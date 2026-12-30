/* Copyright 2012-2014 Neko. */
#include "lib/types/scalar_interface.h"

#include "x86-core-base/machine/machine_interface.h"
#include "ibmpc-machine/media/media_interface.h"
#include "ibmpc-machine/runtime/machine_devices.h"
#include "ibmpc-machine/runtime/machine_private.h"
#include "ibmpc-machine/media/fdd_interface.h"
#include "ibmpc-machine/media/hdd_interface.h"

lib_status ibmpc_machine_runtime_devices_initialize_media(ibmpc_machine_runtime_instance *session)
{
    const ibmpc_hardware_board_base_media_geometry *geometry;
    lib_status status;

    if (session == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (session->construction.floppy_slot_count != 0u) {
        geometry = ibmpc_hardware_board_base_floppy_geometry_get(session->construction.media_kind);
        if (geometry == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
        for (lib_size slot = 0u; slot < session->construction.floppy_slot_count; ++slot) {
            status = ibmpc_machine_media_fdd_allocate(geometry, &session->floppy[slot]);
            if (status != LIB_STATUS_OK) return status;
        }
    }
    for (lib_size slot = 0u; slot < session->construction.fixed_disk_slot_count; ++slot) {
        status = ibmpc_machine_media_hdd_allocate(&session->fixed_disk[slot]);
        if (status != LIB_STATUS_OK) return status;
    }
    return LIB_STATUS_OK;
}

lib_status ibmpc_machine_runtime_devices_bind_media(ibmpc_machine_runtime_instance *session)
{
    lib_status status;

    if (session == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    for (lib_size slot = 0u; slot < session->construction.floppy_slot_count; ++slot) {
        status = ibmpc_hardware_board_base_media_registry_bind(session->media_registry,
            slot == 0u ? IBMPC_MACHINE_MEDIA_FDD_ID : IBMPC_MACHINE_MEDIA_FDD_SECONDARY_ID,
            session->floppy[slot], ibmpc_machine_media_fdd_media_provider());
        if (status != LIB_STATUS_OK) return status;
    }
    for (lib_size slot = 0u; slot < session->construction.fixed_disk_slot_count; ++slot) {
        status = ibmpc_hardware_board_base_media_registry_bind(session->media_registry,
            slot == 0u ? IBMPC_MACHINE_MEDIA_HDD_ID : IBMPC_MACHINE_MEDIA_HDD_SECONDARY_ID,
            session->fixed_disk[slot], ibmpc_machine_media_hdd_media_provider());
        if (status != LIB_STATUS_OK) return status;
    }
    return ibmpc_hardware_board_base_media_registry_freeze(session->media_registry);
}

void ibmpc_machine_runtime_devices_reset(ibmpc_machine_runtime_instance *session)
{
    if (session == LIB_NULL) return;
    for (lib_size slot = 0u; slot < session->construction.floppy_slot_count; ++slot)
        ibmpc_machine_media_fdd_reset(session->floppy[slot]);
    for (lib_size slot = 0u; slot < session->construction.fixed_disk_slot_count; ++slot)
        ibmpc_machine_media_hdd_reset(session->fixed_disk[slot]);
}

void ibmpc_machine_runtime_devices_finalize(ibmpc_machine_runtime_instance *session)
{
    if (session == LIB_NULL) return;
    /* Empty slots also participate in partial-construction rollback. */
    for (lib_size slot = 0u; slot < IBMPC_MACHINE_RUNTIME_FLOPPY_SLOT_COUNT; ++slot)
        ibmpc_machine_media_fdd_destroy(&session->floppy[slot]);
    for (lib_size slot = 0u; slot < IBMPC_MACHINE_RUNTIME_FIXED_DISK_SLOT_COUNT; ++slot)
        ibmpc_machine_media_hdd_destroy(&session->fixed_disk[slot]);
}
