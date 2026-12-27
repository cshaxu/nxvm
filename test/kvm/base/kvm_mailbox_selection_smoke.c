#include "lib/types/test_interface.h"
#include "kvm/base/mailbox_interface.h"

static lib_u32 kvm_base_test_mutex_creates, kvm_base_test_reject_mutex;
static lib_status kvm_base_test_create_mutex(lib_base_sync_mutex **out_mutex)
{
    if (++kvm_base_test_mutex_creates == kvm_base_test_reject_mutex) { *out_mutex = LIB_NULL; return LIB_STATUS_NO_MEMORY; }
    return lib_base_sync_mutex_create(out_mutex);
}
/* Count actual wake requests at the platform boundary, including failures. */
static lib_u32 kvm_base_test_creates, kvm_base_test_destroys, kvm_base_test_signals, kvm_base_test_notifications;
static lib_status kvm_base_test_allocation = LIB_STATUS_NO_MEMORY;
static lib_i32 kvm_base_test_token;
lib_status kvm_base_test_create_event(lib_base_sync_event_mode mode, lib_base_sync_event **out_event)
{
    lib_test_assert(mode == LIB_BASE_SYNC_EVENT_AUTO_RESET);
    ++kvm_base_test_creates;
    *out_event = kvm_base_test_allocation == LIB_STATUS_OK ? (lib_base_sync_event *)&kvm_base_test_token : LIB_NULL;
    return kvm_base_test_allocation;
}
static void kvm_base_test_destroy_event(lib_base_sync_event *wake)
{ if (wake != LIB_NULL) { lib_test_assert(wake == (lib_base_sync_event *)&kvm_base_test_token); ++kvm_base_test_destroys; } }
static lib_status kvm_base_test_signal_event(lib_base_sync_event *wake)
{ lib_test_assert(wake == (lib_base_sync_event *)&kvm_base_test_token); ++kvm_base_test_signals; return LIB_STATUS_OK; }
static lib_status kvm_base_test_notify(void *context)
{ lib_test_assert(context == &kvm_base_test_token); ++kvm_base_test_notifications; return LIB_STATUS_OK; }
#define lib_base_sync_event_create kvm_base_test_create_event
#define lib_base_sync_event_destroy kvm_base_test_destroy_event
#define lib_base_sync_event_signal kvm_base_test_signal_event
#define lib_base_sync_mutex_create kvm_base_test_create_mutex
#include "kvm/base/mailbox.c"
#undef lib_base_sync_mutex_create
#undef lib_base_sync_event_create
#undef lib_base_sync_event_destroy
#undef lib_base_sync_event_signal

int main(void)
{
    static kvm_base_component_mailboxes mailbox;
    for (kvm_base_test_reject_mutex = 1; kvm_base_test_reject_mutex <= 2; ++kvm_base_test_reject_mutex) {
        kvm_base_test_mutex_creates = 0;
        lib_test_assert(kvm_base_component_mailboxes_create(&mailbox) == LIB_STATUS_NO_MEMORY);
        lib_test_assert(mailbox.frame_lock == LIB_NULL && mailbox.control_lock == LIB_NULL);
        lib_test_assert(mailbox.wake == LIB_NULL && kvm_base_test_creates == 0);
        kvm_base_component_mailboxes_destroy(&mailbox);
    }
    kvm_base_test_reject_mutex = 0;
    lib_test_assert(kvm_base_component_mailboxes_create(&mailbox) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_test_creates == 0u && mailbox.notify == LIB_NULL && mailbox.wake == LIB_NULL);
    lib_test_assert(kvm_base_component_mailboxes_notify(&mailbox) == LIB_STATUS_INVALID_STATE);
    kvm_base_component_mailboxes_destroy(&mailbox);
    lib_test_assert(kvm_base_test_destroys == 0u);

    /* Window succeeds even when default-wake allocation would fail. */
    lib_test_assert(kvm_base_component_mailboxes_create(&mailbox) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&mailbox, kvm_base_test_notify, &kvm_base_test_token) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_test_creates == 0u && mailbox.wake == LIB_NULL);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&mailbox, LIB_NULL, LIB_NULL) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&mailbox, kvm_base_test_notify, LIB_NULL) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_base_component_mailboxes_notify(&mailbox) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_test_notifications == 1u && kvm_base_test_creates == 0u && kvm_base_test_signals == 0u);
    kvm_base_component_mailboxes_destroy(&mailbox);
    lib_test_assert(kvm_base_test_destroys == 0u);

    /* Failed Console selection owns nothing and can be safely disposed. */
    lib_test_assert(kvm_base_component_mailboxes_create(&mailbox) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&mailbox, LIB_NULL, LIB_NULL) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(kvm_base_test_creates == 1u && mailbox.notify == LIB_NULL && mailbox.wake == LIB_NULL);
    kvm_base_component_mailboxes_destroy(&mailbox);
    lib_test_assert(kvm_base_test_destroys == 0u);
    kvm_base_test_allocation = LIB_STATUS_OK;
    lib_test_assert(kvm_base_component_mailboxes_create(&mailbox) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&mailbox, LIB_NULL, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_test_creates == 2u && mailbox.wake != LIB_NULL);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&mailbox, LIB_NULL, LIB_NULL) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&mailbox, kvm_base_test_notify, &kvm_base_test_token) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_base_component_mailboxes_notify(&mailbox) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_test_signals == 1u && kvm_base_test_notifications == 1u && kvm_base_test_creates == 2u);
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
    lib_test_assert(kvm_base_test_destroys == 1u);
    return 0;
}
