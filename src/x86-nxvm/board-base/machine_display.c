#include "lib/types/scalar_interface.h"
#include "x86-nxvm/board-base/machine_board_interface.h"

#include "x86-nxvm/board-base/machine_board_state.h"
#include "x86-nxvm/board-base/vadp.h"

static lib_bool display_accessible(const x86_nxvm_board_state *board)
{
    x86_core_machine_lifecycle lifecycle;
    return x86_core_machine_get_lifecycle(board->core, &lifecycle) == LIB_STATUS_OK &&
        (lifecycle == X86_CORE_MACHINE_STOPPED || lifecycle == X86_CORE_MACHINE_PAUSED);
}

/* Machine owner only, during device programming. Lend 64 KiB at
 * A0000 until the next change or reset. NULL restores legacy decode. */
void x86_nxvm_board_set_vga_window(x86_nxvm_board_state *board, lib_u8 *window)
{
    x86_video_set_window(board->shared_vadp->chip, window);
}

lib_status x86_nxvm_board_copy_vga_palette(const x86_nxvm_board_state *board,
    lib_u32 rgb[X86_VIDEO_PALETTE_ENTRIES])
{
    if (!board || !rgb) return LIB_STATUS_INVALID_ARGUMENT;
    if (!display_accessible(board)) return LIB_STATUS_INVALID_STATE;
    if (!board->shared_vadp || !board->shared_vadp->vga_present) return LIB_STATUS_UNSUPPORTED;
    x86_video_copy_dac(board->shared_vadp->chip, rgb);
    return LIB_STATUS_OK;
}

lib_status x86_nxvm_board_capture_display_snapshot(const x86_nxvm_board_state *board,
    x86_video_snapshot *out_snapshot)
{
    x86_nxvm_board_state *mutable_board = (x86_nxvm_board_state *)board;

    if (board == LIB_NULL || out_snapshot == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (!display_accessible(board)) {
        return LIB_STATUS_INVALID_STATE;
    }
    return x86_nxvm_board_vadp_capture_snapshot(mutable_board->shared_vadp,
        out_snapshot);
}

lib_status x86_nxvm_board_observe_display_snapshot(const x86_nxvm_board_state *board,
    lib_u8 acknowledged_generation_valid,
    lib_u64 acknowledged_generation,
    x86_video_snapshot_observation *out_observation)
{

    if (board == LIB_NULL || out_observation == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (!display_accessible(board)) {
        return LIB_STATUS_INVALID_STATE;
    }
    x86_nxvm_board_vadp_observe_snapshot(board->shared_vadp,
        acknowledged_generation_valid, acknowledged_generation, out_observation);
    return LIB_STATUS_OK;
}


lib_status x86_nxvm_board_configure_display(x86_nxvm_board_state *board,
    const x86_nxvm_board_display_config *config)
{
    lib_status status;

    if (board == LIB_NULL || !x86_core_machine_configuration_is_open(board->core) ||
            board->display_configured) {
        return LIB_STATUS_INVALID_STATE;
    }

    if (!x86_nxvm_board_vadp_config_is_valid(config)) return LIB_STATUS_INVALID_ARGUMENT;
    if (config->vertical_irq != 0u) {
        status = x86_nxvm_board_pic_irq_source_bind(&board->shared_vadp->irq_source,
            board->shared_pic_master, board->shared_pic_slave, config->vertical_irq);
        if (status != LIB_STATUS_OK) return status;
    }
    status = x86_nxvm_board_vadp_configure(board->shared_vadp, config);
    if (status != LIB_STATUS_OK) return status;
    if (config->vertical_irq == 0u) board->shared_vadp->irq_source = LIB_NULL;
    board->display_ports = config->ports;
    board->display_configured = LIB_TRUE;
    return LIB_STATUS_OK;
}
