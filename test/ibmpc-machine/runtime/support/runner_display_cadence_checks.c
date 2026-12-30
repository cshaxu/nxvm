#include "kvm/base/frame_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "ibmpc-machine/runtime/control.h"
#include "ibmpc-machine/runtime/display.h"
#include "ibmpc-machine/runtime/lifecycle.h"
#include "ibmpc-machine/runtime/machine_private.h"
#include "x86-debug/product/protocol_interface.h"
#include "emulator_machine_fixture_interface.h"
#include "session_cases_interface.h"

static void ibmpc_machine_test_runtime_support_runner_completed_state(void *context,
    emulator_machine_state state, lib_u32 run_generation)
{
    if (state != EMULATOR_MACHINE_RUNNING)
        ibmpc_machine_test_runtime_support_emulator_machine_state_changed(context, state, run_generation);
}

/* Every caller has confirmed PAUSED. Check the original guest index as well
 * as its resolved publication colour; the fixture programs a nonstandard palette. */
static lib_bool ibmpc_machine_test_runtime_support_runner_pixel_equals(const ibmpc_machine_runtime_instance *machine,
    const kvm_types_window_frame_storage *frame, lib_size pixel, lib_u8 colour)
{
    return machine->latest_snapshot.pixels[pixel] == colour &&
        frame->data.graphics->pixels[pixel] == machine->latest_snapshot.palette_rgb[colour];
}

static lib_bool ibmpc_machine_test_runtime_support_runner_debug_execute(ibmpc_machine_runtime_instance *machine,
    const emulator_machine_debug_lease *lease, const x86_debug_request *request,
    x86_debug_response *response)
{
    lib_size bytes = 0u;

    return emulator_machine_debug_execute_with_lease(machine->executor, lease,
        request, sizeof(*request), response, sizeof(*response), &bytes) ==
        LIB_STATUS_OK && bytes == sizeof(*response);
}

typedef struct ibmpc_machine_test_runtime_support_runner_port_write {
    lib_u16 port;
    lib_u8 value;
} ibmpc_machine_test_runtime_support_runner_port_write;

static lib_bool ibmpc_machine_test_runtime_support_runner_program_ports(ibmpc_machine_runtime_instance *machine,
    const emulator_machine_debug_lease *lease,
    const ibmpc_machine_test_runtime_support_runner_port_write *ports, lib_size count)
{
    x86_debug_response response;

    for (lib_size index = 0u; index < count; ++index)
        if (!ibmpc_machine_test_runtime_support_runner_debug_execute(machine, lease, &(x86_debug_request) {
                .operation = X86_DEBUG_WRITE_PORT, .port = ports[index].port,
                .bytes = 1u, .address = ports[index].value
            }, &response)) return LIB_FALSE;
    return LIB_TRUE;
}

static lib_bool ibmpc_machine_test_runtime_support_runner_step_and_pause(ibmpc_machine_runtime_instance *machine,
    const ibmpc_machine_test_runtime_support_emulator_machine_state_waiter *waiter, lib_u32 instructions)
{
    emulator_machine_debug_lease lease;
    x86_debug_response response;

    if (emulator_machine_debug_acquire(machine->executor, &lease) != LIB_STATUS_OK ||
        !ibmpc_machine_test_runtime_support_runner_debug_execute(machine, &lease, &(x86_debug_request) {
            .operation = X86_DEBUG_SET_EXECUTION_PLAN,
            .execution_kind = X86_DEBUG_EXECUTION_TRACE, .instruction_count = instructions
        }, &response) || lib_base_sync_event_reset(waiter->event) != LIB_STATUS_OK)
        return LIB_FALSE;
    /* Expire only host presentation eligibility while the executor is paused;
     * the real runner must still decide whether any guest content changed. */
    machine->last_display_publish_milliseconds = 0u;
    if (ibmpc_machine_runtime_resume(machine) != LIB_STATUS_OK ||
        lib_base_sync_event_wait(waiter->event, 2000u) != LIB_BASE_SYNC_WAIT_SIGNALED ||
        emulator_machine_state_get(machine->executor) != EMULATOR_MACHINE_PAUSED ||
        emulator_machine_debug_acquire(machine->executor, &lease) != LIB_STATUS_OK)
        return LIB_FALSE;
    return ibmpc_machine_test_runtime_support_runner_debug_execute(machine, &lease, &(x86_debug_request) {
        .operation = X86_DEBUG_GET_EXECUTION_RESULT
    }, &response) && response.enabled && response.value == instructions;
}

