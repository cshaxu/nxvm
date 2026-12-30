#include "ibmpc-hardware/chips/kbc8042/kbc8042_interface.h"
#include "ibmpc-hardware/chips/kbc8042/controller.h"
#include "../support/keyboard_interface.h"
#include "ibmpc-hardware/chips/ps2mouse/ps2mouse_interface.h"

typedef struct ibmpc_hardware_test_chips_kbc8042_controller_fixture {
    ibmpc_hardware_chips_kbc8042_device *controller;
    ibmpc_hardware_chips_keyboard_device *keyboard;
    ibmpc_hardware_chips_ps2mouse_device *mouse;
    lib_bool irq[2];
    lib_u32 assertions[2];
    lib_u32 releases[2];
    lib_u32 reset_pulses;
    lib_u32 extension_calls;
    lib_u32 observations;
    lib_u32 bat_takes;
    lib_u8 output;
} ibmpc_hardware_test_chips_kbc8042_controller_fixture;

static ibmpc_hardware_chips_kbc8042_command_extension_result ibmpc_hardware_test_chips_kbc8042_command_extension(void *context,
    lib_u8 command, lib_u8 input_port, lib_u8 command_byte, lib_u8 *out_data)
{
    ibmpc_hardware_test_chips_kbc8042_controller_fixture *f = context;

    (void)input_port;
    (void)command_byte;
    if (f == LIB_NULL || out_data == LIB_NULL) {
        return IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_EXTENSION_UNHANDLED;
    }
    ++f->extension_calls;
    if (command == 0xa3u) return IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_EXTENSION_HANDLED;
    if (command != 0xa5u) return IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_EXTENSION_UNHANDLED;
    *out_data = 0xb4u;
    return IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_EXTENSION_SPECIAL_READ;
}

static ibmpc_hardware_chips_keyboard_signals ibmpc_hardware_test_chips_kbc8042_keyboard_inputs(void *context)
{
    ibmpc_hardware_test_chips_kbc8042_controller_fixture *f = context;
    ++f->observations;
    return ibmpc_hardware_chips_keyboard_get_signals(f->keyboard);
}

static lib_bool ibmpc_hardware_test_chips_kbc8042_keyboard_start(void *context)
{
    return ibmpc_hardware_chips_keyboard_start(((ibmpc_hardware_test_chips_kbc8042_controller_fixture *)context)->keyboard);
}

static lib_bool ibmpc_hardware_test_chips_kbc8042_keyboard_take_bat(void *context)
{
    ibmpc_hardware_test_chips_kbc8042_controller_fixture *f = context;
    ++f->bat_takes;
    return ibmpc_hardware_chips_keyboard_take_bat(f->keyboard);
}

static void ibmpc_hardware_test_chips_kbc8042_keyboard_clear_bat(void *context)
{
    ibmpc_hardware_chips_keyboard_clear_bat(((ibmpc_hardware_test_chips_kbc8042_controller_fixture *)context)->keyboard);
}

static void ibmpc_hardware_test_chips_kbc8042_keyboard_cancel(void *context)
{
    ibmpc_hardware_chips_keyboard_cancel_parameter(((ibmpc_hardware_test_chips_kbc8042_controller_fixture *)context)->keyboard);
}

static void ibmpc_hardware_test_chips_kbc8042_keyboard_reply(void *context, const lib_u8 *bytes, lib_u8 count)
{
    ibmpc_hardware_test_chips_kbc8042_controller_fixture *f = context;
    ibmpc_hardware_chips_kbc8042_receive_reply(f->controller, IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_KEYBOARD, bytes, count);
}

static void ibmpc_hardware_test_chips_kbc8042_keyboard_stream_reset(void *context)
{
    ibmpc_hardware_chips_kbc8042_reset_keyboard_stream(((ibmpc_hardware_test_chips_kbc8042_controller_fixture *)context)->controller);
}

static void ibmpc_hardware_test_chips_kbc8042_keyboard_write(void *context, lib_u8 byte)
{
    ibmpc_hardware_test_chips_kbc8042_controller_fixture *f = context;
    const ibmpc_hardware_chips_keyboard_link link = { ibmpc_hardware_test_chips_kbc8042_keyboard_reply, ibmpc_hardware_test_chips_kbc8042_keyboard_stream_reset, f };
    ibmpc_hardware_chips_keyboard_write(f->keyboard, byte, &link);
}

static void ibmpc_hardware_test_chips_kbc8042_aux_write(void *context, lib_u8 byte)
{
    ibmpc_hardware_test_chips_kbc8042_controller_fixture *f = context;
    ibmpc_hardware_chips_ps2mouse_reply reply;
    if (ibmpc_hardware_chips_ps2mouse_write(f->mouse, byte, &reply) == LIB_STATUS_OK) {
        ibmpc_hardware_chips_kbc8042_receive_reply(f->controller, IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_AUX,
            reply.bytes, reply.count);
    }
}

static void ibmpc_hardware_test_chips_kbc8042_keyboard_accepted(void *context, lib_u8 byte)
{
    ibmpc_hardware_chips_keyboard_note_output(((ibmpc_hardware_test_chips_kbc8042_controller_fixture *)context)->keyboard, byte);
}

static lib_status ibmpc_hardware_test_chips_kbc8042_keyboard_admit(void *context, const lib_u8 *bytes,
    lib_size count, lib_u8 *output, lib_size capacity, lib_size *output_count)
{
    return ibmpc_hardware_chips_keyboard_admit(((ibmpc_hardware_test_chips_kbc8042_controller_fixture *)context)->keyboard,
        bytes, count, output, capacity, output_count);
}

static lib_bool ibmpc_hardware_test_chips_kbc8042_keyboard_advance(void *context, lib_u64 ticks,
    lib_status (*emit)(void *context, const lib_u8 *bytes, lib_size count),
    void *emit_context)
{
    return ibmpc_hardware_chips_keyboard_advance(((ibmpc_hardware_test_chips_kbc8042_controller_fixture *)context)->keyboard,
        ticks, emit, emit_context);
}

static void ibmpc_hardware_test_chips_kbc8042_irq(void *context, lib_bool auxiliary, lib_bool asserted)
{
    ibmpc_hardware_test_chips_kbc8042_controller_fixture *f = context;
    const lib_u8 index = auxiliary ? 1u : 0u;
    f->irq[index] = asserted;
    if (asserted) ++f->assertions[index];
    else ++f->releases[index];
}

static void ibmpc_hardware_test_chips_kbc8042_output_port(void *context, lib_u8 byte)
{
    ibmpc_hardware_test_chips_kbc8042_controller_fixture *f = context;
    f->output = byte;
    if ((byte & 1u) == 0u) ++f->reset_pulses;
}

