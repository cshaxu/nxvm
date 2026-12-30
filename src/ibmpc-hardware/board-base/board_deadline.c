#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "ibmpc-hardware/board-base/fdc.h"
#include "ibmpc-hardware/board-base/vadp.h"

static lib_bool ibmpc_hardware_board_base_consider_relative(lib_u64 source_ticks, lib_u64 *io_source_ticks)
{
    if (source_ticks == 0u) return LIB_TRUE;
    if (*io_source_ticks == 0u || source_ticks < *io_source_ticks)
        *io_source_ticks = source_ticks;
    return LIB_FALSE;
}

static lib_bool ibmpc_hardware_board_base_consider_clock(const x86_core_base_machine_clock_domain *clock,
    lib_u64 device_ticks, lib_u64 *io_source_ticks)
{
    lib_u64 source_ticks;

    if (device_ticks == 0u) return LIB_TRUE;
    if (x86_core_base_machine_clock_domain_source_ticks_until(clock, device_ticks,
            &source_ticks) != LIB_STATUS_OK) return LIB_FALSE;
    return ibmpc_hardware_board_base_consider_relative(source_ticks, io_source_ticks);
}

static lib_bool ibmpc_hardware_board_base_consider_absolute(lib_u64 now, lib_u64 due_tick,
    lib_u64 *io_source_ticks)
{
    if (due_tick <= now) return LIB_TRUE;
    return ibmpc_hardware_board_base_consider_relative(due_tick - now, io_source_ticks);
}

static void ibmpc_hardware_board_base_consider_pit(ibmpc_hardware_chips_pit825x_device *pit, lib_bool poll_refresh,
    const x86_core_base_machine_clock_domain *clock, lib_u64 now,
    lib_bool coherent, lib_u64 *projection, lib_u64 *io_source_ticks)
{
    if (coherent && *projection > now) {
        (void)ibmpc_hardware_board_base_consider_relative(*projection - now, io_source_ticks);
        return;
    }
    lib_u64 device_ticks, source_ticks;
    const lib_status next = poll_refresh ?
        ibmpc_hardware_chips_pit825x_ticks_until_wake(pit, 1u, &device_ticks) :
        ibmpc_hardware_chips_pit825x_ticks_until_next_output(pit, &device_ticks);
    if (next != LIB_STATUS_OK ||
        x86_core_base_machine_clock_domain_source_ticks_until(clock, device_ticks,
            &source_ticks) != LIB_STATUS_OK) return;
    if (coherent && source_ticks <= LIB_UINT64_MAX - now) *projection = now + source_ticks;
    (void)ibmpc_hardware_board_base_consider_relative(source_ticks, io_source_ticks);
}

static void ibmpc_hardware_board_base_other_deadlines(ibmpc_hardware_board_base_state *board, lib_u64 now,
    x86_core_base_machine_attachment_deadline_observation *out_observation)
{
    lib_u64 device_ticks, due_tick;
    if (board->profile_binding.cpu_hold_asserted != LIB_NULL &&
        board->profile_binding.cpu_hold_asserted(board->profile_binding.context))
        out_observation->source_ticks = 1u;
    if (board->timing_declarations_copied) {
        if (board->shared_vadp != LIB_NULL &&
            ibmpc_hardware_chips_video_ticks_until_event(board->shared_vadp->chip, &device_ticks) ==
                LIB_STATUS_OK && ibmpc_hardware_board_base_consider_clock(&board->vadp_clock,
                    device_ticks, &out_observation->source_ticks))
            out_observation->immediate_due = LIB_TRUE;

        /* A frozen fallback ratio remains an L2 timing claim, but is still a
         * Core-local conversion for a programmed PIT wake edge. */
        const lib_bool coherent = board->pit_advanced_through_tick == now && now != LIB_UINT64_MAX;
        const lib_bool poll_refresh = board->dma_configured &&
            board->dma_wiring.refresh_disconnected && !board->profile_binding.owns_refresh_output;
        ibmpc_hardware_board_base_consider_pit(board->shared_pit, poll_refresh, &board->pit_clock, now,
            coherent, &board->pit_projected_due[0], &out_observation->source_ticks);
        if (board->auxiliary_pit != LIB_NULL)
            ibmpc_hardware_board_base_consider_pit(board->auxiliary_pit, LIB_FALSE, &board->auxiliary_pit_clock, now,
                coherent, &board->pit_projected_due[1], &out_observation->source_ticks);

        if (board->rtc_cmos_configured &&
            ibmpc_hardware_chips_rtc146818_ticks_until_irq(board->shared_rtc, &device_ticks) ==
                LIB_STATUS_OK && ibmpc_hardware_board_base_consider_clock(&board->rtc_clock,
                    device_ticks, &out_observation->source_ticks))
            out_observation->immediate_due = LIB_TRUE;
    }
    if (ibmpc_hardware_board_base_hdc_next_due_tick(board->hdc, &due_tick) ==
        LIB_STATUS_OK && ibmpc_hardware_board_base_consider_absolute(now, due_tick,
            &out_observation->source_ticks))
        out_observation->immediate_due = LIB_TRUE;
    if (board->profile_binding.next_deadline != LIB_NULL &&
        board->profile_binding.next_deadline(board->profile_binding.context, now, &due_tick) &&
        ibmpc_hardware_board_base_consider_absolute(now, due_tick,
            &out_observation->source_ticks))
        out_observation->immediate_due = LIB_TRUE;
    if (board->shared_kbc != LIB_NULL &&
        ibmpc_hardware_board_at_kbc_ticks_until_event(board->shared_kbc,
            &device_ticks) == LIB_STATUS_OK &&
        ibmpc_hardware_board_base_consider_clock(&board->kbc_clock, device_ticks,
            &out_observation->source_ticks))
        out_observation->immediate_due = LIB_TRUE;
    if (ibmpc_hardware_board_base_pic_ticks_until_event(board->shared_pic_master,
            board->shared_pic_slave, &device_ticks) == LIB_STATUS_OK &&
        ibmpc_hardware_board_base_consider_relative(device_ticks,
            &out_observation->source_ticks))
        out_observation->immediate_due = LIB_TRUE;
    if (board->keyboard_topology == IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI &&
        board->keyboard_binding->deadline(board->xt_keyboard,
            &device_ticks) == LIB_STATUS_OK) {
        if (ibmpc_hardware_board_base_consider_relative(device_ticks, &out_observation->source_ticks))
            out_observation->immediate_due = LIB_TRUE;
    }
}

