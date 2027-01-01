/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM */
/* rt_cond.c — PL/I runtime library (pli_runtime): conditions: signal, ON stack/ONCODE, traps. */
/* Split from pli_rt.c; pli_rt.h + pli_rt_abi.def stay the single ABI source. */
#include "pli_rt.h"
/* The ON state is per-task (QR2.8): rt_sched.h hands out the copy that
 * belongs to the running task (ADR-234). */
#include "rt_sched.h"
#include <stdint.h>
/* stderr printing routes through pli_plat_fprintf (the platform seam). */

void pli_signal_error(const char *msg) {
  pli_rt_fini();
  pli_plat_fprintf(pli_plat_stderr(), "ERROR condition raised: %s\n", msg ? msg : "(unspecified)");
  pli_exit(8);
}

/* Centralised abort path (Phase 6): flush runtime output, print msg, exit 8. */
void pli_abort(const char *msg) {
  pli_rt_fini();
  pli_plat_fprintf(pli_plat_stderr(), "%s\n", msg ? msg : "(unspecified)");
  pli_exit(8);
}

/* ERROR handler stack (rules (91)-(94)): ON pushes a handler entry, REVERT
 * pops, SIGNAL dispatches to the top. Id 0 (and an empty stack) means the
 * system action. Programmer-named conditions (rules (94),(99)) share the
 * stack as tagged entries (key 0 is ERROR). Each entry carries the compiled
 * handler address plus its capture context (rule 91): the establishing-frame
 * addresses of automatics the unit touches, or NULL when the unit touches
 * none. A SIGNAL runs the topmost handler established for its own condition
 * — wherever it was pushed, including another object file — then resumes.
 * Per-task (QR2.8): each task owns its handler stack and ONCODE. Under the
 * fiber model the state follows the fiber, not the OS thread (ADR-234). */
/* Always-inline, portable: MSVC has no __attribute__((always_inline)). */
#if defined(_MSC_VER)
#define PLI_ALWAYS_INLINE __forceinline
#else
#define PLI_ALWAYS_INLINE inline __attribute__((always_inline))
#endif

/* The ON state of the running task. */
static PLI_ALWAYS_INLINE pli_task_local *on_state(void) { return rt_task_local(); }

/* Return capacity when the stack has been popped well below it (C7): nesting
 * has no language limit, and a deep activation must not pin its frames after
 * it unwinds. A failed realloc is harmless (the old block stays valid). */
static PLI_ALWAYS_INLINE void on_shrink(pli_task_local *st) {
  if (st->on_cap > PLI_ON_INIT && st->on_sp <= st->on_cap / 4) {
    int cap = st->on_cap / 2;
    pli_on_frame *ns =
        (pli_on_frame *)pli_plat_realloc(st->on_stack, (size_t)cap * sizeof *ns);
    if (ns) {
      st->on_stack = ns;
      st->on_cap = cap;
    }
  }
}

void rt_pli_on_push(long long key, long long id, void *fn, void *ctx) {
  pli_task_local *st = on_state();
  if (st->on_sp == st->on_cap) {
    int cap = st->on_cap ? st->on_cap * 2 : PLI_ON_INIT;
    pli_on_frame *ns =
        (pli_on_frame *)pli_plat_realloc(st->on_stack, (size_t)cap * sizeof *ns);
    if (!ns)
      pli_abort("ON stack out of memory for a condition");
    st->on_stack = ns;
    st->on_cap = cap;
  }
  st->on_stack[st->on_sp].key = key;
  st->on_stack[st->on_sp].src = 0;
  st->on_stack[st->on_sp].id = id;
  st->on_stack[st->on_sp].fn = fn;
  st->on_stack[st->on_sp].ctx = ctx;
  st->on_stack[st->on_sp].snap = 0;
  ++st->on_sp;
}

/* Topmost id for a key, or 0 when none (or SYSTEM) is established for it.
 * T2a: static inline so the scan folds into the ABI wrapper at C-compile time. */
