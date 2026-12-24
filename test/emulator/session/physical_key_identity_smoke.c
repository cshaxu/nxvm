#include "lib/types/test_interface.h"
#include "emulator/session/event_queue.h"

typedef struct emulator_session_test_capture {
    kvm_types_input_origin expected;
    lib_u32 makes, breaks, extended_breaks;
} emulator_session_test_capture;

static lib_bool emulator_session_test_receive(void *context, const kvm_types_input_event *event)
{
    emulator_session_test_capture *c = context;
    lib_test_assert(event->type == KVM_TYPES_EVENT_KEY);
    lib_test_assert(event->origin.identity == c->expected.identity && event->origin.source == c->expected.source);
    if (event->data.key.pressed) ++c->makes;
    else {
        ++c->breaks;
        if (event->data.key.flags & LIB_KEY_FLAG_EXTENDED) ++c->extended_breaks;
    }
    return LIB_TRUE;
}

static void emulator_session_test_dispatch(emulator_session_queue *q, kvm_types_input_event *event, emulator_session_test_capture *c)
{
    c->expected = event->origin;
    lib_test_assert(emulator_session_dispatch_input(q, event, EMULATOR_SESSION_MACHINE_RUNNING,
        emulator_session_test_receive, c));
}

static void emulator_session_test_check(lib_key key, lib_u16 scan, lib_i32 release_first, lib_i32 extended_first)
{
    emulator_session_queue storage = { 0 }, *q = &storage;
    kvm_types_input_event event = { 0 };
    emulator_session_test_capture c = { 0 };
    lib_test_assert(emulator_session_queue_initialize(q));
    event.type = KVM_TYPES_EVENT_KEY;
    event.origin = (kvm_types_input_origin){ 1, KVM_TYPES_INPUT_WINDOW };
    event.data.key.key = key;
    event.data.key.scan_code = scan;
    event.data.key.pressed = LIB_TRUE;
    emulator_session_test_dispatch(q, &event, &c);
    emulator_session_test_dispatch(q, &event, &c); /* Repeat never adds a second held-key entry. */
    event.data.key.flags = LIB_KEY_FLAG_EXTENDED;
    emulator_session_test_dispatch(q, &event, &c);
    if (release_first) {
        event.data.key.pressed = LIB_FALSE;
        event.data.key.flags = extended_first ? LIB_KEY_FLAG_EXTENDED : 0;
        emulator_session_test_dispatch(q, &event, &c);
    }
    event.type = KVM_TYPES_EVENT_SOURCE_RETIRED;
    event.origin = (kvm_types_input_origin){ 2, KVM_TYPES_INPUT_CONSOLE };
    emulator_session_test_dispatch(q, &event, &c); /* Another source cannot release either key. */
    lib_test_assert(c.breaks == (lib_u32)release_first);
    event.origin = (kvm_types_input_origin){ 1, KVM_TYPES_INPUT_WINDOW };
    emulator_session_test_dispatch(q, &event, &c);
    lib_test_assert(c.makes == 3 && c.breaks == 2 && c.extended_breaks == 1);
    emulator_session_test_dispatch(q, &event, &c);
    lib_test_assert(c.breaks == 2); /* Retirement is idempotent. */
    emulator_session_queue_dispose(q);
}

static void emulator_session_test_check_sources(emulator_session_machine_state retirement_state)
{
    emulator_session_queue storage = { 0 }, *q = &storage;
    kvm_types_input_event event = { 0 };
    emulator_session_test_capture c = { 0 };
    lib_test_assert(emulator_session_queue_initialize(q));
    event.type = KVM_TYPES_EVENT_KEY;
    event.data.key.key = LIB_KEY_CONTROL;
    event.data.key.scan_code = 0x1d;
    event.data.key.pressed = LIB_TRUE;
    event.origin = (kvm_types_input_origin){ 1, KVM_TYPES_INPUT_WINDOW };
    emulator_session_test_dispatch(q, &event, &c);
    event.origin = (kvm_types_input_origin){ 2, KVM_TYPES_INPUT_CONSOLE };
    emulator_session_test_dispatch(q, &event, &c);
    emulator_session_test_dispatch(q, &event, &c);
    event.type = KVM_TYPES_EVENT_SOURCE_RETIRED;
    event.origin = (kvm_types_input_origin){ 1, KVM_TYPES_INPUT_WINDOW };
    c.expected = event.origin;
    lib_test_assert(emulator_session_dispatch_input(q, &event, retirement_state, emulator_session_test_receive, &c));
    lib_test_assert(c.breaks == (retirement_state == EMULATOR_SESSION_MACHINE_RUNNING ? 1u : 0u));
    lib_u32 before = c.breaks;
    emulator_session_test_dispatch(q, &event, &c); /* Retired while paused must not leave a delayed break. */
    lib_test_assert(c.breaks == before);
    event.origin = (kvm_types_input_origin){ 2, KVM_TYPES_INPUT_CONSOLE };
    emulator_session_test_dispatch(q, &event, &c);
    lib_test_assert(c.makes == 3 && c.breaks == before + 1u);
    emulator_session_queue_dispose(q);
}

