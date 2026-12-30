#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "x86-core-base/machine/trace_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"

lib_status ibmpc_hardware_board_base_initialize_clocks(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_clock_plan *plan)
{
    if (x86_core_base_machine_clock_domain_initialize(&board->dma_clock,
            &plan->dma) != LIB_STATUS_OK ||
        x86_core_base_machine_clock_domain_initialize(&board->pit_clock,
            &plan->pit) != LIB_STATUS_OK ||
        x86_core_base_machine_clock_domain_initialize(&board->auxiliary_pit_clock,
            &plan->auxiliary_pit) != LIB_STATUS_OK ||
        x86_core_base_machine_clock_domain_initialize(&board->rtc_clock,
            &plan->rtc) != LIB_STATUS_OK ||
        x86_core_base_machine_clock_domain_initialize(&board->vadp_clock,
            &plan->vadp) != LIB_STATUS_OK ||
        x86_core_base_machine_clock_domain_initialize(&board->kbc_clock,
            &plan->kbc) != LIB_STATUS_OK) return LIB_STATUS_INVALID_ARGUMENT;
    return LIB_STATUS_OK;
}

void ibmpc_hardware_board_base_reset_clocks(void *owner)
{
    ibmpc_hardware_board_base_state *board = owner;
    board->pit_projected_due[0] = 0u;
    board->pit_projected_due[1] = 0u;
    board->pit_advanced_through_tick = LIB_UINT64_MAX;
    x86_core_base_machine_clock_domain_reset(&board->dma_clock);
    x86_core_base_machine_clock_domain_reset(&board->pit_clock);
    x86_core_base_machine_clock_domain_reset(&board->auxiliary_pit_clock);
    x86_core_base_machine_clock_domain_reset(&board->rtc_clock);
    x86_core_base_machine_clock_domain_reset(&board->vadp_clock);
    x86_core_base_machine_clock_domain_reset(&board->kbc_clock);
}

lib_u64 ibmpc_hardware_board_base_dma_ticks(void *owner, lib_u64 source_ticks)
{
    ibmpc_hardware_board_base_state *board = owner;
    if (board == LIB_NULL) return 0u;
    return x86_core_base_machine_clock_domain_advance(&board->dma_clock, source_ticks);
}

lib_bool ibmpc_hardware_board_base_dma_request(void *owner)
{
    const ibmpc_hardware_board_base_state *board = owner;
    if (board == LIB_NULL) return LIB_FALSE;
    return ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma);
}

void ibmpc_hardware_board_base_dma_advance(void *owner, lib_u64 dma_ticks)
{
    ibmpc_hardware_board_base_state *board = owner;
    if (board == LIB_NULL) return;
    ibmpc_hardware_board_base_dma_advance_transaction(board->shared_dma,
        board->core, dma_ticks);
}

void ibmpc_hardware_board_base_before_internal_advance(void *owner,
    lib_u64 source_ticks, lib_u64 due_tick)
{
    ibmpc_hardware_board_base_state *board = owner;
    lib_u64 primary_ticks;
    lib_u64 auxiliary_ticks;

    if (board == LIB_NULL || source_ticks == 0u) return;
    board->pit_advanced_through_tick = LIB_UINT64_MAX;
    primary_ticks = x86_core_base_machine_clock_domain_advance(&board->pit_clock,
        source_ticks);
    auxiliary_ticks = board->auxiliary_pit != LIB_NULL ?
        x86_core_base_machine_clock_domain_advance(&board->auxiliary_pit_clock,
            source_ticks) : 0u;
    if (primary_ticks != 0u) ibmpc_hardware_chips_pit825x_advance(board->shared_pit, primary_ticks);
    if (auxiliary_ticks != 0u) ibmpc_hardware_chips_pit825x_advance(board->auxiliary_pit, auxiliary_ticks);
    board->pit_advanced_through_tick = due_tick;
    if (primary_ticks != 0u) {
        x86_core_base_machine_trace_record(board->core, IBMPC_HARDWARE_BOARD_BASE_TRACE_PIT_ADVANCE,
            0u, (lib_u32)primary_ticks, 0u);
    }
    if (board->profile_binding.advance != LIB_NULL)
        board->profile_binding.advance(board->profile_binding.context,
            source_ticks, due_tick);
    ibmpc_hardware_board_base_pic_refresh_pending(board->shared_pic_master,
        board->shared_pic_slave);
    x86_core_base_machine_trace_record(board->core, IBMPC_HARDWARE_BOARD_BASE_TRACE_PIC_REFRESH,
        0u, 0u, 0u);

    /* Newly ready media cannot enter the PIC arbitration already completed at
     * this tick; preserve the board's existing readiness boundary. */
    if (board->fdc_configured) {
        ibmpc_hardware_board_base_fdc_advance_at(board->fdc, due_tick);
        x86_core_base_machine_trace_record(board->core, IBMPC_HARDWARE_BOARD_BASE_TRACE_FDC_ADVANCE,
            0u, 0u, 0u);
    }
    if (board->hdc_configured) {
        ibmpc_hardware_board_base_hdc_advance_at(board->hdc, due_tick);
        x86_core_base_machine_trace_record(board->core, IBMPC_HARDWARE_BOARD_BASE_TRACE_HDC_ADVANCE,
            0u, 0u, 0u);
    }
}