static lib_status ibmpc_hardware_test_chips_kbc8042_create_with_extension(ibmpc_hardware_test_chips_kbc8042_controller_fixture *f,
    ibmpc_hardware_chips_kbc8042_command_extension_result (*extension)(void *context,
        lib_u8 command, lib_u8 input_port, lib_u8 command_byte,
        lib_u8 *out_data))
{
    const ibmpc_hardware_chips_kbc8042_link link = {
        .keyboard_inputs = ibmpc_hardware_test_chips_kbc8042_keyboard_inputs, .keyboard_start = ibmpc_hardware_test_chips_kbc8042_keyboard_start,
        .keyboard_take_bat = ibmpc_hardware_test_chips_kbc8042_keyboard_take_bat, .keyboard_clear_bat = ibmpc_hardware_test_chips_kbc8042_keyboard_clear_bat,
        .keyboard_cancel_parameter = ibmpc_hardware_test_chips_kbc8042_keyboard_cancel, .keyboard_write = ibmpc_hardware_test_chips_kbc8042_keyboard_write,
        .aux_write = ibmpc_hardware_test_chips_kbc8042_aux_write, .keyboard_accepted = ibmpc_hardware_test_chips_kbc8042_keyboard_accepted,
        .keyboard_admit = ibmpc_hardware_test_chips_kbc8042_keyboard_admit, .keyboard_advance = ibmpc_hardware_test_chips_kbc8042_keyboard_advance,
        .irq = ibmpc_hardware_test_chips_kbc8042_irq, .output_port = ibmpc_hardware_test_chips_kbc8042_output_port,
        .command_extension = extension, .context = f
    };
    lib_status status = ibmpc_hardware_chips_keyboard_create(&f->keyboard);
    if (status == LIB_STATUS_OK) status = ibmpc_hardware_chips_ps2mouse_create(&f->mouse);
    if (status == LIB_STATUS_OK) status = ibmpc_hardware_chips_kbc8042_create(&link, &f->controller);
    return status;
}

static lib_status ibmpc_hardware_test_chips_kbc8042_create(ibmpc_hardware_test_chips_kbc8042_controller_fixture *f)
{
    return ibmpc_hardware_test_chips_kbc8042_create_with_extension(f, ibmpc_hardware_test_chips_kbc8042_command_extension);
}

static void ibmpc_hardware_test_chips_kbc8042_destroy(ibmpc_hardware_test_chips_kbc8042_controller_fixture *f)
{
    ibmpc_hardware_chips_kbc8042_destroy(f->controller);
    f->controller = LIB_NULL;
    ibmpc_hardware_chips_keyboard_destroy(f->keyboard);
    f->keyboard = LIB_NULL;
    ibmpc_hardware_chips_ps2mouse_destroy(f->mouse);
    f->mouse = LIB_NULL;
}

static lib_bool ibmpc_hardware_test_chips_kbc8042_transport(ibmpc_hardware_test_chips_kbc8042_controller_fixture *f)
{
    ibmpc_hardware_chips_kbc8042_device *c = f->controller;
    lib_bool failed = LIB_FALSE;
    lib_u64 ticks = 0u;
    lib_u32 edges;
    ibmpc_hardware_chips_kbc8042_write_command(c, 0x20u);
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0x43u || f->irq[0] || f->irq[1];
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xadu);
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xaeu);
    failed |= !f->irq[0] || ibmpc_hardware_chips_kbc8042_read_data(c) != 0xaau || f->irq[0];
    ibmpc_hardware_chips_kbc8042_set_command_response_timing(c, 2u);
    ibmpc_hardware_chips_kbc8042_write_data(c, 0xffu);
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & 1u) != 0u;
    failed |= ibmpc_hardware_chips_kbc8042_ticks_until_event(c, &ticks) != LIB_STATUS_OK || ticks != 2u;
    ibmpc_hardware_chips_kbc8042_advance(c, 1u);
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & 1u) != 0u;
    ibmpc_hardware_chips_kbc8042_advance(c, 1u);
    edges = f->assertions[0];
    failed |= !f->irq[0] || ibmpc_hardware_chips_kbc8042_read_data(c) != 0xfau;
    failed |= f->assertions[0] != edges + 1u || !f->irq[0];
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0xaau || f->irq[0];
    ibmpc_hardware_chips_kbc8042_set_command_response_timing(c, 0u);
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xd4u);
    ibmpc_hardware_chips_kbc8042_write_data(c, 0xffu);
    failed |= !f->irq[1] || f->irq[0] || (ibmpc_hardware_chips_kbc8042_read_status(c) & 0x21u) != 0x21u;
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0xfau || !f->irq[1];
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0xaau || !f->irq[1];
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0u || f->irq[1];
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xd1u);
    ibmpc_hardware_chips_kbc8042_write_data(c, 3u);
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xfeu);
    failed |= f->reset_pulses != 1u || f->output != 3u;
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xd0u);
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 3u;
    ibmpc_hardware_chips_kbc8042_set_aux_present(c, LIB_FALSE);
    {
        const lib_u8 packet[3] = { 8u, 1u, 1u };
        failed |= ibmpc_hardware_chips_kbc8042_receive_aux_packet(c, packet) != LIB_STATUS_INVALID_STATE;
    }
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xa8u);
    failed |= ibmpc_hardware_chips_kbc8042_aux_enabled(c);
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xa9u);
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 1u;
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xaau);
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0x55u;
    ibmpc_hardware_chips_keyboard_set_typematic_timing(f->keyboard, 100u, 24u);
    /* The inhibited wire holds a make without publishing it. */
    failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_byte(c, 0x1cu) != LIB_STATUS_OK;
    failed |= f->irq[0] || (ibmpc_hardware_chips_kbc8042_read_status(c) & IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_OBF) != 0u;
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xaeu);
    ibmpc_hardware_chips_kbc8042_advance(c, 0u);
    failed |= !f->irq[0] || ibmpc_hardware_chips_kbc8042_read_data(c) != 0x1eu;

    failed |= ibmpc_hardware_chips_keyboard_get_signals(f->keyboard).repeat_bytes != 1u;
    /* A release during ADh cancels repeat before the link reopens. */
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xadu);
    failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_byte(c, 0xf0u) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_byte(c, 0x1cu) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_chips_keyboard_get_signals(f->keyboard).repeat_bytes != 0u ||
        ibmpc_hardware_chips_kbc8042_ticks_until_event(c, &ticks) != LIB_STATUS_INVALID_STATE;
    ibmpc_hardware_chips_kbc8042_advance(c, 10000u);
    failed |= f->irq[0] || (ibmpc_hardware_chips_kbc8042_read_status(c) & IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_OBF) != 0u;
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xaeu);
    for (lib_u8 i = 0u; i < 2u; ++i) {
        failed |= ibmpc_hardware_chips_kbc8042_ticks_until_event(c, &ticks) != LIB_STATUS_OK || ticks != 0u;
        ibmpc_hardware_chips_kbc8042_advance(c, 0u);
    }
    failed |= !f->irq[0] || ibmpc_hardware_chips_kbc8042_read_data(c) != 0x9eu || f->irq[0] ||
        ibmpc_hardware_chips_kbc8042_ticks_until_event(c, &ticks) != LIB_STATUS_INVALID_STATE;
    ibmpc_hardware_chips_keyboard_set_typematic_timing(f->keyboard, 0u, 0u);
    return failed;
}

static lib_bool ibmpc_hardware_test_chips_kbc8042_reset_command_byte(void)
{
    ibmpc_hardware_test_chips_kbc8042_controller_fixture fixture = {0};
    lib_bool failed = ibmpc_hardware_test_chips_kbc8042_create(&fixture) != LIB_STATUS_OK;
    if (!failed) {
        ibmpc_hardware_chips_kbc8042_set_reset_command_byte(fixture.controller, 0x65u);
        ibmpc_hardware_chips_kbc8042_reset(fixture.controller);
        ibmpc_hardware_chips_kbc8042_write_command(fixture.controller, 0x20u);
        failed |= ibmpc_hardware_chips_kbc8042_read_data(fixture.controller) != 0x65u ||
            ibmpc_hardware_chips_kbc8042_aux_enabled(fixture.controller);
        ibmpc_hardware_chips_kbc8042_write_command(fixture.controller, 0xa8u);
        failed |= !ibmpc_hardware_chips_kbc8042_aux_enabled(fixture.controller);
    }
    ibmpc_hardware_test_chips_kbc8042_destroy(&fixture);
    return failed;
}

