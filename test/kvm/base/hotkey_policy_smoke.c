#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "kvm/base/hotkey_interface.h"


typedef struct kvm_base_test_capture {
    kvm_types_input_event events[128];
    lib_u32 count;
} kvm_base_test_capture;

static lib_bool kvm_base_test_capture_event(void *opaque, const kvm_types_input_event *event)
{
    kvm_base_test_capture *capture = (kvm_base_test_capture *)opaque;
    if (capture == LIB_NULL || event == LIB_NULL || capture->count == 128u) return LIB_FALSE;
    capture->events[capture->count++] = *event;
    return LIB_TRUE;
}

static void kvm_base_test_check_trigger_release(void)
{
    kvm_base_test_capture capture = { 0 };
    kvm_base_hotkey_matcher matcher;
    kvm_types_input_event event = { .type = KVM_TYPES_EVENT_KEY,
        .data.key = { .key = 'P', .scan_code = 0x19 } };
    kvm_base_hotkey_registry registry = { 0 };
    kvm_base_hotkey_registration binding = { 'P',
        LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, "pause-toggle", LIB_TRUE };
    lib_test_assert(kvm_base_hotkey_registry_register(&registry, &binding) == LIB_STATUS_OK);
    binding.on_release = LIB_FALSE;
    lib_test_assert(kvm_base_hotkey_registry_register(&registry, &binding) == LIB_STATUS_INVALID_STATE);
    lib_memory_set(binding.identifier, 'X', sizeof(binding.identifier));
    lib_test_assert(kvm_base_hotkey_registry_register(&registry, &binding) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(registry.count == 1u);
    kvm_base_hotkey_matcher_initialize(&matcher, &registry);
    for (lib_u32 i = 0; i < 2; ++i) {
        event.data.key.pressed = LIB_TRUE;
        event.data.key.modifiers = LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT;
        lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
        lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
        lib_test_assert(capture.count == i);
        event.data.key.pressed = LIB_FALSE;
        event.data.key.modifiers = 0;
        lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
        lib_test_assert(capture.count == i + 1 && capture.events[i].type == KVM_TYPES_EVENT_HOTKEY);
    }
    kvm_base_hotkey_matcher_discard(&matcher);
}

static void kvm_base_test_check_chords(void)
{
    const lib_u8 chord = LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT;
    const kvm_base_hotkey_registry registry = {
        .entries = { { 'F', chord, KVM_TYPES_TOGGLE_FULLSCREEN, LIB_TRUE },
            { 'W', chord, "fixture-action", LIB_FALSE } }, .count = 2u
    };
    kvm_base_hotkey_matcher matcher;
    kvm_base_test_capture capture = { 0 };
    kvm_types_input_event key = { .type = KVM_TYPES_EVENT_KEY,
        .data.key = { .key = LIB_KEY_ENTER, .scan_code = 0x1c, .pressed = LIB_TRUE,
            .modifiers = LIB_KEY_MODIFIER_ALT } };
    kvm_base_hotkey_matcher_initialize(&matcher, &registry);
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &key, kvm_base_test_capture_event, &capture, LIB_TRUE));
    lib_test_assert(capture.count == 1u && capture.events[0].type == KVM_TYPES_EVENT_KEY &&
        capture.events[0].data.key.key == LIB_KEY_ENTER);
    key.data.key = (lib_key_event){ .key = 'F', .scan_code = 0x21, .modifiers = chord, .pressed = LIB_TRUE };
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &key, kvm_base_test_capture_event, &capture, LIB_TRUE));
    lib_test_assert(capture.count == 1u);
    key.data.key.pressed = LIB_FALSE;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &key, kvm_base_test_capture_event, &capture, LIB_TRUE));
    lib_test_assert(capture.count == 2u && capture.events[1].type == KVM_TYPES_EVENT_HOTKEY &&
        lib_text_compare((const char *)capture.events[1].data.hotkey.identifier, KVM_TYPES_TOGGLE_FULLSCREEN) == 0);
    key.data.key = (lib_key_event){ .key = 'W', .modifiers = chord, .pressed = LIB_TRUE };
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &key, kvm_base_test_capture_event, &capture, LIB_TRUE));
    lib_test_assert(capture.count == 3u && capture.events[2].type == KVM_TYPES_EVENT_HOTKEY &&
        lib_text_compare((const char *)capture.events[2].data.hotkey.identifier, "fixture-action") == 0);
    kvm_base_hotkey_matcher_discard(&matcher);
}

