/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM */
/* runtime/platform/windows/rt_plat.c — default platform TU: the host half of the split
 * runtime. Implements every symbol declared in pli_rt_plat.h against the host
 * libc/pthreads (or Win32), so the portable TUs stay branch-free. Bodies are
 * the former pli_rt_port.h wrappers (ADR-221) plus the sync/pli_thread.h
 * backends, moved out-of-line unchanged. This is the TU --rt-platform
 * replaces: a custom platform provides these same symbols and the portable
 * blob links against it untouched. Self-contained by contract: names only
 * libc and pli_rt_plat.h here. */
#define _CRT_SECURE_NO_WARNINGS

#include "platform/pli_rt_plat.h"

#include <stdarg.h>
#include <io.h>

/* --- allocation: direct libc (the portable TUs must not name these) */
void *pli_plat_malloc(size_t n) { return malloc(n); }
void *pli_plat_calloc(size_t n, size_t size) { return calloc(n, size); }
void *pli_plat_realloc(void *p, size_t n) { return realloc(p, n); }
void pli_plat_free(void *p) { free(p); }

/* --- exit/abort raw ends (flushing happens in portable pli_exit/pli_abort) */
void pli_plat_exit(int code) { exit(code); }
void pli_plat_abort(void) { abort(); }

void pli_plat_pause(void) {
#if defined(__i386__) || defined(__x86_64__)
  __builtin_ia32_pause();
#else
  /* noop on non-x86 targets */
#endif
}

void rt_fiber_unsupported(void) {
  pli_plat_fprintf(stderr, "TASK: this platform has no fiber backend\n");
  pli_plat_abort();
}

/* --- process spawn: one branch per platform, wait-status dance included */
FILE *pli_plat_popen(const char *cmd, const char *mode) {
  return _popen(cmd, mode);
}
int pli_plat_pclose(FILE *fp) {
  return _pclose(fp);
}
int pli_plat_system(const char *cmd) {
  return system(cmd);
}

/* --- calendar time: re-entrant POSIX, locked _s on Windows */
time_t pli_plat_time(time_t *t) { return time(t); }
void pli_plat_localtime(const time_t *t, struct tm *out) {
  localtime_s(out, t);
}

/* --- FILE I/O: mode strings ("r"/"w" vs "rb"/"wb") chosen by the callers */
FILE *pli_plat_fopen(const char *path, const char *mode) { return fopen(path, mode); }
int pli_plat_fclose(FILE *fp) { return fclose(fp); }
size_t pli_plat_fread(void *p, size_t size, size_t n, FILE *fp) {
  return fread(p, size, n, fp);
}
size_t pli_plat_fwrite(const void *p, size_t size, size_t n, FILE *fp) {
  return fwrite(p, size, n, fp);
}
int pli_plat_fgetc(FILE *fp) { return fgetc(fp); }
int pli_plat_getchar(void) { return getchar(); }
int pli_plat_fputc(int c, FILE *fp) { return fputc(c, fp); }
int pli_plat_fflush(FILE *fp) { return fflush(fp); }
int pli_plat_ferror(FILE *fp) { return ferror(fp); }
/* Buffering control (for BUFFERED/UNBUFFERED OPEN options). */
int pli_plat_setvbuf(FILE *fp, char *buf, int mode, size_t size) {
#if defined(__APPLE__) || defined(__MACH__)
  /* macOS doesn't export setvbuf from libc.dylib; accept but no-op. */
  (void)fp; (void)buf; (void)mode; (void)size;
  return 0;
#else
  return setvbuf(fp, buf, mode, size);
#endif
}
/* Sequential record positioning (REWRITE/DELETE, rule (112)). POSIX uses the
 * ISO seek/tell pair: `long` is 64-bit on the LP64 targets, and a record file
 * larger than 2 GiB is out of scope for this slice. Windows needs the 64-bit
 * CRT calls (long is 32-bit there). */
int pli_plat_fseek(FILE *fp, long long off, int whence) {
  return _fseeki64(fp, off, whence);
}
long long pli_plat_ftell(FILE *fp) {
  return _ftelli64(fp);
}
/* Truncate after a DELETE has shifted the tail down. The caller flushes
 * first; this flushes again because the FILE position must be settled. */
