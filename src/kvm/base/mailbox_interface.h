#ifndef KVM_BASE_MAILBOX_INTERFACE_H
#define KVM_BASE_MAILBOX_INTERFACE_H

#include "lib/base/sync_interface.h"
#include "kvm/base/frame_exchange_interface.h"

#define KVM_BASE_COMPONENT_CONTROL_CAPACITY 32u
#define KVM_BASE_COMPONENT_CONTROL_PAYLOAD_CAPACITY 128u
#define KVM_BASE_COMPONENT_CONTROL_REQUEST_ACK 0x80000000u

/* ACK is shared. All other kinds and payload bytes
 * belong to the consumer; initialize unused bytes before enqueueing. */
typedef struct kvm_base_component_control {
    lib_u32 kind;
    lib_u8 payload[KVM_BASE_COMPONENT_CONTROL_PAYLOAD_CAPACITY];
} kvm_base_component_control;

typedef lib_status (*kvm_base_mailbox_notify_fn)(void *context);

/* Each KVM leaf owns exactly one of these. It contains two independent
 * mailboxes: a borrowed latest-wins frame exchange and a FIFO control queue. The native
 * wake object is merely their shared wait primitive, never a third mailbox.
 * Independent locks protect frames and controls. Terminal closure takes
 * frame then control; ordinary control never waits for frame observation or rendering. */
typedef struct kvm_base_component_mailboxes {
    lib_base_sync_mutex *frame_lock;
    lib_base_sync_mutex *control_lock;
    kvm_base_frame_exchange *frames;
    kvm_base_component_control controls[KVM_BASE_COMPONENT_CONTROL_CAPACITY];
    lib_u32 control_head;
    lib_u32 control_count;
    lib_bool closed;
    /* Selected once during startup; non-NULL notify means selection succeeded. */
    lib_base_sync_event *wake;
    kvm_base_mailbox_notify_fn notify;
    void *notify_context;
} kvm_base_component_mailboxes;

/* Mailboxes and copied controls are required caller-owned objects.
 * Creates independent blocking frame/control locks, without a wake object.
 * Failure leaves an empty, destroyable mailbox; no operation is then valid. */
lib_status kvm_base_component_mailboxes_create(kvm_base_component_mailboxes *mailboxes);
/* One-time startup selection, before publishing the component to any caller.
 * NULL notify creates the default wait primitive; otherwise no wake is allocated.
 * Failure leaves selection unset. Context lives until worker join and caller
 * quiescence. After selection, notification failure is after enqueue: do not replay. */
lib_status kvm_base_component_mailboxes_select_notify(kvm_base_component_mailboxes *mailboxes,
    kvm_base_mailbox_notify_fn notify, void *context);
lib_status kvm_base_component_mailboxes_notify(kvm_base_component_mailboxes *mailboxes);
lib_bool kvm_base_component_mailboxes_close(kvm_base_component_mailboxes *mailboxes);
void kvm_base_component_mailboxes_destroy(kvm_base_component_mailboxes *mailboxes);
/* Bind the single producer-owned exchange; later notifications must use the
 * same exchange. It outlives worker join and mailbox destruction. */
lib_status kvm_base_component_mailboxes_publish_frame(kvm_base_component_mailboxes *mailboxes,
    kvm_base_frame_exchange *frames);
/* Appends one copied control. Capacity failure leaves the FIFO unchanged. */
lib_status kvm_base_component_mailboxes_enqueue_control(
    kvm_base_component_mailboxes *mailboxes, const kvm_base_component_control *control);
typedef enum kvm_base_control_result {
    KVM_BASE_CONTROL_EMPTY,
    KVM_BASE_CONTROL_READY,
    KVM_BASE_CONTROL_CLOSED
} kvm_base_control_result;

kvm_base_control_result kvm_base_component_mailboxes_take_control(kvm_base_component_mailboxes *mailboxes,
    kvm_base_component_control *out_control);
/* Only a non-NULL result supplies previous (if requested) and requires
 * exactly one finish, even if the mailbox closes during presentation. */
const void *kvm_base_component_mailboxes_take_frame(kvm_base_component_mailboxes *mailboxes,
    const void **out_previous);
void kvm_base_component_mailboxes_redraw_frame(kvm_base_component_mailboxes *mailboxes);
void kvm_base_component_mailboxes_finish_frame(kvm_base_component_mailboxes *mailboxes,
    lib_bool success);

#endif
