#include "lib/types/test_interface.h"
#include "emulator/machine/input_queue.h"

int main(void)
{
    emulator_machine_input_queue storage = { 0 }, *queue = &storage;
    const kvm_types_input_event first = {
        .origin = { 1u, KVM_TYPES_INPUT_WINDOW }, .type = KVM_TYPES_EVENT_MOUSE,
        .data.mouse = { .relative = LIB_TRUE, .delta_y = 16, .buttons = LIB_MOUSE_BUTTON_LEFT }
    };
    const kvm_types_input_event last = {
        .origin = { 2u, KVM_TYPES_INPUT_CONSOLE }, .type = KVM_TYPES_EVENT_MOUSE,
        .data.mouse = { .relative = LIB_TRUE, .delta_y = -16, .buttons = LIB_MOUSE_BUTTON_RIGHT }
    };
    const kvm_types_input_event *events[] = { &first, &first, &last };
    kvm_types_input_event actual;

    lib_test_assert(emulator_machine_input_queue_initialize(queue) == LIB_STATUS_OK);
    emulator_machine_input_queue_admit(queue, LIB_TRUE);
    for (lib_size i = 0; i < sizeof(events) / sizeof(events[0]); ++i)
        lib_test_assert(emulator_machine_input_queue_push(queue, events[i]) == LIB_STATUS_OK);
    for (lib_size i = 0; i < sizeof(events) / sizeof(events[0]); ++i) {
        const kvm_types_input_event *expected = events[i];
        lib_test_assert(emulator_machine_input_queue_pop(queue, &actual));
        lib_test_assert(actual.type == KVM_TYPES_EVENT_MOUSE);
        lib_test_assert(actual.origin.source == expected->origin.source);
        lib_test_assert(actual.origin.identity == expected->origin.identity);
        lib_test_assert(actual.data.mouse.relative);
        lib_test_assert(!actual.data.mouse.cell_valid);
        lib_test_assert(!actual.data.mouse.double_click);
        lib_test_assert(!actual.data.mouse.delta_x);
        lib_test_assert(actual.data.mouse.delta_y == expected->data.mouse.delta_y);
        lib_test_assert(!actual.data.mouse.absolute_x);
        lib_test_assert(!actual.data.mouse.absolute_y);
        lib_test_assert(!actual.data.mouse.wheel_x);
        lib_test_assert(!actual.data.mouse.wheel_y);
        lib_test_assert(actual.data.mouse.buttons == expected->data.mouse.buttons);
    }
    lib_test_assert(!emulator_machine_input_queue_pending(queue));
    lib_test_assert(!emulator_machine_input_queue_pop(queue, &actual));
    emulator_machine_input_queue_dispose(queue);
    return 0;
}
