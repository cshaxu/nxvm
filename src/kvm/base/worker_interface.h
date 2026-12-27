#ifndef KVM_BASE_WORKER_INTERFACE_H
#define KVM_BASE_WORKER_INTERFACE_H

#include "kvm/base/component_interface.h"
#include "kvm/base/mailbox_interface.h"

#include "lib/types/atomic_interface.h"

/* Every return guarantees worker/callback quiescence, including cleanup errors. */
typedef lib_status (*kvm_base_component_join_fn)(kvm_base_component *component);
typedef void (*kvm_base_component_dispose_fn)(kvm_base_component *component);

struct kvm_base_component {
    kvm_base_component_mailboxes mailboxes;
    kvm_base_component_delivery delivery;
    kvm_base_hotkey_matcher hotkey_matcher;
    kvm_types_input_origin origin;
    lib_atomic_i32 stopping;
    lib_atomic_i32 failure;
    kvm_base_component_join_fn join_worker;
    kvm_base_component_dispose_fn dispose;
};

/* Internal construction only. Each leaf validates both required sinks before
 * allocating its component and supplies its own join and dispose functions. */
lib_status kvm_base_component_initialize(kvm_base_component *component,
    const kvm_base_component_options *options, const kvm_base_component_delivery *delivery,
    kvm_types_input_source source, kvm_base_component_join_fn join_worker, kvm_base_component_dispose_fn dispose);
/* Notify the borrowed exchange after the producer's typed commit.
 * Closure or terminal fault rejects later publications with INVALID_STATE. */
lib_status kvm_base_component_publish_frame(kvm_base_component *component,
    kvm_base_frame_exchange *frames);
/* Workers pass a live component, a valid event and a bound delivery sink. */
lib_bool kvm_base_component_emit(kvm_base_component *component, const kvm_types_input_event *event);
/* Uses the component's normal source attribution and source-local matcher,
 * but lets a leaf choose how to deliver matcher output.  This is internal:
 * leaves may filter delivery but never replace matching semantics.
 * allow_replay tags this make's eligibility for later ordinary replay. */
lib_bool kvm_base_component_emit_to(kvm_base_component *component, const kvm_types_input_event *event,
    kvm_types_input_sink delivery_sink, void *delivery_context, lib_bool allow_replay);
/* Source-local cleanup bypasses matching so withheld prefixes cannot replay
 * while a source is losing its ability to observe balanced host input. */
lib_bool kvm_base_component_reset_input(kvm_base_component *component);
lib_status kvm_base_component_enqueue_control(kvm_base_component *component,
    const kvm_base_component_control *control);
lib_bool kvm_base_component_take_control(kvm_base_component *component, kvm_base_component_control *out_control);
void kvm_base_component_acknowledge(kvm_base_component *component, lib_status status);
void kvm_base_component_retire(kvm_base_component *component, lib_status status);
/* Terminal failure: closes admission and reports once on the detecting thread,
 * then wakes the worker. Retirement follows input quiescence, not reporting. */
void kvm_base_component_fail(kvm_base_component *component, lib_status status);

#endif
