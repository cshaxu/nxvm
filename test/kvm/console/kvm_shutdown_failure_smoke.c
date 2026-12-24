#include "../fixtures/console_frame_interface.h"
static kvm_frame_exchange *frames;
#include "lib/types/test_interface.h"
#include "kvm/console/console.h"
#include "lib/console/binding_interface.h"
#include "../../lib/fixtures/lifetime_interface.h"

static base_sync_event *asleep;
static base_sync_event *held_worker;
static lib_status start_failure;
static lib_u32 attempts, retired, failures, joins;
static lib_status reject_notify(void *context)
{
    lib_test_assert(context != LIB_NULL);
    ++attempts;
    return LIB_STATUS_IO_ERROR;
}
static lib_status start_worker(base_sync_task_entry entry, void *context, base_sync_task **task)
{
    return start_failure != LIB_STATUS_OK ? start_failure : base_sync_task_create(entry, context, task);
}
static base_sync_wait_result observed_wait_any(base_sync_event *const *events,
    lib_u32 count, const base_sync_task *task, lib_u32 timeout, lib_u32 *index)
{
    if (held_worker != LIB_NULL && lifetime_fault > 2u)
        (void)base_sync_event_wait(held_worker, LIB_UINT32_MAX);
    if (asleep) base_sync_event_signal(asleep);
    return base_sync_wait_any(events, count, task, timeout, index);
}
static lib_status bounded_join(base_sync_task *task, lib_bool wait)
{
    lib_test_assert(wait == (lifetime_fault != 1u && lifetime_fault != 3u));
    ++joins;
    if (lifetime_fault == 2u || lifetime_fault == 4u) return LIB_STATUS_INTERNAL_ERROR;
    lib_status status = base_sync_task_reap(task, wait);
    return lifetime_fault == 5u && status == LIB_STATUS_OK ? LIB_STATUS_IO_ERROR : status;
}
static lib_status terminal_signal(base_sync_task *task)
{
    if (lifetime_fault == 1u || lifetime_fault == 3u) return LIB_STATUS_IO_ERROR;
    return base_sync_task_request_cancel(task);
}
#define base_sync_task_create start_worker
#define base_sync_task_reap bounded_join
#define base_sync_task_request_cancel terminal_signal
#define base_sync_wait_any observed_wait_any
#include "kvm/console/worker.c"
#undef base_sync_task_request_cancel
#undef base_sync_task_create
#undef base_sync_task_reap
#undef base_sync_wait_any