static void emulator_session_test_check_input_reset(void)
{
    emulator_session_queue q = { 0 };
    kvm_types_input_event event = { .type = KVM_TYPES_EVENT_KEY };
    emulator_session_test_capture c = { 0 };

    lib_test_assert(emulator_session_queue_initialize(&q));
    event.data.key.key = LIB_KEY_ALT;
    event.data.key.scan_code = 0x38u;
    event.data.key.pressed = LIB_TRUE;
    event.origin = (kvm_types_input_origin){ 1, KVM_TYPES_INPUT_WINDOW };
    emulator_session_test_dispatch(&q, &event, &c);
    event.origin = (kvm_types_input_origin){ 2, KVM_TYPES_INPUT_CONSOLE };
    emulator_session_test_dispatch(&q, &event, &c);
    event.type = KVM_TYPES_EVENT_INPUT_RESET;
    emulator_session_test_dispatch(&q, &event, &c);
    lib_test_assert(c.breaks == 1u && q.pressed_count == 1u);
    event.origin = (kvm_types_input_origin){ 1, KVM_TYPES_INPUT_WINDOW };
    emulator_session_test_dispatch(&q, &event, &c);
    lib_test_assert(c.breaks == 2u && q.pressed_count == 0u);
    emulator_session_test_dispatch(&q, &event, &c);
    lib_test_assert(c.breaks == 2u); /* Reset is idempotent. */

    event.type = KVM_TYPES_EVENT_KEY;
    event.data.key.pressed = LIB_TRUE;
    emulator_session_test_dispatch(&q, &event, &c);
    lib_test_assert(c.makes == 3u && q.pressed_count == 1u);
    event.type = KVM_TYPES_EVENT_INPUT_RESET;
    lib_test_assert(emulator_session_dispatch_input(&q, &event,
        EMULATOR_SESSION_MACHINE_PAUSED, emulator_session_test_receive, &c));
    lib_test_assert(c.breaks == 2u && q.pressed_count == 0u);
    emulator_session_queue_dispose(&q);
}

static lib_bool emulator_session_test_receive_text(void *context, const kvm_types_input_event *event)
{
    lib_u32 *calls = context;
    lib_test_assert(event->type == KVM_TYPES_EVENT_KEY && event->data.key.scalar == 0x4e2du);
    lib_test_assert(event->origin.identity == 17u && event->origin.source == KVM_TYPES_INPUT_WINDOW);
    return ++*calls == 1u;
}

static void emulator_session_test_check_text(void)
{
    emulator_session_queue q = { 0 };
    kvm_types_input_event event = { 0 };
    lib_u32 calls = 0u;
    event.type = KVM_TYPES_EVENT_KEY;
    event.origin = (kvm_types_input_origin){ 17, KVM_TYPES_INPUT_WINDOW };
    event.data.key.pressed = LIB_TRUE;
    event.data.key.scalar = 0x4e2du;
    lib_test_assert(emulator_session_dispatch_input(&q, &event, EMULATOR_SESSION_MACHINE_PAUSED, emulator_session_test_receive_text, &calls));
    lib_test_assert(emulator_session_dispatch_input(&q, &event, EMULATOR_SESSION_MACHINE_STOPPED, emulator_session_test_receive_text, &calls));
    lib_test_assert(calls == 0u);
    lib_test_assert(emulator_session_dispatch_input(&q, &event, EMULATOR_SESSION_MACHINE_RUNNING, emulator_session_test_receive_text, &calls));
    lib_test_assert(!emulator_session_dispatch_input(&q, &event, EMULATOR_SESSION_MACHINE_RUNNING, emulator_session_test_receive_text, &calls));
    lib_test_assert(calls == 2u && q.pressed_count == 0u);
}