static PLI_ALWAYS_INLINE
long long rt_pli_on_top(long long key) {
  pli_task_local *st = on_state();
  for (int i = st->on_sp - 1; i >= 0; --i)
    if (st->on_stack[i].key == key)
      return st->on_stack[i].id;
  return 0;
}
/* Topmost handler address for a key, or NULL when none (or SYSTEM). */
static PLI_ALWAYS_INLINE
void *rt_pli_on_top_fn(long long key) {
  pli_task_local *st = on_state();
  for (int i = st->on_sp - 1; i >= 0; --i)
    if (st->on_stack[i].key == key)
      return st->on_stack[i].fn;
  return NULL;
}
/* Capture context of the topmost handler for a key (NULL when none). */
static PLI_ALWAYS_INLINE
void *rt_pli_on_top_ctx(long long key) {
  pli_task_local *st = on_state();
  for (int i = st->on_sp - 1; i >= 0; --i)
    if (st->on_stack[i].key == key)
      return st->on_stack[i].ctx;
  return NULL;
}
/* Establishment scoped to a block activation (rule 91; ADR-350): a repeated
 * ON for the same condition in one activation replaces the earlier unit
 * instead of stacking a second one. `base` is the depth saved at the
 * activation's entry, so only units this activation established are
 * candidates; an entry below `base` belongs to an enclosing activation and
 * stays untouched under the new unit. */
void pli_on_establish(long long key, long long id, char *fn, char *ctx,
                      long long base) {
  pli_task_local *st = on_state();
  if (base < 0)
    base = 0;
  for (int i = st->on_sp - 1; i >= (int)base; --i)
    if (st->on_stack[i].key == key) {
      for (int j = i; j < st->on_sp - 1; ++j)
        st->on_stack[j] = st->on_stack[j + 1];
      --st->on_sp;
      break;
    }
  pli_on_push(key, id, (void *)fn, (void *)ctx);
}

/* REVERT scoped to a block activation (rule 92; ADR-350): drop the topmost
 * entry for `key` only when this activation established it. A REVERT in a
 * block that armed nothing is ignored, never the caller's unit. */
void pli_on_revert(long long key, long long base) {
  pli_task_local *st = on_state();
  if (base < 0 || base > st->on_sp)
    return;
  for (int i = st->on_sp - 1; i >= (int)base; --i)
    if (st->on_stack[i].key == key) {
      for (int j = i; j < st->on_sp - 1; ++j)
        st->on_stack[j] = st->on_stack[j + 1];
      --st->on_sp;
      on_shrink(st);
      return;
    }
}

/* Drop the topmost entry for a key; a no-op when none is established. */
void rt_pli_on_pop(long long key) {
  pli_task_local *st = on_state();
  for (int i = st->on_sp - 1; i >= 0; --i)
    if (st->on_stack[i].key == key) {
      for (int j = i; j < st->on_sp - 1; ++j)
        st->on_stack[j] = st->on_stack[j + 1];
      --st->on_sp;
      on_shrink(st);
      return;
    }
}
/* T2b: combined scan — return the top id for `key` and write its capture
 * context through `ctx_out` in a single pass, halving the per-fault stack
 * walks versus the separate pli_on_top_cond + pli_on_top_ctx pair. */
long long pli_on_top_pair(long long key, char *ctx_out) {
  pli_task_local *st = on_state();
  for (int pass = 0; pass < 2; ++pass) {
    long long want = pass == 0 ? key : -14LL;
    if (pass == 1 && (key == -14LL || key == RT_FINISH_KEY))
      break;
    for (int i = st->on_sp - 1; i >= 0; --i)
      if (st->on_stack[i].key == want) {
        *(void **)ctx_out = st->on_stack[i].ctx;
        return st->on_stack[i].id;
      }
  }
  *(void **)ctx_out = NULL;
  return 0;
}
char *pli_on_top_fn_pair(long long key, char *ctx_out) {
  pli_task_local *st = on_state();
  for (int pass = 0; pass < 2; ++pass) {
    long long want = pass == 0 ? key : -14LL;
    if (pass == 1 && (key == -14LL || key == RT_FINISH_KEY))
      break;
    for (int i = st->on_sp - 1; i >= 0; --i)
      if (st->on_stack[i].key == want) {
        *(void **)ctx_out = st->on_stack[i].ctx;
        return (char *)st->on_stack[i].fn;
      }
  }
  *(void **)ctx_out = NULL;
  return NULL;
}

/* FINISH (rule 94; ADR-322): raised in a task when the procedure the task
 * was created for returns. The spawn wrapper records that procedure in the
 * per-task state, and every procedure exit that has an ON unit in scope asks
 * here whether it is the one — a nested call, a normal call, and the main
 * task are all no-ops. The unit runs before the event completes, so a
 * waiter sees the writes it made. RT_FINISH_KEY is defined in rt_fiber.h.
 */