static lib_bool ibmpc_hardware_test_chips_kbc8042_selected_command_extension(ibmpc_hardware_test_chips_kbc8042_controller_fixture *f)
{
    ibmpc_hardware_chips_kbc8042_device *c = f->controller;
    lib_u32 calls;

    if (c == LIB_NULL) return LIB_FALSE;
    ibmpc_hardware_chips_kbc8042_reset(c);
    f->irq[0] = LIB_FALSE;
    f->irq[1] = LIB_FALSE;
    calls = f->extension_calls;
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xa3u);
    if (f->extension_calls != calls + 1u ||
        (ibmpc_hardware_chips_kbc8042_read_status(c) & 0x01u) != 0u || f->irq[0] || f->irq[1]) {
        return LIB_FALSE;
    }
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xa5u);
    if (f->extension_calls != calls + 2u ||
        (ibmpc_hardware_chips_kbc8042_read_status(c) & 0x01u) != 0u || f->irq[0] || f->irq[1] ||
        ibmpc_hardware_chips_kbc8042_read_data(c) != 0xb4u ||
        (ibmpc_hardware_chips_kbc8042_read_status(c) & 0x01u) != 0u) {
        return LIB_FALSE;
    }
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xa5u);
    ibmpc_hardware_chips_kbc8042_write_data(c, 0xf2u);
    if (!f->irq[0] || ibmpc_hardware_chips_kbc8042_read_data(c) != 0xfau) return LIB_FALSE;
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xa5u);
    if (ibmpc_hardware_chips_kbc8042_read_data(c) != 0xabu ||
        ibmpc_hardware_chips_kbc8042_read_data(c) != 0x41u || f->irq[0] ||
        ibmpc_hardware_chips_kbc8042_read_data(c) == 0xb4u) return LIB_FALSE;
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xa5u);
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xaau);
    return ibmpc_hardware_chips_kbc8042_read_data(c) == 0x55u &&
        (ibmpc_hardware_chips_kbc8042_read_status(c) & 0x01u) == 0u;
}

static lib_bool ibmpc_hardware_test_chips_kbc8042_generic_commands_remain_unhandled(void)
{
    ibmpc_hardware_test_chips_kbc8042_controller_fixture fixture = {0};
    lib_bool result;

    if (ibmpc_hardware_test_chips_kbc8042_create_with_extension(&fixture, LIB_NULL) != LIB_STATUS_OK) {
        ibmpc_hardware_test_chips_kbc8042_destroy(&fixture);
        return LIB_FALSE;
    }
    ibmpc_hardware_chips_kbc8042_write_command(fixture.controller, 0xa3u);
    ibmpc_hardware_chips_kbc8042_write_command(fixture.controller, 0xa4u);
    ibmpc_hardware_chips_kbc8042_write_command(fixture.controller, 0xa5u);
    result = (ibmpc_hardware_chips_kbc8042_read_status(fixture.controller) & 0x01u) == 0u &&
        !fixture.irq[0] && !fixture.irq[1];
    ibmpc_hardware_test_chips_kbc8042_destroy(&fixture);
    return result;
}

static lib_bool ibmpc_hardware_test_chips_kbc8042_parameter_interleaving(ibmpc_hardware_test_chips_kbc8042_controller_fixture *f)
{
    static const lib_u8 commands[] = { 0xedu, 0xf0u, 0xf3u };
    static const struct {
        lib_u8 command;
        lib_bool takes_data;
        lib_u8 data;
    } interventions[] = {
        { 0x20u, LIB_FALSE, 0u }, { 0xaau, LIB_FALSE, 0u },
        { 0xabu, LIB_FALSE, 0u }, { 0xadu, LIB_FALSE, 0u },
        { 0xaeu, LIB_FALSE, 0u }, { 0xa7u, LIB_FALSE, 0u },
        { 0xa8u, LIB_FALSE, 0u }, { 0xa9u, LIB_FALSE, 0u },
        { 0xc0u, LIB_FALSE, 0u }, { 0xd0u, LIB_FALSE, 0u },
        { 0xe0u, LIB_FALSE, 0u }, { 0xfeu, LIB_FALSE, 0u },
        { 0xffu, LIB_FALSE, 0u }, { 0x60u, LIB_TRUE, 0x07u },
        { 0xd1u, LIB_TRUE, 0x03u }, { 0xd4u, LIB_TRUE, 0xf2u }
    };
    ibmpc_hardware_chips_kbc8042_device *c = f->controller;
    lib_bool failed = LIB_FALSE;
    lib_u8 topology;
    lib_size key;
    lib_size item;
    for (topology = 0u; topology < 2u; ++topology) {
        for (key = 0u; key < sizeof(commands); ++key) {
            for (item = 0u; item < sizeof(interventions) / sizeof(interventions[0]); ++item) {
                lib_u8 drain;
                ibmpc_hardware_chips_keyboard_reset(f->keyboard);
                ibmpc_hardware_chips_ps2mouse_reset(f->mouse);
                ibmpc_hardware_chips_kbc8042_set_aux_present(c, topology != 0u);
                ibmpc_hardware_chips_kbc8042_reset(c);
                ibmpc_hardware_chips_kbc8042_write_data(c, commands[key]);
                failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0xfau;
                ibmpc_hardware_chips_kbc8042_write_command(c, interventions[item].command);
                if (interventions[item].takes_data) {
                    ibmpc_hardware_chips_kbc8042_write_data(c, interventions[item].data);
                }
                for (drain = 0u; drain < 8u && (ibmpc_hardware_chips_kbc8042_read_status(c) & 1u) != 0u; ++drain) {
                    (void)ibmpc_hardware_chips_kbc8042_read_data(c);
                }
                failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & 1u) != 0u;
                ibmpc_hardware_chips_kbc8042_write_data(c, 0xeeu);
                failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & 1u) == 0u ||
                    ibmpc_hardware_chips_kbc8042_read_data(c) != 0xeeu ||
                    (ibmpc_hardware_chips_kbc8042_read_status(c) & 1u) != 0u;
            }
        }
    }
    return failed;
}

static lib_bool ibmpc_hardware_test_chips_kbc8042_packet_saturation(ibmpc_hardware_test_chips_kbc8042_controller_fixture *f)
{
    const lib_u8 packet[3] = { 8u, 2u, 3u };
    lib_bool failed = LIB_FALSE;
    lib_u8 index;
    ibmpc_hardware_chips_keyboard_reset(f->keyboard);
    ibmpc_hardware_chips_kbc8042_set_aux_present(f->controller, LIB_TRUE);
    ibmpc_hardware_chips_kbc8042_reset(f->controller);
    for (index = 0u; index < 21u; ++index) {
        failed |= ibmpc_hardware_chips_kbc8042_receive_aux_packet(f->controller, packet) != LIB_STATUS_OK;
    }
    failed |= ibmpc_hardware_chips_kbc8042_receive_aux_packet(f->controller, packet) != LIB_STATUS_INVALID_STATE;
    for (index = 0u; index < 63u; ++index) {
        failed |= (ibmpc_hardware_chips_kbc8042_read_status(f->controller) & 0x21u) != 0x21u ||
            ibmpc_hardware_chips_kbc8042_read_data(f->controller) != packet[index % 3u];
    }
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(f->controller) & 0x21u) != 0u;
    return failed;
}