static void ibmpc_hardware_board_base_dma_deadlines(ibmpc_hardware_board_base_state *board, lib_u64 now,
    x86_core_base_machine_attachment_deadline_observation *out_observation)
{
    lib_u64 due_tick;
    const lib_bool dma_pending = ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma);
    const lib_bool dma_qualified = board->timing_declarations_copied && board->dma_clock_explicit;
    if (dma_pending && !dma_qualified) {
        out_observation->l1_compatibility = LIB_TRUE;
        out_observation->fast_advance_blocked = LIB_TRUE;
    }

    if (dma_pending && dma_qualified &&
        ibmpc_hardware_board_base_consider_clock(&board->dma_clock, 1u,
            &out_observation->source_ticks))
        out_observation->immediate_due = LIB_TRUE;
    if (board->fdc_configured &&
        ibmpc_hardware_board_base_fdc_next_due_tick(board->fdc, &due_tick) ==
        LIB_STATUS_OK) {
        if (due_tick <= now) out_observation->fast_advance_blocked = LIB_TRUE;
        if (ibmpc_hardware_board_base_consider_absolute(now, due_tick,
                &out_observation->source_ticks))
            out_observation->immediate_due = LIB_TRUE;
    }
}

void ibmpc_hardware_board_base_deadline_observe(void *owner, lib_u64 now,
    x86_core_base_machine_attachment_deadline_observation *out_observation)
{
    ibmpc_hardware_board_base_state *board = owner;

    if (out_observation == LIB_NULL) return;
    *out_observation = (x86_core_base_machine_attachment_deadline_observation){0};
    if (board == LIB_NULL) return;
    ibmpc_hardware_board_base_other_deadlines(board, now, out_observation);
    ibmpc_hardware_board_base_dma_deadlines(board, now, out_observation);
}

lib_bool ibmpc_hardware_board_base_isolated_floppy_dma(ibmpc_hardware_board_base_state *board,
    lib_u64 now, lib_u64 due)
{
    if (!board || !board->fdc_configured || !board->dma_clock_explicit ||
        !board->timing_declarations_copied || due <= now ||
        !ibmpc_hardware_chips_fdc8272_dma_byte_active(board->fdc->chip, due) ||
        !ibmpc_hardware_board_base_dma_channel_exclusive(board->shared_dma,
            board->dma_wiring.fdc_channel)) return LIB_FALSE;

    x86_core_base_machine_attachment_deadline_observation other = {0}, transfer = {0};
    ibmpc_hardware_board_base_other_deadlines(board, now, &other);
    if (other.immediate_due || (other.source_ticks && other.source_ticks <= due - now)) return LIB_FALSE;
    ibmpc_hardware_board_base_dma_deadlines(board, now, &transfer);
    return !transfer.immediate_due && transfer.source_ticks == due - now;
}