static lib_bool input(void *p,const kvm_input_event *e)
{ (void)p; lib_test_assert(e->type==KVM_EVENT_SOURCE_RETIRED); ++retired; return LIB_TRUE; }
static void failure(void *p,lib_u64 id,lib_status s)
{ (void)p; lib_test_assert(id && s==LIB_STATUS_IO_ERROR); ++failures; }
int main(int argc, char **argv)
{
    if (argc == 2) {
        lifetime_fault = (lib_u32)(argv[1][0] - '0');
        lib_test_assert(lib_test_at_exit(unexpected_cleanup) == 0);
        lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_MANUAL_RESET, &held_worker) == LIB_STATUS_OK);
        if (lifetime_fault <= 2u) lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_MANUAL_RESET, &asleep) == LIB_STATUS_OK);
        kvm_console_options o = {0};
        kvm_component_delivery callbacks = { .input_sink = input, .failure_sink = failure };
        kvm_console *c = LIB_NULL;
        (void)kvm_console_create(&o, &callbacks, &c);
        if (lifetime_fault <= 2u) lib_test_assert(base_sync_event_wait(asleep, 3000) == BASE_SYNC_WAIT_SIGNALED);
        (void)kvm_console_destroy(c);
        return 90; /* The parent rejects an ordinary return as well as a crash. */
    }
    lib_test_assert(kvm_frame_exchange_create(sizeof(kvm_text_frame),
        kvm_console_frame_retire, &frames) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_publish_frame(LIB_NULL, frames) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_console_destroy(LIB_NULL) == LIB_STATUS_OK);

    for(lib_u32 mode=0;mode<4;++mode) {
        kvm_console_options o = {0};
        kvm_component_delivery callbacks = {0}; kvm_console *c=LIB_NULL;
        lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_MANUAL_RESET, &asleep) == LIB_STATUS_OK);
        attempts=retired=failures=joins=0;
        callbacks.input_sink=input; callbacks.failure_sink=failure;
        lib_test_assert(kvm_console_create(&o, &callbacks, &c)==LIB_STATUS_OK);
        lib_test_assert(base_sync_event_wait(asleep,3000)==BASE_SYNC_WAIT_SIGNALED);
        c->base.mailboxes.notify = reject_notify;
        if(mode==0) lib_test_assert(kvm_component_request_stop(&c->base)==LIB_STATUS_OK);
        if(mode==1) {
            kvm_component_control title={.kind=42u};
            lib_test_assert(kvm_component_enqueue_control(&c->base,&title)==LIB_STATUS_OK);
        }
        if(mode==2) {
            kvm_text_frame frame={0};
            lib_test_assert(kvm_console_frame_prepare(&frame, 80u, 25u, 80u, LIB_TRUE) == LIB_STATUS_OK);
            lib_test_assert(test_console_frame(c, frames,&frame)==LIB_STATUS_OK);
            kvm_console_frame_release(&frame);
        }
        if(mode==3) {
            lib_console_event activated={.kind=LIB_CONSOLE_EVENT_ACTIVATED,.binding_generation=1};
            lib_console_set_generation(c->logical_console,1);
            lib_test_assert(lib_console_deliver_event(c->logical_console,&activated)==LIB_STATUS_OK);
        }
        lib_test_assert(attempts==2 && c->base.stopping && !retired);
        /* The dedicated terminal wake is independent of failed ordinary
         * notification, so destroy waits for real retirement and frees once. */
        lib_test_assert(kvm_console_destroy(c)==LIB_STATUS_OK);
        lib_test_assert(joins==1 && retired==1 && failures==1);
        base_sync_event_destroy(asleep);
    }
    {
        kvm_console_options o = {0};
        kvm_component_delivery callbacks = { .input_sink = input, .failure_sink = failure };
        kvm_console *c = LIB_NULL;
        lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_MANUAL_RESET, &asleep) == LIB_STATUS_OK);
        lib_test_assert(asleep != LIB_NULL);
        const lib_status errors[] = { LIB_STATUS_IO_ERROR, LIB_STATUS_NO_MEMORY };
        attempts = retired = failures = joins = 0u;
        for (lib_size i = 0; i < sizeof(errors) / sizeof(errors[0]); ++i) {
            start_failure = errors[i];
            lib_test_assert(kvm_console_create(&o, &callbacks, &c) == start_failure && c == LIB_NULL);
            lib_test_assert(joins == 0u && retired == 0u && failures == 0u);
        }
        start_failure = LIB_STATUS_OK;
        base_sync_event_destroy(asleep);
    }
    {
        kvm_console_options o = {0};
        kvm_component_delivery callbacks = { .input_sink = input, .failure_sink = failure };
        kvm_console *c = LIB_NULL;
        lifetime_fault = 5u;
        asleep = LIB_NULL;
        lib_test_assert(kvm_console_create(&o, &callbacks, &c) == LIB_STATUS_OK);
        lib_test_assert(kvm_console_destroy(c) == LIB_STATUS_IO_ERROR);
        lifetime_fault = 0u;
    }
    {
        kvm_console_options o = {0};
        kvm_component_delivery callbacks = { .input_sink = input, .failure_sink = failure };
        kvm_console *c = LIB_NULL;
        lib_test_assert(kvm_console_create(&o, &callbacks, &c) == LIB_STATUS_OK);
        lib_test_assert(kvm_component_request_stop(&c->base) == LIB_STATUS_OK);
        lib_test_assert(base_sync_task_join(c->worker) == LIB_STATUS_OK);
        lifetime_fault = 1u; /* Failed wake after known exit is safe, not fatal. */
        lib_test_assert(kvm_console_destroy(c) == LIB_STATUS_IO_ERROR);
        lifetime_fault = 0u;
    }
    kvm_frame_exchange_destroy(frames);
    return 0;
}