static lib_bool ibmpc_hardware_test_chips_kbc8042_configuration_and_serial(ibmpc_hardware_test_chips_kbc8042_controller_fixture *f)
{
    static const lib_u8 pin_values[] = {0u, 3u, 0xa5u, 0xffu};
    const lib_u8 keys[] = {0x1cu, 0x32u};
    const lib_u8 overflow[IBMPC_HARDWARE_CHIPS_KBC8042_KEYBOARD_SERIAL_CAPACITY + 1u] = {0};
    ibmpc_hardware_chips_kbc8042_device *c = f->controller;
    lib_u64 ticks = 0u;
    lib_bool failed = LIB_FALSE;
    ibmpc_hardware_chips_keyboard_reset(f->keyboard);
    ibmpc_hardware_chips_kbc8042_reset(c);
    for (lib_size i = 0u; i < sizeof(pin_values); ++i) {
        ibmpc_hardware_chips_kbc8042_set_input_port(c, pin_values[i]);
        ibmpc_hardware_chips_kbc8042_write_command(c, 0xc0u);
        failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != pin_values[i];
        ibmpc_hardware_chips_kbc8042_set_test_inputs(c, pin_values[i]);
        ibmpc_hardware_chips_kbc8042_write_command(c, 0xe0u);
        failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != (pin_values[i] & 3u);
    }
    ibmpc_hardware_chips_kbc8042_set_reset_output_port(c, 3u);
    ibmpc_hardware_chips_kbc8042_set_reset_system_flag(c, LIB_TRUE);
    ibmpc_hardware_chips_kbc8042_set_command_response_status_polls(c, 2u);
    ibmpc_hardware_chips_kbc8042_reset(c);
    failed |= f->output != 3u;
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_SYS) == 0u;
    ibmpc_hardware_chips_kbc8042_set_reset_system_flag(c, LIB_FALSE);
    ibmpc_hardware_chips_kbc8042_reset(c);
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_SYS) != 0u;
    ibmpc_hardware_chips_kbc8042_write_command(c, 0x20u);
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & 1u) != 0u;
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & 1u) != 0u;
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & 1u) == 0u || ibmpc_hardware_chips_kbc8042_read_data(c) != 0x43u;
    ibmpc_hardware_chips_kbc8042_set_command_response_status_polls(c, 0u);
    ibmpc_hardware_chips_kbc8042_set_serial_delivery_timing(c, 3u);
    ibmpc_hardware_chips_kbc8042_reset(c); /* Configured serial delay survives reset. */
    failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_bytes(c, LIB_NULL, 1u) != LIB_STATUS_INVALID_ARGUMENT;
    failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_bytes(c, LIB_NULL, 0u) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_bytes(c, keys, sizeof(keys)) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_bytes(c, overflow, sizeof(overflow)) != LIB_STATUS_NO_MEMORY;
    failed |= ibmpc_hardware_chips_kbc8042_ticks_until_event(c, &ticks) != LIB_STATUS_OK || ticks != 3u;
    ibmpc_hardware_chips_kbc8042_advance(c, 2u);
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & 1u) != 0u;
    ibmpc_hardware_chips_kbc8042_advance(c, 1u);
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0x1eu;
    ibmpc_hardware_chips_kbc8042_advance(c, 3u);
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0x30u || (ibmpc_hardware_chips_kbc8042_read_status(c) & 1u) != 0u;
    ibmpc_hardware_chips_kbc8042_set_serial_delivery_timing(c, 0u);
    return failed;
}

static lib_bool ibmpc_hardware_test_chips_kbc8042_response_delay_then_status_poll(ibmpc_hardware_test_chips_kbc8042_controller_fixture *f)
{
    ibmpc_hardware_chips_kbc8042_device *c = f->controller;
    lib_bool failed = LIB_FALSE;

    ibmpc_hardware_chips_kbc8042_set_command_response_timing(c, 2u);
    ibmpc_hardware_chips_kbc8042_set_command_response_status_polls(c, 1u);

    ibmpc_hardware_chips_keyboard_reset(f->keyboard);
    ibmpc_hardware_chips_ps2mouse_reset(f->mouse);
    ibmpc_hardware_chips_kbc8042_reset(c);
    failed |= !ibmpc_hardware_chips_keyboard_start(f->keyboard);
    ibmpc_hardware_chips_kbc8042_write_command(c, 0x20u);
    ibmpc_hardware_chips_kbc8042_advance(c, 1u);
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & 1u) != 0u;
    ibmpc_hardware_chips_kbc8042_advance(c, 1u);
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & 1u) != 0u;
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & 1u) == 0u ||
        ibmpc_hardware_chips_kbc8042_read_data(c) != 0x43u;
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0xaau;

    ibmpc_hardware_chips_keyboard_reset(f->keyboard);
    ibmpc_hardware_chips_kbc8042_reset(c);
    ibmpc_hardware_chips_kbc8042_write_data(c, 0xf2u);
    ibmpc_hardware_chips_kbc8042_advance(c, 2u);
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & 1u) != 0u;
    failed |= !f->irq[0] || ibmpc_hardware_chips_kbc8042_read_data(c) != 0xfau ||
        ibmpc_hardware_chips_kbc8042_read_data(c) != 0xabu ||
        ibmpc_hardware_chips_kbc8042_read_data(c) != 0x41u;

    ibmpc_hardware_chips_ps2mouse_reset(f->mouse);
    ibmpc_hardware_chips_kbc8042_reset(c);
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xd4u);
    ibmpc_hardware_chips_kbc8042_write_data(c, 0xf2u);
    ibmpc_hardware_chips_kbc8042_advance(c, 2u);
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & 1u) != 0u;
    failed |= !f->irq[1] || (ibmpc_hardware_chips_kbc8042_read_status(c) & 0x21u) != 0x21u ||
        ibmpc_hardware_chips_kbc8042_read_data(c) != 0xfau || ibmpc_hardware_chips_kbc8042_read_data(c) != 0u;

    ibmpc_hardware_chips_kbc8042_set_command_response_timing(c, 0u);
    ibmpc_hardware_chips_kbc8042_set_command_response_status_polls(c, 0u);
    return failed;
}