void pli_task_finish_target(char *fn) {
  on_state()->finish_fn = (void *)fn;
}
void pli_signal_finish(char *fn) {
  pli_task_local *st = on_state();
  if (!fn || st->finish_fn != (void *)fn)
    return;
  char *ctx = NULL;
  char *h = pli_on_top_fn_pair(RT_FINISH_KEY, (char *)&ctx);
  if (!h)
    return; /* no unit: the implicit action is simply to end the task */
  /* IRGen's handler takes its capture context as the only argument; the
   * pointer round-trip through a union avoids an object-to-function cast. */
  union {
    char *obj;
    void (*fn)(void *);
  } u;
  u.obj = h;
  /* Push an ON context around the FINISH unit so the ON builtins read the
   * condition; pop restores the caller's ONCODE. */
  pli_on_ctx_push((long long)RT_FINISH_KEY, 0, NULL, 0, NULL, 0);
  u.fn(ctx);
  pli_on_ctx_pop();
}

void pli_on_push_error(long long id, char *fn, char *ctx) {
  pli_on_push(0, id, (void*)fn, (void*)ctx);
}
void pli_on_pop_error(void) {
  pli_on_pop(0);
}
long long pli_on_top_error(void) {
  return pli_on_top(0);
}
void pli_on_push_cond(long long key, long long id, char *fn, char *ctx) {
  pli_on_push(key, id, (void*)fn, (void*)ctx);
}
void pli_on_pop_cond(long long key) {
  pli_on_pop(key);
}
long long pli_on_top_cond(long long key) {
  return pli_on_top(key);
}
char *pli_on_top_fn(long long key) {
  return (char*)rt_pli_on_top_fn(key);
}
char *pli_on_top_ctx(long long key) {
  return (char*)rt_pli_on_top_ctx(key);
}
long long pli_on_depth_error(void) {
  return on_state()->on_sp;
}
void pli_on_reset_error(long long d) {
  pli_task_local *st = on_state();
  if (d >= 0 && d <= st->on_sp) {
    st->on_sp = (int)d;
    on_shrink(st);
  }
}

/* A11: copy the attacher's ON units into `dst` (the new task's per-task
 * state), skipping FINISH so an inherited FINISH unit can never fire in the
 * wrong task. The fn/ctx pointers are shallow-copied: compiled code and
 * capture contexts are shared with the attacher, matching capture-context
 * lifetime (ADR-253). Called at spawn with rt_cur == the attacher, so
 * rt_task_local() is the source. Mirrors the OOM abort of rt_pli_on_push. */
void pli_on_inherit(pli_task_local *dst) {
  pli_task_local *src = rt_task_local(); /* the attacher */
  if (dst->on_stack) {
    pli_plat_free(dst->on_stack);
    dst->on_stack = NULL;
  }
  /* Leave dst in a consistent state: a recycled fiber may carry a stale
   * on_cap with a now-freed on_stack. */
  dst->on_sp = 0;
  dst->on_cap = 0;
  /* The ON context stack and CONVERSION retry state are transient per
   * handler invocation and are never inherited by a new task. */
  dst->on_ctx_sp = 0;
  dst->conv_buf = NULL;
  dst->conv_lenp = NULL;
  dst->conv_cap = 0;
  dst->conv_bad_idx = 0;
  dst->conv_retry = 0;
  int n = 0;
  for (int i = 0; i < src->on_sp; ++i)
    if (src->on_stack[i].key != RT_FINISH_KEY)
      ++n;
  if (n) {
    dst->on_stack =
        (pli_on_frame *)pli_plat_malloc((size_t)n * sizeof(pli_on_frame));
    if (!dst->on_stack)
      pli_abort("ON stack out of memory for inheritance");
    int k = 0;
    for (int i = 0; i < src->on_sp; ++i)
      if (src->on_stack[i].key != RT_FINISH_KEY)
        dst->on_stack[k++] = src->on_stack[i]; /* shallow copy of fn/ctx */
    dst->on_sp = n;
    dst->on_cap = n;
  }
}
int pli_oncode(void) {
  return on_state()->oncode;
}
void pli_set_oncode(int c) {
  on_state()->oncode = c;
}