static void kvm_base_test_check_record_prefix(const kvm_base_hotkey_registry *registry)
{
    kvm_base_hotkey_matcher matcher;
    kvm_base_test_capture capture = { 0 };
    kvm_types_input_event event = { .type = KVM_TYPES_EVENT_KEY };
    const lib_u8 ctrl = LIB_KEY_MODIFIER_CONTROL;
    const lib_u8 chord = ctrl | LIB_KEY_MODIFIER_ALT;
    const lib_key_event keys[] = {
        { .key=LIB_KEY_CONTROL, .scan_code=0x1d, .modifiers=ctrl, .pressed=LIB_TRUE },
        { .key=LIB_KEY_ALT, .scan_code=0x38, .modifiers=chord, .pressed=LIB_TRUE },
        { .key=LIB_KEY_CONTROL, .scan_code=0x1d, .modifiers=chord, .pressed=LIB_TRUE },
        { .key='X', .scan_code=0x2d, .modifiers=chord, .pressed=LIB_FALSE }, /* Unmatched break flushes all three. */
        { .key=LIB_KEY_ALT, .scan_code=0x38, .modifiers=ctrl, .pressed=LIB_FALSE },
        { .key=LIB_KEY_CONTROL, .scan_code=0x1d, .modifiers=0, .pressed=LIB_FALSE }
    };
    kvm_base_hotkey_matcher_initialize(&matcher, registry);
    for (lib_u16 i = 0; i < 6; ++i) {
        event.data.key = keys[i];
        event.data.key.repeat_count = i + 1u;
        lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
        lib_test_assert(capture.count == (i < 3 ? 0u : i + 1u));
    }
    for (lib_u16 i = 0; i < 6; ++i) {
        lib_test_assert(capture.events[i].type == KVM_TYPES_EVENT_KEY);
        lib_test_assert(capture.events[i].data.key.repeat_count == i + 1u);
    }
    lib_test_assert(matcher.held_count == 0u);

    /* A release binding absorbs every trigger repeat, even after lock changes. */
    matcher.registry.entries[0].on_release = LIB_TRUE;
    for (lib_u16 i = 0; i < 3; ++i) {
        event.data.key = keys[i];
        lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    }
    event.data.key = (lib_key_event){ .key='P', .scan_code=0x19, .modifiers=chord, .pressed=LIB_TRUE };
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    event.data.key.control_state = LIB_KEY_STATE_NUM_LOCK;
    event.data.key.repeat_count = 4;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    lib_test_assert(capture.count == 6 && matcher.held_count == 3u);
    event.data.key.pressed = LIB_FALSE;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    lib_test_assert(capture.count == 7 && capture.events[6].type == KVM_TYPES_EVENT_HOTKEY);
    kvm_base_hotkey_matcher_discard(&matcher);

    /* Immediate bindings retain their per-make count for a single repeated record. */
    kvm_base_hotkey_matcher_initialize(&matcher, registry);
    event.data.key.pressed = LIB_TRUE;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    lib_test_assert(capture.count == 11 && matcher.held_count == 1u);
    for (lib_u32 i = 7; i < capture.count; ++i)
        lib_test_assert(capture.events[i].type == KVM_TYPES_EVENT_HOTKEY);
    kvm_base_hotkey_matcher_discard(&matcher);

    /* A non-replayable prefix keeps only the make, even after thaw. */
    capture.count = 0u;
    event.data.key = keys[0];
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_FALSE));
    for (lib_u32 i = 0u; i < 100u; ++i)
        lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    lib_test_assert(matcher.held_count == 1u);
    event.data.key = keys[5];
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    lib_test_assert(capture.count == 1u && !capture.events[0].data.key.pressed);
    kvm_base_hotkey_matcher_discard(&matcher);
}