static lib_bool ibmpc_hardware_test_chips_kbc8042_response_deadline_matches_publishability(ibmpc_hardware_test_chips_kbc8042_controller_fixture *f)
{
    const lib_u8 keys[] = { 0x1cu, 0x32u };
    const lib_u8 packet[3] = { 8u, 2u, 3u };
    ibmpc_hardware_chips_kbc8042_device *c = f->controller;
    lib_u64 ticks = 0u;
    lib_bool failed = LIB_FALSE;
    lib_u8 index;

    ibmpc_hardware_chips_kbc8042_set_command_response_timing(c, 0u);
    ibmpc_hardware_chips_kbc8042_set_command_response_status_polls(c, 0u);
    ibmpc_hardware_chips_kbc8042_set_serial_delivery_timing(c, 3u);
    ibmpc_hardware_chips_keyboard_reset(f->keyboard);
    ibmpc_hardware_chips_kbc8042_reset(c);
    failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_bytes(c, keys, sizeof(keys)) !=
        LIB_STATUS_OK;
    ibmpc_hardware_chips_kbc8042_write_command(c, 0x20u);
    f->observations = 0u;
    failed |= ibmpc_hardware_chips_kbc8042_ticks_until_event(c, &ticks) != LIB_STATUS_OK ||
        ticks != 3u;
    failed |= f->observations != 1u;
    ibmpc_hardware_chips_kbc8042_advance(c, 2u);
    failed |= ibmpc_hardware_chips_kbc8042_ticks_until_event(c, &ticks) != LIB_STATUS_OK ||
        ticks != 1u;
    ibmpc_hardware_chips_kbc8042_advance(c, 1u);
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0x1eu ||
        ibmpc_hardware_chips_kbc8042_ticks_until_event(c, &ticks) != LIB_STATUS_OK || ticks != 3u;
    ibmpc_hardware_chips_kbc8042_advance(c, 3u);
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0x30u ||
        ibmpc_hardware_chips_kbc8042_read_data(c) != 0x43u;

    ibmpc_hardware_chips_keyboard_reset(f->keyboard);
    ibmpc_hardware_chips_kbc8042_reset(c);
    failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_bytes(c, keys, sizeof(keys)) !=
        LIB_STATUS_OK;
    ibmpc_hardware_chips_kbc8042_write_data(c, 0xf5u);
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & 1u) == 0u ||
        ibmpc_hardware_chips_kbc8042_read_data(c) != 0xfau;

    ibmpc_hardware_chips_kbc8042_set_serial_delivery_timing(c, 0u);
    ibmpc_hardware_chips_kbc8042_set_command_response_timing(c, 2u);
    ibmpc_hardware_chips_keyboard_reset(f->keyboard);
    ibmpc_hardware_chips_kbc8042_reset(c);
    f->observations = 0u;
    failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_byte(c, 0x1cu) != LIB_STATUS_OK;
    failed |= f->observations != 1u;
    ibmpc_hardware_chips_kbc8042_write_command(c, 0x20u);
    failed |= ibmpc_hardware_chips_kbc8042_ticks_until_event(c, &ticks) != LIB_STATUS_OK ||
        ticks != 2u;
    ibmpc_hardware_chips_kbc8042_advance(c, 2u);
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0x1eu ||
        ibmpc_hardware_chips_kbc8042_read_data(c) != 0x43u;

    ibmpc_hardware_chips_kbc8042_set_command_response_timing(c, 0u);
    ibmpc_hardware_chips_kbc8042_reset(c);
    for (index = 0u; index < 21u; ++index) {
        failed |= ibmpc_hardware_chips_kbc8042_receive_aux_packet(c, packet) != LIB_STATUS_OK;
    }
    ibmpc_hardware_chips_kbc8042_write_command(c, 0x20u);
    ibmpc_hardware_chips_kbc8042_write_command(c, 0x20u);
    failed |= ibmpc_hardware_chips_kbc8042_ticks_until_event(c, &ticks) != LIB_STATUS_INVALID_STATE;

    ibmpc_hardware_chips_kbc8042_set_command_response_timing(c, 0u);
    ibmpc_hardware_chips_kbc8042_set_command_response_status_polls(c, 0u);
    ibmpc_hardware_chips_kbc8042_set_serial_delivery_timing(c, 0u);
    return failed;
}

static lib_bool ibmpc_hardware_test_chips_kbc8042_status_latches(ibmpc_hardware_test_chips_kbc8042_controller_fixture *f)
{
    ibmpc_hardware_chips_kbc8042_device *c = f->controller;
    lib_bool failed = LIB_FALSE;
    ibmpc_hardware_chips_keyboard_reset(f->keyboard);
    ibmpc_hardware_chips_kbc8042_set_aux_present(c, LIB_TRUE);
    ibmpc_hardware_chips_kbc8042_reset(c);
    ibmpc_hardware_chips_kbc8042_set_input_port(c, 0u);
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_INHIBIT) == 0u;
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xc0u);
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) &
        (IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_CD | IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_INHIBIT)) != IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_CD;
    ibmpc_hardware_chips_kbc8042_set_input_port(c, 0x80u);
    /* A queued successor is not yet the current output-buffer byte. */
    ibmpc_hardware_chips_kbc8042_write_command(c, 0x20u);
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_INHIBIT) != 0u;
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0u;
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) &
        (IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_CD | IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_INHIBIT)) != (IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_CD | IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_INHIBIT);
    ibmpc_hardware_chips_kbc8042_set_input_port(c, 0u);
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_INHIBIT) == 0u;
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0x43u;
    /* Reading status/data does not change the last input-port provenance. */
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_CD) == 0u;
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xd1u);
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_CD) == 0u;
    ibmpc_hardware_chips_kbc8042_write_data(c, 3u);
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_CD) != 0u;
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xe0u);
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_CD) == 0u;
    (void)ibmpc_hardware_chips_kbc8042_read_data(c);
    ibmpc_hardware_chips_kbc8042_reset(c);
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_CD) != 0u;
    return failed;
}

static lib_bool ibmpc_hardware_test_chips_kbc8042_command_personalities(ibmpc_hardware_test_chips_kbc8042_controller_fixture *f)
{
    ibmpc_hardware_chips_kbc8042_device *c = f->controller;
    lib_bool failed = LIB_FALSE;
    for (lib_u8 scenario = 0u; scenario < 8u; ++scenario) {
        lib_bool auxiliary = scenario >= 4u;
        lib_u8 bits = (lib_u8)((scenario % 4u) * 0x20u);
        lib_u8 command = (auxiliary ? 3u : 1u) | bits;
        lib_bool translated = (bits & 0x40u) != 0u &&
            (auxiliary || (bits & 0x20u) == 0u);
        ibmpc_hardware_chips_keyboard_reset(f->keyboard);
        ibmpc_hardware_chips_kbc8042_set_aux_present(c, auxiliary);
        ibmpc_hardware_chips_kbc8042_reset(c);
        ibmpc_hardware_chips_kbc8042_write_command(c, 0x60u);
        ibmpc_hardware_chips_kbc8042_write_data(c, command);
        ibmpc_hardware_chips_kbc8042_write_command(c, 0x20u);
        failed |= f->irq[0] != !auxiliary || f->irq[1];
        failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != command || f->irq[0];
        failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_byte(c, 0x1cu) != LIB_STATUS_OK;
        failed |= !f->irq[0] || ibmpc_hardware_chips_kbc8042_read_data(c) != (translated ? 0x1eu : 0x1cu);
        ibmpc_hardware_chips_kbc8042_write_data(c, 0xf2u);
        failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0xfau;
        failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0xabu;
        failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != (translated ? 0x41u : 0x83u);
        if (!auxiliary) {
            ibmpc_hardware_chips_kbc8042_write_command(c, 0xa7u);
            ibmpc_hardware_chips_kbc8042_write_command(c, 0xa8u);
            ibmpc_hardware_chips_kbc8042_write_command(c, 0x20u);
            failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != command;
        }
    }
    return failed;
}