static lib_bool ibmpc_machine_test_runtime_support_runner_blink_cycle(ibmpc_machine_runtime_instance *machine,
    const ibmpc_machine_test_runtime_support_emulator_machine_state_waiter *waiter,
    kvm_types_window_frame_storage *frame, lib_u32 run_generation, lib_bool character)
{
    static const ibmpc_machine_test_runtime_support_runner_port_write ports[] = {
        {0x03c4u, 3u}, {0x03c5u, 0u}, {0x03c4u, 2u}, {0x03c5u, 1u},
        {0x03d4u, 0u}, {0x03d5u, 6u}, {0x03d4u, 1u}, {0x03d5u, 0u},
        {0x03d4u, 6u}, {0x03d5u, 6u}, {0x03d4u, 7u}, {0x03d5u, 0x10u},
        {0x03d4u, 9u}, {0x03d5u, 1u}, {0x03d4u, 0x11u}, {0x03d5u, 0u},
        {0x03d4u, 0x12u}, {0x03d5u, 1u}, {0x03d4u, 0x13u}, {0x03d5u, 1u},
        {0x03d4u, 0x14u}, {0x03d5u, 31u}, {0x03d4u, 0x15u}, {0x03d5u, 3u},
        {0x03d4u, 0x0bu}, {0x03d5u, 1u}, {0x03d4u, 0x0eu}, {0x03d5u, 0u},
        {0x03d4u, 0x0fu}, {0x03d5u, 0u}
    };
    emulator_machine_debug_lease lease;
    x86_debug_response response;
    lib_bool hidden = LIB_FALSE;
    lib_bool visible_again = LIB_FALSE;
    lib_u32 sequence;

    if (emulator_machine_debug_acquire(machine->executor, &lease) != LIB_STATUS_OK ||
        !ibmpc_machine_test_runtime_support_runner_program_ports(machine, &lease, ports, sizeof(ports) / sizeof(ports[0])) ||
        !ibmpc_machine_test_runtime_support_runner_debug_execute(machine, &lease, &(x86_debug_request) {
            .operation = X86_DEBUG_WRITE_LINEAR, .address = 0xa0000u,
            .bytes = 1u, .data = {'A'}
        }, &response) || !ibmpc_machine_test_runtime_support_runner_debug_execute(machine, &lease,
            &(x86_debug_request) {.operation = X86_DEBUG_READ_PORT,
                .port = 0x03dau, .bytes = 1u}, &response) ||
        !ibmpc_machine_test_runtime_support_runner_program_ports(machine, &lease, (const ibmpc_machine_test_runtime_support_runner_port_write[]) {
            {0x03d4u, 0x0au}, {0x03d5u, character ? 31u : 0u},
            {0x03c0u, 0x30u}, {0x03c0u, character ? 8u : 0u},
            {0x03c4u, 2u}, {0x03c5u, 2u}
        }, 6u) || !ibmpc_machine_test_runtime_support_runner_debug_execute(machine, &lease, &(x86_debug_request) {
            .operation = X86_DEBUG_WRITE_LINEAR, .address = 0xa0000u,
            .bytes = 1u, .data = {character ? 0x92u : 2u}
        }, &response) || !ibmpc_machine_test_runtime_support_runner_step_and_pause(machine, waiter, 4u) ||
        !kvm_base_publisher_copy_published_frame(&ibmpc_machine_test_runtime_support_publisher, run_generation, frame))
        return LIB_FALSE;
    if (character ? !frame->frame.graphics || frame->data.graphics->width != 8u ||
            frame->data.graphics->height != 2u || !ibmpc_machine_test_runtime_support_runner_pixel_equals(machine, frame, 0, 2u) :
        frame->frame.graphics || !frame->data.text->cursor_phase)
        return LIB_FALSE;
    sequence = frame->frame.sequence;
    /* Only real execution may produce the next named blink transition. */
    for (lib_u16 segment = 0u; segment < 128u && !visible_again; ++segment) {
        lib_bool visible;

        if (!kvm_base_publisher_copy_published_frame(&ibmpc_machine_test_runtime_support_publisher, run_generation, frame) ||
            frame->frame.sequence != sequence || !ibmpc_machine_test_runtime_support_runner_step_and_pause(machine, waiter, 16u) ||
            !kvm_base_publisher_copy_published_frame(&ibmpc_machine_test_runtime_support_publisher, run_generation, frame))
            return LIB_FALSE;
        if (character ? !frame->frame.graphics || frame->data.graphics->width != 8u ||
                frame->data.graphics->height != 2u || !ibmpc_machine_test_runtime_support_runner_pixel_equals(machine, frame, 1, 1u) :
            frame->frame.graphics || frame->data.text->text_columns != 1u ||
                frame->data.text->text_rows != 1u) return LIB_FALSE;
        visible = character ? ibmpc_machine_test_runtime_support_runner_pixel_equals(machine, frame, 0, 2u) :
            frame->data.text->cursor_phase;
        if (character && !visible && !ibmpc_machine_test_runtime_support_runner_pixel_equals(machine, frame, 0, 1u)) return LIB_FALSE;
        if (!visible || hidden) {
            if ((!hidden || visible) && frame->frame.sequence == sequence) return LIB_FALSE;
            if (!visible) hidden = LIB_TRUE;
            else visible_again = LIB_TRUE;
        }
        sequence = frame->frame.sequence;
    }
    if (!hidden || !visible_again)
        lib_c_fprintf(lib_c_stderr, "RUNNER:BLINK-CYCLE:FAIL character=%u hidden=%u\n",
            character, hidden);
    return hidden && visible_again;
}