lib_bool ibmpc_hardware_board_base_pic_pending(void *owner)
{
    ibmpc_hardware_board_base_state *board = owner;
    if (board == LIB_NULL) return LIB_FALSE;
    return ibmpc_hardware_board_base_pic_scan_interrupt(board->shared_pic_master,
        board->shared_pic_slave) ? LIB_TRUE : LIB_FALSE;
}

lib_u8 ibmpc_hardware_board_base_pic_acknowledge(void *owner)
{
    ibmpc_hardware_board_base_state *board = owner;
    if (board == LIB_NULL) return 0u;
    return ibmpc_hardware_board_base_pic_get_interrupt(board->shared_pic_master,
        board->shared_pic_slave);
}

/* Input and video follow Core's readiness phase. Presentation only consumes
 * copied snapshots outside this guest-time advancement. */
void ibmpc_hardware_board_base_after_internal_advance(void *owner,
    lib_u64 source_ticks, lib_u64 due_tick)
{
    ibmpc_hardware_board_base_state *board = owner;
    lib_u64 rtc_ticks;
    lib_u64 kbc_ticks;
    lib_u64 vadp_ticks;

    (void)due_tick;
    if (board == LIB_NULL || source_ticks == 0u) return;
    rtc_ticks = x86_core_base_machine_clock_domain_advance(&board->rtc_clock, source_ticks);
    if (board->rtc_cmos_configured && rtc_ticks != 0u) {
        ibmpc_hardware_chips_rtc146818_advance(board->shared_rtc, rtc_ticks);
    }
    x86_core_base_machine_trace_record(board->core, IBMPC_HARDWARE_BOARD_BASE_TRACE_RTC_ADVANCE,
        0u, (lib_u32)rtc_ticks, 0u);
    kbc_ticks = x86_core_base_machine_clock_domain_advance(&board->kbc_clock, source_ticks);
    if (board->keyboard_topology == IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI) {
        board->keyboard_binding->advance(board->xt_keyboard, source_ticks);
    } else if (board->keyboard_topology != IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_NONE) {
        ibmpc_hardware_board_at_kbc_advance(board->shared_kbc, kbc_ticks);
    }
    ibmpc_hardware_board_base_pic_advance(board->shared_pic_master, board->shared_pic_slave,
        source_ticks);
    x86_core_base_machine_trace_record(board->core, IBMPC_HARDWARE_BOARD_BASE_TRACE_KBC_ADVANCE,
        0u, (lib_u32)kbc_ticks, 0u);
    if (board->shared_vadp != LIB_NULL) {
        vadp_ticks = x86_core_base_machine_clock_domain_advance(&board->vadp_clock,
            source_ticks);
        ibmpc_hardware_board_base_vadp_advance(board->shared_vadp, vadp_ticks);
        x86_core_base_machine_trace_record(board->core, IBMPC_HARDWARE_BOARD_BASE_TRACE_VADP_ADVANCE,
            0u, (lib_u32)vadp_ticks, 0u);
    }
}
