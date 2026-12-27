#ifndef KVM_BASE_HOTKEY_INTERFACE_H
#define KVM_BASE_HOTKEY_INTERFACE_H

#include "kvm/types/event_interface.h"

#define KVM_BASE_HOTKEY_CAPACITY 16u

typedef struct kvm_base_hotkey_registration {
    lib_key key;
    lib_u8 modifiers;
    lib_u8 identifier[KVM_TYPES_HOTKEY_IDENTIFIER_CAPACITY];
    lib_bool on_release; /* Consume repeats and emit once on the trigger break. */
} kvm_base_hotkey_registration;

/* Supply a zero-initialized or statically populated registry, or use initialize.
 * The first count entries have unique key/modifier pairs and terminated identifiers.
 * Keep count within KVM_BASE_HOTKEY_CAPACITY. Use register to append bindings. */
typedef struct kvm_base_hotkey_registry {
    kvm_base_hotkey_registration entries[KVM_BASE_HOTKEY_CAPACITY];
    lib_u32 count;
} kvm_base_hotkey_registry;

typedef enum kvm_base_hotkey_key_state {
    KVM_BASE_HOTKEY_PENDING,
    KVM_BASE_HOTKEY_DELIVERED,
    KVM_BASE_HOTKEY_CONSUMED,
    KVM_BASE_HOTKEY_REPEAT /* Pending record only, no separate held key. */
} kvm_base_hotkey_key_state;

typedef struct kvm_base_hotkey_held_key {
    kvm_types_input_event make;
    kvm_base_hotkey_key_state state;
    lib_bool allow_replay;
    const kvm_base_hotkey_registration *deferred;
} kvm_base_hotkey_held_key;

typedef struct kvm_base_hotkey_matcher {
    kvm_base_hotkey_registry registry;
    /* In make order; every held physical key has exactly one disposition. */
    kvm_base_hotkey_held_key *held;
    lib_size held_count;
    lib_size held_capacity;
    lib_bool failed;
} kvm_base_hotkey_matcher;

/* Both initializers require destination storage. A NULL source registry means no hotkeys. */
void kvm_base_hotkey_registry_initialize(kvm_base_hotkey_registry *registry);
lib_status kvm_base_hotkey_registry_register(kvm_base_hotkey_registry *registry,
    const kvm_base_hotkey_registration *binding);
void kvm_base_hotkey_matcher_initialize(kvm_base_hotkey_matcher *matcher,
    const kvm_base_hotkey_registry *registry);
/* Submit and discard require an initialized matcher. Submit requires event and sink.
 * Emits ordinary events and matched KVM_TYPES_EVENT_HOTKEY values through sink.
 * Immediate triggers honor make counts (zero means one). Release triggers
 * emit once per press. Delivered makes retain their breaks.
 * KEY preserves pending repeats, unmapped units and unmatched breaks.
 * Failure is terminal until discard; no partial replay is retried.
 * allow_replay is captured on the first make, not refreshed by repeats.
 * False suppresses only delayed ordinary make replay, never chord matching
 * or later releases. Initialize once; discard releases held storage. */
lib_bool kvm_base_hotkey_matcher_submit(kvm_base_hotkey_matcher *matcher,
    const kvm_types_input_event *event, kvm_types_input_sink sink, void *context,
    lib_bool allow_replay);
void kvm_base_hotkey_matcher_discard(kvm_base_hotkey_matcher *matcher);

#endif
