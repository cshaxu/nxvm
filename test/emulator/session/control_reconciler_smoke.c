#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "emulator/session/event_queue.h"

/* These stubs keep the test at the application control boundary while making
 * the paused guest-injection barrier observable. */
static lib_u32 emulator_session_test_delivered_guest_input;
static lib_bool emulator_session_test_deliver_input(void *context, const kvm_types_input_event *event)
{ (void)context; (void)event; ++emulator_session_test_delivered_guest_input; return LIB_TRUE; }

static void emulator_session_test_take(emulator_session_queue *queue, emulator_session_event *out_event)
{ lib_test_assert(emulator_session_queue_take(queue, LIB_FALSE, out_event)); }

static lib_bool emulator_session_test_expect_release(void *opaque, const kvm_types_input_event *event)
{
    kvm_types_input_origin *source = opaque;
    lib_test_assert(event->type == KVM_TYPES_EVENT_MOUSE && event->origin.identity == source->identity &&
        event->origin.source == source->source);
    lib_test_assert(event->data.mouse.relative && !event->data.mouse.cell_valid &&
        !event->data.mouse.buttons && !event->data.mouse.delta_x && !event->data.mouse.delta_y);
    source->identity = 0u;
    return LIB_TRUE;
}

static void emulator_session_test_check_drag_handoff(emulator_session_queue *queue)
{
    emulator_session_event event;
    kvm_types_input_event input = { .type = KVM_TYPES_EVENT_MOUSE, .origin = { 41u, KVM_TYPES_INPUT_CONSOLE },
        .data.mouse = { .relative = LIB_TRUE, .buttons = 1u, .cell_valid = LIB_TRUE } };
    kvm_types_input_origin source = input.origin;
    lib_test_assert(emulator_session_queue_push_kvm_for_run(queue, &input, 7u));
    lib_test_assert(emulator_session_queue_push(queue, &(emulator_session_event){
        .kind = EMULATOR_SESSION_EVENT_COMPONENT_COMPLETED,
        .value.component = { EMULATOR_SESSION_PRESENTATION_COMPONENT_WINDOW, LIB_TRUE } }));
    input.data.mouse.buttons = 0u;
    lib_test_assert(emulator_session_queue_push_kvm_for_run(queue, &input, 7u));
    emulator_session_test_take(queue, &event);
    lib_test_assert(emulator_session_dispatch_input(queue, &event.value.kvm,
        EMULATOR_SESSION_MACHINE_RUNNING, emulator_session_test_deliver_input, LIB_NULL));
    emulator_session_test_take(queue, &event);
    lib_test_assert(event.kind == EMULATOR_SESSION_EVENT_COMPONENT_COMPLETED);
    lib_test_assert(emulator_session_release_mouse(queue, EMULATOR_SESSION_MACHINE_RUNNING,
        emulator_session_test_expect_release, &source) && !source.identity);
    lib_test_assert(!emulator_session_queue_take(queue, LIB_FALSE, &event));
    input.origin = (kvm_types_input_origin){ 42u, KVM_TYPES_INPUT_WINDOW };
    input.data.mouse.buttons = 1u;
    input.data.mouse.cell_valid = LIB_FALSE;
    lib_test_assert(emulator_session_queue_push_kvm_for_run(queue, &input, 7u));
    emulator_session_test_take(queue, &event);
    lib_test_assert(emulator_session_dispatch_input(queue, &event.value.kvm,
        EMULATOR_SESSION_MACHINE_RUNNING, emulator_session_test_deliver_input, LIB_NULL));
    input.type = KVM_TYPES_EVENT_SOURCE_RETIRED;
    source = input.origin;
    input.origin = (kvm_types_input_origin){ 41u, KVM_TYPES_INPUT_CONSOLE };
    lib_test_assert(emulator_session_dispatch_input(queue, &input,
        EMULATOR_SESSION_MACHINE_RUNNING, emulator_session_test_expect_release, &source) && source.identity == 42u);
    input.origin = source;
    lib_test_assert(emulator_session_dispatch_input(queue, &input,
        EMULATOR_SESSION_MACHINE_RUNNING, emulator_session_test_expect_release, &source) && !source.identity);
}

