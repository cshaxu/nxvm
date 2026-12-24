#include "lib/types/scalar_interface.h"
#include "nxvm-hardware/board-base/machine_board_interface.h"

#include "nxvm-hardware/board-base/machine_board_state.h"
#include "nxvm-hardware/board-base/vadp.h"

static lib_bool nxvm_hardware_board_base_display_accessible(const nxvm_hardware_board_base_state *board)
{
    x86_core_base_machine_lifecycle lifecycle;
    return x86_core_base_machine_get_lifecycle(board->core, &lifecycle) == LIB_STATUS_OK &&
        (lifecycle == X86_CORE_BASE_MACHINE_STOPPED || lifecycle == X86_CORE_BASE_MACHINE_PAUSED);
}

/* Machine owner only, during device programming. Lend 64 KiB at
 * A0000 until the next change or reset. NULL restores legacy decode. */
void nxvm_hardware_board_base_set_vga_window(nxvm_hardware_board_base_state *board, lib_u8 *window)
{
    nxvm_hardware_chips_video_set_window(board->shared_vadp->chip, window);
}

lib_status nxvm_hardware_board_base_copy_vga_palette(const nxvm_hardware_board_base_state *board,
    lib_u32 rgb[NXVM_HARDWARE_CHIPS_VIDEO_PALETTE_ENTRIES])
{
    if (!board || !rgb) return LIB_STATUS_INVALID_ARGUMENT;
    if (!nxvm_hardware_board_base_display_accessible(board)) return LIB_STATUS_INVALID_STATE;
    if (!board->shared_vadp || !board->shared_vadp->vga_present) return LIB_STATUS_UNSUPPORTED;
    nxvm_hardware_chips_video_copy_dac(board->shared_vadp->chip, rgb);
    return LIB_STATUS_OK;
}

lib_status nxvm_hardware_board_base_capture_display_snapshot(const nxvm_hardware_board_base_state *board,
    nxvm_hardware_chips_video_snapshot *out_snapshot)
{
    nxvm_hardware_board_base_state *mutable_board = (nxvm_hardware_board_base_state *)board;

    if (board == LIB_NULL || out_snapshot == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (!nxvm_hardware_board_base_display_accessible(board)) {
        return LIB_STATUS_INVALID_STATE;
    }
    return nxvm_hardware_board_base_vadp_capture_snapshot(mutable_board->shared_vadp,
        out_snapshot);
}

lib_status nxvm_hardware_board_base_observe_display_snapshot(const nxvm_hardware_board_base_state *board,
    lib_u8 acknowledged_generation_valid,
    lib_u64 acknowledged_generation,
    nxvm_hardware_chips_video_snapshot_observation *out_observation)
{

    if (board == LIB_NULL || out_observation == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (!nxvm_hardware_board_base_display_accessible(board)) {
        return LIB_STATUS_INVALID_STATE;
    }
    nxvm_hardware_board_base_vadp_observe_snapshot(board->shared_vadp,
        acknowledged_generation_valid, acknowledged_generation, out_observation);
    return LIB_STATUS_OK;
}


lib_status nxvm_hardware_board_base_configure_display(nxvm_hardware_board_base_state *board,
    const nxvm_hardware_board_base_display_config *config)
{
    lib_status status;

    if (board == LIB_NULL || !x86_core_base_machine_configuration_is_open(board->core) ||
            board->display_configured) {
        return LIB_STATUS_INVALID_STATE;
    }

    if (!nxvm_hardware_board_base_vadp_config_is_valid(config)) return LIB_STATUS_INVALID_ARGUMENT;
    if (config->vertical_irq != 0u) {
        status = nxvm_hardware_board_base_pic_irq_source_bind(&board->shared_vadp->irq_source,
            board->shared_pic_master, board->shared_pic_slave, config->vertical_irq);
        if (status != LIB_STATUS_OK) return status;
    }
    status = nxvm_hardware_board_base_vadp_configure(board->shared_vadp, config);
    if (status != LIB_STATUS_OK) return status;
    if (config->vertical_irq == 0u) board->shared_vadp->irq_source = LIB_NULL;
    board->display_ports = config->ports;
    board->display_configured = LIB_TRUE;
    return LIB_STATUS_OK;
}