static lib_bool ibmpc_machine_test_runtime_support_runner_bound_delivery(ibmpc_machine_runtime_instance *machine,
    ibmpc_machine_test_runtime_support_emulator_machine_state_waiter *waiter)
{
    static const ibmpc_machine_test_runtime_support_runner_port_write graphics[] = {
        {0x03c4u, 0u}, {0x03c5u, 1u}, {0x03c4u, 1u}, {0x03c5u, 1u},
        {0x03c4u, 0u}, {0x03c5u, 3u},
        {0x03c4u, 4u}, {0x03c5u, 6u},
        {0x03c4u, 2u}, {0x03c5u, 0x0fu},
        {0x03ceu, 5u}, {0x03cfu, 0u},
        {0x03ceu, 6u}, {0x03cfu, 0x05u}, {0x03c2u, 0x03u},
        {0x03c0u, 0x30u}, {0x03c0u, 0x01u},
        {0x03d4u, 1u}, {0x03d5u, 0x27u},
        {0x03d4u, 7u}, {0x03d5u, 0x10u},
        {0x03d4u, 0x12u}, {0x03d5u, 0xc7u},
        {0x03d4u, 0x13u}, {0x03d5u, 0x14u},
        {0x03d4u, 0x09u}, {0x03d5u, 0u},
        {0x03d4u, 0x17u}, {0x03d5u, 0xe3u},
        {0x03d4u, 0x18u}, {0x03d5u, 0xffu}
    };
    static const ibmpc_machine_test_runtime_support_runner_port_write text[] = {
        {0x03d8u, 0x0du}, {0x03c2u, 3u},
        {0x03c4u, 4u}, {0x03c5u, 7u},
        {0x03c4u, 3u}, {0x03c5u, 4u},
        {0x03c4u, 2u}, {0x03c5u, 4u},
        {0x03ceu, 5u}, {0x03cfu, 0u},
        {0x03ceu, 6u}, {0x03cfu, 4u},
        {0x03c0u, 0x30u}, {0x03c0u, 0u},
        {0x03d4u, 1u}, {0x03d5u, 79u},
        {0x03d4u, 7u}, {0x03d5u, 0x12u},
        {0x03d4u, 9u}, {0x03d5u, 7u},
        {0x03d4u, 0x12u}, {0x03d5u, 0x8fu},
        {0x03d4u, 0x13u}, {0x03d5u, 40u},
        {0x03d4u, 0x17u}, {0x03d5u, 0xe3u},
        {0x03d4u, 0x18u}, {0x03d5u, 0xffu},
        {0x03d4u, 0x0au}, {0x03d5u, 6u},
        {0x03d4u, 0x0bu}, {0x03d5u, 7u},
        {0x03d4u, 0x0eu}, {0x03d5u, 0x0fu},
        {0x03d4u, 0x0fu}, {0x03d5u, 0x52u}
    };
    emulator_machine_debug_lease lease;
    x86_debug_response response;
    static kvm_types_window_frame_storage published;
    lib_u32 sequence;
    lib_u32 run_generation;

    emulator_machine_set_state_sink(machine->executor,
        ibmpc_machine_test_runtime_support_runner_completed_state, waiter);
    if (lib_base_sync_event_reset(waiter->event) != LIB_STATUS_OK ||
        !emulator_machine_reset(machine->executor) ||
        lib_base_sync_event_wait(waiter->event, 2000u) != LIB_BASE_SYNC_WAIT_SIGNALED ||
        emulator_machine_state_get(machine->executor) != EMULATOR_MACHINE_PAUSED)
        return LIB_FALSE;
    run_generation = emulator_machine_run_generation(machine->executor);
    if (kvm_base_publisher_copy_published_frame(&ibmpc_machine_test_runtime_support_publisher,
            run_generation, &published) ||
        emulator_machine_debug_acquire(machine->executor, &lease) != LIB_STATUS_OK ||
        !ibmpc_machine_test_runtime_support_runner_debug_execute(machine, &lease, &(x86_debug_request) {
            .operation = X86_DEBUG_READ_PORT, .port = 0x03dau, .bytes = 1u
        }, &response)) return LIB_FALSE;
    sequence = ibmpc_machine_test_runtime_support_publisher.published_frame_sequence;
    if (!ibmpc_machine_test_runtime_support_runner_program_ports(machine, &lease, graphics,
            sizeof(graphics) / sizeof(graphics[0]))) return LIB_FALSE;
    if (!ibmpc_machine_test_runtime_support_runner_debug_execute(machine, &lease, &(x86_debug_request) {
            .operation = X86_DEBUG_WRITE_LINEAR, .address = 0x500u,
            .bytes = 2u, .data = {0xebu, 0xfeu}
        }, &response) || !ibmpc_machine_test_runtime_support_runner_debug_execute(machine, &lease,
            &(x86_debug_request) {.operation = X86_DEBUG_WRITE_REGISTER,
                .register_id = X86_DEBUG_CS, .address = 0u}, &response) ||
        !ibmpc_machine_test_runtime_support_runner_debug_execute(machine, &lease, &(x86_debug_request) {
            .operation = X86_DEBUG_WRITE_REGISTER,
            .register_id = X86_DEBUG_EIP, .address = 0x500u
        }, &response) || !ibmpc_machine_test_runtime_support_runner_debug_execute(machine, &lease,
            &(x86_debug_request) {.operation = X86_DEBUG_WRITE_LINEAR,
                .address = 0xa0000u, .bytes = 1u, .data = {0x80u}}, &response) ||
!ibmpc_machine_test_runtime_support_runner_step_and_pause(machine, waiter, 4u) ||
        !kvm_base_publisher_copy_published_frame(&ibmpc_machine_test_runtime_support_publisher,
            run_generation, &published) || !published.frame.graphics ||
        published.data.graphics->width != 320u || published.data.graphics->height != 200u ||
        !ibmpc_machine_test_runtime_support_runner_pixel_equals(machine, &published, 0, 15u) || published.frame.sequence != sequence + 1u)
        return LIB_FALSE;
    sequence = published.frame.sequence;
    if (!ibmpc_machine_test_runtime_support_runner_step_and_pause(machine, waiter, 4u) ||
        ibmpc_machine_test_runtime_support_publisher.published_frame_sequence != sequence ||
        !kvm_base_publisher_copy_published_frame(&ibmpc_machine_test_runtime_support_publisher,
            run_generation, &published) || !published.frame.graphics || published.frame.sequence != sequence)
        return LIB_FALSE;
    if (emulator_machine_debug_acquire(machine->executor, &lease) != LIB_STATUS_OK ||
        !ibmpc_machine_test_runtime_support_runner_debug_execute(machine, &lease, &(x86_debug_request) {
            .operation = X86_DEBUG_READ_PORT, .port = 0x03dau, .bytes = 1u
        }, &response) || !ibmpc_machine_test_runtime_support_runner_program_ports(machine, &lease, text,
            sizeof(text) / sizeof(text[0])) ||
        !ibmpc_machine_test_runtime_support_runner_debug_execute(machine, &lease, &(x86_debug_request) {
            .operation = X86_DEBUG_WRITE_LINEAR, .address = 0xa0000u + 65u * 32u,
            .bytes = 1u, .data = {0x80u}
        }, &response) || !ibmpc_machine_test_runtime_support_runner_debug_execute(machine, &lease, &(x86_debug_request) {
            .operation = X86_DEBUG_WRITE_LINEAR, .address = 0xa0000u + 8192u + 65u * 32u,
            .bytes = 1u, .data = {0x40u}
        }, &response)) return LIB_FALSE;
    for (lib_u8 plane = 0u; plane < 2u; ++plane) {
        const lib_u8 first = plane == 0u ? 'A' : 0x17u;
        const lib_u8 last = plane == 0u ? 'A' : 0x2fu;

        if (!ibmpc_machine_test_runtime_support_runner_program_ports(machine, &lease, (const ibmpc_machine_test_runtime_support_runner_port_write[]) {
                {0x03c4u, 2u}, {0x03c5u, (lib_u8)(1u << plane)} }, 2u) ||
            !ibmpc_machine_test_runtime_support_runner_debug_execute(machine, &lease, &(x86_debug_request) {
                .operation = X86_DEBUG_WRITE_LINEAR, .address = 0xa0000u,
                .bytes = 1u, .data = {first}
            }, &response) || !ibmpc_machine_test_runtime_support_runner_debug_execute(machine, &lease, &(x86_debug_request) {
                .operation = X86_DEBUG_WRITE_LINEAR, .address = 0xa0000u + 3920u,
                .bytes = 1u, .data = {last}
            }, &response)) return LIB_FALSE;
    }
    if (!kvm_base_publisher_copy_published_frame(&ibmpc_machine_test_runtime_support_publisher,
            run_generation, &published) || !published.frame.graphics || published.frame.sequence != sequence ||
        !ibmpc_machine_test_runtime_support_runner_step_and_pause(machine, waiter, 4u) ||
        !kvm_base_publisher_copy_published_frame(&ibmpc_machine_test_runtime_support_publisher, run_generation, &published) ||
        published.frame.graphics || published.frame.sequence != sequence + 1u ||
        published.data.text->text_columns != 80u || published.data.text->text_rows != 50u ||
        kvm_base_text_symbol(published.data.text->cells[0]) != KVM_TYPES_TEXT_GLYPH_BASE + 'A' ||
        kvm_base_text_symbol(published.data.text->cells[3920u]) != KVM_TYPES_TEXT_GLYPH_BASE + KVM_TYPES_WINDOW_FONT_GLYPHS + 'A' ||
        published.data.text->font->primary[65u * 32u] != 0x80u ||
        published.data.text->font->secondary[65u * 32u] != 0x40u ||
        !published.data.text->cursor_phase ||
        published.data.text->cursor_column != 2 || published.data.text->cursor_row != 49)
        return LIB_FALSE;
    sequence = published.frame.sequence;
    if (emulator_machine_debug_acquire(machine->executor, &lease) != LIB_STATUS_OK ||
        !ibmpc_machine_test_runtime_support_runner_program_ports(machine, &lease, (const ibmpc_machine_test_runtime_support_runner_port_write[]) {
            {0x03c4u, 2u}, {0x03c5u, 4u} }, 2u) ||
        !ibmpc_machine_test_runtime_support_runner_debug_execute(machine, &lease, &(x86_debug_request) {
            .operation = X86_DEBUG_WRITE_LINEAR, .address = 0xa0000u + 8192u + 65u * 32u,
            .bytes = 1u, .data = {0x20u}
        }, &response) || !ibmpc_machine_test_runtime_support_runner_step_and_pause(machine, waiter, 4u) ||
        !kvm_base_publisher_copy_published_frame(&ibmpc_machine_test_runtime_support_publisher, run_generation, &published) ||
        published.frame.sequence != sequence + 1u ||
        published.data.text->font->secondary[65u * 32u] != 0x20u) return LIB_FALSE;
    sequence = published.frame.sequence;
    if (!ibmpc_machine_test_runtime_support_runner_step_and_pause(machine, waiter, 4u) ||
        ibmpc_machine_test_runtime_support_publisher.published_frame_sequence != sequence)
        return LIB_FALSE;
    if (emulator_machine_debug_acquire(machine->executor, &lease) != LIB_STATUS_OK ||
        !ibmpc_machine_test_runtime_support_runner_debug_execute(machine, &lease, &(x86_debug_request) {
            .operation = X86_DEBUG_READ_PORT, .port = 0x03dau, .bytes = 1u
        }, &response) || !ibmpc_machine_test_runtime_support_runner_program_ports(machine, &lease,
            (const ibmpc_machine_test_runtime_support_runner_port_write[]) {
                {0x03c4u, 0u}, {0x03c5u, 1u}, {0x03c4u, 1u}, {0x03c5u, 0u},
                {0x03c4u, 0u}, {0x03c5u, 3u}, {0x03c0u, 0x33u}, {0x03c0u, 8u}
            }, 8u) || !ibmpc_machine_test_runtime_support_runner_step_and_pause(machine, waiter, 4u) ||
        !kvm_base_publisher_copy_published_frame(&ibmpc_machine_test_runtime_support_publisher, run_generation, &published) ||
        !published.frame.graphics || published.data.graphics->width != 720u ||
        published.data.graphics->height != 400u || !ibmpc_machine_test_runtime_support_runner_pixel_equals(machine, &published, 0, 7u) ||
        !ibmpc_machine_test_runtime_support_runner_pixel_equals(machine, &published, 1, 1u) ||
        !ibmpc_machine_test_runtime_support_runner_pixel_equals(machine, &published, 392u * 720u + 2u, 7u) ||
        published.frame.sequence != sequence + 1u) {
        lib_c_fprintf(lib_c_stderr, "RUNNER:PIXEL-TEXT:graphics=%u width=%u height=%u sequence=%u expected=%u first=%u second=%u last=%u\n",
            published.frame.graphics != LIB_NULL, published.data.graphics->width, published.data.graphics->height,
            published.frame.sequence, sequence + 1u, published.data.graphics->pixels[0],
            published.data.graphics->pixels[1], published.data.graphics->pixels[392u * 720u + 2u]);
        return LIB_FALSE;
    }
    sequence = published.frame.sequence;
    if (!ibmpc_machine_test_runtime_support_runner_step_and_pause(machine, waiter, 4u) ||
        ibmpc_machine_test_runtime_support_publisher.published_frame_sequence != sequence)
        return LIB_FALSE;
    if (emulator_machine_debug_acquire(machine->executor, &lease) != LIB_STATUS_OK ||
        !ibmpc_machine_test_runtime_support_runner_debug_execute(machine, &lease, &(x86_debug_request) {
            .operation = X86_DEBUG_READ_PORT, .port = 0x03dau, .bytes = 1u
        }, &response) || !ibmpc_machine_test_runtime_support_runner_program_ports(machine, &lease,
            (const ibmpc_machine_test_runtime_support_runner_port_write[]) {
                {0x03c4u, 0u}, {0x03c5u, 1u}, {0x03c4u, 1u}, {0x03c5u, 1u},
                {0x03c4u, 0u}, {0x03c5u, 3u}, {0x03c0u, 0x33u}, {0x03c0u, 0u},
                {0x03d4u, 0x14u}, {0x03d5u, 1u}, {0x03c4u, 2u}, {0x03c5u, 2u}
            }, 12u) || !ibmpc_machine_test_runtime_support_runner_debug_execute(machine, &lease,
            &(x86_debug_request) {.operation = X86_DEBUG_WRITE_LINEAR,
                .address = 0xa0000u, .bytes = 1u, .data = {1u}}, &response) ||
        !ibmpc_machine_test_runtime_support_runner_step_and_pause(machine, waiter, 4u) ||
        !kvm_base_publisher_copy_published_frame(&ibmpc_machine_test_runtime_support_publisher, run_generation, &published) ||
        !published.frame.graphics || published.data.graphics->width != 640u ||
        published.data.graphics->height != 400u || !ibmpc_machine_test_runtime_support_runner_pixel_equals(machine, &published, 0, 1u) ||
        !ibmpc_machine_test_runtime_support_runner_pixel_equals(machine, &published, 640u, 0u) || published.frame.sequence != sequence + 1u)
        return LIB_FALSE;
    for (lib_u16 x = 0u; x < 8u; ++x)
        if (!ibmpc_machine_test_runtime_support_runner_pixel_equals(machine, &published, 1280u + x, 1u)) return LIB_FALSE;
    sequence = published.frame.sequence;
    if (!ibmpc_machine_test_runtime_support_runner_blink_cycle(machine, waiter, &published, run_generation, LIB_FALSE) ||
        !ibmpc_machine_test_runtime_support_runner_blink_cycle(machine, waiter, &published, run_generation, LIB_TRUE))
        return LIB_FALSE;
    sequence = published.frame.sequence;
    if (lib_base_sync_event_reset(waiter->event) != LIB_STATUS_OK ||
        !emulator_machine_reset(machine->executor) ||
        lib_base_sync_event_wait(waiter->event, 2000u) != LIB_BASE_SYNC_WAIT_SIGNALED ||
        emulator_machine_state_get(machine->executor) != EMULATOR_MACHINE_PAUSED ||
        kvm_base_publisher_copy_published_frame(&ibmpc_machine_test_runtime_support_publisher,
            run_generation, &published) ||
        kvm_base_publisher_copy_published_frame(&ibmpc_machine_test_runtime_support_publisher,
            emulator_machine_run_generation(machine->executor), &published)) return LIB_FALSE;
    return ibmpc_machine_test_runtime_support_publisher.published_frame_sequence == sequence;
}