int main(void)
{
    emulator_session_queue storage = { 0 }, *queue = &storage;
    emulator_session_event event;
    lib_console_line start = { 5u, "start" };
    lib_console_line pause = { 5u, "pause" };
    kvm_types_input_event raw_key = { 0 };
    kvm_types_input_event raw_mouse = { 0 };
    kvm_types_input_event retired = { 0 };
    kvm_types_input_event hotkey = { 0 };

    lib_test_assert(emulator_session_queue_initialize(queue));
    const kvm_types_input_event close = { .type = KVM_TYPES_EVENT_WINDOW_CLOSE, .origin = { 42u, KVM_TYPES_INPUT_WINDOW } };
    lib_test_assert(emulator_session_queue_push_kvm_for_run(queue, &close, 7u));
    emulator_session_test_take(queue, &event);
    lib_test_assert(!emulator_session_accept_kvm_event(&event, 8u, EMULATOR_SESSION_MACHINE_RUNNING));
    lib_test_assert(!emulator_session_accept_kvm_event(&event, 7u, EMULATOR_SESSION_MACHINE_STOPPED));
    lib_test_assert(emulator_session_accept_kvm_event(&event, 7u, EMULATOR_SESSION_MACHINE_PAUSED));
    raw_key.type = KVM_TYPES_EVENT_KEY;
    raw_key.origin = (kvm_types_input_origin){ 41u, KVM_TYPES_INPUT_CONSOLE };
    raw_key.data.key.key = 'A';
    raw_key.data.key.pressed = LIB_TRUE;

    /* Application events admitted after each completed monitor -> raw ->
       monitor handoff remain one FIFO. Native records left in the host input
       buffer before either activation are deliberately flushed by the broker;
       this test does not claim to preserve those pre-cutover records. */
    lib_test_assert(emulator_session_queue_push_monitor_line(queue, &start, 0));
    lib_test_assert(emulator_session_queue_push(queue, &(emulator_session_event){
        .kind = EMULATOR_SESSION_EVENT_BROKER_COMPLETED, .value.broker_vm_console_current = LIB_TRUE }));
    lib_test_assert(emulator_session_queue_push_kvm_for_run(queue, &raw_key, 7u));
    lib_test_assert(emulator_session_queue_push(queue, &(emulator_session_event){
        .kind = EMULATOR_SESSION_EVENT_BROKER_COMPLETED, .value.broker_vm_console_current = LIB_FALSE }));
    lib_test_assert(emulator_session_queue_push_monitor_line(queue, &pause, 0));
    emulator_session_test_take(queue, &event); lib_test_assert(event.kind == EMULATOR_SESSION_EVENT_MONITOR_LINE);
    emulator_session_test_take(queue, &event); lib_test_assert(event.kind == EMULATOR_SESSION_EVENT_BROKER_COMPLETED &&
        event.value.broker_vm_console_current);
    emulator_session_test_take(queue, &event); lib_test_assert(event.kind == EMULATOR_SESSION_EVENT_KVM_INPUT &&
        emulator_session_accept_kvm_event(&event, 7u, EMULATOR_SESSION_MACHINE_RUNNING));
    emulator_session_test_take(queue, &event); lib_test_assert(event.kind == EMULATOR_SESSION_EVENT_BROKER_COMPLETED &&
        !event.value.broker_vm_console_current);
    emulator_session_test_take(queue, &event); lib_test_assert(event.kind == EMULATOR_SESSION_EVENT_MONITOR_LINE);

    /* Window -> Console input belongs to the activated run. A raw event from
       the former Console can never be delivered after Window owns a new run. */
    lib_test_assert(emulator_session_queue_push_kvm_for_run(queue, &raw_key, 6u));
    emulator_session_test_take(queue, &event);
    lib_test_assert(!emulator_session_accept_kvm_event(&event, 7u, EMULATOR_SESSION_MACHINE_RUNNING));

    /* Retirement is ledger cleanup, never guest input.  It remains admitted
       after a run changes so the unique source cannot leave held keys behind;
       emulator_session_dispatch_input still emits no guest release while stopped. */
    retired.type = KVM_TYPES_EVENT_SOURCE_RETIRED;
    retired.origin = raw_key.origin;
    lib_test_assert(emulator_session_queue_push_kvm_for_run(queue, &retired, 7u));
    emulator_session_test_take(queue, &event); lib_test_assert(emulator_session_accept_kvm_event(&event, 7u,
        EMULATOR_SESSION_MACHINE_RUNNING));
    lib_test_assert(emulator_session_accept_kvm_event(&event, 8u, EMULATOR_SESSION_MACHINE_STOPPED));
    lib_test_assert(emulator_session_accept_kvm_event(&event, 7u, EMULATOR_SESSION_MACHINE_PAUSED));
    lib_test_assert(emulator_session_dispatch_input(queue, &event.value.kvm,
        EMULATOR_SESSION_MACHINE_STOPPED, emulator_session_test_deliver_input, LIB_NULL));

    /* A frozen Window must not affect a paused VM with any late ordinary
       input. Releases remain admitted only for the app's pressed-key ledger;
       they must not cross the separate VM ingress boundary. */
    lib_test_assert(emulator_session_queue_push_kvm_for_run(queue, &raw_key, 7u));
    emulator_session_test_take(queue, &event);
    lib_test_assert(!emulator_session_accept_kvm_event(&event, 7u, EMULATOR_SESSION_MACHINE_PAUSED));
    raw_key.data.key.pressed = LIB_FALSE;
    lib_test_assert(emulator_session_queue_push_kvm_for_run(queue, &raw_key, 7u));
    emulator_session_test_take(queue, &event); lib_test_assert(emulator_session_accept_kvm_event(&event, 7u,
        EMULATOR_SESSION_MACHINE_PAUSED));
    lib_test_assert(emulator_session_dispatch_input(queue, &event.value.kvm,
        EMULATOR_SESSION_MACHINE_PAUSED, emulator_session_test_deliver_input, LIB_NULL));
    raw_mouse.type = KVM_TYPES_EVENT_MOUSE;
    raw_mouse.origin = raw_key.origin;
    raw_mouse.data.mouse.buttons = 0u;
    lib_test_assert(emulator_session_queue_push_kvm_for_run(queue, &raw_mouse, 7u));
    emulator_session_test_take(queue, &event);
    lib_test_assert(!emulator_session_accept_kvm_event(&event, 7u, EMULATOR_SESSION_MACHINE_PAUSED));
    lib_test_assert(emulator_session_accept_kvm_event(&event, 7u, EMULATOR_SESSION_MACHINE_RUNNING));
    lib_test_assert(emulator_session_dispatch_input(queue, &raw_mouse,
        EMULATOR_SESSION_MACHINE_PAUSED, emulator_session_test_deliver_input, LIB_NULL));
    lib_test_assert(emulator_session_test_delivered_guest_input == 0u);

    /* Paused still admits a current-run registered hotkey for product
       handling. A stale run remains rejected. Guest-producing hotkeys are
       consumed at the control/guest boundary while paused. */
    hotkey.type = KVM_TYPES_EVENT_HOTKEY;
    hotkey.origin = raw_key.origin;
    lib_memory_copy(hotkey.data.hotkey.identifier, "pause-toggle",
        sizeof("pause-toggle"));
    lib_test_assert(emulator_session_queue_push_kvm_for_run(queue, &hotkey, 7u));
    emulator_session_test_take(queue, &event);
    lib_test_assert(emulator_session_accept_kvm_event(&event, 7u, EMULATOR_SESSION_MACHINE_PAUSED));
    lib_test_assert(emulator_session_queue_push_kvm_for_run(queue, &hotkey, 6u));
    emulator_session_test_take(queue, &event);
    lib_test_assert(!emulator_session_accept_kvm_event(&event, 7u, EMULATOR_SESSION_MACHINE_PAUSED));
    lib_memory_copy(hotkey.data.hotkey.identifier, "send-ctrl-alt-del",
        sizeof("send-ctrl-alt-del"));
    lib_test_assert(emulator_session_dispatch_input(queue, &hotkey,
        EMULATOR_SESSION_MACHINE_PAUSED, emulator_session_test_deliver_input, LIB_NULL));
    lib_memory_copy(hotkey.data.hotkey.identifier, "send-alt-tab",
        sizeof("send-alt-tab"));
    lib_test_assert(emulator_session_dispatch_input(queue, &hotkey,
        EMULATOR_SESSION_MACHINE_PAUSED, emulator_session_test_deliver_input, LIB_NULL));
    lib_test_assert(emulator_session_test_delivered_guest_input == 0u);

    /* A KVM component's capacity failure is a product control fact, not a
       swallowed leaf-local status. The monitor consumer reports this kind. */
    lib_test_assert(emulator_session_queue_push(queue, &(emulator_session_event){
        .kind = EMULATOR_SESSION_EVENT_KVM_DELIVERY_FAILED, .run_generation = 7u,
        .value.delivery_failure = { 41u, LIB_STATUS_LIMIT_EXCEEDED } }));
    emulator_session_test_take(queue, &event);
    lib_test_assert(event.kind == EMULATOR_SESSION_EVENT_KVM_DELIVERY_FAILED);
    lib_test_assert(event.value.delivery_failure.source_identity == 41u);
    lib_test_assert(event.value.delivery_failure.status == LIB_STATUS_LIMIT_EXCEEDED);

    /* UI owns native monitor delivery now; the app queue still records its
       copied terminal failure as one control fact. */
    lib_test_assert(emulator_session_queue_push_console_failed(queue));
    emulator_session_test_take(queue, &event);
    lib_test_assert(event.kind == EMULATOR_SESSION_EVENT_CONSOLE_FAILED);
    lib_test_assert(!emulator_session_queue_take(queue, LIB_FALSE, &event));
    emulator_session_test_check_drag_handoff(queue);
    emulator_session_queue_dispose(queue);
    return 0;
}