/* ON context (IBM built-ins, CF-10b): one frame per handler invocation,
 * tracking the raised condition so ONPROC/ONLOC/ONCONDCOND/ONCONDID/ONCODE
 * read task-local state. pli_on_ctx_push saves the previous ONCODE, sets the
 * new one and pushes the frame; pli_on_ctx_pop restores the saved ONCODE. */
static PLI_ALWAYS_INLINE void ctx_fill(char *dst, long long cap, const char *src,
                                       long long len) {
  long long n = (len < 0) ? 0 : (len > cap ? cap : len);
  for (long long i = 0; i < n; ++i)
    dst[i] = src[i];
  for (long long i = n; i < cap; ++i)
    dst[i] = ' ';
}

void pli_on_ctx_push(long long key, long long code, const char *proc,
                     long long proc_len, const char *cond, long long cond_len) {
  pli_task_local *st = on_state();
  if (st->on_ctx_sp == st->on_ctx_cap) {
    int cap = st->on_ctx_cap ? st->on_ctx_cap * 2 : 8;
    pli_on_ctx_frame *ns = (pli_on_ctx_frame *)pli_plat_realloc(
        st->on_ctx, (size_t)cap * sizeof *ns);
    if (!ns)
      pli_abort("ON context stack out of memory");
    st->on_ctx = ns;
    st->on_ctx_cap = cap;
  }
  pli_on_ctx_frame *f = &st->on_ctx[st->on_ctx_sp++];
  f->saved_oncode = st->oncode;
  f->key = key;
  f->code = code;
  st->oncode = (int)code;
  ctx_fill(f->proc, PLI_ON_CTX_NAME, proc ? proc : "", proc ? proc_len : 0);
  ctx_fill(f->cond, PLI_ON_CTX_NAME, cond ? cond : "", cond ? cond_len : 0);
}

void pli_on_ctx_pop(void) {
  pli_task_local *st = on_state();
  if (st->on_ctx_sp > 0) {
    --st->on_ctx_sp;
    st->oncode = st->on_ctx[st->on_ctx_sp].saved_oncode;
  }
}

/* The top context frame, or NULL (and 0) out of context. */
static PLI_ALWAYS_INLINE int ctx_top(pli_on_ctx_frame **out) {
  pli_task_local *st = on_state();
  if (st->on_ctx_sp <= 0) {
    *out = NULL;
    return 0;
  }
  *out = &st->on_ctx[st->on_ctx_sp - 1];
  return 1;
}

/* ONPROC()/ONPROCEDURE()/ONLOC(): the raiser procedure name, CHAR(64)
 * blank-padded in context, blanks out of context. */
void pli_onproc(char *buf, long long cap) {
  pli_on_ctx_frame *f;
  if (!ctx_top(&f))
    ctx_fill(buf, cap, "", 0);
  else
    ctx_fill(buf, cap, f->proc, PLI_ON_CTX_NAME);
}

/* ONCONDCOND(): the raised condition name, CHAR(64), only for user
 * (CONDITION) contexts; a null (blank) string otherwise. */
void pli_oncondcond(char *buf, long long cap) {
  pli_on_ctx_frame *f;
  if (!ctx_top(&f) || !(f->key > 0 || f->key <= -2000000))
    ctx_fill(buf, cap, "", 0);
  else
    ctx_fill(buf, cap, f->cond, PLI_ON_CTX_NAME);
}

/* ONCONDID(): the IBM ONCONDID code of the raised condition, 0 out of
 * context. User conditions (positive FNV key or internal <= -2000000) are 3. */
int pli_oncondid(void) {
  pli_on_ctx_frame *f;
  if (!ctx_top(&f))
    return 0;
  if (f->key > 0 || f->key <= -2000000)
    return 3; /* CONDITION */
  switch (f->key) {
    case 0: return 7;    /* ERROR */
    case -1: return 15;  /* SIZE */
    case -2: return 19;  /* SUBSCRIPTRANGE */
    case -3: return 23;  /* ZERODIVIDE */
    case -4: return 4;   /* CONVERSION */
    case -5: return 17;  /* STRINGRANGE */
    case -6: return 8;   /* FINISH */
    case -7: return 1;   /* AREA */
    case -8: return 22;  /* UNDERFLOW */
    case -9: return 13;  /* OVERFLOW */
    case -10: return 9;  /* FIXEDOVERFLOW */
    case -11: return 18; /* STRINGSIZE */
    case -12: return 16; /* STORAGE */
    case -15: return 2;  /* ATTENTION */
    default: break;
  }
  if (f->key >= -1000 && f->key < -2000) return 5;   /* ENDFILE */
  if (f->key >= -2000 && f->key < -3000) return 21;  /* UNDEFINEDFILE */
  if (f->key >= -3000 && f->key < -4000) return 6;   /* ENDPAGE */
  if (f->key >= -4000 && f->key < -5000) return 14;  /* RECORD */
  if (f->key >= -5000 && f->key < -6000) return 11;  /* KEY */
  if (f->key >= -6000 && f->key < -7000) return 12;  /* NAME */
  return 0;
}

