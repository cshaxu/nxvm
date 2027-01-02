#include "../fixtures/console_frame_interface.h"
static kvm_base_frame_exchange *kvm_console_test_frames;
#include "lib/types/test_interface.h"
#include "kvm/console/console.h"
#include "lib/console/binding_interface.h"
#include "../../lib/fixtures/lifetime_interface.h"

static lib_base_sync_event *kvm_console_test_asleep;
static lib_base_sync_event *kvm_console_test_held_worker;
static lib_u32 kvm_console_test_attempts, kvm_console_test_retired, kvm_console_test_failures;
static lib_status kvm_console_test_reject_notify(void *context)
{
    lib_test_assert(context != LIB_NULL);
    ++kvm_console_test_attempts;
    return LIB_STATUS_IO_ERROR;
}
static void kvm_console_test_before_wait(void)
{
    if (kvm_console_test_asleep) lib_base_sync_event_signal(kvm_console_test_asleep);
    /* A normal mailbox wake must not retire a live worker before forced reap. */
    if (kvm_console_test_held_worker && kvm_console_test_asleep)
        (void)lib_base_sync_event_wait(kvm_console_test_held_worker, LIB_UINT32_MAX);
}
#include "../../lib/base/sync_probe_interface.h"
#include "kvm/console/worker.c"
#undef lib_base_sync_task_request_cancel
#undef lib_base_sync_task_create
#undef lib_base_sync_task_reap
#undef lib_base_sync_wait_any