lib_i32 ibmpc_machine_test_runtime_support_check_runner_display_cadence(ibmpc_machine_test_runtime_support_session_factory *create)
{
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    ibmpc_machine_test_runtime_support_emulator_machine_state_waiter waiter = {0};
    static kvm_types_window_frame_storage frame;
    lib_bool produced;
    lib_i32 failed = 0;

    if (create(LIB_NULL, &session) != LIB_STATUS_OK ||
        ibmpc_machine_runtime_set_speed(session, IBMPC_MACHINE_RUNTIME_SPEED_TURBO) != LIB_STATUS_OK) {
        failed = 1;
        goto done;
    }
    if (ibmpc_machine_runtime_publish_display(session, LIB_TRUE) != LIB_STATUS_OK ||
        ibmpc_machine_runtime_copy_emulator_frame(session, &frame, &produced) != LIB_STATUS_OK ||
        produced ||
        ibmpc_machine_test_runtime_support_emulator_machine_bind(session, &ibmpc_machine_test_runtime_support_publisher) != LIB_STATUS_OK ||
        ibmpc_machine_test_runtime_support_emulator_machine_state_waiter_initialize(session, &waiter) !=
            LIB_STATUS_OK ||
        ibmpc_machine_runtime_resume(session) != LIB_STATUS_OK ||
        !ibmpc_machine_test_runtime_support_emulator_machine_wait_state(session, &waiter,
            EMULATOR_MACHINE_RUNNING, 2000u) ||
        ibmpc_machine_runtime_request_pause(session) != LIB_STATUS_OK ||
        !ibmpc_machine_test_runtime_support_emulator_machine_wait_state(session, &waiter,
            EMULATOR_MACHINE_PAUSED, 2000u) ||
        ibmpc_machine_runtime_resume(session) != LIB_STATUS_OK ||
        !ibmpc_machine_test_runtime_support_emulator_machine_wait_state(session, &waiter,
            EMULATOR_MACHINE_RUNNING, 2000u) ||
        ibmpc_machine_runtime_request_pause(session) != LIB_STATUS_OK ||
        !ibmpc_machine_test_runtime_support_emulator_machine_wait_state(session, &waiter,
            EMULATOR_MACHINE_PAUSED, 2000u)) {
        failed = 1;
        goto done;
    }
    failed |= !ibmpc_machine_test_runtime_support_runner_bound_delivery(session, &waiter);
done:
    ibmpc_machine_runtime_stop(session);
    failed |= !ibmpc_machine_test_runtime_support_emulator_machine_wait_state(session, &waiter,
        EMULATOR_MACHINE_STOPPED, 2000u);
    ibmpc_machine_test_runtime_support_emulator_machine_unbind(session, &ibmpc_machine_test_runtime_support_publisher);
    ibmpc_machine_test_runtime_support_emulator_machine_state_waiter_finalize(&waiter);
    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    if (failed) return 1;
    lib_c_printf("RUNNER-CADENCE:OK\nCOMPOSITION-RUNNER-CADENCE:OK\n");
    return 0;
}