/* Metadata-limited ON builtins (CF-10b): the compiler does not track line
 * numbers, subscripts or offsets, so IBM's zero defaults are returned. */
int pli_onoffset(void) { return 0; }
int pli_online(void) { return 0; }
int pli_onsubscript(void) { return 0; }
int pli_onlbound(void) { return 0; }
int pli_onhbound(void) { return 0; }

/* Flush list output so condition diagnostics precede handler output. */
static void rt_cond_flush(void) {
  rt_flush_stdout();
  pli_plat_fflush(pli_plat_stdout());
}

void pli_stringsize(void) {
  rt_cond_flush();
  pli_plat_fprintf(pli_plat_stderr(), "STRINGSIZE: string truncated\n");
}

void pli_zdiv_msg(void) {
  rt_cond_flush();
  pli_plat_fprintf(pli_plat_stderr(), "ZERODIVIDE: division by zero\n");
}

void pli_subrg_msg(void) {
  rt_cond_flush();
  pli_plat_fprintf(pli_plat_stderr(), "SUBSCRIPTRANGE: subscript out of range\n");
}

void pli_conv_msg(void) {
  rt_cond_flush();
  pli_plat_fprintf(pli_plat_stderr(), "CONVERSION: invalid numeric conversion\n");
}

void pli_cond_msg(const char *name, long long len, long long key) {
  (void)key;
  rt_cond_flush();
  if (len < 0)
    len = 0;
  pli_plat_fprintf(pli_plat_stderr(), "CONDITION condition raised: %.*s\n",
                   (int)len, name ? name : "");
}

void pli_on_snap_top(void) {
  pli_task_local *st = on_state();
  if (st->on_sp > 0)
    st->on_stack[st->on_sp - 1].snap = 1;
}

void pli_on_snap(long long key) {
  pli_task_local *st = on_state();
  for (int pass = 0; pass < 2; ++pass) {
    long long want = pass == 0 ? key : -14LL;
    if (pass == 1 && (key == -14LL || key == RT_FINISH_KEY))
      break;
    for (int i = st->on_sp - 1; i >= 0; --i) {
      if (st->on_stack[i].key != want)
        continue;
      if (st->on_stack[i].snap) {
        rt_cond_flush();
        pli_plat_fprintf(pli_plat_stdout(),
                         "SNAP: condition raised (ONCODE diagnostic), oncode=%d\n",
                         st->oncode);
        pli_plat_fflush(pli_plat_stdout());
      }
      return;
    }
  }
}

/* RESIGNAL (rule 91): invoke the next eligible unit below the innermost
   matching frame. The inner unit is still running and stays on the stack. */
long long pli_resignal_run(long long key, long long code) {
  pli_task_local *st = on_state();
  int first = -1;
  for (int i = st->on_sp - 1; i >= 0; --i) {
    if (st->on_stack[i].key == key) {
      first = i;
      break;
    }
  }
  if (first < 0) {
    for (int i = st->on_sp - 1; i >= 0; --i) {
      if (st->on_stack[i].key == -14LL) {
        first = i;
        break;
      }
    }
  }
  for (int j = first - 1; j >= 0; --j) {
    pli_on_frame fr = st->on_stack[j];
    if (fr.key != key && fr.key != -14LL)
      continue;
    if (!fr.fn)
      return 0;
    /* Push an ON context around the outer unit so the ON builtins read the
     * resignaled condition; pop restores the caller's ONCODE. */
    pli_on_ctx_push((long long)key, (long long)code, NULL, 0, NULL, 0);
    typedef void (*OnFn)(void *);
    union { void *p; OnFn f; } u;
    u.p = fr.fn;
    u.f(fr.ctx);
    pli_on_ctx_pop();
    return 1;
  }
  return 0;
}

static long long rt_clamp_len(long long n, long long cap) {
  if (n < 0)
    return 0;
  return n > cap ? cap : n;
}