int main(void)
{
    kvm_base_hotkey_registry registry;
    kvm_base_hotkey_matcher matcher;
    kvm_base_test_capture capture = { 0 };
    kvm_types_input_event event = { 0 };

    kvm_base_hotkey_registry_initialize(&registry);
    lib_test_assert(kvm_base_hotkey_registry_register(&registry,
        &(kvm_base_hotkey_registration){ 'P',
            LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, "pause-toggle", LIB_FALSE }) == LIB_STATUS_OK);
    kvm_base_hotkey_matcher_initialize(&matcher, &registry);
    event.type = KVM_TYPES_EVENT_KEY;
    event.data.key.key = LIB_KEY_CONTROL;
    event.data.key.scan_code = 0x1du;
    event.data.key.pressed = LIB_TRUE;
    event.data.key.modifiers = LIB_KEY_MODIFIER_CONTROL;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event,
        &capture, LIB_TRUE));
    event.data.key.key = LIB_KEY_ALT;
    event.data.key.flags = 0u;
    event.data.key.scan_code = 0x38u;
    event.data.key.modifiers = LIB_KEY_MODIFIER_CONTROL |
        LIB_KEY_MODIFIER_ALT;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event,
        &capture, LIB_TRUE));
    event.type = KVM_TYPES_EVENT_KEY;
    event.data.key.key = 'P';
    event.data.key.scan_code = 0x19u;
    event.data.key.pressed = LIB_TRUE;
    event.data.key.modifiers = LIB_KEY_MODIFIER_CONTROL |
        LIB_KEY_MODIFIER_ALT;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event,
        &capture, LIB_TRUE));
    lib_test_assert(capture.count == 1u && capture.events[0].type == KVM_TYPES_EVENT_HOTKEY);
    lib_test_assert(lib_text_compare((const char *)capture.events[0].data.hotkey.identifier,
        "pause-toggle") == 0);
    /* Auto-repeat, then a second press while Ctrl/Alt stay held. Neither
       operation may forget the outstanding modifier breaks. */
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    event.data.key.pressed = LIB_FALSE;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    event.data.key.pressed = LIB_TRUE;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    lib_test_assert(capture.count == 3u);
    lib_test_assert(capture.events[1].type == KVM_TYPES_EVENT_HOTKEY);
    lib_test_assert(capture.events[2].type == KVM_TYPES_EVENT_HOTKEY);
    event.data.key.pressed = LIB_FALSE;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event,
        &capture, LIB_TRUE));
    event.data.key.key = LIB_KEY_ALT;
    event.data.key.flags = 0u;
    event.data.key.scan_code = 0x38u;
    event.data.key.pressed = LIB_TRUE;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    lib_test_assert(matcher.held_count == 2u); /* Held modifier repeat is consumed. */
    event.data.key.pressed = LIB_FALSE;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event,
        &capture, LIB_TRUE));
    event.data.key.key = LIB_KEY_CONTROL;
    event.data.key.scan_code = 0x1du;
    event.data.key.modifiers = 0u;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event,
        &capture, LIB_TRUE));
    lib_test_assert(capture.count == 3u && matcher.held_count == 0u);
    /* Both physical Ctrl keys share a logical key, but a matched chord must
       suppress both breaks rather than leaking the second to the guest. */
    capture.count = 0u;
    kvm_base_hotkey_matcher_discard(&matcher);
    kvm_base_hotkey_matcher_initialize(&matcher, &registry);
    event.type = KVM_TYPES_EVENT_KEY;
    event.data.key.key = LIB_KEY_CONTROL;
    event.data.key.scan_code = 0x1du;
    event.data.key.pressed = LIB_TRUE;
    event.data.key.modifiers = LIB_KEY_MODIFIER_CONTROL;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    event.data.key.flags = LIB_KEY_FLAG_EXTENDED;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    event.data.key.key = LIB_KEY_ALT;
    event.data.key.flags = 0u;
    event.data.key.scan_code = 0x38u;
    event.data.key.modifiers = LIB_KEY_MODIFIER_CONTROL |
        LIB_KEY_MODIFIER_ALT;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    event.data.key.key = 'P';
    event.data.key.scan_code = 0x19u;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    lib_test_assert(capture.count == 1u && capture.events[0].type == KVM_TYPES_EVENT_HOTKEY);
    event.data.key.pressed = LIB_FALSE;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    event.data.key.key = LIB_KEY_ALT;
    event.data.key.flags = 0u;
    event.data.key.scan_code = 0x38u;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    event.data.key.key = LIB_KEY_CONTROL;
    event.data.key.scan_code = 0x1du;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    event.data.key.flags = LIB_KEY_FLAG_EXTENDED;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    lib_test_assert(capture.count == 1u);
    event.data.key.flags = 0u;
    /* An uncompleted registered prefix is never swallowed: the original
       modifier and the mismatching key replay in their source order. */
    capture.count = 0u;
    kvm_base_hotkey_matcher_discard(&matcher);
    kvm_base_hotkey_matcher_initialize(&matcher, &registry);
    event.type = KVM_TYPES_EVENT_KEY;
    event.data.key.key = LIB_KEY_CONTROL;
    event.data.key.pressed = LIB_TRUE;
    event.data.key.modifiers = LIB_KEY_MODIFIER_CONTROL;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    event.data.key.key = 'X';
    event.data.key.scan_code = 0x2du;
    event.data.key.modifiers = LIB_KEY_MODIFIER_CONTROL;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    lib_test_assert(capture.count == 2u);
    lib_test_assert(capture.events[0].data.key.key == LIB_KEY_CONTROL);
    lib_test_assert(capture.events[1].data.key.key == 'X');
    /* Once Ctrl was delivered with X, later Alt/P cannot consume that make. */
    event.data.key.key = LIB_KEY_ALT; event.data.key.scan_code = 0x38;
    event.data.key.modifiers = 3;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    event.data.key.key = 'P'; event.data.key.scan_code = 0x19;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    lib_test_assert(capture.count == 4 && capture.events[3].type == KVM_TYPES_EVENT_KEY);

    /* All repeated records of one pending key retire when a chord matches. */
    capture.count = 0;
    kvm_base_hotkey_matcher_discard(&matcher);
    kvm_base_hotkey_matcher_initialize(&matcher, &registry);
    event.data.key.key = LIB_KEY_CONTROL; event.data.key.scan_code = 0x1d;
    event.data.key.modifiers = 1;
    for (lib_u32 i = 0; i != 100; ++i)
        lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    lib_test_assert(matcher.held_count == 100 && capture.count == 0);
    event.data.key.key = LIB_KEY_ALT; event.data.key.scan_code = 0x38;
    event.data.key.modifiers = 3;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    event.data.key.key = 'P'; event.data.key.scan_code = 0x19;
    lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    lib_test_assert(capture.count == 1 && capture.events[0].type == KVM_TYPES_EVENT_HOTKEY);
    lib_test_assert(matcher.held_count == 3);
    /* Distinct held physical keys retain their own dispositions. */
    capture.count = 0u;
    kvm_base_hotkey_matcher_discard(&matcher);
    kvm_base_hotkey_matcher_initialize(&matcher, &registry);
    event.data.key.key = 'P';
    event.data.key.modifiers = LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT;
    for (lib_u32 i = 0; i < 64; ++i) {
        event.data.key.scan_code = (lib_u16)(i + 1);
        lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    }
    lib_test_assert(matcher.held_count == 64 && capture.count == 64);
    event.data.key.pressed = LIB_FALSE;
    for (lib_u32 i = 0; i < 64; ++i) {
        event.data.key.scan_code = (lib_u16)(i + 1);
        lib_test_assert(kvm_base_hotkey_matcher_submit(&matcher, &event, kvm_base_test_capture_event, &capture, LIB_TRUE));
    }
    lib_test_assert(matcher.held_count == 0 && capture.count == 64);
    kvm_base_hotkey_matcher_discard(&matcher);
    kvm_base_test_check_trigger_release();
    kvm_base_test_check_chords();
    kvm_base_test_check_record_prefix(&registry);
    return 0;
}
