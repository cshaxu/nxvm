#include "lib/types/memory_interface.h"

#include "ibmpc-hardware/board-xt/xt_ppi_keyboard.h"

lib_status ibmpc_hardware_board_xt_ppi_keyboard_create(
    const ibmpc_hardware_board_xt_ppi_keyboard_config *config, x86_core_base_machine_context *machine,
    ibmpc_hardware_board_xt_ppi_keyboard **out_keyboard)
{
    ibmpc_hardware_board_xt_ppi_keyboard *keyboard;
    lib_status status;
    if (out_keyboard == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_keyboard = LIB_NULL;
    if (machine == LIB_NULL || !ibmpc_hardware_board_xt_ppi_keyboard_config_is_valid(config))
        return LIB_STATUS_INVALID_ARGUMENT;
    keyboard = lib_allocate_zero(1u, sizeof(*keyboard));
    if (keyboard == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    status = ibmpc_hardware_board_xt_ppi_keyboard_initialize(keyboard, config, machine);
    if (status != LIB_STATUS_OK) {
        lib_release(keyboard);
        return status;
    }
    *out_keyboard = keyboard;
    return LIB_STATUS_OK;
}

void ibmpc_hardware_board_xt_ppi_keyboard_destroy(ibmpc_hardware_board_xt_ppi_keyboard *keyboard)
{
    ibmpc_hardware_board_xt_ppi_keyboard_finalize(keyboard);
    lib_release(keyboard);
}

#define IBMPC_HARDWARE_BOARD_XT_PPI_PORT_B_CLOCK_NOT_HELD 0x40u
#define IBMPC_HARDWARE_BOARD_XT_PPI_PORT_B_CLEAR_KEYBOARD 0x80u
#define IBMPC_HARDWARE_BOARD_XT_PPI_PORT_B_DISABLE_RAM_PARITY 0x10u
#define IBMPC_HARDWARE_BOARD_XT_PPI_PORT_B_DISABLE_IO_CHECK 0x20u
#define IBMPC_HARDWARE_BOARD_XT_PPI_PORT_C_IO_CHECK 0x40u
#define IBMPC_HARDWARE_BOARD_XT_PPI_PORT_C_TIMER_OUTPUT 0x20u
#define IBMPC_HARDWARE_BOARD_XT_PPI_PORT_C_RAM_PARITY 0x80u

static ibmpc_hardware_chips_ppi8255_pins ibmpc_hardware_board_xt_ppi_port_b(
    const ibmpc_hardware_board_xt_ppi_keyboard *keyboard)
{
    ibmpc_hardware_chips_ppi8255_pins pins = {0u, 0u};
    if (keyboard != LIB_NULL) ibmpc_hardware_chips_ppi8255_output(keyboard->ppi, 1u, &pins);
    return pins;
}

static lib_u8 ibmpc_hardware_board_xt_ppi_keyboard_port_c_input(
    const ibmpc_hardware_board_xt_ppi_keyboard *keyboard)
{
    lib_u8 value = (ibmpc_hardware_board_xt_ppi_port_b(keyboard).latch & 0x08u) != 0u ?
        keyboard->config.switches_high & 0x0fu : keyboard->config.switches_low & 0x0fu;
    if (keyboard->timer_output != LIB_NULL &&
        keyboard->timer_output(keyboard->timer_output_owner)) {
        value |= IBMPC_HARDWARE_BOARD_XT_PPI_PORT_C_TIMER_OUTPUT;
    }
    if (keyboard->io_check_asserted) value |= IBMPC_HARDWARE_BOARD_XT_PPI_PORT_C_IO_CHECK;
    if (keyboard->ram_parity_asserted) value |= IBMPC_HARDWARE_BOARD_XT_PPI_PORT_C_RAM_PARITY;
    return value;
}

static lib_bool ibmpc_hardware_board_xt_ppi_keyboard_nmi_pending(
    const ibmpc_hardware_board_xt_ppi_keyboard *keyboard)
{
    ibmpc_hardware_chips_ppi8255_pins pins = ibmpc_hardware_board_xt_ppi_port_b(keyboard);
    if (pins.output_mask != 0xffu) return LIB_FALSE;
    return (keyboard->io_check_asserted &&
        (pins.latch & IBMPC_HARDWARE_BOARD_XT_PPI_PORT_B_DISABLE_IO_CHECK) == 0u) ||
        (keyboard->ram_parity_asserted &&
        (pins.latch & IBMPC_HARDWARE_BOARD_XT_PPI_PORT_B_DISABLE_RAM_PARITY) == 0u);
}

void ibmpc_hardware_board_xt_ppi_keyboard_refresh_nmi(ibmpc_hardware_board_xt_ppi_keyboard *keyboard)
{
    if (keyboard == LIB_NULL) return;
    if (!ibmpc_hardware_board_xt_ppi_keyboard_nmi_pending(keyboard)) {
        keyboard->nmi_signaled = LIB_FALSE;
    } else if (!keyboard->nmi_signaled && keyboard->nmi_request != LIB_NULL &&
        keyboard->nmi_request(keyboard->nmi_owner)) {
        keyboard->nmi_signaled = LIB_TRUE;
    }
}

static lib_bool ibmpc_hardware_board_xt_ppi_keyboard_delivery_enabled(
    const ibmpc_hardware_board_xt_ppi_keyboard *keyboard)
{
    ibmpc_hardware_chips_ppi8255_pins pins = ibmpc_hardware_board_xt_ppi_port_b(keyboard);
    return pins.output_mask == 0xffu &&
        (pins.latch & (IBMPC_HARDWARE_BOARD_XT_PPI_PORT_B_CLOCK_NOT_HELD |
        IBMPC_HARDWARE_BOARD_XT_PPI_PORT_B_CLEAR_KEYBOARD)) ==
            IBMPC_HARDWARE_BOARD_XT_PPI_PORT_B_CLOCK_NOT_HELD;
}

static void ibmpc_hardware_board_xt_ppi_keyboard_publish_speaker(
    ibmpc_hardware_board_xt_ppi_keyboard *keyboard)
{
    ibmpc_hardware_chips_ppi8255_pins pins;
    if (keyboard == LIB_NULL || keyboard->speaker_update == LIB_NULL) return;
    pins = ibmpc_hardware_board_xt_ppi_port_b(keyboard);
    pins.latch &= pins.output_mask;
    keyboard->speaker_update(keyboard->speaker_owner,
        (pins.latch & 0x01u) != 0u, (pins.latch & 0x02u) != 0u);
}

static void ibmpc_hardware_board_xt_ppi_keyboard_deassert_irq(
    ibmpc_hardware_board_xt_ppi_keyboard *keyboard)
{
    if (keyboard == LIB_NULL || !keyboard->irq1_asserted) return;
    if (keyboard->irq != LIB_NULL) keyboard->irq(keyboard->irq_owner, LIB_FALSE);
    keyboard->irq1_asserted = LIB_FALSE;
}

static void ibmpc_hardware_board_xt_ppi_keyboard_publish_lines(ibmpc_hardware_board_xt_ppi_keyboard *keyboard)
{
    ibmpc_hardware_chips_ppi8255_pins pins;
    if (keyboard->line_observer == LIB_NULL) return;
    pins = ibmpc_hardware_board_xt_ppi_port_b(keyboard);
    pins.latch &= pins.output_mask;
    keyboard->line_observer(keyboard->line_observer_owner,
        (pins.latch & IBMPC_HARDWARE_BOARD_XT_PPI_PORT_B_CLOCK_NOT_HELD) == 0u,
        (pins.latch & IBMPC_HARDWARE_BOARD_XT_PPI_PORT_B_CLEAR_KEYBOARD) != 0u);
}

static void ibmpc_hardware_board_xt_ppi_keyboard_clear_byte(
    ibmpc_hardware_board_xt_ppi_keyboard *keyboard)
{
    if (keyboard == LIB_NULL) return;
    keyboard->byte_ready = LIB_FALSE;
    ibmpc_hardware_board_xt_ppi_keyboard_deassert_irq(keyboard);
    if (keyboard->byte_released != LIB_NULL) {
        keyboard->byte_released(keyboard->byte_released_owner);
    }
}

static lib_status ibmpc_hardware_board_xt_ppi_keyboard_read(void *owner,
    lib_u16 port, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)tick;
    ibmpc_hardware_board_xt_ppi_keyboard *keyboard = owner;
    lib_u8 input = 0u, value = 0u;
    lib_status status;

    if (keyboard == LIB_NULL || out_value == LIB_NULL ||
        port < keyboard->config.port_a || port > keyboard->config.control_port) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (port == keyboard->config.port_a) input = keyboard->byte_ready ? keyboard->current_byte : 0u;
    else if (port == keyboard->config.port_c) input = ibmpc_hardware_board_xt_ppi_keyboard_port_c_input(keyboard);
    status = ibmpc_hardware_chips_ppi8255_read(keyboard->ppi, (lib_u8)(port - keyboard->config.port_a), input, &value);
    if (status == LIB_STATUS_OK) *out_value = value;
    return status;
}

static lib_status ibmpc_hardware_board_xt_ppi_keyboard_write(void *owner,
    lib_u16 port, lib_u8 access_bytes, lib_u32 value)
{
    ibmpc_hardware_board_xt_ppi_keyboard *keyboard = owner;
    lib_u8 byte = (lib_u8)value;
    lib_status status;

    (void)access_bytes;
    if (keyboard == LIB_NULL || port < keyboard->config.port_a ||
        port > keyboard->config.control_port) return LIB_STATUS_INVALID_ARGUMENT;
    status = ibmpc_hardware_chips_ppi8255_write(keyboard->ppi, (lib_u8)(port - keyboard->config.port_a), byte);
    if (status != LIB_STATUS_OK) return status;
    if (port == keyboard->config.port_b || port == keyboard->config.control_port) {
        ibmpc_hardware_chips_ppi8255_pins pins = ibmpc_hardware_board_xt_ppi_port_b(keyboard);
        ibmpc_hardware_board_xt_ppi_keyboard_publish_speaker(keyboard);
        if (port == keyboard->config.port_b &&
            (pins.latch & pins.output_mask & IBMPC_HARDWARE_BOARD_XT_PPI_PORT_B_CLEAR_KEYBOARD) != 0u) {
            ibmpc_hardware_board_xt_ppi_keyboard_clear_byte(keyboard);
        }
        ibmpc_hardware_board_xt_ppi_keyboard_publish_lines(keyboard);
        ibmpc_hardware_board_xt_ppi_keyboard_refresh_nmi(keyboard);
    }
    return LIB_STATUS_OK;
}

lib_i32 ibmpc_hardware_board_xt_ppi_keyboard_config_is_valid(
    const ibmpc_hardware_board_xt_ppi_keyboard_config *config)
{
    return config != LIB_NULL && config->port_a <= 0xfffcu &&
        config->port_b == config->port_a + 1u &&
        config->port_c == config->port_a + 2u &&
        config->control_port == config->port_a + 3u && config->irq < 16u;
}

lib_status ibmpc_hardware_board_xt_ppi_keyboard_initialize(
    ibmpc_hardware_board_xt_ppi_keyboard *keyboard,
    const ibmpc_hardware_board_xt_ppi_keyboard_config *config, x86_core_base_machine_context *machine)
{
    x86_core_base_machine_port_route routes[4];
    lib_size index;
    lib_status status;

    if (keyboard == LIB_NULL || machine == LIB_NULL ||
        !ibmpc_hardware_board_xt_ppi_keyboard_config_is_valid(config)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    status = ibmpc_hardware_chips_ppi8255_create(&keyboard->ppi);
    if (status != LIB_STATUS_OK) return status;
    for (index = 0u; index < 4u; ++index) {
        routes[index] = (x86_core_base_machine_port_route) {
            (lib_u16)(config->port_a + index),
            ibmpc_hardware_board_xt_ppi_keyboard_read,
            ibmpc_hardware_board_xt_ppi_keyboard_write, keyboard, LIB_FALSE, 0u};
    }
    status = x86_core_base_machine_install_port_routes(machine, routes, 4u);
    if (status != LIB_STATUS_OK) {
        ibmpc_hardware_chips_ppi8255_destroy(keyboard->ppi);
        keyboard->ppi = LIB_NULL;
        return status;
    }
    keyboard->config = *config;
    ibmpc_hardware_board_xt_ppi_keyboard_reset(keyboard);
    return LIB_STATUS_OK;
}

void ibmpc_hardware_board_xt_ppi_keyboard_bind_irq(ibmpc_hardware_board_xt_ppi_keyboard *keyboard,
    ibmpc_hardware_board_xt_ppi_irq_line irq, void *owner)
{
    if (keyboard == LIB_NULL) return;
    keyboard->irq = irq;
    keyboard->irq_owner = owner;
}

void ibmpc_hardware_board_xt_ppi_keyboard_bind_nmi(ibmpc_hardware_board_xt_ppi_keyboard *keyboard,
    ibmpc_hardware_board_xt_ppi_nmi_request request, void *owner)
{
    if (keyboard == LIB_NULL) return;
    keyboard->nmi_request = request;
    keyboard->nmi_owner = owner;
    ibmpc_hardware_board_xt_ppi_keyboard_refresh_nmi(keyboard);
}

void ibmpc_hardware_board_xt_ppi_keyboard_bind_speaker(ibmpc_hardware_board_xt_ppi_keyboard *keyboard,
    ibmpc_hardware_board_xt_ppi_speaker_update update, void *owner)
{
    if (keyboard == LIB_NULL) return;
    keyboard->speaker_update = update;
    keyboard->speaker_owner = owner;
    ibmpc_hardware_board_xt_ppi_keyboard_publish_speaker(keyboard);
}

void ibmpc_hardware_board_xt_ppi_keyboard_bind_keyboard_observer(
    ibmpc_hardware_board_xt_ppi_keyboard *keyboard, ibmpc_hardware_board_xt_ppi_line_observer observer,
    void *owner, ibmpc_hardware_board_xt_ppi_byte_released released)
{
    if (keyboard == LIB_NULL) return;
    keyboard->line_observer = observer;
    keyboard->line_observer_owner = owner;
    keyboard->byte_released = released;
    keyboard->byte_released_owner = owner;
    ibmpc_hardware_board_xt_ppi_keyboard_publish_lines(keyboard);
}

void ibmpc_hardware_board_xt_ppi_keyboard_bind_timer_output(ibmpc_hardware_board_xt_ppi_keyboard *keyboard,
    lib_bool (*output)(void *owner), void *owner)
{
    if (keyboard == LIB_NULL) return;
    keyboard->timer_output = output;
    keyboard->timer_output_owner = owner;
}

void ibmpc_hardware_board_xt_ppi_keyboard_reset(ibmpc_hardware_board_xt_ppi_keyboard *keyboard)
{
    if (keyboard == LIB_NULL) return;
    ibmpc_hardware_board_xt_ppi_keyboard_deassert_irq(keyboard);
    ibmpc_hardware_chips_ppi8255_reset(keyboard->ppi);
    keyboard->current_byte = 0u;
    keyboard->byte_ready = LIB_FALSE;
    keyboard->io_check_asserted = LIB_FALSE;
    keyboard->ram_parity_asserted = LIB_FALSE;
    keyboard->nmi_signaled = LIB_FALSE;
    ibmpc_hardware_board_xt_ppi_keyboard_publish_speaker(keyboard);
    ibmpc_hardware_board_xt_ppi_keyboard_publish_lines(keyboard);
}

void ibmpc_hardware_board_xt_ppi_keyboard_finalize(ibmpc_hardware_board_xt_ppi_keyboard *keyboard)
{
    if (keyboard == LIB_NULL) return;
    keyboard->line_observer = LIB_NULL;
    keyboard->line_observer_owner = LIB_NULL;
    ibmpc_hardware_board_xt_ppi_keyboard_reset(keyboard);
    ibmpc_hardware_chips_ppi8255_destroy(keyboard->ppi);
    keyboard->ppi = LIB_NULL;
    keyboard->nmi_request = LIB_NULL;
    keyboard->nmi_owner = LIB_NULL;
    keyboard->speaker_update = LIB_NULL;
    keyboard->speaker_owner = LIB_NULL;
    keyboard->timer_output = LIB_NULL;
    keyboard->timer_output_owner = LIB_NULL;
    keyboard->byte_released = LIB_NULL;
    keyboard->byte_released_owner = LIB_NULL;
}

lib_status ibmpc_hardware_board_xt_ppi_keyboard_set_fault_input(
    ibmpc_hardware_board_xt_ppi_keyboard *keyboard, ibmpc_hardware_board_xt_ppi_fault_input input,
    lib_i32 asserted)
{
    if (keyboard == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (input == IBMPC_HARDWARE_BOARD_XT_PPI_FAULT_IO_CHECK) {
        keyboard->io_check_asserted = asserted ? LIB_TRUE : LIB_FALSE;
    } else if (input == IBMPC_HARDWARE_BOARD_XT_PPI_FAULT_RAM_PARITY) {
        keyboard->ram_parity_asserted = asserted ? LIB_TRUE : LIB_FALSE;
    } else return LIB_STATUS_INVALID_ARGUMENT;
    ibmpc_hardware_board_xt_ppi_keyboard_refresh_nmi(keyboard);
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_board_xt_ppi_keyboard_receive_device_byte(
    ibmpc_hardware_board_xt_ppi_keyboard *keyboard, lib_u8 native_byte)
{
    if (keyboard == LIB_NULL || keyboard->byte_ready ||
        !ibmpc_hardware_board_xt_ppi_keyboard_delivery_enabled(keyboard)) {
        return LIB_STATUS_INVALID_STATE;
    }
    keyboard->current_byte = native_byte;
    keyboard->byte_ready = LIB_TRUE;
    if (keyboard->irq != LIB_NULL) keyboard->irq(keyboard->irq_owner, LIB_TRUE);
    keyboard->irq1_asserted = LIB_TRUE;
    return LIB_STATUS_OK;
}