void pli_conv_begin(char *buf, char *lenp, long long cap) {
  long long *lenptr = (long long *)lenp;
  pli_task_local *st = on_state();
  st->conv_buf = buf;
  st->conv_lenp = lenptr;
  st->conv_cap = cap;
  st->conv_retry = 0;
  long long n = lenptr ? *lenptr : 0;
  long long bad = 0;
  int found = 0;
  for (long long i = 0; i < n; ++i) {
    char c = buf[i];
    if ((c >= '0' && c <= '9') || c == ' ' || c == '+' || c == '-' ||
        c == '.' || c == 'e' || c == 'E')
      continue;
    bad = i;
    found = 1;
    break;
  }
  st->conv_bad_idx = found ? bad : 0;
}

long long pli_onchar_get(void) {
  pli_task_local *st = on_state();
  if (!st->conv_buf || !st->conv_lenp)
    return 32; /* blank outside a CONVERSION */
  long long n = *st->conv_lenp;
  if (st->conv_bad_idx < 0 || st->conv_bad_idx >= n)
    return 32; /* blank outside a CONVERSION */
  return (long long)(unsigned char)st->conv_buf[st->conv_bad_idx];
}

void pli_onchar_set(long long c) {
  pli_task_local *st = on_state();
  if (!st->conv_buf || !st->conv_lenp)
    return;
  long long n = *st->conv_lenp;
  if (st->conv_bad_idx < 0 || st->conv_bad_idx >= n)
    return;
  st->conv_buf[st->conv_bad_idx] = (char)c;
  st->conv_retry = 1;
}

void pli_onsource_char_set(char *src, long long n) {
  pli_task_local *st = on_state();
  if (!st->conv_buf || !st->conv_lenp)
    return;
  long long len = rt_clamp_len(n, st->conv_cap);
  pli_memcpy(st->conv_buf, src, (size_t)len);
  *st->conv_lenp = len;
  st->conv_retry = 1;
}

long long pli_conv_retry_get(void) {
  return on_state()->conv_retry;
}

void pli_conv_save(char *dst) {
  long long *d = (long long *)dst;
  pli_task_local *st = on_state();
  d[0] = (long long)(uintptr_t)st->conv_buf;
  d[1] = (long long)(uintptr_t)st->conv_lenp;
  d[2] = st->conv_cap;
  d[3] = st->conv_bad_idx;
  d[4] = st->conv_retry;
}

void pli_conv_restore(char *src) {
  const long long *s = (const long long *)src;
  pli_task_local *st = on_state();
  st->conv_buf = (char *)(uintptr_t)s[0];
  st->conv_lenp = (long long *)(uintptr_t)s[1];
  st->conv_cap = s[2];
  st->conv_bad_idx = s[3];
  st->conv_retry = s[4];
}

/* ONKEY() (rule (123), Appendix 1): returns BIT(1) = 1 if a SIGNAL is
   currently being handled (i.e. we're inside an ON handler unit). */
int pli_onkey(void) {
  return on_state()->on_sp > 0 ? 1 : 0;
}

/* ONSOURCE() (rule (123), Appendix 1): returns the key of the current
   SIGNAL's source condition (0 = SYSTEM/none). */
int pli_on_source(void) {
  pli_task_local *st = on_state();
  if (st->on_sp > 0)
    return (int)st->on_stack[st->on_sp - 1].src;
  return st->on_source;
}

/* ONSOURCE = key (TR 123, ADR-210): set the source condition key of the
   currently-handled SIGNAL. If inside an ON handler, sets the topmost stack
   entry; otherwise stores a pending key for later ONSOURCE() reads. The
   entry's own condition key is a separate field: overwriting it would make
   the ERROR handler unfindable (pli_on_top / pli_on_pop match on it). */
void pli_set_on_source(int key) {
  pli_task_local *st = on_state();
  if (st->on_sp > 0)
    st->on_stack[st->on_sp - 1].src = (long long)key;
  else
    st->on_source = key;
}

/* ONFILE() (rule (123), Appendix 1): the file of the current I/O condition.
   No file-condition tracking exists while ON ENDFILE/KEY stays diagnosed, so
   every reachable call is out-of-context -> blank (IBM's null string). */
void pli_onfile(char *buf, long long cap) {
  for (long long i = 0; i < cap; ++i)
    buf[i] = ' ';
}

