#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "lib/kvm-base/hotkey_interface.h"


typedef struct kvm_capture {
    kvm_input_event events[128];
    lib_u32 count;
} kvm_capture;

static lib_bool kvm_capture_event(void *opaque, const kvm_input_event *event)
{
    kvm_capture *capture = (kvm_capture *)opaque;
    if (capture == LIB_NULL || event == LIB_NULL || capture->count == 128u) return LIB_FALSE;
    capture->events[capture->count++] = *event;
    return LIB_TRUE;
}

static void check_trigger_release(void)
{
    kvm_capture capture = { 0 };
    kvm_hotkey_matcher matcher;
    kvm_input_event event = { .type = KVM_EVENT_KEY,
        .data.key = { .key = 'P', .scan_code = 0x19 } };
    kvm_hotkey_registry registry = { 0 };
    kvm_hotkey_registration binding = { 'P',
        BASE_KEY_MODIFIER_CONTROL | BASE_KEY_MODIFIER_ALT, "pause-toggle", LIB_TRUE };
    lib_test_assert(kvm_hotkey_registry_register(&registry, &binding) == LIB_STATUS_OK);
    binding.on_release = LIB_FALSE;
    lib_test_assert(kvm_hotkey_registry_register(&registry, &binding) == LIB_STATUS_INVALID_STATE);
    lib_memory_set(binding.identifier, 'X', sizeof(binding.identifier));
    lib_test_assert(kvm_hotkey_registry_register(&registry, &binding) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(registry.count == 1u);
    kvm_hotkey_matcher_initialize(&matcher, &registry);
    for (lib_u32 i = 0; i < 2; ++i) {
        event.data.key.pressed = LIB_TRUE;
        event.data.key.modifiers = BASE_KEY_MODIFIER_CONTROL | BASE_KEY_MODIFIER_ALT;
        lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
        lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
        lib_test_assert(capture.count == i);
        event.data.key.pressed = LIB_FALSE;
        event.data.key.modifiers = 0;
        lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
        lib_test_assert(capture.count == i + 1 && capture.events[i].type == KVM_EVENT_HOTKEY);
    }
    kvm_hotkey_matcher_discard(&matcher);
}

int main(void)
{
    kvm_hotkey_registry registry;
    kvm_hotkey_matcher matcher;
    kvm_capture capture = { 0 };
    kvm_input_event event = { 0 };

    kvm_hotkey_registry_initialize(&registry);
    lib_test_assert(kvm_hotkey_registry_register(&registry,
        &(kvm_hotkey_registration){ 'P',
            BASE_KEY_MODIFIER_CONTROL | BASE_KEY_MODIFIER_ALT, "pause-toggle", LIB_FALSE }) == LIB_STATUS_OK);
    kvm_hotkey_matcher_initialize(&matcher, &registry);
    event.type = KVM_EVENT_KEY;
    event.data.key.key = BASE_KEY_CONTROL;
    event.data.key.scan_code = 0x1du;
    event.data.key.pressed = LIB_TRUE;
    event.data.key.modifiers = BASE_KEY_MODIFIER_CONTROL;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event,
        &capture, LIB_TRUE));
    event.data.key.key = BASE_KEY_ALT;
    event.data.key.flags = 0u;
    event.data.key.scan_code = 0x38u;
    event.data.key.modifiers = BASE_KEY_MODIFIER_CONTROL |
        BASE_KEY_MODIFIER_ALT;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event,
        &capture, LIB_TRUE));
    event.type = KVM_EVENT_KEY;
    event.data.key.key = 'P';
    event.data.key.scan_code = 0x19u;
    event.data.key.pressed = LIB_TRUE;
    event.data.key.modifiers = BASE_KEY_MODIFIER_CONTROL |
        BASE_KEY_MODIFIER_ALT;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event,
        &capture, LIB_TRUE));
    lib_test_assert(capture.count == 1u && capture.events[0].type == KVM_EVENT_HOTKEY);
    lib_test_assert(lib_text_compare((const char *)capture.events[0].data.hotkey.identifier,
        "pause-toggle") == 0);
    /* Auto-repeat, then a second press while Ctrl/Alt stay held. Neither
       operation may forget the outstanding modifier breaks. */
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
    event.data.key.pressed = LIB_FALSE;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
    event.data.key.pressed = LIB_TRUE;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
    lib_test_assert(capture.count == 3u);
    lib_test_assert(capture.events[1].type == KVM_EVENT_HOTKEY);
    lib_test_assert(capture.events[2].type == KVM_EVENT_HOTKEY);
    event.data.key.pressed = LIB_FALSE;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event,
        &capture, LIB_TRUE));
    event.data.key.key = BASE_KEY_ALT;
    event.data.key.flags = 0u;
    event.data.key.scan_code = 0x38u;
    event.data.key.pressed = LIB_TRUE;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
    lib_test_assert(matcher.held_count == 2u); /* Held modifier repeat is consumed. */
    event.data.key.pressed = LIB_FALSE;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event,
        &capture, LIB_TRUE));
    event.data.key.key = BASE_KEY_CONTROL;
    event.data.key.scan_code = 0x1du;
    event.data.key.modifiers = 0u;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event,
        &capture, LIB_TRUE));
    lib_test_assert(capture.count == 3u && matcher.held_count == 0u);
    /* Both physical Ctrl keys use LIB_WIN32_KEY_CONTROL, but a matched chord must
       suppress both breaks rather than leaking the second to the guest. */
    capture.count = 0u;
    kvm_hotkey_matcher_discard(&matcher);
    kvm_hotkey_matcher_initialize(&matcher, &registry);
    event.type = KVM_EVENT_KEY;
    event.data.key.key = BASE_KEY_CONTROL;
    event.data.key.scan_code = 0x1du;
    event.data.key.pressed = LIB_TRUE;
    event.data.key.modifiers = BASE_KEY_MODIFIER_CONTROL;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
    event.data.key.flags = BASE_KEY_FLAG_EXTENDED;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
    event.data.key.key = BASE_KEY_ALT;
    event.data.key.flags = 0u;
    event.data.key.scan_code = 0x38u;
    event.data.key.modifiers = BASE_KEY_MODIFIER_CONTROL |
        BASE_KEY_MODIFIER_ALT;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
    event.data.key.key = 'P';
    event.data.key.scan_code = 0x19u;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
    lib_test_assert(capture.count == 1u && capture.events[0].type == KVM_EVENT_HOTKEY);
    event.data.key.pressed = LIB_FALSE;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
    event.data.key.key = BASE_KEY_ALT;
    event.data.key.flags = 0u;
    event.data.key.scan_code = 0x38u;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
    event.data.key.key = BASE_KEY_CONTROL;
    event.data.key.scan_code = 0x1du;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
    event.data.key.flags = BASE_KEY_FLAG_EXTENDED;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
    lib_test_assert(capture.count == 1u);
    event.data.key.flags = 0u;
    /* An uncompleted registered prefix is never swallowed: the original
       modifier and the mismatching key replay in their source order. */
    capture.count = 0u;
    kvm_hotkey_matcher_discard(&matcher);
    kvm_hotkey_matcher_initialize(&matcher, &registry);
    event.type = KVM_EVENT_KEY;
    event.data.key.key = BASE_KEY_CONTROL;
    event.data.key.pressed = LIB_TRUE;
    event.data.key.modifiers = BASE_KEY_MODIFIER_CONTROL;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
    event.data.key.key = 'X';
    event.data.key.scan_code = 0x2du;
    event.data.key.modifiers = BASE_KEY_MODIFIER_CONTROL;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
    lib_test_assert(capture.count == 2u);
    lib_test_assert(capture.events[0].data.key.key == BASE_KEY_CONTROL);
    lib_test_assert(capture.events[1].data.key.key == 'X');
    /* Once Ctrl was delivered with X, later Alt/P cannot consume that make. */
    event.data.key.key = BASE_KEY_ALT; event.data.key.scan_code = 0x38;
    event.data.key.modifiers = 3;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
    event.data.key.key = 'P'; event.data.key.scan_code = 0x19;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
    lib_test_assert(capture.count == 4 && capture.events[3].type == KVM_EVENT_KEY);

    /* Repeated pending make consumes no new physical-key slot. */
    capture.count = 0;
    kvm_hotkey_matcher_discard(&matcher);
    kvm_hotkey_matcher_initialize(&matcher, &registry);
    event.data.key.key = BASE_KEY_CONTROL; event.data.key.scan_code = 0x1d;
    event.data.key.modifiers = 1;
    for (lib_u32 i = 0; i != 100; ++i)
        lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
    lib_test_assert(matcher.held_count == 1 && capture.count == 0);
    event.data.key.key = BASE_KEY_ALT; event.data.key.scan_code = 0x38;
    event.data.key.modifiers = 3;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
    event.data.key.key = 'P'; event.data.key.scan_code = 0x19;
    lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
    lib_test_assert(capture.count == 1 && capture.events[0].type == KVM_EVENT_HOTKEY);
    /* Many distinct held physical keys grow the single ledger; repeats do not. */
    capture.count = 0u;
    kvm_hotkey_matcher_discard(&matcher);
    kvm_hotkey_matcher_initialize(&matcher, &registry);
    event.data.key.key = 'P';
    event.data.key.modifiers = BASE_KEY_MODIFIER_CONTROL | BASE_KEY_MODIFIER_ALT;
    for (lib_u32 i = 0; i < 64; ++i) {
        event.data.key.scan_code = (lib_u16)(i + 1);
        lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
    }
    lib_test_assert(matcher.held_count == 64 && capture.count == 64);
    event.data.key.pressed = LIB_FALSE;
    for (lib_u32 i = 0; i < 64; ++i) {
        event.data.key.scan_code = (lib_u16)(i + 1);
        lib_test_assert(kvm_hotkey_matcher_submit(&matcher, &event, kvm_capture_event, &capture, LIB_TRUE));
    }
    lib_test_assert(matcher.held_count == 0 && capture.count == 64);
    kvm_hotkey_matcher_discard(&matcher);
    check_trigger_release();
    return 0;
}
