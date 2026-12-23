#include "lib/types/memory_interface.h"
#include "kvm/base/hotkey_interface.h"
#include "kvm/base/modifier.h"

static const kvm_hotkey_registration *kvm_hotkey_registry_match(
    const kvm_hotkey_registry *registry, lib_key key, lib_u8 modifiers)
{
    lib_u32 index;
    for (index = 0u; index < registry->count; ++index) {
        const kvm_hotkey_registration *entry = &registry->entries[index];
        if (entry->key == key && entry->modifiers == modifiers) return entry;
    }
    return LIB_NULL;
}

static lib_bool kvm_hotkey_registry_has_modifier(const kvm_hotkey_registry *registry,
    lib_u8 modifier)
{
    lib_u32 index;
    for (index = 0u; index < registry->count; ++index) {
        if ((registry->entries[index].modifiers & modifier) != 0u)
            return LIB_TRUE;
    }
    return LIB_FALSE;
}

static lib_bool kvm_hotkey_same_key(const kvm_input_event *a,
    const kvm_input_event *b)
{
    if ((a->data.key.flags & LIB_KEY_FLAG_EXTENDED) !=
        (b->data.key.flags & LIB_KEY_FLAG_EXTENDED)) return LIB_FALSE;
    if (a->data.key.scan_code != 0u || b->data.key.scan_code != 0u)
        return a->data.key.scan_code == b->data.key.scan_code;
    return a->data.key.key == b->data.key.key;
}

/* Resolve the prefix in source order. A match consumes it without a sink.
 * Extra records for one pending key disappear with the prefix, not at break. */
static lib_bool kvm_hotkey_resolve_pending(kvm_hotkey_matcher *matcher,
    kvm_input_sink sink, void *context, const kvm_hotkey_held_key *released)
{
    lib_size kept = 0;
    for (lib_size i = 0u; i < matcher->held_count; ++i) {
        kvm_hotkey_held_key *key = &matcher->held[i];
        if (key->state == KVM_HOTKEY_PENDING || key->state == KVM_HOTKEY_REPEAT) {
            if (sink && key->allow_replay && !sink(context, &key->make)) return LIB_FALSE;
            if (key->state == KVM_HOTKEY_REPEAT) continue;
            key->state = sink ? KVM_HOTKEY_DELIVERED : KVM_HOTKEY_CONSUMED;
        }
        if (key == released) continue;
        if (kept != i) matcher->held[kept] = *key;
        ++kept;
    }
    matcher->held_count = kept;
    return LIB_TRUE;
}

static lib_bool kvm_hotkey_hold(kvm_hotkey_matcher *matcher,
    const kvm_input_event *event, lib_bool allow_replay, kvm_hotkey_key_state state)
{
    if (matcher->held_count == matcher->held_capacity) {
        lib_size capacity = matcher->held_capacity ? matcher->held_capacity * 2u : 8u;
        kvm_hotkey_held_key *held;
        if (capacity < matcher->held_capacity ||
            capacity > LIB_SIZE_MAX / sizeof(*held)) return LIB_FALSE;
        held = lib_reallocate(matcher->held, capacity * sizeof(*held));
        if (held == LIB_NULL) return LIB_FALSE;
        matcher->held = held;
        matcher->held_capacity = capacity;
    }
    matcher->held[matcher->held_count++] = (kvm_hotkey_held_key) {
        *event, state, allow_replay, LIB_NULL };
    return LIB_TRUE;
}

static lib_bool kvm_hotkey_emit(kvm_input_event event, const kvm_hotkey_registration *binding,
    kvm_input_sink sink, void *context)
{
    const lib_u16 count = binding->on_release ? 1u : event.data.key.repeat_count;
    lib_u16 emitted = 0u;
    event.type = KVM_EVENT_HOTKEY;
    lib_memory_copy(event.data.hotkey.identifier, binding->identifier, sizeof(binding->identifier));
    do {
        if (!sink(context, &event)) return LIB_FALSE;
    } while (++emitted < count);
    return LIB_TRUE;
}

static lib_bool kvm_hotkey_release(kvm_hotkey_matcher *matcher, lib_size index,
    const kvm_input_event *event, kvm_input_sink sink, void *context)
{
    kvm_hotkey_held_key *key = index == matcher->held_count ? LIB_NULL : &matcher->held[index];
    if (!key || key->state != KVM_HOTKEY_CONSUMED)
        return kvm_hotkey_resolve_pending(matcher, sink, context, key) && sink(context, event);
    if (key->deferred && !kvm_hotkey_emit(*event, key->deferred, sink, context))
        return LIB_FALSE;
    --matcher->held_count;
    lib_memory_move(key, key + 1, (matcher->held_count - index) * sizeof(*key));
    return LIB_TRUE;
}

