#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/atomic_interface.h"
#include "lib/types/test_interface.h"
#include "kvm/base/worker_interface.h"
#include "kvm/base/component.c"


typedef struct kvm_base_test_component_probe {
    lib_u32 input_count;
    lib_u32 failure_count;
    lib_u64 last_identity;
    lib_status last_failure;
    kvm_types_event_type last_type;
    lib_u32 last_scalar;
    char last_hotkey[KVM_TYPES_HOTKEY_IDENTIFIER_CAPACITY];
    lib_bool accept_input;
} kvm_base_test_component_probe;

static lib_bool kvm_base_test_component_probe_input(void *opaque, const kvm_types_input_event *event)
{
    kvm_base_test_component_probe *probe = (kvm_base_test_component_probe *)opaque;
    if (probe == LIB_NULL || event == LIB_NULL || !probe->accept_input) return LIB_FALSE;
    lib_test_assert(event->origin.source == KVM_TYPES_INPUT_WINDOW);
    ++probe->input_count;
    probe->last_identity = event->origin.identity;
    probe->last_type = event->type;
    if (event->type == KVM_TYPES_EVENT_KEY) probe->last_scalar = event->data.key.scalar;
    if (event->type == KVM_TYPES_EVENT_HOTKEY)
        lib_memory_copy(probe->last_hotkey, event->data.hotkey.identifier,
            sizeof(probe->last_hotkey));
    return LIB_TRUE;
}

/* Leaf policy belongs after kvm-base attribution and matching. This test probe
 * models frozen Window delivery: regular matcher output succeeds but does not
 * enter the application sink; registered hotkeys still do. */
static lib_bool kvm_base_test_component_probe_hotkeys_only(void *opaque, const kvm_types_input_event *event)
{
    return event != LIB_NULL && event->type != KVM_TYPES_EVENT_HOTKEY ? LIB_TRUE :
        kvm_base_test_component_probe_input(opaque, event);
}

static void kvm_base_test_component_probe_failure(void *opaque, lib_u64 source_identity,
    lib_status status)
{
    kvm_base_test_component_probe *probe = (kvm_base_test_component_probe *)opaque;
    lib_test_assert(probe != LIB_NULL);
    ++probe->failure_count;
    probe->last_identity = source_identity;
    probe->last_failure = status;
}

static lib_status kvm_base_test_component_probe_stop(kvm_base_component *component)
{ (void)component; return LIB_STATUS_OK; }

static void kvm_base_test_component_probe_dispose(kvm_base_component *component)
{ kvm_base_component_mailboxes_destroy(&component->mailboxes); }

