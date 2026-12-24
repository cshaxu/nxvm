#ifndef KVM_FIXTURES_TEST_KEYBOARD_CAPTURE_H
#define KVM_FIXTURES_TEST_KEYBOARD_CAPTURE_H

#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "kvm/base/worker_interface.h"

typedef struct kvm_fixtures_test_capture {
    kvm_types_input_event events[256];
    lib_u32 count, attempts, reject_at;
} kvm_fixtures_test_capture;
static lib_bool kvm_fixtures_test_capture_event(void *opaque, const kvm_types_input_event *event)
{
    kvm_fixtures_test_capture *c = opaque;
    if (++c->attempts == c->reject_at) return LIB_FALSE;
    lib_test_assert(c->count < 256);
    if (event->type == KVM_TYPES_EVENT_KEY && event->data.key.key) {
        lib_test_assert(event->data.key.key == 'A' || event->data.key.key == 'B');
        lib_test_assert(event->data.key.scan_code == (event->data.key.key == 'A' ? 0x1eu : 0x30u));
        lib_test_assert(event->data.key.flags == 0 && event->data.key.modifiers == 0);
    } else if (event->type == KVM_TYPES_EVENT_KEY) {
        lib_test_assert(!event->data.key.scalar || event->data.key.scalar == 0x1f600 ||
            event->data.key.scalar == 0x4e00 || event->data.key.scalar == 'a');
    } else lib_test_assert(event->type == KVM_TYPES_EVENT_INPUT_RESET);

    c->events[c->count] = *event;
    c->events[c->count++].origin.identity = 0;
    return LIB_TRUE;
}
static void kvm_fixtures_test_key_sequence(const kvm_fixtures_test_capture *c, const char *keys, lib_u32 pressed)
{
    lib_test_assert(c->count == lib_text_length(keys));
    for (lib_u32 i = 0; i < c->count; ++i) {
        lib_test_assert(c->events[i].type == KVM_TYPES_EVENT_KEY);
        lib_test_assert(c->events[i].data.key.key == (lib_u32)keys[i]);
        lib_test_assert(c->events[i].data.key.pressed == ((pressed >> i) & 1u));
    }
}

static void kvm_fixtures_test_no_failure(void *opaque, lib_u64 source, lib_status status)
{ (void)opaque; (void)source; (void)status; }
static lib_status kvm_fixtures_test_no_join(kvm_base_component *component)
{ (void)component; return LIB_STATUS_OK; }
static void kvm_fixtures_test_no_dispose(kvm_base_component *component)
{ kvm_base_component_mailboxes_destroy(&component->mailboxes); }

#endif
