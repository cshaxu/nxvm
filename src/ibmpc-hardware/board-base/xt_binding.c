#include "ibmpc-hardware/board-base/xt_binding_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "ibmpc-hardware/chips/xtkeyboard/xtkeyboard_interface.h"

static lib_u64 ibmpc_hardware_board_base_xt_keyboard_duration(lib_u64 rate, lib_u32 us)
{
    lib_u64 whole = (rate / 1000000u) * us;
    lib_u64 fraction = (rate % 1000000u) * us;
    return whole + fraction / 1000000u + (fraction % 1000000u != 0u);
}

static lib_status ibmpc_hardware_board_base_xt_keyboard_deliver(void *owner, lib_u8 byte)
{
    return ibmpc_hardware_board_xt_ppi_keyboard_receive_device_byte(owner, byte);
}

static void ibmpc_hardware_board_base_xt_keyboard_lines(void *owner,
    lib_u8 clock_held, lib_u8 clear_asserted)
{
    ibmpc_hardware_chips_xtkeyboard_set_lines(owner, clock_held, clear_asserted);
}

static void ibmpc_hardware_board_base_xt_keyboard_released(void *owner)
{
    ibmpc_hardware_chips_xtkeyboard_receiver_ready(owner);
}

static lib_u8 ibmpc_hardware_board_base_xt_ppi_request_nmi(void *owner)
{
    x86_core_base_machine_context *machine = (x86_core_base_machine_context *)owner;

    return x86_core_base_machine_signal_nmi(machine);
}

static void ibmpc_hardware_board_base_xt_ppi_update_speaker(void *owner,
    lib_u8 timer_gate, lib_u8 data_enabled)
{
    ibmpc_hardware_board_base_speaker_set_gate(owner,
        (timer_gate ? 0x01u : 0u) | (data_enabled ? 0x02u : 0u));
}

static lib_bool ibmpc_hardware_board_base_xt_ppi_timer_output(void *owner)
{
    const ibmpc_hardware_board_base_state *board = owner;
    return ibmpc_hardware_chips_pit825x_get_output(board->shared_pit, 2u);
}

lib_status ibmpc_hardware_board_base_set_xt_ppi_fault_input(ibmpc_hardware_board_base_state *board,
    ibmpc_hardware_board_xt_ppi_fault_input input, lib_i32 asserted)
{
    if (board == LIB_NULL || !x86_core_base_machine_mutable_operation_is_allowed(board->core) ||
        board->keyboard_topology != IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI) {
        return LIB_STATUS_INVALID_STATE;
    }
    return ibmpc_hardware_board_xt_ppi_keyboard_set_fault_input(board->xt_ppi_keyboard,
        input, asserted);
}

static lib_bool ibmpc_hardware_board_base_xt_valid(const void *settings)
{
    return ibmpc_hardware_board_xt_ppi_keyboard_config_is_valid(settings);
}

static lib_status ibmpc_hardware_board_base_xt_create(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_config *config)
{
    lib_status status = ibmpc_hardware_board_xt_ppi_keyboard_create(
        config->keyboard_settings, board->core, &board->xt_ppi_keyboard);
    if (status != LIB_STATUS_OK) return status;
    const lib_u64 rate = config->time_axis.ticks_per_second;
    const ibmpc_hardware_chips_xtkeyboard_timing timing = {
        ibmpc_hardware_board_base_xt_keyboard_duration(rate, 12500u),
        ibmpc_hardware_board_base_xt_keyboard_duration(rate, 300000u),
        ibmpc_hardware_board_base_xt_keyboard_duration(rate, 60u),
        ibmpc_hardware_board_base_xt_keyboard_duration(rate, 25u),
        /* L2 nominal 83-key repeat model, not enhanced-keyboard timing. */
        ibmpc_hardware_board_base_xt_keyboard_duration(rate, 500000u),
        ibmpc_hardware_board_base_xt_keyboard_duration(rate, 100000u)
    };
    return ibmpc_hardware_chips_xtkeyboard_create(&timing,
        ibmpc_hardware_board_base_xt_keyboard_deliver, board->xt_ppi_keyboard,
        &board->xt_keyboard);
}

static lib_status ibmpc_hardware_board_base_xt_wire(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_config *config)
{
    const ibmpc_hardware_board_xt_ppi_keyboard_config *settings = config->keyboard_settings;
    ibmpc_hardware_chips_pit825x_set_output(board->shared_pit, 2u, ibmpc_hardware_board_base_speaker_timer_output, board);
    ibmpc_hardware_board_base_speaker_set_gate(board, 0u);
    lib_status status = ibmpc_hardware_board_base_pic_irq_source_bind(&board->keyboard_irq1_source,
        board->shared_pic_master, board->shared_pic_slave, settings->irq);
    if (status != LIB_STATUS_OK) return status;
    ibmpc_hardware_board_xt_ppi_keyboard_bind_irq(board->xt_ppi_keyboard,
        ibmpc_hardware_board_base_pic_timer_output, board->keyboard_irq1_source);
    ibmpc_hardware_board_xt_ppi_keyboard_bind_nmi(board->xt_ppi_keyboard,
        ibmpc_hardware_board_base_xt_ppi_request_nmi, board->core);
    ibmpc_hardware_board_xt_ppi_keyboard_bind_speaker(board->xt_ppi_keyboard,
        ibmpc_hardware_board_base_xt_ppi_update_speaker, board);
    ibmpc_hardware_board_xt_ppi_keyboard_bind_timer_output(board->xt_ppi_keyboard,
        ibmpc_hardware_board_base_xt_ppi_timer_output, board);
    ibmpc_hardware_board_xt_ppi_keyboard_bind_keyboard_observer(board->xt_ppi_keyboard,
        ibmpc_hardware_board_base_xt_keyboard_lines, board->xt_keyboard,
        ibmpc_hardware_board_base_xt_keyboard_released);
    return LIB_STATUS_OK;
}

static void ibmpc_hardware_board_base_xt_reset(ibmpc_hardware_board_base_state *board)
{
    ibmpc_hardware_board_xt_ppi_keyboard_reset(board->xt_ppi_keyboard);
    ibmpc_hardware_chips_xtkeyboard_reset(board->xt_keyboard);
}

static void ibmpc_hardware_board_base_xt_destroy(ibmpc_hardware_board_base_state *board)
{
    ibmpc_hardware_chips_xtkeyboard_destroy(board->xt_keyboard);
    ibmpc_hardware_board_xt_ppi_keyboard_destroy(board->xt_ppi_keyboard);
}

const ibmpc_hardware_board_base_keyboard_binding ibmpc_hardware_board_base_xt_binding = {
    ibmpc_hardware_board_base_xt_valid, ibmpc_hardware_board_base_xt_create, ibmpc_hardware_board_base_xt_wire, ibmpc_hardware_board_base_xt_reset, ibmpc_hardware_board_base_xt_destroy,
    ibmpc_hardware_chips_xtkeyboard_receive_native_bytes, ibmpc_hardware_chips_xtkeyboard_advance,
    ibmpc_hardware_chips_xtkeyboard_ticks_until_event, ibmpc_hardware_board_xt_ppi_keyboard_refresh_nmi
};