static void emulator_session_test_check_capacity(void)
{
    emulator_session_queue q = { 0 };
    kvm_types_input_event event = { 0 };
    emulator_session_test_capture c = { 0 };
    const lib_u32 capacity = EMULATOR_SESSION_EVENT_PRESSED_CAPACITY;
    lib_test_assert(emulator_session_queue_initialize(&q));
    event.type = KVM_TYPES_EVENT_KEY;
    event.data.key.key = LIB_KEY_CONTROL;
    event.data.key.scan_code = 0x1d;
    event.data.key.pressed = LIB_TRUE;
    event.origin.source = KVM_TYPES_INPUT_WINDOW;
    /* Same physical key on distinct sources must occupy distinct entries. */
    for (lib_u32 i = 1u; i <= capacity; ++i) {
        event.origin.identity = i;
        emulator_session_test_dispatch(&q, &event, &c);
        lib_test_assert(q.pressed_count == i && c.makes == i);
    }
    event.origin = (kvm_types_input_origin){ 1, KVM_TYPES_INPUT_WINDOW };
    emulator_session_test_dispatch(&q, &event, &c); /* Repeat at capacity still succeeds. */
    lib_test_assert(q.pressed_count == capacity && c.makes == capacity + 1u);
    /* Neither a new physical key nor a new source may bypass the ledger. */
    for (lib_u32 i = 0u; i < 2u; ++i) {
        event.origin.identity = i == 0u ? 1u : capacity + 1u;
        event.data.key.flags = i == 0u ? LIB_KEY_FLAG_EXTENDED : 0u;
        lib_test_assert(!emulator_session_dispatch_input(&q, &event,
            EMULATOR_SESSION_MACHINE_RUNNING, emulator_session_test_receive, &c));
        lib_test_assert(q.pressed_count == capacity && c.makes == capacity + 1u);
    }
    event.type = KVM_TYPES_EVENT_SOURCE_RETIRED;
    emulator_session_test_dispatch(&q, &event, &c); /* Rejected source has nothing to release. */
    lib_test_assert(q.pressed_count == capacity && c.breaks == 0u);
    event.type = KVM_TYPES_EVENT_KEY;
    event.origin = (kvm_types_input_origin){ 1, KVM_TYPES_INPUT_WINDOW };
    event.data.key.pressed = LIB_FALSE;
    emulator_session_test_dispatch(&q, &event, &c);
    lib_test_assert(q.pressed_count == capacity - 1u && c.breaks == 1u);
    event.origin.identity = capacity + 1u;
    event.data.key.pressed = LIB_TRUE;
    emulator_session_test_dispatch(&q, &event, &c); /* Freed slot admits the formerly rejected key. */
    lib_test_assert(q.pressed_count == capacity && c.makes == capacity + 2u);
    event.type = KVM_TYPES_EVENT_SOURCE_RETIRED;
    for (lib_u32 i = 1u; i <= capacity + 1u; ++i) {
        event.origin.identity = i;
        emulator_session_test_dispatch(&q, &event, &c);
    }
    lib_test_assert(q.pressed_count == 0u && c.breaks == capacity + 1u);
    lib_test_assert(c.extended_breaks == 0u); /* Rejected extended key was never stored. */
    for (lib_u32 i = 1u; i <= capacity + 1u; ++i) {
        event.origin.identity = i;
        emulator_session_test_dispatch(&q, &event, &c);
    }
    lib_test_assert(c.breaks == capacity + 1u); /* No duplicate retirement releases. */
    emulator_session_queue_dispose(&q);
}

int main(void)
{
    lib_i32 release_first, extended_first;
    for (release_first = 0; release_first <= 1; ++release_first)
        for (extended_first = 0; extended_first <= 1; ++extended_first) {
            emulator_session_test_check(LIB_KEY_CONTROL, 0x1d, release_first, extended_first);
            emulator_session_test_check(LIB_KEY_ALT, 0x38, release_first, extended_first);
            emulator_session_test_check(LIB_KEY_CONTROL, 0, release_first, extended_first);
        }
    emulator_session_test_check_sources(EMULATOR_SESSION_MACHINE_RUNNING);
    emulator_session_test_check_sources(EMULATOR_SESSION_MACHINE_PAUSED);
    emulator_session_test_check_input_reset();
    emulator_session_test_check_text();
    emulator_session_test_check_capacity();
    return 0;
}