static lib_bool kvm_console_test_input(void *p,const kvm_types_input_event *e)
{
    (void)p;
    lib_test_assert(e->type==KVM_TYPES_EVENT_SOURCE_RETIRED);
    /* Immediate stop may bypass the first wait. Hold retirement instead. */
    if (kvm_console_test_held_worker && !kvm_console_test_asleep)
        (void)lib_base_sync_event_wait(kvm_console_test_held_worker, LIB_UINT32_MAX);
    ++kvm_console_test_retired;
    return LIB_TRUE;
}
static void kvm_console_test_failure(void *p,lib_u64 id,lib_status s)
{ (void)p; lib_test_assert(id && s==LIB_STATUS_IO_ERROR); ++kvm_console_test_failures; }
int main(int argc, char **argv)
{
    lib_base_test_sync.before_wait = kvm_console_test_before_wait;
    if (argc == 2) {
        lib_fixtures_test_lifetime_fault = (lib_u32)(argv[1][0] - '0');
        lib_base_test_sync.fail_cancel = lib_fixtures_test_lifetime_fault == 1u || lib_fixtures_test_lifetime_fault == 3u;
        lib_base_test_sync.fail_join = !lib_base_test_sync.fail_cancel;
        lib_test_assert(lib_test_at_exit(lib_fixtures_test_unexpected_cleanup) == 0);
        lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &kvm_console_test_held_worker) == LIB_STATUS_OK);
        if (lib_fixtures_test_lifetime_fault <= 2u) lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &kvm_console_test_asleep) == LIB_STATUS_OK);
        kvm_console_options o = {0};
        kvm_base_component_delivery callbacks = { .input_sink = kvm_console_test_input, .failure_sink = kvm_console_test_failure };
        kvm_console *c = LIB_NULL;
        (void)kvm_console_create(&o, &callbacks, &c);
        if (lib_fixtures_test_lifetime_fault <= 2u) lib_test_assert(lib_base_sync_event_wait(kvm_console_test_asleep, 3000) == LIB_BASE_SYNC_WAIT_SIGNALED);
        (void)kvm_console_destroy(c);
        return 90; /* The parent rejects an ordinary return as well as a crash. */
    }
    lib_test_assert(kvm_base_frame_exchange_create(sizeof(kvm_types_text_frame),
        kvm_base_console_frame_retire, &kvm_console_test_frames) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_publish_frame(LIB_NULL, kvm_console_test_frames) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_console_destroy(LIB_NULL) == LIB_STATUS_OK);

    for(lib_u32 mode=0;mode<4;++mode) {
        kvm_console_options o = {0};
        kvm_base_component_delivery callbacks = {0}; kvm_console *c=LIB_NULL;
        lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &kvm_console_test_asleep) == LIB_STATUS_OK);
        kvm_console_test_attempts=kvm_console_test_retired=kvm_console_test_failures=lib_base_test_sync.reaps=0;
        callbacks.input_sink=kvm_console_test_input; callbacks.failure_sink=kvm_console_test_failure;
        lib_test_assert(kvm_console_create(&o, &callbacks, &c)==LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_event_wait(kvm_console_test_asleep,3000)==LIB_BASE_SYNC_WAIT_SIGNALED);
        c->base.mailboxes.notify = kvm_console_test_reject_notify;
        if(mode==0) lib_test_assert(kvm_base_component_request_stop(&c->base)==LIB_STATUS_OK);
        if(mode==1) {
            kvm_base_component_control title={.kind=42u};
            lib_test_assert(kvm_base_component_enqueue_control(&c->base,&title)==LIB_STATUS_OK);
        }
        if(mode==2) {
            kvm_types_text_frame frame={0};
            lib_test_assert(kvm_base_console_frame_prepare(&frame, 80u, 25u, 80u, LIB_TRUE) == LIB_STATUS_OK);
            lib_test_assert(kvm_fixtures_test_console_frame(c, kvm_console_test_frames,&frame)==LIB_STATUS_OK);
            kvm_base_console_frame_release(&frame);
        }
        if(mode==3) {
            lib_console_event activated={.kind=LIB_CONSOLE_EVENT_ACTIVATED,.binding_generation=1};
            lib_console_set_generation(c->logical_console,1);
            lib_test_assert(lib_console_deliver_event(c->logical_console,&activated)==LIB_STATUS_OK);
        }
        lib_test_assert(kvm_console_test_attempts==2 && c->base.stopping && !kvm_console_test_retired);
        /* The dedicated terminal wake is independent of failed ordinary
         * notification, so destroy waits for real retirement and frees once. */
        lib_test_assert(kvm_console_destroy(c)==LIB_STATUS_OK);
        lib_test_assert(lib_base_test_sync.waited && lib_base_test_sync.reaps==1 && kvm_console_test_retired==1 && kvm_console_test_failures==1);
        lib_base_sync_event_destroy(kvm_console_test_asleep);
    }
    {
        kvm_console_options o = {0};
        kvm_base_component_delivery callbacks = { .input_sink = kvm_console_test_input, .failure_sink = kvm_console_test_failure };
        kvm_console *c = LIB_NULL;
        lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &kvm_console_test_asleep) == LIB_STATUS_OK);
        lib_test_assert(kvm_console_test_asleep != LIB_NULL);
        const lib_status errors[] = { LIB_STATUS_IO_ERROR, LIB_STATUS_NO_MEMORY };
        kvm_console_test_attempts = kvm_console_test_retired = kvm_console_test_failures = lib_base_test_sync.reaps = 0u;
        for (lib_size i = 0; i < sizeof(errors) / sizeof(errors[0]); ++i) {
            lib_base_test_sync.start_failure = errors[i];
            lib_test_assert(kvm_console_create(&o, &callbacks, &c) == lib_base_test_sync.start_failure && c == LIB_NULL);
            lib_test_assert(lib_base_test_sync.reaps == 0u && kvm_console_test_retired == 0u && kvm_console_test_failures == 0u);
        }
        lib_base_test_sync.start_failure = LIB_STATUS_OK;
        lib_base_sync_event_destroy(kvm_console_test_asleep);
    }
    {
        kvm_console_options o = {0};
        kvm_base_component_delivery callbacks = { .input_sink = kvm_console_test_input, .failure_sink = kvm_console_test_failure };
        kvm_console *c = LIB_NULL;
        lib_base_test_sync.fail_close = LIB_TRUE;
        kvm_console_test_asleep = LIB_NULL;
        lib_test_assert(kvm_console_create(&o, &callbacks, &c) == LIB_STATUS_OK);
        lib_test_assert(kvm_console_destroy(c) == LIB_STATUS_IO_ERROR);
        lib_base_test_sync.fail_close = LIB_FALSE;
    }
    {
        kvm_console_options o = {0};
        kvm_base_component_delivery callbacks = { .input_sink = kvm_console_test_input, .failure_sink = kvm_console_test_failure };
        kvm_console *c = LIB_NULL;
        lib_test_assert(kvm_console_create(&o, &callbacks, &c) == LIB_STATUS_OK);
        lib_test_assert(kvm_base_component_request_stop(&c->base) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_task_join(c->worker) == LIB_STATUS_OK);
        lib_base_test_sync.fail_cancel = LIB_TRUE; /* Failed wake after known exit is safe, not fatal. */
        lib_test_assert(kvm_console_destroy(c) == LIB_STATUS_IO_ERROR);
        lib_test_assert(!lib_base_test_sync.waited);
    }
    kvm_base_frame_exchange_destroy(kvm_console_test_frames);
    return 0;
}
