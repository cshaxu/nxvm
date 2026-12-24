#include "lib/types/test_interface.h"
#include "lib/base/sync_interface.h"

static base_sync_event *contended, *finished;
static _Thread_local lib_bool contender;
static void tracked_lock(base_sync_mutex *mutex)
{
    if (contender) {
        lib_test_assert(base_sync_event_signal(contended) == LIB_STATUS_OK); /* The contender has reached the owner-held lock. */
    }
    base_sync_mutex_lock(mutex);
}
#define base_sync_mutex_lock tracked_lock
#include "kvm/base/mailbox.c"
#undef base_sync_mutex_lock

static kvm_component_mailboxes mailbox;
static kvm_frame_exchange *frames;
static lib_i32 operation;
static void compete(void *unused, const base_sync_task *task)
{
    (void)unused;
    (void)task;
    contender = LIB_TRUE;
    if (operation == 0)
        lib_test_assert(kvm_component_mailboxes_publish_frame(&mailbox, frames) == LIB_STATUS_OK);
    else if (operation == 1) {
        const lib_u32 *frame = kvm_component_mailboxes_take_frame(&mailbox, LIB_NULL);
        lib_test_assert(frame != LIB_NULL && *frame == 80u);
        kvm_component_mailboxes_finish_frame(&mailbox, LIB_TRUE);
    } else if (operation == 2)
        lib_test_assert(kvm_component_mailboxes_close(&mailbox));
    else {
        kvm_component_control control;
        lib_test_assert(kvm_component_mailboxes_take_control(&mailbox, &control) == KVM_CONTROL_EMPTY);
    }
    lib_test_assert(base_sync_event_signal(finished) == LIB_STATUS_OK);
}

int main(void)
{
    for (operation = 0; operation < 4; ++operation) {
        base_sync_task *thread;
        kvm_component_control taken;
        const kvm_component_control title = { .kind = 42u };
        lib_test_assert(kvm_frame_exchange_create(sizeof(lib_u32), LIB_NULL,
            &frames) == LIB_STATUS_OK);
        *(lib_u32 *)kvm_frame_exchange_writer(frames) = 80u;
        kvm_frame_exchange_publish(frames);
        lib_test_assert(kvm_component_mailboxes_create(&mailbox) == LIB_STATUS_OK);
        lib_test_assert(kvm_component_mailboxes_publish_frame(&mailbox, frames) == LIB_STATUS_OK);
        lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_MANUAL_RESET, &contended) == LIB_STATUS_OK);
        lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_MANUAL_RESET, &finished) == LIB_STATUS_OK);
        base_sync_mutex *held = operation == 3 ? mailbox.control_lock : mailbox.frame_lock;
        base_sync_mutex_lock(held);
        lib_test_assert(base_sync_task_create(compete, LIB_NULL, &thread) == LIB_STATUS_OK);
        lib_test_assert(base_sync_event_wait(contended, 5000) == BASE_SYNC_WAIT_SIGNALED);
        lib_test_assert(base_sync_event_wait(finished, 0) == BASE_SYNC_WAIT_TIMED_OUT);
        /* Even closure's pending frame-lock acquisition must not hold control. */
        if (operation == 3) {
            const lib_u32 *frame = kvm_component_mailboxes_take_frame(&mailbox, LIB_NULL);
            lib_test_assert(frame != LIB_NULL && *frame == 80u);
            kvm_component_mailboxes_finish_frame(&mailbox, LIB_TRUE);
        } else {
            lib_test_assert(kvm_component_mailboxes_enqueue_control(&mailbox, &title) == LIB_STATUS_OK);
            lib_test_assert(kvm_component_mailboxes_take_control(&mailbox, &taken) == KVM_CONTROL_READY);
            lib_test_assert(taken.kind == 42u);
        }
        base_sync_mutex_unlock(held);
        lib_test_assert(base_sync_event_wait(finished, 5000) == BASE_SYNC_WAIT_SIGNALED);
        if (operation == 2) {
            lib_test_assert(kvm_component_mailboxes_take_control(&mailbox, &taken) ==
                KVM_CONTROL_CLOSED);
            lib_test_assert(kvm_component_mailboxes_publish_frame(&mailbox, frames) == LIB_STATUS_INVALID_STATE);
        }
        lib_test_assert(base_sync_task_destroy(thread) == LIB_STATUS_OK);
        base_sync_event_destroy(finished);
        base_sync_event_destroy(contended);
        kvm_component_mailboxes_destroy(&mailbox);
        kvm_frame_exchange_destroy(frames);
    }
    return 0;
}
