#include "lib/types/test_interface.h"
#ifndef LIB_BASE_LINUX_TEST_SYNC_FAKES_H
#define LIB_BASE_LINUX_TEST_SYNC_FAKES_H

/* Deterministic POSIX boundary substitute. The production Linux algorithm
 * runs unchanged; no OS scheduling or elapsed sleep decides the assertions. */
#define LIB_TYPES_LINUX_SYNC_H
#define LIB_TYPES_LINUX_CLOCK_H
#include "lib/types/scalar_interface.h"

typedef struct { lib_bool alive, locked; } lib_linux_pthread_mutex_t;
typedef struct { lib_bool alive; } lib_linux_pthread_cond_t;
typedef struct { lib_bool alive; lib_i32 clock; } lib_linux_pthread_condattr_t;
typedef lib_i32 lib_linux_pthread_once_t;
typedef lib_i32 lib_linux_pthread_t;
typedef lib_i64 lib_linux_time_t;
typedef struct { lib_linux_time_t tv_sec; lib_i64 tv_nsec; } lib_linux_timespec;
#define LIB_LINUX_PTHREAD_MUTEX_INITIALIZER { LIB_TRUE, LIB_FALSE }
#define LIB_LINUX_PTHREAD_ONCE_INIT 0
#define LIB_LINUX_CLOCK_MONOTONIC 1
#define LIB_LINUX_ETIMEDOUT 110
#define LIB_LINUX_EINTR 4

