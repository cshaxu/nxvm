#include "lib/types/test_interface.h"
#include "lib/base/sync_interface.h"

static lib_base_sync_event *kvm_base_test_contended, *kvm_base_test_finished;
static _Thread_local lib_bool kvm_base_test_contender;
static void kvm_base_test_tracked_lock(lib_base_sync_mutex *mutex)
{
    if (kvm_base_test_contender) {
        lib_test_assert(lib_base_sync_event_signal(kvm_base_test_contended) == LIB_STATUS_OK); /* The contender has reached the owner-held lock. */
    }
    lib_base_sync_mutex_lock(mutex);
}
#define lib_base_sync_mutex_lock kvm_base_test_tracked_lock
#include "kvm/base/mailbox.c"
#undef lib_base_sync_mutex_lock

static kvm_base_component_mailboxes kvm_base_test_mailbox;
static kvm_base_frame_exchange *kvm_base_test_frames;
static lib_i32 kvm_base_test_operation;
static void kvm_base_test_compete(void *unused, const lib_base_sync_task *task)
{
    (void)unused;
    (void)task;
    kvm_base_test_contender = LIB_TRUE;
    if (kvm_base_test_operation == 0)
        lib_test_assert(kvm_base_component_mailboxes_publish_frame(&kvm_base_test_mailbox, kvm_base_test_frames) == LIB_STATUS_OK);
    else if (kvm_base_test_operation == 1) {
        const lib_u32 *frame = kvm_base_component_mailboxes_take_frame(&kvm_base_test_mailbox, LIB_NULL);
        lib_test_assert(frame != LIB_NULL && *frame == 80u);
        kvm_base_component_mailboxes_finish_frame(&kvm_base_test_mailbox, LIB_TRUE);
    } else if (kvm_base_test_operation == 2)
        lib_test_assert(kvm_base_component_mailboxes_close(&kvm_base_test_mailbox));
    else {
        kvm_base_component_control control;
        lib_test_assert(kvm_base_component_mailboxes_take_control(&kvm_base_test_mailbox, &control) == KVM_BASE_CONTROL_EMPTY);
    }
    lib_test_assert(lib_base_sync_event_signal(kvm_base_test_finished) == LIB_STATUS_OK);
}

int main(void)
{
    for (kvm_base_test_operation = 0; kvm_base_test_operation < 4; ++kvm_base_test_operation) {
        lib_base_sync_task *thread;
        kvm_base_component_control taken;
        const kvm_base_component_control title = { .kind = 42u };
        lib_test_assert(kvm_base_frame_exchange_create(sizeof(lib_u32), LIB_NULL,
            &kvm_base_test_frames) == LIB_STATUS_OK);
        *(lib_u32 *)kvm_base_frame_exchange_writer(kvm_base_test_frames) = 80u;
        kvm_base_frame_exchange_publish(kvm_base_test_frames);
        lib_test_assert(kvm_base_component_mailboxes_create(&kvm_base_test_mailbox) == LIB_STATUS_OK);
        lib_test_assert(kvm_base_component_mailboxes_publish_frame(&kvm_base_test_mailbox, kvm_base_test_frames) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &kvm_base_test_contended) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &kvm_base_test_finished) == LIB_STATUS_OK);
        lib_base_sync_mutex *held = kvm_base_test_operation == 3 ? kvm_base_test_mailbox.control_lock : kvm_base_test_mailbox.frame_lock;
        lib_base_sync_mutex_lock(held);
        lib_test_assert(lib_base_sync_task_create(kvm_base_test_compete, LIB_NULL, &thread) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_event_wait(kvm_base_test_contended, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
        lib_test_assert(lib_base_sync_event_wait(kvm_base_test_finished, 0) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
        /* Even closure's pending frame-lock acquisition must not hold control. */
        if (kvm_base_test_operation == 3) {
            const lib_u32 *frame = kvm_base_component_mailboxes_take_frame(&kvm_base_test_mailbox, LIB_NULL);
            lib_test_assert(frame != LIB_NULL && *frame == 80u);
            kvm_base_component_mailboxes_finish_frame(&kvm_base_test_mailbox, LIB_TRUE);
        } else {
            lib_test_assert(kvm_base_component_mailboxes_enqueue_control(&kvm_base_test_mailbox, &title) == LIB_STATUS_OK);
            lib_test_assert(kvm_base_component_mailboxes_take_control(&kvm_base_test_mailbox, &taken) == KVM_BASE_CONTROL_READY);
            lib_test_assert(taken.kind == 42u);
        }
        lib_base_sync_mutex_unlock(held);
        lib_test_assert(lib_base_sync_event_wait(kvm_base_test_finished, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
        if (kvm_base_test_operation == 2) {
            lib_test_assert(kvm_base_component_mailboxes_take_control(&kvm_base_test_mailbox, &taken) ==
                KVM_BASE_CONTROL_CLOSED);
            lib_test_assert(kvm_base_component_mailboxes_publish_frame(&kvm_base_test_mailbox, kvm_base_test_frames) == LIB_STATUS_INVALID_STATE);
        }
        lib_test_assert(lib_base_sync_task_destroy(thread) == LIB_STATUS_OK);
        lib_base_sync_event_destroy(kvm_base_test_finished);
        lib_base_sync_event_destroy(kvm_base_test_contended);
        kvm_base_component_mailboxes_destroy(&kvm_base_test_mailbox);
        kvm_base_frame_exchange_destroy(kvm_base_test_frames);
    }
    return 0;
}