int pli_plat_ftruncate(FILE *fp, long long size) {
  if (fflush(fp) != 0)
    return -1;
  return _chsize_s(_fileno(fp), size);
}
/* Printf via vfprintf: the ... crosses the seam, so __builtin_va_list never
 * appears in the portable blob's ABI. */
int pli_plat_fprintf(FILE *fp, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int n = vfprintf(fp, fmt, ap);
  va_end(ap);
  return n;
}
/* Standard streams: POSIX exports them as globals, Windows as macros. */
FILE *pli_plat_stdout(void) { return stdout; }
FILE *pli_plat_stderr(void) { return stderr; }

/* --- the tasking model (ADR-234): the environment, the machine, the clock */
const char *pli_plat_getenv(const char *name) {
  const char *v = getenv(name);
  return v ? v : "";
}

/* --- threading backends (single selection block; bodies ex pli_thread.h) */
/* Windows backend (first half). */
#include <process.h>
/* The tasking model (ADR-234): the machine size, a monotonic clock, the
 * page size, and a lazily committed fiber stack with a guard page below. */
int pli_plat_cpu_count(void) {
  SYSTEM_INFO si;
  GetSystemInfo(&si);
  return (int)si.dwNumberOfProcessors;
}
long long pli_plat_now_ms(void) { return (long long)GetTickCount64(); }
long long pli_plat_now_us(void) {
  LARGE_INTEGER f, t;
  QueryPerformanceFrequency(&f);
  QueryPerformanceCounter(&t);
  return (long long)(t.QuadPart * 1000000 / f.QuadPart);
}
size_t pli_plat_page_size(void) {
  SYSTEM_INFO si;
  GetSystemInfo(&si);
  return (size_t)si.dwPageSize;
}
/* Read standard input without the stdio buffer: the input broker reads on
 * its own thread, and the bytes it hands to the tasks must be the same
 * bytes the program would have read - so the stdio buffer must not be in
 * the way. */
int pli_plat_stdin_read(char *buf, int n) {
  if (n <= 0)
    return 0;
  HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
  if (h == NULL || h == INVALID_HANDLE_VALUE)
    return 0;
  DWORD got = 0;
  if (!ReadFile(h, buf, (DWORD)n, &got, NULL))
    return 0; /* a console with no input: the read fails */
  return (int)got;
}
/* Windows needs nothing per thread: the vectored handler is process-wide,
 * and the overflow report's emergency stack is allocated by the handler
 * itself on whatever thread faults. */
void pli_plat_thread_init(void) {}

/* The fiber stack: address space, not memory.
 *
 * The ceiling is reserved, not committed: a task that never touches its
 * stack costs one chunk, not the whole ceiling, so a program with ten
 * thousand tasks still fits in a small address space. The pages are
 * committed as the stack grows into them, by the vectored handler below:
 * it recognises a fault on a chunk's guard page, commits the next chunk
 * and lifts the guard, and the stack grows on. A stack that reaches the
 * last guard page has run out of room, and it is reported as an overflow.
 *
 * The stacks come from an *arena*: one reservation, carved into slots.
 * A program with twenty thousand tasks would otherwise make twenty
 * thousand reservations, and the reservation itself is a kernel call
 * that costs about a microsecond each. One arena costs one call. The
 * slots are handed out from a free list, and a slot's guard page sits
 * between it and the next one, so a stack that runs out faults into its
 * own guard and is reported as an overflow.
 *
 * The arena is listed in a lock-free list: the handler may run at any
 * moment, so it takes no lock. The list only grows — a stack that is
 * released stays in the list, and committing a released stack fails, which
 * leaves the fault to the default handler (a real crash, reported as
 * such). */
/* The stack grows in chunks (ADR-239).
 *
 * A chunk is RT_STACK_CHUNK bytes: usable stack with a guard page at its
 * bottom. The guard is what makes the growth fault, and the handler
 * commits the next chunk and lifts the guard, so the stack grows on.
 *
 * The guard page is not decoration. The kernel builds the exception
 * record on the *user's* stack, so the handler needs committed memory
 * below the stack pointer that faulted. A stack that ran into
 * uncommitted memory would fault the kernel's own bookkeeping first, and
 * the process would die before the handler could do anything. The chunk
 * above the guard is that memory: the fault happens on the guard, and
 * the room the kernel needs is in the chunk above it. */
#define RT_STACK_CHUNK (64u * 1024u) /* the commit granularity */
#define RT_ARENA_SLOTS 64             /* slots per arena reservation */

