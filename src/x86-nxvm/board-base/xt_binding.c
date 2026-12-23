#include "x86-nxvm/board-base/xt_binding_interface.h"
#include "x86-nxvm/board-base/machine_board_state.h"
#include "x86-nxvm/chips/xtkeyboard/xtkeyboard_interface.h"

static lib_u64 x86_nxvm_board_xt_keyboard_duration(lib_u64 rate, lib_u32 us)
{
    lib_u64 whole = (rate / 1000000u) * us;
    lib_u64 fraction = (rate % 1000000u) * us;
    return whole + fraction / 1000000u + (fraction % 1000000u != 0u);
}

static lib_status x86_nxvm_board_xt_keyboard_deliver(void *owner, lib_u8 byte)
{
    return x86_nxvm_board_xt_ppi_keyboard_receive_device_byte(owner, byte);
}

static void x86_nxvm_board_xt_keyboard_lines(void *owner,
    lib_u8 clock_held, lib_u8 clear_asserted)
{
    x86_xt_keyboard_set_lines(owner, clock_held, clear_asserted);
}

static void x86_nxvm_board_xt_keyboard_released(void *owner)
{
    x86_xt_keyboard_receiver_ready(owner);
}

static lib_u8 x86_nxvm_board_xt_ppi_request_nmi(void *owner)
{
    x86_core_machine *machine = (x86_core_machine *)owner;

    return x86_core_machine_signal_nmi(machine);
}

static void x86_nxvm_board_xt_ppi_update_speaker(void *owner,
    lib_u8 timer_gate, lib_u8 data_enabled)
{
    x86_nxvm_board_speaker_set_gate(owner,
        (timer_gate ? 0x01u : 0u) | (data_enabled ? 0x02u : 0u));
}

static lib_bool x86_nxvm_board_xt_ppi_timer_output(void *owner)
{
    const x86_nxvm_board_state *board = owner;
    return x86_pit_get_output(board->shared_pit, 2u);
}

lib_status x86_nxvm_board_set_xt_ppi_fault_input(x86_nxvm_board_state *board,
    x86_nxvm_board_xt_ppi_fault_input input, lib_i32 asserted)
{
    if (board == LIB_NULL || !x86_core_machine_mutable_operation_is_allowed(board->core) ||
        board->keyboard_topology != X86_NXVM_BOARD_KEYBOARD_TOPOLOGY_XT_PPI) {
        return LIB_STATUS_INVALID_STATE;
    }
    return x86_nxvm_board_xt_ppi_keyboard_set_fault_input(board->xt_ppi_keyboard,
        input, asserted);
}

static lib_bool xt_valid(const void *settings)
{
    return x86_nxvm_board_xt_ppi_keyboard_config_is_valid(settings);
}

static lib_status xt_create(x86_nxvm_board_state *board,
    const x86_nxvm_board_config *config)
{
    lib_status status = x86_nxvm_board_xt_ppi_keyboard_create(
        config->keyboard_settings, board->core, &board->xt_ppi_keyboard);
    if (status != LIB_STATUS_OK) return status;
    const lib_u64 rate = config->time_axis.ticks_per_second;
    const x86_xt_keyboard_timing timing = {
        x86_nxvm_board_xt_keyboard_duration(rate, 12500u),
        x86_nxvm_board_xt_keyboard_duration(rate, 300000u),
        x86_nxvm_board_xt_keyboard_duration(rate, 60u),
        x86_nxvm_board_xt_keyboard_duration(rate, 25u),
        /* L2 nominal 83-key repeat model, not enhanced-keyboard timing. */
        x86_nxvm_board_xt_keyboard_duration(rate, 500000u),
        x86_nxvm_board_xt_keyboard_duration(rate, 100000u)
    };
    return x86_xt_keyboard_create(&timing,
        x86_nxvm_board_xt_keyboard_deliver, board->xt_ppi_keyboard,
        &board->xt_keyboard);
}

static lib_status xt_wire(x86_nxvm_board_state *board,
    const x86_nxvm_board_config *config)
{
    const x86_nxvm_board_xt_ppi_keyboard_config *settings = config->keyboard_settings;
    x86_pit_set_output(board->shared_pit, 2u, x86_nxvm_board_speaker_timer_output, board);
    x86_nxvm_board_speaker_set_gate(board, 0u);
    lib_status status = x86_nxvm_board_pic_irq_source_bind(&board->keyboard_irq1_source,
        board->shared_pic_master, board->shared_pic_slave, settings->irq);
    if (status != LIB_STATUS_OK) return status;
    x86_nxvm_board_xt_ppi_keyboard_bind_irq(board->xt_ppi_keyboard,
        x86_nxvm_board_pic_timer_output, board->keyboard_irq1_source);
    x86_nxvm_board_xt_ppi_keyboard_bind_nmi(board->xt_ppi_keyboard,
        x86_nxvm_board_xt_ppi_request_nmi, board->core);
    x86_nxvm_board_xt_ppi_keyboard_bind_speaker(board->xt_ppi_keyboard,
        x86_nxvm_board_xt_ppi_update_speaker, board);
    x86_nxvm_board_xt_ppi_keyboard_bind_timer_output(board->xt_ppi_keyboard,
        x86_nxvm_board_xt_ppi_timer_output, board);
    x86_nxvm_board_xt_ppi_keyboard_bind_keyboard_observer(board->xt_ppi_keyboard,
        x86_nxvm_board_xt_keyboard_lines, board->xt_keyboard,
        x86_nxvm_board_xt_keyboard_released);
    return LIB_STATUS_OK;
}

static void xt_reset(x86_nxvm_board_state *board)
{
    x86_nxvm_board_xt_ppi_keyboard_reset(board->xt_ppi_keyboard);
    x86_xt_keyboard_reset(board->xt_keyboard);
}

static void xt_destroy(x86_nxvm_board_state *board)
{
    x86_xt_keyboard_destroy(board->xt_keyboard);
    x86_nxvm_board_xt_ppi_keyboard_destroy(board->xt_ppi_keyboard);
}

const x86_nxvm_board_keyboard_binding x86_nxvm_board_xt_binding = {
    xt_valid, xt_create, xt_wire, xt_reset, xt_destroy,
    x86_xt_keyboard_receive_native_bytes, x86_xt_keyboard_advance,
    x86_xt_keyboard_ticks_until_event, x86_nxvm_board_xt_ppi_keyboard_refresh_nmi
};
