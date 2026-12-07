/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM */
/* rt_core.c — PL/I runtime library (pli_runtime): lifecycle: init/fini/STOP. */
/* Split from pli_rt.c; pli_rt.h + pli_rt_abi.def stay the single ABI source. */
#include "pli_rt.h"
#include "rt_sched.h" /* the tasking model and the scheduler (ADR-234) */
/* System headers arrive via pli_rt_plat.h (the platform seam): allocation,
 * process I/O, and stdio all route through the pli_plat_* wrappers below. */

/* Version stamp for the bitcode runtime (OPTIMIZATION.md §10, P3): runtime.bc
 * is compiled by the same LLVM as pli, and IRGen checks this global before
 * linking it into a module. A stale bitcode would silently mis-compile, so a
 * missing or mismatched stamp is diagnosed instead. */
#ifndef PLI_LLVM_VERSION
#define PLI_LLVM_VERSION "unknown"
#endif
const char pli_llvm_version[] = PLI_LLVM_VERSION;

void pli_rt_init(void) {
  col = 0;
  items_on_line = 0;
  data_items = 0;
  data_value_next = 0;
  tok_semi = 0;
  /* ADR-234: pick the tasking model and size the task stacks before any
   * task exists, so a lock object never sees both models. */
  rt_sched_init();
}

void pli_rt_fini(void) {
  /* ADR-298: the legacy model detaches its task threads; let them finish
   * before the process tears the runtime down. */
  rt_wait_tasks();
  /* ADR-220: flush buffered stdout before the trailing-newline fputc so
   * the final newline lands after the buffered content, not before it. */
  rt_out_lock();
  rt_flush_file_out();
  rt_flush_stdout();
  if (col > 0) {
    pli_plat_fputc('\n', pli_plat_stdout());
    col = 0;
  }
  pli_plat_fflush(pli_plat_stdout());
  rt_out_unlock();
}

/* Centralised process exit (Phase 6): the one exit path; the raw exit() call
 * lives in the platform TU (pli_plat_exit) so no portable TU names it. */
void pli_exit(int code) { pli_plat_exit(code); }

void pli_stop(void) {
  pli_rt_fini();
  pli_exit(0);
}

int pli_system(const char *cmd, long long len) {
  /* A negative length is a caller bug: the size_t cast would ask for a
   * huge allocation and copy 2^64-1 bytes. */
  if (len < 0)
    return -1;
  char *buf = (char *)pli_plat_malloc((size_t)len + 1);
  if (!buf) {
    return -1;
  }
  pli_memcpy(buf, cmd, (size_t)len);
  buf[len] = '\0';
  /* system() is used instead of popen(): qemu-user cannot spawn a shell via
   * posix_spawn (the popen path segfaults), while system() works there. The
   * output is discarded either way; only the exit status matters. */
  int status = pli_plat_system(buf);
  pli_free(buf);
  return status;
}

/* Weak default: target platform bitcode that predates pli_plat_system falls
 * back here. libc system() is not used: qemu-user cannot run posix_spawn
 * (which system() uses internally) and segfaults. Return -1 (spawning not
 * available); a strong platform-TU definition overrides this when present. */
__attribute__((weak))
int pli_plat_system(const char *cmd) {
  (void)cmd;
  return -1;
}

/* EMPTY() (ADR-200): returns a null AREA handle. The AREA is a pointer;
   an empty/null AREA is simply NULL. */
char *pli_empty_area(void) {
  return NULL;
}
