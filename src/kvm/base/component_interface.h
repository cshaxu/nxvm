#ifndef KVM_BASE_COMPONENT_INTERFACE_H
#define KVM_BASE_COMPONENT_INTERFACE_H

#include "kvm/base/hotkey_interface.h"

typedef struct kvm_base_component kvm_base_component;

/* Delivery is deliberately reported without exposing an application queue.
 * The callback must be non-blocking; it is the application's fault boundary
 * for an input record that could not be copied into its control path.
 * May run on any detecting thread, before retirement. Copy/enqueue only;
 * never synchronously destroy or rebind from this callback. */
typedef void (*kvm_base_component_failure_sink)(void *context,
    lib_u64 source_identity, lib_status status);

/* Identical creation contract for every KVM leaf. Leaf-specific capability is
 * deliberately absent here: Window title/mouse and Console logical-handle
 * access remain explicit leaf APIs. */
typedef struct kvm_base_component_delivery {
    kvm_types_input_sink input_sink;
    void *input_context;
    kvm_base_component_failure_sink failure_sink;
    void *failure_context;
} kvm_base_component_delivery;

typedef struct kvm_base_component_options {
    kvm_base_hotkey_registry hotkeys;
} kvm_base_component_options;

/* FIFO barrier through consumption of the latest pending frame, not paint.
 * Match KVM_TYPES_EVENT_ACK by source and acceptance order. Do not reuse outstanding
 * replies after a timeout. Failure or retirement cancels outstanding waits.
 * The sink must accept worker ACKs concurrently with reader input. */
lib_status kvm_base_component_request_ack(kvm_base_component *component);
/* Idempotently close admission. The worker drains accepted controls even
 * when the FIFO was full at closure. A terminal fault aborts the drain. */
lib_status kvm_base_component_request_stop(kvm_base_component *component);
/* Synchronous destruction: request terminal stop, wait for the worker and its
 * callbacks to exit, then free storage. The owner serializes destroy and never
 * calls it from a component callback or worker. Every normal return consumes
 * the object; errors report cleanup failures after quiescence. If worker exit
 * cannot be established, the process terminates without callbacks. NULL is OK. */
lib_status kvm_base_component_destroy(kvm_base_component *component);

#endif
