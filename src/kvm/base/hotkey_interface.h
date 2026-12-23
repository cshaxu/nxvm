#ifndef KVM_BASE_HOTKEY_INTERFACE_H
#define KVM_BASE_HOTKEY_INTERFACE_H

#include "kvm/types/event_interface.h"

#define KVM_HOTKEY_CAPACITY 16u

typedef struct kvm_hotkey_registration {
    lib_key key;
    lib_u8 modifiers;
    lib_u8 identifier[KVM_HOTKEY_IDENTIFIER_CAPACITY];
    lib_bool on_release; /* Consume repeats and emit once on the trigger break. */
} kvm_hotkey_registration;

typedef struct kvm_hotkey_registry {
    kvm_hotkey_registration entries[KVM_HOTKEY_CAPACITY];
    lib_u32 count;
} kvm_hotkey_registry;

typedef enum kvm_hotkey_key_state {
    KVM_HOTKEY_PENDING,
    KVM_HOTKEY_DELIVERED,
    KVM_HOTKEY_CONSUMED
} kvm_hotkey_key_state;

typedef struct kvm_hotkey_held_key {
    kvm_input_event make;
    kvm_hotkey_key_state state;
    lib_bool allow_replay;
    const kvm_hotkey_registration *deferred;
} kvm_hotkey_held_key;

typedef struct kvm_hotkey_matcher {
    kvm_hotkey_registry registry;
    /* In make order; every held physical key has exactly one disposition. */
    kvm_hotkey_held_key *held;
    lib_size held_count;
    lib_size held_capacity;
    lib_bool failed;
} kvm_hotkey_matcher;

/* Both initializers require destination storage. A NULL source registry means no hotkeys. */
void kvm_hotkey_registry_initialize(kvm_hotkey_registry *registry);
lib_status kvm_hotkey_registry_register(kvm_hotkey_registry *registry,
    const kvm_hotkey_registration *binding);
void kvm_hotkey_matcher_initialize(kvm_hotkey_matcher *matcher,
    const kvm_hotkey_registry *registry);
/* Submit and discard require an initialized matcher. Submit requires event and sink.
 * Emits ordinary events and matched KVM_EVENT_HOTKEY values through sink.
 * Repeats retain their original disposition; delivered makes retain breaks.
 * Failure is terminal until discard; no partial replay is retried.
 * allow_replay is captured on the first make, not refreshed by repeats.
 * False suppresses only delayed ordinary make replay, never chord matching
 * or later releases. Initialize once; discard releases held storage. */
lib_bool kvm_hotkey_matcher_submit(kvm_hotkey_matcher *matcher,
    const kvm_input_event *event, kvm_input_sink sink, void *context,
    lib_bool allow_replay);
void kvm_hotkey_matcher_discard(kvm_hotkey_matcher *matcher);
/* Borrowed until the next submit/discard. Includes either physical side of a
 * modifier; synthesis must not release a key already owned by this ledger. */
const kvm_input_event *kvm_hotkey_matcher_held_key(
    const kvm_hotkey_matcher *matcher, lib_key key);

#endif
