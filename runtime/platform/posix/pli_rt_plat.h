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
/* Union-friendly wrapper: the initializer is nested one level, so the
 * portable pli_once box can initialize its native member. */
#define PLI_ONCE_INIT { PTHREAD_ONCE_INIT }

#endif /* PLI_RT_PLAT_POSIX_H */