static INIT_ONCE rt_stacks_once = INIT_ONCE_STATIC_INIT;
static PVOID rt_veh = NULL;

/* The arena: one reservation, carved into slots.
 *
 * A program with twenty thousand tasks would otherwise make twenty thousand
 * reservations, and a reservation is a kernel call that costs about a
 * microsecond. One arena costs one call, and the slots come out of it
 * without one.
 *
 * The arena is only used for stacks of one size at a time: the first stack
 * of a given size creates the arena, and later stacks of that size take
 * slots from it. The arena's slots are equal-sized, so a faulting address
 * names its slot by arithmetic - the handler searches no list.
 *
 * A slot is laid out from its bottom up, because that is the direction a
 * stack grows:
 *
 *     +----------------------+  slot_base + slot
 *     |  the stack's top     |  the fiber starts here
 *     |  (grows downward)    |
 *     |                      |
 *     |  the usable region  |  the chunks, with a guard page
 *     |                      |  at the bottom of each
 *     +----------------------+  slot_base + page
 *     |  the guard page      |  a write that lands outside the
 *     |                      |  stack stops here
 *     +----------------------+  slot_base
 *
 * The usable region is a whole number of chunks. Each chunk ends with a
 * guard page, and the handler commits the next chunk and lifts the guard
 * when the stack reaches it. The slot's own guard page, below the usable
 * region, catches a write that lands outside the stack altogether.
 *
 * The free list is shared by the workers, so it is guarded by a spin lock:
 * the critical section is a couple of instructions, and a stack allocation
 * is not the hot path (the fiber pool reuses the stacks). */
typedef struct RtArena {
  struct RtArena *next;
  char *base;        /* the reservation */
  size_t bytes;      /* its size */
  size_t slot;       /* the slot size: the usable size plus the guard page */
  size_t usable;     /* the usable size of a slot */
  size_t page;       /* the guard page size */
  volatile LONG *free_slots; /* the free slot indices, LIFO */
  int free_top;      /* how many are on the free list */
  int free_count;    /* the free list's capacity */
  volatile LONG lock; /* the free list's spin lock */
} RtArena;

static RtArena *rt_arenas = NULL;
static volatile LONG rt_arena_lock = 0;

static LONG CALLBACK rt_stack_veh(EXCEPTION_POINTERS *ep);

/* The stack overflow report (ADR-239).
 *
 * A fiber stack that runs out of room faults on its guard page, and the
 * vectored handler cannot run on the faulting stack: the stack is full,
 * and the dispatcher that called the handler needed stack room below the
 * faulting stack pointer too. So the report runs on an *emergency stack*:
 * the exception context is rewritten to continue there, and the report
 * exits the program.
 *
 * This is the Windows counterpart of the alternate stack that POSIX gives
 * the signal handler (ADR-237). Both platforms say the same thing and
 * exit with the same code. */
#define RT_EMERGENCY_BYTES (64u * 1024u)
static __declspec(thread) char *rt_emergency = NULL;