/* UNSPEC(var) = bits (rule (123), ADR-196): copy raw storage. Copies min(srcLen,
   dstSize) bytes; remaining dst bytes are zero-filled when src is shorter. */
void pli_unspec_assign(char *dst, long long dstSize, char *src, long long srcLen) {
  long long n = srcLen < dstSize ? srcLen : dstSize;
  pli_memcpy(dst, src, (size_t)n);
  if (n < dstSize) {
    char *tail = dst + n;
    for (long long i = 0; i < dstSize - n; ++i)
      tail[i] = 0;
  }
}

/* SUBSCRIPTRANGE abort (no handler): a runtime subscript is out of bounds.
 * Reached when no SUBSCRIPTRANGE handler is established; otherwise IRGen
 * routes the trap to the handler and resumes with the index clamped. */
void pli_subscript_oob(void) {
  pli_abort("SUBSCRIPTRANGE: array subscript out of bounds");
}

/* ZERODIVIDE abort (no handler): division or modulo by zero. Reached when no
 * ZERODIVIDE handler is established; otherwise IRGen routes the trap to the
 * handler and resumes with 0. */
void pli_zerodivide(void) {
  pli_abort("ZERODIVIDE: division by zero");
}

/* FIXED overflow (QR1.2: binary arithmetic, decimal precision, float to
 * fixed conversions): abort path of the SIZE dispatch (QR1.4, ADR-097).
 * Reached when no SIZE handler is established; otherwise IRGen routes the
 * trap to the SIZE handler and resumes. */
void pli_fixed_overflow(void) {
  pli_signal_error("FIXED overflow");
}

/* CONVERSION abort (rule 94, ADR-170): character-to-fixed conversion of text
 * with no valid digits. Reached when no CONVERSION handler is established;
 * otherwise IRGen routes the trap to the CONVERSION handler and resumes with 0. */
void pli_conversion(void) {
  pli_signal_error("CONVERSION: invalid numeric conversion");
}

/* STRINGRANGE implicit action (rules (60)-(63),(94), ADR-297): the condition
 * was raised but no handler is established. IBM prints a message and resumes
 * with the clamped SUBSTR value, so this returns to the trap's join. The
 * stdout flush keeps the message in source order with list-directed output. */
void pli_stringrange(void) {
  rt_flush_stdout();
  pli_plat_fflush(pli_plat_stdout());
  pli_plat_fprintf(pli_plat_stderr(), "STRINGRANGE: substring arguments out of range\n");
}

/* UNDERFLOW (rule 94; ADR-326): IBM's implicit action is a message and
 * execution continues; the trap lowering has already set the result to 0. */
void pli_underflow(void) {
  rt_flush_stdout();
  pli_plat_fflush(pli_plat_stdout());
  pli_plat_fprintf(pli_plat_stderr(), "UNDERFLOW: floating-point result too small\n");
}

/* OVERFLOW (rule 94; ADR-333): IBM's implicit action is a message followed by
 * ERROR, which aborts when no ERROR unit is established. With an OVERFLOW unit
 * the dispatcher runs it; a normal return then raises ERROR from IRGen. */
void pli_overflow(void) {
  rt_flush_stdout();
  pli_plat_fflush(pli_plat_stdout());
  pli_plat_fprintf(pli_plat_stderr(), "OVERFLOW: floating-point result too large\n");
  pli_signal_error("OVERFLOW");
}

/* FIXEDOVERFLOW (rule 94; ADR-334): same implicit action, message then ERROR.
 * A unit that returns normally resumes; this entry is the no-unit path. */
void pli_fixedoverflow(void) {
  rt_flush_stdout();
  pli_plat_fflush(pli_plat_stdout());
  pli_plat_fprintf(pli_plat_stderr(), "FIXEDOVERFLOW: decimal result longer than 31 digits\n");
  pli_signal_error("FIXEDOVERFLOW");
}

/* OVERFLOW's normal-return rule (rule 94; ADR-333): a unit that returns
 * normally raises ERROR, and with no ERROR unit the system action is this
 * message followed by the abort. */
void pli_overflow_error(void) {
  rt_flush_stdout();
  pli_plat_fflush(pli_plat_stdout());
  pli_signal_error("normal return from an OVERFLOW unit");
}

/* ALLOCATE (rule 87): heap-allocate n bytes for a based structure. A null
 * return would be an ALLOCATION condition (M4); the interim raises a hard
 * error. */