static lib_bool ibmpc_hardware_test_chips_kbc8042_native_repeat_transport(ibmpc_hardware_test_chips_kbc8042_controller_fixture *f)
{
    const lib_u8 make[] = { 0xe0u, 0x75u };
    const lib_u8 released[] = { 0xe0u, 0xf0u, 0x75u };
    const lib_u8 malformed[] = { 0xe0u, 0xf0u, 0xf0u };
    ibmpc_hardware_chips_kbc8042_device *c = f->controller;
    lib_u64 ticks;
    lib_bool failed = LIB_FALSE;

    ibmpc_hardware_chips_keyboard_reset(f->keyboard);
    ibmpc_hardware_chips_kbc8042_reset(c);
    ibmpc_hardware_chips_kbc8042_set_command_response_timing(c, 0u);
    ibmpc_hardware_chips_kbc8042_set_command_response_status_polls(c, 0u);
    ibmpc_hardware_chips_kbc8042_set_serial_delivery_timing(c, 0u);
    ibmpc_hardware_chips_keyboard_set_typematic_timing(f->keyboard, 100u, 24u);
    ibmpc_hardware_chips_kbc8042_write_command(c, 0x60u);
    ibmpc_hardware_chips_kbc8042_write_data(c, 1u); /* Observe native Set 2, without translation. */
    failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_bytes(c, make, sizeof(make)) != LIB_STATUS_OK;
    failed |= !f->irq[0] || ibmpc_hardware_chips_kbc8042_read_data(c) != 0xe0u;
    failed |= !f->irq[0] || ibmpc_hardware_chips_kbc8042_read_data(c) != 0x75u || f->irq[0];
    ibmpc_hardware_chips_kbc8042_advance(c, 25u);
    ibmpc_hardware_chips_kbc8042_set_input_port(c, 0u);
    ibmpc_hardware_chips_kbc8042_advance(c, 10000u);
    failed |= ibmpc_hardware_chips_kbc8042_ticks_until_event(c, &ticks) != LIB_STATUS_INVALID_STATE;
    failed |= !ibmpc_hardware_test_chips_support_repeat_due_in(f->keyboard, 75u);
    ibmpc_hardware_chips_kbc8042_set_input_port(c, 0x80u);
    failed |= ibmpc_hardware_chips_kbc8042_ticks_until_event(c, &ticks) != LIB_STATUS_OK || ticks != 75u;
    ibmpc_hardware_chips_kbc8042_advance(c, 75u);
    failed |= !f->irq[0] || ibmpc_hardware_chips_kbc8042_read_data(c) != 0xe0u;
    failed |= !f->irq[0] || ibmpc_hardware_chips_kbc8042_read_data(c) != 0x75u || f->irq[0];
    failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_bytes(c, malformed, sizeof(malformed)) !=
        LIB_STATUS_INVALID_ARGUMENT || f->irq[0];
    failed |= !ibmpc_hardware_test_chips_support_repeat_due_in(f->keyboard, 24u);

    /* One OBF byte plus the entire serial backlog: rejection cannot cancel
     * the repeat or accept the break prefix. Freeing room accepts it once. */
    for (lib_size index = 0u; index <= IBMPC_HARDWARE_CHIPS_KBC8042_KEYBOARD_SERIAL_CAPACITY; ++index) {
        failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_byte(c, 0x14u) != LIB_STATUS_OK;
    }
    failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_bytes(c, released, sizeof(released)) != LIB_STATUS_NO_MEMORY;
    failed |= ibmpc_hardware_chips_keyboard_get_signals(f->keyboard).repeat_bytes != 2u;
    ibmpc_hardware_chips_kbc8042_advance(c, 10000u);
    failed |= ibmpc_hardware_chips_kbc8042_ticks_until_event(c, &ticks) != LIB_STATUS_INVALID_STATE;
    failed |= !ibmpc_hardware_test_chips_support_repeat_due_in(f->keyboard, 24u);
    for (lib_size index = 0u; index < sizeof(released); ++index) {
        failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0x14u;
    }
    failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_bytes(c, released, sizeof(released)) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_chips_keyboard_get_signals(f->keyboard).repeat_bytes != 0u;
    for (lib_size index = sizeof(released); index <= IBMPC_HARDWARE_CHIPS_KBC8042_KEYBOARD_SERIAL_CAPACITY; ++index) {
        failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0x14u;
    }
    for (lib_size index = 0u; index < sizeof(released); ++index) {
        failed |= !f->irq[0] || ibmpc_hardware_chips_kbc8042_read_data(c) != released[index];
    }
    failed |= f->irq[0] || (ibmpc_hardware_chips_kbc8042_read_status(c) & 1u) != 0u;
    ibmpc_hardware_chips_keyboard_set_typematic_timing(f->keyboard, LIB_UINT32_MAX, LIB_UINT32_MAX);
    failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_bytes(c, make, sizeof(make)) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0xe0u || ibmpc_hardware_chips_kbc8042_read_data(c) != 0x75u;
    failed |= ibmpc_hardware_chips_kbc8042_ticks_until_event(c, &ticks) != LIB_STATUS_OK ||
        ticks != LIB_UINT32_MAX;
    ibmpc_hardware_chips_kbc8042_advance(c, LIB_UINT32_MAX - 1u);
    failed |= ibmpc_hardware_chips_kbc8042_ticks_until_event(c, &ticks) != LIB_STATUS_OK || ticks != 1u;
    return failed;
}

static lib_bool ibmpc_hardware_test_chips_kbc8042_keyboard_output_clear(ibmpc_hardware_test_chips_kbc8042_controller_fixture *f)
{
    static const lib_u8 commands[] = { 0xf0u, 0xf4u, 0xf5u, 0xf6u };
    static const lib_u8 buffered[] = { 0x14u, 0x14u };
    ibmpc_hardware_chips_kbc8042_device *c = f->controller;
    lib_bool failed = LIB_FALSE;

    for (lib_u8 timed = 0u; timed < 2u; ++timed) {
        for (lib_size index = 0u; index < sizeof(commands); ++index) {
            ibmpc_hardware_chips_keyboard_reset(f->keyboard);
            ibmpc_hardware_chips_kbc8042_reset(c);
            ibmpc_hardware_chips_kbc8042_set_command_response_timing(c, 0u);
            ibmpc_hardware_chips_kbc8042_set_command_response_status_polls(c, 0u);
            ibmpc_hardware_chips_kbc8042_set_serial_delivery_timing(c, 0u);
            ibmpc_hardware_chips_kbc8042_write_command(c, 0x60u);
            ibmpc_hardware_chips_kbc8042_write_data(c, 1u);
            failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_byte(c, 0x1cu) != LIB_STATUS_OK;
            ibmpc_hardware_chips_kbc8042_set_serial_delivery_timing(c, timed != 0u ? 3u : 0u);
            failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_bytes(c, buffered, sizeof(buffered)) != LIB_STATUS_OK;
            failed |= c->data.keyboard_serial_count != sizeof(buffered);
            ibmpc_hardware_chips_kbc8042_write_data(c, commands[index]);
            failed |= c->data.keyboard_serial_count != 0u ||
                c->data.serial_delivery_remaining_ticks != 0u;
            /* Keyboard clear cannot retract output already owned by KBC. */
            failed |= !f->irq[0] || ibmpc_hardware_chips_kbc8042_read_data(c) != 0x1cu;
            failed |= !f->irq[0] || ibmpc_hardware_chips_kbc8042_read_data(c) != 0xfau;
            failed |= f->irq[0] || (ibmpc_hardware_chips_kbc8042_read_status(c) & IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_OBF) != 0u;
            ibmpc_hardware_chips_kbc8042_advance(c, 3u);
            failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_OBF) != 0u;
        }
    }
    /* A translated break prefix already consumed by KBC must also be reset. */
    ibmpc_hardware_chips_keyboard_reset(f->keyboard);
    ibmpc_hardware_chips_kbc8042_reset(c);
    ibmpc_hardware_chips_kbc8042_set_serial_delivery_timing(c, 0u);
    failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_byte(c, 0xf0u) != LIB_STATUS_OK;
    failed |= !c->data.set2_break_pending;
    ibmpc_hardware_chips_kbc8042_write_data(c, 0xf4u);
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0xfau;
    failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_byte(c, 0x1cu) != LIB_STATUS_OK;
    failed |= !f->irq[0] || ibmpc_hardware_chips_kbc8042_read_data(c) != 0x1eu || f->irq[0];
    return failed;
}