/* The emergency stack, allocated the first time a thread needs it. */
static char *rt_emergency_get(void) {
  if (!rt_emergency)
    rt_emergency = (char *)VirtualAlloc(NULL, RT_EMERGENCY_BYTES,
                                        MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
  return rt_emergency;
}

/* The report. It runs on the emergency stack and never returns. */
__declspec(noreturn) static void rt_overflow_report(void) {
  static const char msg[] =
      "TASK: stack overflow (the task's stack ran out)\n";
  DWORD n = 0;
  HANDLE h = GetStdHandle(STD_ERROR_HANDLE);
  WriteFile(h, msg, (DWORD)(sizeof msg - 1), &n, NULL);
  ExitProcess(134);
}

/* Report the overflow: continue execution on the emergency stack, where
 * there is room for the report. */
static LONG rt_report_overflow(EXCEPTION_POINTERS *ep) {
  char *alt = rt_emergency_get();
  if (!alt)
    return EXCEPTION_CONTINUE_SEARCH; /* no room anywhere: let it crash */
  CONTEXT *ctx = ep->ContextRecord;
  /* The report is entered as if it had been called: the emergency
   * stack's top is the return address slot, so the frame that the
   * prologue sets up lands 16-byte aligned, as the ABI wants. ARM64 has
   * no return slot (the link register carries it) and requires SP to stay
   * 16-byte aligned, so park it 16 bytes below the top instead. */
#if defined(__aarch64__)
  ctx->Sp = (DWORD64)((uintptr_t)alt + RT_EMERGENCY_BYTES - 16);
  ctx->Pc = (DWORD64)(uintptr_t)rt_overflow_report;
#else
  ctx->Rsp = (DWORD64)((uintptr_t)alt + RT_EMERGENCY_BYTES - 8);
  ctx->Rip = (DWORD64)(uintptr_t)rt_overflow_report;
#endif
  return EXCEPTION_CONTINUE_EXECUTION;
}

static BOOL CALLBACK rt_stacks_init_cb(PINIT_ONCE o, PVOID p, PVOID *c) {
  (void)o;
  (void)p;
  (void)c;

  rt_veh = AddVectoredExceptionHandler(1, rt_stack_veh);
  return TRUE;
}

/* The arena that holds the faulting address, or NULL. The slots are
 * equal-sized, so the slot is found by arithmetic. */
static RtArena *rt_arena_of(char *addr) {
  for (RtArena *a = rt_arenas; a; a = a->next) {
    if (addr >= a->base && addr < a->base + a->bytes)
      return a;
  }
  return NULL;
}

static LONG CALLBACK rt_stack_veh(EXCEPTION_POINTERS *ep) {
  EXCEPTION_RECORD *r = ep->ExceptionRecord;
  /* A guard page reports a guard violation (STATUS_GUARD_PAGE_VIOLATION,
   * 0x80000001) and an uncommitted page reports an access violation. Both
   * mean the same thing here: the stack reached a page it may not use. The
   * address tells a real fault from ours. */
  if (r->ExceptionCode != EXCEPTION_ACCESS_VIOLATION &&
      r->ExceptionCode != 0x80000001u)
    return EXCEPTION_CONTINUE_SEARCH;
  /* ExceptionAddress is the faulting *instruction*; the address that was
   * actually accessed is the first extra information field. */
  char *fault = (char *)r->ExceptionInformation[1];
  size_t page = pli_plat_page_size();
  RtArena *a = rt_arena_of(fault);
  if (!a)
    return EXCEPTION_CONTINUE_SEARCH;
  size_t idx = (size_t)(fault - a->base) / a->slot;
  char *usable = a->base + idx * a->slot + a->page;
  if (fault < usable || fault >= usable + a->usable)
    return EXCEPTION_CONTINUE_SEARCH;
  /* The chunks are counted from the top, because the stack starts at the
   * top and grows down. A chunk is a page of guard at its bottom and
   * usable stack above it. */
  char *top = usable + a->usable;
  size_t chunk = ((size_t)(top - fault) - 1) / RT_STACK_CHUNK;
  char *lo = top - (chunk + 1) * RT_STACK_CHUNK; /* the chunk's bottom */
  if (fault >= lo + page)
    return EXCEPTION_CONTINUE_SEARCH; /* not the guard: a real fault */
  /* The guard page at the bottom of this chunk: the stack has filled the
   * chunk. Commit the next one and lift the guard, and the stack grows
   * on into it. */
  if ((chunk + 1) * RT_STACK_CHUNK < a->usable) {
    char *next = lo - RT_STACK_CHUNK;
    if (!VirtualAlloc(next + page, RT_STACK_CHUNK - page, MEM_COMMIT, PAGE_READWRITE))
      return EXCEPTION_CONTINUE_SEARCH;
    /* PAGE_GUARD is a flag on top of a protection, not a protection by
     * itself. */
    if (!VirtualAlloc(next, page, MEM_COMMIT, PAGE_GUARD | PAGE_READWRITE))
      return EXCEPTION_CONTINUE_SEARCH;
    DWORD old = 0;
    /* Lift the guard: the stack grows on through it. */
    if (!VirtualProtect(lo, page, PAGE_READWRITE, &old))
      return EXCEPTION_CONTINUE_SEARCH;
    return EXCEPTION_CONTINUE_EXECUTION;
  }
  /* The last chunk: the stack ran out of room. The handler cannot run on
   * this stack - it is full, and the dispatcher that called us needed room
   * below the faulting stack pointer too - so the report runs on the
   * emergency stack (ADR-239). */
  return rt_report_overflow(ep);
}

/* The arena that holds stacks of this size, or NULL. The list is guarded by
 * a spin lock: creating an arena is rare, and the lock is held for a few
 * instructions. */
static RtArena *rt_arena_new(size_t usable, size_t page) {
  size_t slot = usable + page;
  size_t bytes = slot * RT_ARENA_SLOTS;
  char *base = (char *)VirtualAlloc(NULL, bytes, MEM_RESERVE, PAGE_NOACCESS);
  if (!base)
    return NULL;
  RtArena *a = (RtArena *)malloc(sizeof(RtArena));
  if (!a) {
    VirtualFree(base, 0, MEM_RELEASE);
    return NULL;
  }
  a->free_slots = (volatile LONG *)malloc(sizeof(LONG) * RT_ARENA_SLOTS);
  if (!a->free_slots) {
    free(a);
    VirtualFree(base, 0, MEM_RELEASE);
    return NULL;
  }
  a->base = base;
  a->bytes = bytes;
  a->slot = slot;
  a->usable = usable;
  a->page = page;
  /* Every slot starts free, with nothing committed yet. */
  for (int i = 0; i < RT_ARENA_SLOTS; ++i)
    a->free_slots[i] = i;
  a->free_top = RT_ARENA_SLOTS;
  a->free_count = RT_ARENA_SLOTS;
  a->lock = 0;
  while (InterlockedCompareExchange(&rt_arena_lock, 1, 0) != 0)
    Sleep(0);
  a->next = rt_arenas;
  rt_arenas = a;
  InterlockedExchange(&rt_arena_lock, 0);
  return a;
}

/* Take a free slot from the arena, or -1 when it is full. */
static long rt_arena_take(RtArena *a) {
  while (InterlockedCompareExchange(&a->lock, 1, 0) != 0)
    Sleep(0);
  long index = -1;
  if (a->free_top > 0)
    index = (long)a->free_slots[--a->free_top];
  InterlockedExchange(&a->lock, 0);
  return index;
}

/* Take a slot from an arena of this size, making a new arena when they are
 * all full. The arenas are searched newest first: the newest one is the one
 * most likely to have room, and the older ones are tried in turn (a slot
 * released to an older arena must not be lost). */
static long rt_arena_take_slot(size_t usable, size_t page, RtArena **out_arena) {
  /* Snapshot the list under the list lock, then take from each arena in
   * turn. The arenas only ever grow, so an arena found here stays valid. */
  while (InterlockedCompareExchange(&rt_arena_lock, 1, 0) != 0)
    Sleep(0);
  RtArena *first = rt_arenas;
  InterlockedExchange(&rt_arena_lock, 0);
  for (RtArena *a = first; a; a = a->next) {
    if (a->usable != usable)
      continue;
    long index = rt_arena_take(a);
    if (index >= 0) {
      *out_arena = a;
      return index;
    }
  }
  /* Every arena of this size is full: make another one. */
  RtArena *a = rt_arena_new(usable, page);
  if (!a)
    return -1;
  long index = rt_arena_take(a);
  if (index < 0)
    return -1;
  *out_arena = a;
  return index;
}

/* Give a slot back to its arena. */
static void rt_arena_give(RtArena *a, size_t index) {
  while (InterlockedCompareExchange(&a->lock, 1, 0) != 0)
    Sleep(0);
  if (a->free_top < a->free_count)
    a->free_slots[a->free_top++] = (LONG)index;
  InterlockedExchange(&a->lock, 0);
}

int pli_plat_stack_alloc(size_t *size_inout, void **out_base) {
  size_t page = pli_plat_page_size();
  /* The usable region is a whole number of chunks: every chunk ends with a
   * guard page, and the handler computes the chunks from the region's top,
   * so a partial chunk would put the guard in the wrong place. */
  size_t size = (*size_inout + RT_STACK_CHUNK - 1) & ~(RT_STACK_CHUNK - 1);
  InitOnceExecuteOnce(&rt_stacks_once, rt_stacks_init_cb, NULL, NULL);
  /* The arena holds the stacks: one reservation, many slots. A new arena
   * is made when the current one is full. */
  RtArena *a = NULL;
  long index = rt_arena_take_slot(size, page, &a);
  if (index < 0)
    return -1;
  char *slot_base = a->base + (size_t)index * a->slot;
  /* The usable region sits above the slot's guard page, so the fiber's
   * stack (which starts at its top and grows down) stays inside the slot:
   * the top is at the slot's end, and the guard page is below the usable
   * region. */
  char *usable = slot_base + a->page;
  /* The first chunk: the top of the usable region, its usable part and the
   * guard page below it. The guard is what makes the next growth fault
   * where the handler can deal with it. */
  char *top = usable + size;
  if (!VirtualAlloc(top - RT_STACK_CHUNK + page, RT_STACK_CHUNK - page,
                    MEM_COMMIT, PAGE_READWRITE)) {
    rt_arena_give(a, (size_t)index); /* the slot is still free */
    return -1;
  }
  /* PAGE_GUARD is a flag on top of a protection, not a protection by
   * itself. */
  if (!VirtualAlloc(top - RT_STACK_CHUNK, page, MEM_COMMIT,
                    PAGE_GUARD | PAGE_READWRITE)) {
    rt_arena_give(a, (size_t)index);
    return -1;
  }
  *size_inout = size; /* the usable size the caller gets */
  *out_base = usable;
  return 0;
}
void pli_plat_stack_free(void *base, size_t size) {
  (void)size;
  if (!base)
    return;
  /* The slot goes back to its arena's free list; the pages stay committed,
   * so the next task that takes the slot does not pay for them again. */
  char *bp = (char *)base;
  for (RtArena *a = rt_arenas; a; a = a->next) {
    if (bp >= a->base && bp < a->base + a->bytes) {
      rt_arena_give(a, (size_t)(bp - a->base) / a->slot);
      return;
    }
  }
}
/* Mutual exclusion around one shared EVENT/task table. The portable seam
 * stores a fixed-size box (ADR-401); the native object is its first member. */
_Static_assert(sizeof(pli_mutex_native) <= PLI_PLAT_BOX_BYTES,
               "pli_mutex box too small for CRITICAL_SECTION");
_Static_assert(sizeof(pli_cond_native) <= PLI_PLAT_BOX_BYTES,
               "pli_cond box too small for CONDITION_VARIABLE");
_Static_assert(sizeof(pli_once_native) <= PLI_PLAT_BOX_BYTES,
               "pli_once box too small for INIT_ONCE");
void pli_mutex_init(pli_mutex *m) { InitializeCriticalSection(&m->native); }
void pli_mutex_lock(pli_mutex *m) { EnterCriticalSection(&m->native); }
void pli_mutex_unlock(pli_mutex *m) { LeaveCriticalSection(&m->native); }
/* Recursive mutex: a CRITICAL_SECTION is recursive by nature. */
void pli_mutex_init_recursive(pli_mutex *m) {
  InitializeCriticalSection(&m->native);
}
/* Condition broadcast/wait paired with the mutex above. */
void pli_cond_init(pli_cond *c) { InitializeConditionVariable(&c->native); }
void pli_cond_wait(pli_cond *c, pli_mutex *m) {
  SleepConditionVariableCS(&c->native, &m->native, INFINITE);
}
int pli_cond_timedwait(pli_cond *c, pli_mutex *m, long long timeout_ms) {
  /* A negative timeout waits forever: the scheduler parks an idle worker
   * with one, and a zero timeout would turn the park into a spin. */
  if (timeout_ms < 0)
    return SleepConditionVariableCS(&c->native, &m->native, INFINITE) ? 1 : 0;
  return SleepConditionVariableCS(&c->native, &m->native,
                                  (DWORD)timeout_ms)
             ? 1
             : 0;
}
void pli_cond_signal(pli_cond *c) { WakeConditionVariable(&c->native); }
void pli_cond_broadcast(pli_cond *c) { WakeAllConditionVariable(&c->native); }
/* One-time initialisation for mutexes/conds that have no static initializer. */
/* Adapter carrying a `void(*)(void)` through InitOnceExecuteOnce. */
struct pli_once_ctx {
  void (*fn)(void);
};
static BOOL CALLBACK pli_once_trampoline(PINIT_ONCE o, PVOID p, PVOID *c) {
  (void)o;
  (void)c;
  ((struct pli_once_ctx *)p)->fn();
  return TRUE;
}
void pli_call_once(pli_once *o, void (*fn)(void)) {
  /* Synchronous: the stack argument outlives the call. */
  struct pli_once_ctx ctx;
  ctx.fn = fn;
  InitOnceExecuteOnce(&o->native, pli_once_trampoline, &ctx, NULL);
}
/* Spawn a thread running fn(arg); returns 0 on success. */
/* Heap pair carrying `void *(*)(void *)` through _beginthreadex. */
/* _beginthreadex needs `unsigned __stdcall`; carry fn+arg on the heap. */
struct pli_spawn_ctx {
  void *(*fn)(void *);
  void *arg;
};
static unsigned __stdcall pli_spawn_trampoline(void *p) {
  struct pli_spawn_ctx *c = (struct pli_spawn_ctx *)p;
  void *(*fn)(void *) = c->fn;
  void *arg = c->arg;
  free(c);
  fn(arg);
  _endthreadex(0);
  return 0;
}
int pli_spawn(pli_thread *th, void *(*fn)(void *), void *arg) {
  struct pli_spawn_ctx *c = (struct pli_spawn_ctx *)malloc(sizeof(*c));
  if (!c)
    return -1;
  c->fn = fn;
  c->arg = arg;
  uintptr_t h = _beginthreadex(NULL, 0, pli_spawn_trampoline, c, 0, NULL);
  if (h == 0) {
    free(c);
    return -1;
  }
  *th = h;
  return 0;
}
void pli_thread_detach(pli_thread th) { CloseHandle((HANDLE)th); }
/* Sleep for whole milliseconds; ms <= 0 is a no-op. */
void pli_sleep_ms(long long ms) {
  if (ms <= 0)
    return;
  Sleep((DWORD)ms);
}

/* MinGW supplies sin/cos/exp/log/sqrt/pow/floor/ceil/fmod/fabs/atan2 as
 * long-double wrappers, while the UCRT import library has only the __imp_
 * slot. These definitions win over libmingwex.a, so an intrinsic-lowered
 * math call stays on UCRT's double routine. llvm-mingw's aarch64 import
 * libraries already export direct double thunks (and put them in the same
 * archive member as the __imp_ slot), so defining them here would collide;
 * skip the wrappers there and let the import library provide them. */
#if !defined(__aarch64__)
extern double (*__imp_sin)(double);
extern double (*__imp_cos)(double);
extern double (*__imp_exp)(double);
extern double (*__imp_log)(double);
extern double (*__imp_sqrt)(double);
extern double (*__imp_pow)(double, double);
extern double (*__imp_floor)(double);
extern double (*__imp_ceil)(double);
extern double (*__imp_fmod)(double, double);
extern double (*__imp_fabs)(double);
extern double (*__imp_atan2)(double, double);

double sin(double x) { return __imp_sin(x); }
double cos(double x) { return __imp_cos(x); }
double exp(double x) { return __imp_exp(x); }
double log(double x) { return __imp_log(x); }
double sqrt(double x) { return __imp_sqrt(x); }
double pow(double x, double y) { return __imp_pow(x, y); }
double floor(double x) { return __imp_floor(x); }
double ceil(double x) { return __imp_ceil(x); }
double fmod(double x, double y) { return __imp_fmod(x, y); }
double fabs(double x) { return __imp_fabs(x); }
double atan2(double y, double x) { return __imp_atan2(y, x); }
#endif

/* --- shared wrapper (platform-independent; was the header's tail) */
/* Spawn a detached thread running fn(arg); returns 0 on success. */
int pli_spawn_detached(void *(*fn)(void *), void *arg) {
  pli_thread th;
  if (pli_spawn(&th, fn, arg) != 0)
    return -1;
  pli_thread_detach(th);
  return 0;
}

/* Atomic access to a PL/I EVENT word (QR2.8). The word is a plain i32 in a
 * PL/I variable, so it cannot carry C11's _Atomic type; these calls are the
 * only way the runtime touches it.
 *
 * The runtime bitcode — this platform TU included — is built by clang for
 * every supported target, so the compiler atomics are available here. A
 * plain acquire load matters: the Windows Interlocked* alternative is a
 * full-barrier read-modify-write, and the event fast path is exactly the
 * place where the waiter wants a load, not an RMW. */
int pli_plat_load_i32_acquire(const void *p) {
  return __atomic_load_n((const int *)p, __ATOMIC_ACQUIRE);
}
void pli_plat_store_i32_release(void *p, int v) {
  __atomic_store_n((int *)p, v, __ATOMIC_RELEASE);
}
