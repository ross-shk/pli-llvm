/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM */
/* runtime/platform/posix/pli_rt_plat.h — POSIX backend types. */
#ifndef PLI_RT_PLAT_POSIX_H
#define PLI_RT_PLAT_POSIX_H

#include <pthread.h>

/* The native types the portable seam embeds in fixed-size boxes (ADR-401):
 * the box, not these, is what the runtime stores by value. */
typedef pthread_mutex_t pli_mutex_native;
typedef pthread_cond_t pli_cond_native;
typedef pthread_once_t pli_once_native;
typedef pthread_t pli_thread;
/* All-zero initializer: portable TUs compile this box on the build host, which
 * may be macOS whose PTHREAD_ONCE_INIT carries a magic signature word that musl
 * pthread_once rejects. pli_call_once manages the box state without pthread_once. */
#define PLI_ONCE_INIT { 0 }

#endif /* PLI_RT_PLAT_POSIX_H */