static lib_bool ibmpc_hardware_test_chips_kbc8042_initialization_clears_controller_stream(ibmpc_hardware_test_chips_kbc8042_controller_fixture *f)
{
    static const lib_u8 pending_commands[] = {0x60u, 0xd1u, 0xd4u};
    static const lib_u8 prefixes[] = {0xf0u, 0xe1u};
    ibmpc_hardware_chips_kbc8042_device *c = f->controller;
    lib_bool failed = LIB_FALSE;

    for (lib_u8 topology = 0u; topology < 2u; ++topology) {
        for (lib_size pending = 0u; pending < sizeof(pending_commands); ++pending) {
            for (lib_size prefix = 0u; prefix < sizeof(prefixes); ++prefix) {
                ibmpc_hardware_chips_keyboard_reset(f->keyboard);
                ibmpc_hardware_chips_kbc8042_set_aux_present(c, topology != 0u);
                ibmpc_hardware_chips_kbc8042_reset(c);
                ibmpc_hardware_chips_kbc8042_set_command_response_timing(c, 0u);
                ibmpc_hardware_chips_kbc8042_set_command_response_status_polls(c, 0u);
                ibmpc_hardware_chips_kbc8042_set_serial_delivery_timing(c, 0u);
                ibmpc_hardware_chips_kbc8042_write_command(c, 0xadu);
                ibmpc_hardware_chips_kbc8042_write_command(c, 0xaeu);
                failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0xaau;
                failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_byte(c, prefixes[prefix]) !=
                    LIB_STATUS_OK;
                failed |= !c->data.set2_break_pending && c->data.set2_pause_count == 0u;
                ibmpc_hardware_chips_kbc8042_set_serial_delivery_timing(c, 3u);
                failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_byte(c, 0x14u) != LIB_STATUS_OK;
                ibmpc_hardware_chips_kbc8042_write_command(c, pending_commands[pending]);
                ibmpc_hardware_chips_kbc8042_write_command(c, 0xaau);
                failed |= c->data.pending_write != IBMPC_HARDWARE_CHIPS_KBC8042_PENDING_NONE ||
                    c->data.keyboard_serial_count != 0u ||
                    c->data.serial_delivery_remaining_ticks != 0u ||
                    c->data.set2_break_pending || c->data.set2_pause_count != 0u;
                failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0x55u || f->irq[0] || f->irq[1];
                ibmpc_hardware_chips_kbc8042_write_data(c, 0xeeu);
                failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0xeeu;
                /* Controller initialization does not reset the keyboard endpoint. */
                ibmpc_hardware_chips_kbc8042_write_data(c, 0xf4u);
                failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0xfau;
                ibmpc_hardware_chips_kbc8042_write_command(c, 0xaeu);
                failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_byte(c, 0x1cu) != LIB_STATUS_OK;
                ibmpc_hardware_chips_kbc8042_advance(c, 3u);
                failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0x1eu;
                failed |= (ibmpc_hardware_chips_kbc8042_read_status(c) & IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_OBF) != 0u;
            }
        }
    }
    ibmpc_hardware_chips_kbc8042_set_serial_delivery_timing(c, 0u);
    return failed;
}

static lib_bool ibmpc_hardware_test_chips_kbc8042_set3_suppression_and_capacity(ibmpc_hardware_test_chips_kbc8042_controller_fixture *f)
{
    static const lib_u8 a_break[] = { 0xf0u, 0x1cu };
    static const lib_u8 control_break[] = { 0xf0u, 0x14u };
    ibmpc_hardware_chips_kbc8042_device *c = f->controller;
    lib_bool failed = LIB_FALSE;
    ibmpc_hardware_chips_keyboard_reset(f->keyboard);
    ibmpc_hardware_chips_kbc8042_reset(c);
    ibmpc_hardware_chips_kbc8042_set_serial_delivery_timing(c, 0u);
    ibmpc_hardware_chips_kbc8042_set_command_response_timing(c, 0u);
    ibmpc_hardware_chips_kbc8042_set_command_response_status_polls(c, 0u);
    ibmpc_hardware_chips_kbc8042_write_data(c, 0xf0u);
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0xfau;
    ibmpc_hardware_chips_kbc8042_write_data(c, 3u);
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0xfau;
    ibmpc_hardware_chips_keyboard_set_typematic_timing(f->keyboard, 100u, 24u);
    failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_byte(c, 0x1cu) != LIB_STATUS_OK;
    for (lib_size index = 0u; index < IBMPC_HARDWARE_CHIPS_KBC8042_KEYBOARD_SERIAL_CAPACITY; ++index)
        failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_byte(c, 0x14u) != LIB_STATUS_OK;
    /* A suppressed release needs no backlog slot and still cancels repeat. */
    failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_bytes(c, a_break, sizeof(a_break)) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_chips_keyboard_get_signals(f->keyboard).repeat_bytes != 0u;
    failed |= c->data.keyboard_serial_count != IBMPC_HARDWARE_CHIPS_KBC8042_KEYBOARD_SERIAL_CAPACITY;
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0x1cu;
    ibmpc_hardware_chips_kbc8042_write_data(c, 0xfau);
    /* The prior read promoted one controller-owned Ctrl byte; clear preserves it. */
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0x14u;
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0xfau;
    for (lib_size index = 0u; index <= IBMPC_HARDWARE_CHIPS_KBC8042_KEYBOARD_SERIAL_CAPACITY; ++index)
        failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_byte(c, 0x14u) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_bytes(c, control_break, sizeof(control_break)) !=
        LIB_STATUS_NO_MEMORY || ibmpc_hardware_chips_keyboard_get_signals(f->keyboard).repeat_bytes != 1u;
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0x14u;
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0x14u;
    failed |= ibmpc_hardware_chips_kbc8042_receive_keyboard_bytes(c, control_break, sizeof(control_break)) !=
        LIB_STATUS_OK || ibmpc_hardware_chips_keyboard_get_signals(f->keyboard).repeat_bytes != 0u;
    for (lib_size index = 2u; index <= IBMPC_HARDWARE_CHIPS_KBC8042_KEYBOARD_SERIAL_CAPACITY; ++index)
        failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0x14u;
    failed |= ibmpc_hardware_chips_kbc8042_read_data(c) != 0xf0u || ibmpc_hardware_chips_kbc8042_read_data(c) != 0x14u;
    failed |= f->irq[0] || (ibmpc_hardware_chips_kbc8042_read_status(c) & IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_OBF) != 0u;
    return failed;
}