static lib_i32 lib_linux_errno;
static lib_bool lib_base_linux_test_default_attributes;
static lib_i32 lib_base_linux_test_fail_init_step, lib_base_linux_test_init_step, lib_base_linux_test_live_mutexes, lib_base_linux_test_live_conditions, lib_base_linux_test_live_attributes;
static lib_i32 lib_base_linux_test_wait_calls, lib_base_linux_test_wait_result, lib_base_linux_test_clock_failure, lib_base_linux_test_sleep_calls;
static lib_i32 lib_base_linux_test_interrupt_sleep;
static lib_i32 lib_base_linux_test_fail_signal, lib_base_linux_test_fail_lock, lib_base_linux_test_fail_unlock;
static lib_i32 lib_base_linux_test_fail_thread, lib_base_linux_test_fail_join, lib_base_linux_test_thread_joins;
static void *(*lib_base_linux_test_thread_entry)(void *);
static void *lib_base_linux_test_thread_context;
static void (*lib_base_linux_test_wait_hook)(void);
static lib_linux_timespec lib_base_linux_test_observed_deadline;
static lib_bool lib_base_linux_test_init_failed(void) { return ++lib_base_linux_test_init_step == lib_base_linux_test_fail_init_step; }
static inline lib_i32 lib_linux_pthread_mutex_init(lib_linux_pthread_mutex_t *m, const void *a)
{ (void)a; if (lib_base_linux_test_init_failed()) return 1; m->alive = LIB_TRUE; m->locked = LIB_FALSE; ++lib_base_linux_test_live_mutexes; return 0; }
static inline lib_i32 lib_linux_pthread_mutex_destroy(lib_linux_pthread_mutex_t *m)
{ lib_test_assert(m->alive && !m->locked); m->alive = LIB_FALSE; --lib_base_linux_test_live_mutexes; return 0; }
static inline lib_i32 lib_linux_pthread_mutex_lock(lib_linux_pthread_mutex_t *m)
{ lib_test_assert(m->alive && !m->locked); if(lib_base_linux_test_fail_lock) return 1; m->locked = LIB_TRUE; return 0; }
static inline lib_i32 lib_linux_pthread_mutex_unlock(lib_linux_pthread_mutex_t *m)
{ lib_test_assert(m->alive && m->locked); m->locked = LIB_FALSE; return lib_base_linux_test_fail_unlock; }
static inline lib_i32 lib_linux_pthread_condattr_init(lib_linux_pthread_condattr_t *a)
{ if (lib_base_linux_test_init_failed()) return 1; a->alive = LIB_TRUE; a->clock = 0; ++lib_base_linux_test_live_attributes; return 0; }
static inline lib_i32 lib_linux_pthread_condattr_setclock(lib_linux_pthread_condattr_t *a, lib_i32 clock)
{ lib_test_assert(a->alive && clock == LIB_LINUX_CLOCK_MONOTONIC); if (lib_base_linux_test_init_failed()) return 1; a->clock = clock; return 0; }
static inline lib_i32 lib_linux_pthread_condattr_destroy(lib_linux_pthread_condattr_t *a)
{ lib_test_assert(a->alive); a->alive = LIB_FALSE; --lib_base_linux_test_live_attributes; return 0; }
static inline lib_i32 lib_linux_pthread_cond_init(lib_linux_pthread_cond_t *c, const lib_linux_pthread_condattr_t *a)
{ lib_test_assert(a == LIB_NULL ? lib_base_linux_test_default_attributes : a->alive && a->clock == LIB_LINUX_CLOCK_MONOTONIC); if (lib_base_linux_test_init_failed()) return 1; c->alive = LIB_TRUE; ++lib_base_linux_test_live_conditions; return 0; }
static inline lib_i32 lib_linux_pthread_cond_destroy(lib_linux_pthread_cond_t *c)
{ lib_test_assert(c->alive); c->alive = LIB_FALSE; --lib_base_linux_test_live_conditions; return 0; }
static inline lib_i32 lib_linux_pthread_cond_signal(lib_linux_pthread_cond_t *c)
{ lib_test_assert(c->alive); return lib_base_linux_test_fail_signal; }
static inline lib_i32 lib_linux_pthread_cond_broadcast(lib_linux_pthread_cond_t *c)
{ return lib_linux_pthread_cond_signal(c); }
static inline lib_i32 lib_linux_pthread_once(lib_linux_pthread_once_t *once, void (*fn)(void))
{ if (!*once) { *once = 1; fn(); } return 0; }
static inline lib_i32 lib_linux_pthread_cond_wait(lib_linux_pthread_cond_t *c, lib_linux_pthread_mutex_t *m)
{
    lib_test_assert(c->alive && m->locked && ++lib_base_linux_test_wait_calls < 10);
    lib_linux_pthread_mutex_unlock(m);
    if (lib_base_linux_test_wait_hook) lib_base_linux_test_wait_hook();
    lib_linux_pthread_mutex_lock(m);
    return lib_base_linux_test_wait_result;
}
static inline lib_i32 lib_linux_pthread_cond_timedwait(lib_linux_pthread_cond_t *c,
    lib_linux_pthread_mutex_t *m, const lib_linux_timespec *deadline)
{
    if (lib_base_linux_test_wait_calls) lib_test_assert(deadline->tv_sec == lib_base_linux_test_observed_deadline.tv_sec &&
        deadline->tv_nsec == lib_base_linux_test_observed_deadline.tv_nsec);
    lib_base_linux_test_observed_deadline = *deadline;
    return lib_linux_pthread_cond_wait(c, m);
}
static inline lib_i32 lib_linux_clock_gettime(lib_i32 clock, lib_linux_timespec *value)
{
    lib_test_assert(clock == LIB_LINUX_CLOCK_MONOTONIC);
    if (lib_base_linux_test_clock_failure) return 1;
    *value = (lib_linux_timespec){ 100 + lib_base_linux_test_wait_calls, 900000000 };
    return 0;
}
static inline lib_i32 lib_linux_nanosleep(const lib_linux_timespec *duration, lib_linux_timespec *remaining)
{
    ++lib_base_linux_test_sleep_calls;
    if (lib_base_linux_test_interrupt_sleep) {
        lib_base_linux_test_interrupt_sleep = 0; lib_linux_errno = LIB_LINUX_EINTR;
        *remaining = (lib_linux_timespec){ 0, 1 }; return -1;
    }
    lib_test_assert(duration->tv_sec == 0 && duration->tv_nsec == 1);
    return 0;
}
static lib_u32 lib_base_linux_test_yield_calls;
static inline lib_i32 lib_linux_sched_yield(void) { ++lib_base_linux_test_yield_calls; return 0; }
static inline lib_i32 lib_linux_pthread_create(lib_linux_pthread_t *t, const void *a, void *(*fn)(void *), void *ctx)
{
    (void)a;
    if (lib_base_linux_test_fail_thread) return 1;
    *t = 1; lib_base_linux_test_thread_entry = fn; lib_base_linux_test_thread_context = ctx; return 0;
}
static inline lib_i32 lib_linux_pthread_join(lib_linux_pthread_t t, void **result)
{
    (void)result; lib_test_assert(t == 1 && lib_base_linux_test_thread_entry); ++lib_base_linux_test_thread_joins;
    if (lib_base_linux_test_fail_join) return 1;
    lib_base_linux_test_thread_entry(lib_base_linux_test_thread_context); lib_base_linux_test_thread_entry = LIB_NULL; return 0;
}
#endif