int main(void)
{
    kvm_base_test_component_probe probe = { 0 };
    static kvm_base_component first;
    static kvm_base_component second;
    static kvm_base_component third;
    kvm_base_component_options options;
    kvm_types_input_event event;
    kvm_base_component_control control = { 0xabcdef01u,
        { 0 } };
    kvm_base_component_control taken;
    lib_atomic_u64 identity_next;
    kvm_base_hotkey_registry hotkeys;
    lib_u64 identity;
    lib_u32 index;

    probe.accept_input = LIB_TRUE;
    kvm_base_hotkey_registry_initialize(&hotkeys);
    lib_test_assert(kvm_base_hotkey_registry_register(&hotkeys,
        &(kvm_base_hotkey_registration){ 'P',
            LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, "pause-toggle", LIB_FALSE }) == LIB_STATUS_OK);
    /* Verify callback-first layout for positional consumers. */
    kvm_base_component_delivery callbacks = { kvm_base_test_component_probe_input, &probe,
        kvm_base_test_component_probe_failure, &probe };
    options.hotkeys = hotkeys;
    lib_test_assert(kvm_base_component_initialize(&first, &options, &callbacks,
        KVM_TYPES_INPUT_WINDOW, kvm_base_test_component_probe_stop,
        kvm_base_test_component_probe_dispose) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&first.mailboxes,
        LIB_NULL, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_initialize(&second, &options, &callbacks,
        KVM_TYPES_INPUT_WINDOW, kvm_base_test_component_probe_stop,
        kvm_base_test_component_probe_dispose) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&second.mailboxes,
        LIB_NULL, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_initialize(&third, &options, &callbacks,
        KVM_TYPES_INPUT_WINDOW, kvm_base_test_component_probe_stop,
        kvm_base_test_component_probe_dispose) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&third.mailboxes,
        LIB_NULL, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(first.origin.identity != 0u);
    lib_test_assert(second.origin.identity != 0u);
    lib_test_assert(first.origin.identity != second.origin.identity);

    /* Notification binds one exchange; consumption transfers its actual pointer. */
    kvm_base_frame_exchange *frames;
    lib_test_assert(kvm_base_frame_exchange_create(1u, LIB_NULL, &frames) == LIB_STATUS_OK);
    lib_u8 *frame = kvm_base_frame_exchange_writer(frames);
    *frame = 0x5au;
    kvm_base_frame_exchange_publish(frames);
    lib_test_assert(kvm_base_component_publish_frame(LIB_NULL, frames) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_base_component_publish_frame(&first, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_base_component_publish_frame(&first, frames) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(first.mailboxes.wake, 0u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(kvm_base_component_mailboxes_take_frame(&first.mailboxes, LIB_NULL) == frame);
    lib_test_assert(*frame == 0x5au);
    kvm_base_component_mailboxes_finish_frame(&first.mailboxes, LIB_TRUE);

    /* The transport cannot restrict consumer opcodes or interpret payloads.
       Copy every byte (including embedded zeroes) before the caller mutates it. */
    control.kind = LIB_UINT32_MAX;
    for (index = 0u; index < sizeof(control.payload); ++index)
        control.payload[index] = (lib_u8)index;
    lib_test_assert(kvm_base_component_enqueue_control(&second, &control) == LIB_STATUS_OK);
    lib_memory_set(control.payload, 0xff, sizeof(control.payload));
    lib_test_assert(kvm_base_component_mailboxes_take_control(&second.mailboxes, &taken) == KVM_BASE_CONTROL_READY);
    lib_test_assert(taken.kind == LIB_UINT32_MAX);
    for (index = 0u; index < sizeof(taken.payload); ++index)
        lib_test_assert(taken.payload[index] == (lib_u8)index);
    control = (kvm_base_component_control){ 0xabcdef01u, { 0 } };

    /* Source identity is a single non-repeating epoch: issuing the final
       representable value permanently exhausts it instead of wrapping. */
    identity_next = LIB_UINT64_MAX - 1u;
    lib_test_assert(kvm_base_component_allocate_source_identity(&identity_next, &identity) ==
        LIB_STATUS_OK && identity == LIB_UINT64_MAX - 1u);
    lib_test_assert(kvm_base_component_allocate_source_identity(&identity_next, &identity) ==
        LIB_STATUS_OK && identity == LIB_UINT64_MAX);
    lib_test_assert(kvm_base_component_allocate_source_identity(&identity_next, &identity) ==
        LIB_STATUS_LIMIT_EXCEEDED);
    lib_test_assert(lib_atomic_u64_load_explicit(&identity_next,
        LIB_MEMORY_ORDER_RELAXED) == 0u);

    event = (kvm_types_input_event){ .origin = { second.origin.identity, KVM_TYPES_INPUT_CONSOLE },
        .type = KVM_TYPES_EVENT_KEY, .data.key.scalar = 'X' };
    lib_test_assert(kvm_base_component_emit(&first, &event));
    lib_test_assert(probe.last_identity == first.origin.identity &&
        probe.last_type == KVM_TYPES_EVENT_KEY && probe.last_scalar == 'X');
    lib_test_assert(event.origin.identity == second.origin.identity && event.origin.source == KVM_TYPES_INPUT_CONSOLE);
    probe.input_count = 0u;

    event = (kvm_types_input_event){ .type = KVM_TYPES_EVENT_KEY };
    event.data.key.key = 'A';
    event.data.key.pressed = LIB_TRUE;
    lib_test_assert(kvm_base_component_emit(&first, &event));
    lib_test_assert(probe.input_count == 1u);
    lib_test_assert(probe.last_identity == first.origin.identity);
    probe.accept_input = LIB_FALSE;
    lib_test_assert(!kvm_base_component_emit(&first, &event));
    lib_test_assert(probe.failure_count == 1u);
    lib_test_assert(!kvm_base_component_emit(&first, &event));
    kvm_base_component_retire(&first, LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_publish_frame(&first, frames) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(probe.failure_count == 1u);
    lib_test_assert(probe.last_failure == LIB_STATUS_IO_ERROR);
    kvm_base_component_mailboxes_destroy(&first.mailboxes);
    lib_test_assert(kvm_base_component_initialize(&first, &options, &callbacks,
        KVM_TYPES_INPUT_WINDOW, kvm_base_test_component_probe_stop,
        kvm_base_test_component_probe_dispose) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&first.mailboxes,
        LIB_NULL, LIB_NULL) == LIB_STATUS_OK);

    /* A frozen Window's delivery policy must not bypass matching. It silently
       consumes ordinary/mismatched records after kvm-base has attributed them,
       while forwarding only the copied matched identifier to the app sink. */
    probe.accept_input = LIB_TRUE;
    probe.input_count = 0u;
    kvm_base_hotkey_matcher_initialize(&first.hotkey_matcher, &hotkeys);
    event.data.key.key = LIB_KEY_CONTROL;
    event.data.key.scan_code = 0x1du;
    event.data.key.pressed = LIB_TRUE;
    event.data.key.modifiers = LIB_KEY_MODIFIER_CONTROL;
    lib_test_assert(kvm_base_component_emit_to(&first, &event, kvm_base_test_component_probe_hotkeys_only,
        &probe, LIB_TRUE));
    lib_test_assert(first.hotkey_matcher.held_count == 1u &&
        first.hotkey_matcher.held[0].make.data.key.key == LIB_KEY_CONTROL &&
        first.hotkey_matcher.held[0].make.data.key.scan_code == 0x1du);
    event.data.key.key = LIB_KEY_ALT;
    event.data.key.scan_code = 0x38u;
    event.data.key.modifiers = LIB_KEY_MODIFIER_CONTROL |
        LIB_KEY_MODIFIER_ALT;
    lib_test_assert(kvm_base_component_emit_to(&first, &event, kvm_base_test_component_probe_hotkeys_only,
        &probe, LIB_TRUE));
    event.data.key.key = 'P';
    event.data.key.scan_code = 0x19u;
    lib_test_assert(kvm_base_component_emit_to(&first, &event, kvm_base_test_component_probe_hotkeys_only,
        &probe, LIB_TRUE));
    lib_test_assert(probe.input_count == 1u && probe.last_type == KVM_TYPES_EVENT_HOTKEY);
    lib_test_assert(lib_text_compare(probe.last_hotkey, "pause-toggle") == 0);
    lib_test_assert(probe.last_identity == first.origin.identity);
    event.data.key.key = 'X';
    event.data.key.scan_code = 0x2du;
    event.data.key.modifiers = 0u;
    lib_test_assert(kvm_base_component_emit_to(&first, &event, kvm_base_test_component_probe_hotkeys_only,
        &probe, LIB_TRUE));
    lib_test_assert(probe.input_count == 1u);

    for (index = 0u; index < KVM_BASE_COMPONENT_CONTROL_CAPACITY; ++index)
        lib_test_assert(kvm_base_component_enqueue_control(&second, &control) ==
            LIB_STATUS_OK);
    /* A full ordinary FIFO rejects the next request and retains every
       original record. Rejection is returned; the component remains healthy. */
    lib_test_assert(kvm_base_component_enqueue_control(&second, &control) ==
        LIB_STATUS_LIMIT_EXCEEDED);
    lib_test_assert(probe.failure_count == 1u);
    /* Closing a full FIFO preserves all accepted controls without consuming a slot. */
    lib_test_assert(kvm_base_component_request_stop(&second) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_request_stop(&second) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_enqueue_control(&second, &control) == LIB_STATUS_INVALID_STATE);
    for (index = 0u; index < KVM_BASE_COMPONENT_CONTROL_CAPACITY; ++index) {
        lib_test_assert(kvm_base_component_mailboxes_take_control(&second.mailboxes, &taken) == KVM_BASE_CONTROL_READY);
        lib_test_assert(taken.kind == 0xabcdef01u);
    }
    lib_test_assert(kvm_base_component_mailboxes_take_control(&second.mailboxes, &taken) ==
        KVM_BASE_CONTROL_CLOSED);

    /* The last ordinary slot accepts exactly one record; rejection is inert. */
    for (index = 0u; index + 1u < KVM_BASE_COMPONENT_CONTROL_CAPACITY; ++index)
        lib_test_assert(kvm_base_component_enqueue_control(&third, &control) ==
            LIB_STATUS_OK);
    control.payload[0] = LIB_TRUE;
    lib_test_assert(kvm_base_component_enqueue_control(&third, &control) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_enqueue_control(&third, &control) ==
        LIB_STATUS_LIMIT_EXCEEDED);
    lib_test_assert(probe.failure_count == 1u);
    for (index = 0u; index + 1u < KVM_BASE_COMPONENT_CONTROL_CAPACITY; ++index) {
        lib_test_assert(kvm_base_component_mailboxes_take_control(&third.mailboxes, &taken) == KVM_BASE_CONTROL_READY);
        lib_test_assert(taken.kind == 0xabcdef01u);
        lib_test_assert(taken.payload[0] == LIB_FALSE);
    }
    lib_test_assert(kvm_base_component_mailboxes_take_control(&third.mailboxes, &taken) == KVM_BASE_CONTROL_READY);
    lib_test_assert(taken.payload[0] == LIB_TRUE);
    lib_test_assert(kvm_base_component_mailboxes_take_control(&third.mailboxes, &taken) == KVM_BASE_CONTROL_EMPTY);

    lib_test_assert(kvm_base_component_destroy(&first) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_destroy(&second) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_destroy(&third) == LIB_STATUS_OK);
    kvm_base_frame_exchange_destroy(frames);
    return 0;
}