static lib_bool ibmpc_hardware_test_chips_kbc8042_output_pulses(ibmpc_hardware_test_chips_kbc8042_controller_fixture *f)
{
    static const lib_u8 latches[] = {0x03u, 0x05u, 0x09u, 0x0fu};
    ibmpc_hardware_chips_kbc8042_device *c = f->controller;
    lib_bool failed = LIB_FALSE;
    for (lib_u32 duration = 0u; duration <= 3u; duration += 3u) {
        ibmpc_hardware_chips_kbc8042_set_output_pulse_timing(c, duration);
        for (lib_size index = 0u; index < sizeof(latches); ++index) {
            for (lib_u32 command = 0xf0u; command <= 0xffu; ++command) {
                lib_u64 ticks = 0u;
                const lib_u8 mask = (lib_u8)(~command & 0x0fu);
                const lib_u8 latch = latches[index];
                ibmpc_hardware_chips_keyboard_reset(f->keyboard);
                ibmpc_hardware_chips_kbc8042_reset(c);
                ibmpc_hardware_chips_kbc8042_write_command(c, 0xd1u);
                ibmpc_hardware_chips_kbc8042_write_data(c, latch);
                f->reset_pulses = 0u;
                ibmpc_hardware_chips_kbc8042_write_command(c, (lib_u8)command);
                failed |= f->reset_pulses != ((mask & 1u) != 0u ? 1u : 0u);
                failed |= c->data.output_port != latch;
                if (duration != 0u && mask != 0u) {
                    failed |= f->output != (lib_u8)(latch & ~mask);
                    failed |= ibmpc_hardware_chips_kbc8042_ticks_until_event(c, &ticks) != LIB_STATUS_OK ||
                        ticks != duration;
                    ibmpc_hardware_chips_kbc8042_advance(c, duration - 1u);
                    failed |= f->output != (lib_u8)(latch & ~mask);
                    failed |= ibmpc_hardware_chips_kbc8042_ticks_until_event(c, &ticks) != LIB_STATUS_OK || ticks != 1u;
                    ibmpc_hardware_chips_kbc8042_advance(c, 1u);
                }
                failed |= f->output != latch ||
                    ibmpc_hardware_chips_kbc8042_ticks_until_event(c, &ticks) != LIB_STATUS_INVALID_STATE;
            }
        }
    }
    ibmpc_hardware_chips_kbc8042_set_output_pulse_timing(c, 3u);
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xfdu);
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xd1u);
    ibmpc_hardware_chips_kbc8042_write_data(c, 0x07u);
    failed |= f->output != 0x05u;
    ibmpc_hardware_chips_kbc8042_advance(c, 3u);
    failed |= f->output != 0x07u;
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xfdu);
    ibmpc_hardware_chips_kbc8042_advance(c, 1u);
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xfbu);
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xffu);
    failed |= f->output != 0x01u;
    ibmpc_hardware_chips_kbc8042_advance(c, 2u);
    failed |= f->output != 0x01u;
    ibmpc_hardware_chips_kbc8042_advance(c, 1u);
    failed |= f->output != 0x07u;
    ibmpc_hardware_chips_kbc8042_write_command(c, 0xfdu);
    ibmpc_hardware_chips_kbc8042_reset(c);
    failed |= f->output != c->reset_output_port || c->data.output_pulse_mask != 0u ||
        c->data.output_pulse_ticks != 3u;
    ibmpc_hardware_chips_kbc8042_set_output_pulse_timing(c, 0u);
    return failed;
}

static lib_bool ibmpc_hardware_test_chips_kbc8042_output_read_retention(ibmpc_hardware_test_chips_kbc8042_controller_fixture *fixture)
{
    ibmpc_hardware_chips_kbc8042_device *controller = fixture->controller;
    lib_bool failed = LIB_FALSE;

    ibmpc_hardware_chips_kbc8042_reset(controller);
    ibmpc_hardware_chips_kbc8042_set_output_read_retention(controller, LIB_TRUE);
    ibmpc_hardware_chips_kbc8042_write_command(controller, 0xaau);
    failed |= ibmpc_hardware_chips_kbc8042_read_data(controller) != 0x55u;
    failed |= (ibmpc_hardware_chips_kbc8042_read_status(controller) & 1u) != 0u ||
        ibmpc_hardware_chips_kbc8042_read_data(controller) != 0x55u || fixture->irq[0] || fixture->irq[1];
    ibmpc_hardware_chips_kbc8042_reset(controller);
    failed |= ibmpc_hardware_chips_kbc8042_read_data(controller) != 0u;
    ibmpc_hardware_chips_kbc8042_write_command(controller, 0xaau);
    failed |= ibmpc_hardware_chips_kbc8042_read_data(controller) != 0x55u ||
        ibmpc_hardware_chips_kbc8042_read_data(controller) != 0x55u;
    ibmpc_hardware_chips_kbc8042_set_output_read_retention(controller, LIB_FALSE);
    return failed || ibmpc_hardware_chips_kbc8042_read_data(controller) != 0u;
}

int main(void)
{
    ibmpc_hardware_test_chips_kbc8042_controller_fixture fixture = { 0 };
    lib_bool failed;
    if (ibmpc_hardware_test_chips_kbc8042_create(&fixture) != LIB_STATUS_OK) {
        ibmpc_hardware_test_chips_kbc8042_destroy(&fixture);
        return 1;
    }
    fixture.observations = 0u;
    fixture.bat_takes = 0u;
    for (lib_u32 step = 0u; step < 1000u; ++step) {
        ibmpc_hardware_chips_kbc8042_advance(fixture.controller, step % 7u);
    }
    failed = fixture.observations != 1000u || fixture.bat_takes != 0u ||
        fixture.irq[0] || fixture.irq[1];
    failed |= !ibmpc_hardware_chips_keyboard_start(fixture.keyboard);
    ibmpc_hardware_chips_kbc8042_advance(fixture.controller, 0u);
    failed |= fixture.bat_takes != 1u ||
        ibmpc_hardware_chips_kbc8042_read_data(fixture.controller) != 0xaau;
    ibmpc_hardware_chips_keyboard_reset(fixture.keyboard);
    ibmpc_hardware_chips_kbc8042_reset(fixture.controller);
    failed |= ibmpc_hardware_test_chips_kbc8042_transport(&fixture);
    failed |= ibmpc_hardware_test_chips_kbc8042_reset_command_byte();
    failed |= !ibmpc_hardware_test_chips_kbc8042_selected_command_extension(&fixture);
    failed |= !ibmpc_hardware_test_chips_kbc8042_generic_commands_remain_unhandled();
    failed |= ibmpc_hardware_test_chips_kbc8042_parameter_interleaving(&fixture);
    failed |= ibmpc_hardware_test_chips_kbc8042_packet_saturation(&fixture);
    failed |= ibmpc_hardware_test_chips_kbc8042_configuration_and_serial(&fixture);
    failed |= ibmpc_hardware_test_chips_kbc8042_response_delay_then_status_poll(&fixture);
    failed |= ibmpc_hardware_test_chips_kbc8042_response_deadline_matches_publishability(&fixture);
    failed |= ibmpc_hardware_test_chips_kbc8042_status_latches(&fixture);
    failed |= ibmpc_hardware_test_chips_kbc8042_command_personalities(&fixture);
    failed |= ibmpc_hardware_test_chips_kbc8042_native_repeat_transport(&fixture);
    failed |= ibmpc_hardware_test_chips_kbc8042_keyboard_output_clear(&fixture);
    failed |= ibmpc_hardware_test_chips_kbc8042_initialization_clears_controller_stream(&fixture);
    failed |= ibmpc_hardware_test_chips_kbc8042_set3_suppression_and_capacity(&fixture);
    failed |= ibmpc_hardware_test_chips_kbc8042_output_pulses(&fixture);
    failed |= ibmpc_hardware_test_chips_kbc8042_output_read_retention(&fixture);
    ibmpc_hardware_test_chips_kbc8042_destroy(&fixture);
    failed |= fixture.irq[0] || fixture.irq[1];
    return failed ? 1 : 0;
}