static lib_bool kvm_hotkey_match_make(kvm_hotkey_matcher *matcher, kvm_hotkey_held_key *key,
    const kvm_input_event *event, kvm_input_sink sink, void *context)
{
    lib_size i;
    for (i = 0u; i < matcher->held_count; ++i)
        if (matcher->held[i].state == KVM_HOTKEY_DELIVERED &&
            (kvm_hotkey_modifier_bit(matcher->held[i].make.data.key.key) &
                event->data.key.modifiers) != 0u) break;
    const kvm_hotkey_registration *matched = i == matcher->held_count ? kvm_hotkey_registry_match(&matcher->registry,
        event->data.key.key, event->data.key.modifiers) : LIB_NULL;
    if (matched != LIB_NULL) {
        if (matched->on_release) key->deferred = matched;
        kvm_hotkey_resolve_pending(matcher, LIB_NULL, context, LIB_NULL);
        return matched->on_release || kvm_hotkey_emit(*event, matched, sink, context);
    }
    if (key->state == KVM_HOTKEY_CONSUMED) return LIB_TRUE;
    lib_u8 modifier = kvm_hotkey_modifier_bit(event->data.key.key);
    if (modifier != 0u && kvm_hotkey_registry_has_modifier(&matcher->registry, modifier))
        return LIB_TRUE;
    /* The new ordinary make is already pending in insertion order. */
    return kvm_hotkey_resolve_pending(matcher, sink, context, LIB_NULL);
}

static lib_bool kvm_hotkey_transition(kvm_hotkey_matcher *matcher,
    const kvm_input_event *event, kvm_input_sink sink, void *context,
    lib_bool allow_replay)
{
    lib_size index;
    kvm_hotkey_held_key *key;
    kvm_input_event held_transition;

    for (index = 0u; index < matcher->held_count; ++index)
        if (kvm_hotkey_same_key(&matcher->held[index].make, event)) break;
    if (index != matcher->held_count) {
        /* Layout/lock changes must not change an already held key's lifetime. */
        held_transition = *event;
        held_transition.data.key.key = matcher->held[index].make.data.key.key;
        event = &held_transition;
    }
    if (!event->data.key.pressed)
        return kvm_hotkey_release(matcher, index, event, sink, context);
    if (index == matcher->held_count) {
        if (!kvm_hotkey_hold(matcher, event, allow_replay, KVM_HOTKEY_PENDING)) return LIB_FALSE;
    } else {
        key = &matcher->held[index];
        if (key->deferred) return LIB_TRUE;
        if (key->state == KVM_HOTKEY_PENDING)
            return !key->allow_replay ||
                kvm_hotkey_hold(matcher, event, LIB_TRUE, KVM_HOTKEY_REPEAT);
        if (key->state == KVM_HOTKEY_DELIVERED)
            return kvm_hotkey_resolve_pending(matcher, sink, context, LIB_NULL) && sink(context, event);
    }
    return kvm_hotkey_match_make(matcher, &matcher->held[index], event, sink, context);
}

void kvm_hotkey_registry_initialize(kvm_hotkey_registry *registry)
{
    lib_memory_set(registry, 0, sizeof(*registry));
}

lib_status kvm_hotkey_registry_register(kvm_hotkey_registry *registry,
    const kvm_hotkey_registration *binding)
{
    if (registry == LIB_NULL || binding == LIB_NULL || binding->key == 0u ||
        lib_memory_find(binding->identifier, '\0', sizeof(binding->identifier)) == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (kvm_hotkey_registry_match(registry, binding->key, binding->modifiers) != LIB_NULL)
        return LIB_STATUS_INVALID_STATE;
    if (registry->count == KVM_HOTKEY_CAPACITY) return LIB_STATUS_LIMIT_EXCEEDED;
    registry->entries[registry->count++] = *binding;
    return LIB_STATUS_OK;
}

void kvm_hotkey_matcher_initialize(kvm_hotkey_matcher *matcher,
    const kvm_hotkey_registry *registry)
{
    lib_memory_set(matcher, 0, sizeof(*matcher));
    if (registry != LIB_NULL) matcher->registry = *registry;
}

lib_bool kvm_hotkey_matcher_submit(kvm_hotkey_matcher *matcher,
    const kvm_input_event *event, kvm_input_sink sink, void *context,
    lib_bool allow_replay)
{
    lib_bool delivered;
    if (matcher->failed) return LIB_FALSE;
    if (event->type == KVM_EVENT_KEY && event->data.key.key != 0u)
        delivered = kvm_hotkey_transition(matcher, event, sink, context, allow_replay);
    else
        delivered = (event->type != KVM_EVENT_KEY ||
            kvm_hotkey_resolve_pending(matcher, sink, context, LIB_NULL)) && sink(context, event);
    if (!delivered) matcher->failed = LIB_TRUE;
    return delivered;
}

void kvm_hotkey_matcher_discard(kvm_hotkey_matcher *matcher)
{
    lib_release(matcher->held);
    matcher->held = LIB_NULL;
    matcher->held_count = matcher->held_capacity = 0u;
    matcher->failed = LIB_FALSE;
}
