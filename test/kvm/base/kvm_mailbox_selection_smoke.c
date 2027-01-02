#include "lib/types/test_interface.h"
#include "kvm/base/mailbox_interface.h"

#include "../../lib/base/sync_probe_interface.h"
static lib_u32 kvm_base_test_notifications;
static lib_i32 kvm_base_test_token;
static lib_status kvm_base_test_notify(void *context)
{ lib_test_assert(context == &kvm_base_test_token); ++kvm_base_test_notifications; return LIB_STATUS_OK; }
#include "kvm/base/mailbox.c"
#undef lib_base_sync_mutex_create
#undef lib_base_sync_event_create
#undef lib_base_sync_event_destroy
#undef lib_base_sync_event_signal

int main(void)
{
    static kvm_base_component_mailboxes mailbox;
    lib_base_test_sync.observe_signals = LIB_TRUE;
    lib_base_test_sync.mutex_failure = LIB_STATUS_NO_MEMORY;
    lib_base_test_sync.event_failure = LIB_STATUS_NO_MEMORY;
    for (lib_base_test_sync.fail_mutex_at = 1; lib_base_test_sync.fail_mutex_at <= 2; ++lib_base_test_sync.fail_mutex_at) {
        lib_base_test_sync.mutex_ordinal = 0;
        lib_test_assert(kvm_base_component_mailboxes_create(&mailbox) == LIB_STATUS_NO_MEMORY);
        lib_test_assert(mailbox.frame_lock == LIB_NULL && mailbox.control_lock == LIB_NULL);
        lib_test_assert(mailbox.wake == LIB_NULL && lib_base_test_sync.creates == 0);
        kvm_base_component_mailboxes_destroy(&mailbox);
    }
    lib_base_test_sync.fail_mutex_at = 0;
    lib_test_assert(kvm_base_component_mailboxes_create(&mailbox) == LIB_STATUS_OK);
    lib_test_assert(lib_base_test_sync.creates == 0u && mailbox.notify == LIB_NULL && mailbox.wake == LIB_NULL);
    lib_test_assert(kvm_base_component_mailboxes_notify(&mailbox) == LIB_STATUS_INVALID_STATE);
    kvm_base_component_mailboxes_destroy(&mailbox);
    lib_test_assert(lib_base_test_sync.destroys == 0u);

    /* Window succeeds even when default-wake allocation would fail. */
    lib_test_assert(kvm_base_component_mailboxes_create(&mailbox) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&mailbox, kvm_base_test_notify, &kvm_base_test_token) == LIB_STATUS_OK);
    lib_test_assert(lib_base_test_sync.creates == 0u && mailbox.wake == LIB_NULL);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&mailbox, LIB_NULL, LIB_NULL) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&mailbox, kvm_base_test_notify, LIB_NULL) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_base_component_mailboxes_notify(&mailbox) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_test_notifications == 1u && lib_base_test_sync.creates == 0u && lib_base_test_sync.signals == 0u);
    kvm_base_component_mailboxes_destroy(&mailbox);
    lib_test_assert(lib_base_test_sync.destroys == 0u);

    /* Failed Console selection owns nothing and can be safely disposed. */
    lib_test_assert(kvm_base_component_mailboxes_create(&mailbox) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&mailbox, LIB_NULL, LIB_NULL) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(lib_base_test_sync.creates == 1u && mailbox.notify == LIB_NULL && mailbox.wake == LIB_NULL);
    kvm_base_component_mailboxes_destroy(&mailbox);
    lib_test_assert(lib_base_test_sync.destroys == 0u);
    lib_base_test_sync.event_failure = LIB_STATUS_OK;
    lib_test_assert(kvm_base_component_mailboxes_create(&mailbox) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&mailbox, LIB_NULL, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(lib_base_test_sync.creates == 2u && mailbox.wake != LIB_NULL);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&mailbox, LIB_NULL, LIB_NULL) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&mailbox, kvm_base_test_notify, &kvm_base_test_token) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_base_component_mailboxes_notify(&mailbox) == LIB_STATUS_OK);
    lib_test_assert(lib_base_test_sync.signals == 1u && kvm_base_test_notifications == 1u && lib_base_test_sync.creates == 2u);
    lib_test_assert(lib_base_sync_event_wait(mailbox.wake, 0) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_base_sync_event_wait(mailbox.wake, 0) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
    kvm_base_component_control control = { .kind = 1u }, taken;
    kvm_base_frame_exchange *frames;
    lib_test_assert(kvm_base_frame_exchange_create(sizeof(lib_u32), LIB_NULL,
        &frames) == LIB_STATUS_OK);
    lib_u32 *value = kvm_base_frame_exchange_writer(frames);
    *value = 0x12345678u;
    kvm_base_frame_exchange_publish(frames);
    lib_test_assert(kvm_base_component_mailboxes_publish_frame(&mailbox, frames) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_mailboxes_enqueue_control(&mailbox, &control) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_mailboxes_close(&mailbox));
    lib_test_assert(!kvm_base_component_mailboxes_close(&mailbox));
    lib_test_assert(kvm_base_component_mailboxes_publish_frame(&mailbox, frames) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_base_component_mailboxes_enqueue_control(&mailbox, &control) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_base_component_mailboxes_take_control(&mailbox, &taken) == KVM_BASE_CONTROL_READY && taken.kind == 1u);
    lib_test_assert(kvm_base_component_mailboxes_take_control(&mailbox, &taken) == KVM_BASE_CONTROL_CLOSED);
    const void *previous = value;
    lib_test_assert(kvm_base_component_mailboxes_take_frame(&mailbox, &previous) == value);
    lib_test_assert(previous == LIB_NULL);
    lib_test_assert(*value == 0x12345678u); /* Closure retains accepted state. */
    kvm_base_component_mailboxes_finish_frame(&mailbox, LIB_TRUE);
    lib_test_assert(kvm_base_component_mailboxes_take_frame(&mailbox, LIB_NULL) == LIB_NULL);
    kvm_base_component_mailboxes_destroy(&mailbox);
    kvm_base_frame_exchange_destroy(frames);
    lib_test_assert(lib_base_test_sync.destroys == 1u);
    return 0;
}
