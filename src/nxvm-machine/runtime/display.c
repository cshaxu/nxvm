#include "lib/types/scalar_interface.h"
#include "nxvm-hardware/board-base/machine_board_interface.h"

#include "nxvm-hardware/board-base/display_interface.h"

#include "nxvm-machine/runtime/display.h"
#include "nxvm-hardware/adapter/frame_interface.h"

#include "lib/base/clock_interface.h"

#include "nxvm-machine/runtime/machine_private.h"

#define NXVM_MACHINE_RUNTIME_DISPLAY_CADENCE_MILLISECONDS 16u

static lib_status nxvm_machine_runtime_capture_display_snapshot(void *context,
    nxvm_hardware_chips_video_snapshot *out_snapshot)
{
    nxvm_machine_runtime_instance *session = (nxvm_machine_runtime_instance *)context;

    if (session == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return nxvm_hardware_board_base_capture_display_snapshot(session->board, out_snapshot);
}

/* Reserve the full snapshot only when the display needs a capture. */
static lib_status nxvm_machine_runtime_publish_snapshot(nxvm_machine_runtime_instance *machine,
    lib_bool force)
{
    nxvm_hardware_chips_video_snapshot_observation observation = {0};
    nxvm_hardware_chips_video_snapshot snapshot;
    lib_status status;

    status = nxvm_hardware_board_base_display_capture_snapshot_from(machine->display_provider, &snapshot);
    if (status == LIB_STATUS_UNSUPPORTED) return LIB_STATUS_OK;
    if (status != LIB_STATUS_OK) return status;
    if (!force && !snapshot.buffer_changed && !snapshot.cursor_changed)
        return LIB_STATUS_OK;
    status = nxvm_hardware_adapter_frame_validate_source(&snapshot);
    if (status != LIB_STATUS_OK) return status;
    machine->latest_snapshot = snapshot;
    machine->display_frame_pending = LIB_TRUE;
    machine->display_kind = snapshot.kind;
    ++machine->display_generation;
    if (nxvm_hardware_board_base_observe_display_snapshot(machine->board,
            LIB_FALSE, 0u, &observation) == LIB_STATUS_OK &&
        observation.generation_reliable) {
        machine->display_snapshot_generation = observation.generation;
        machine->display_snapshot_generation_valid = LIB_TRUE;
    } else {
        machine->display_snapshot_generation_valid = LIB_FALSE;
    }
    return LIB_STATUS_OK;
}

lib_status nxvm_machine_runtime_publish_display(nxvm_machine_runtime_instance *machine,
    lib_bool force)
{
    nxvm_hardware_chips_video_snapshot_observation observation;
    lib_u64 now;

    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (lib_base_clock_milliseconds(&now) == LIB_STATUS_OK) {
        if (!force && now >= machine->last_display_publish_milliseconds &&
            now - machine->last_display_publish_milliseconds <
                NXVM_MACHINE_RUNTIME_DISPLAY_CADENCE_MILLISECONDS)
            return LIB_STATUS_OK;
        machine->last_display_publish_milliseconds = now;
    }
    if (!force && nxvm_hardware_board_base_observe_display_snapshot(machine->board,
            machine->display_snapshot_generation_valid,
            machine->display_snapshot_generation, &observation) == LIB_STATUS_OK &&
        !observation.capture_required) {
        return LIB_STATUS_OK;
    }
    return nxvm_machine_runtime_publish_snapshot(machine, force);
}

void nxvm_machine_runtime_bind_display(nxvm_machine_runtime_instance *machine)
{
    if (machine == LIB_NULL) return;
    nxvm_hardware_board_base_display_provider_slot_bind(machine->display_provider,
        machine, nxvm_machine_runtime_capture_display_snapshot);
}
