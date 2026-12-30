#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"

#include "ibmpc-machine/runtime/machine_private.h"

#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-machine/runtime/control.h"
#include "ibmpc-machine/runtime/lifecycle.h"
#include "ibmpc-machine/runtime/display.h"
#include "ibmpc-hardware/adapter/frame_interface.h"
#include "ibmpc-machine/media/media_interface.h"
#include "ibmpc-machine/runtime/machine_devices.h"
#include "ibmpc-machine/media/fdd_interface.h"
#include "ibmpc-machine/media/hdd_interface.h"
#include "ibmpc-hardware/adapter/keyboard_mapper_interface.h"
#include "ibmpc-hardware/adapter/mouse_mapper_interface.h"

/* Preserve the accepted path size without retaining the caller's name. */
#define IBMPC_MACHINE_RUNTIME_MEDIA_PATH_CAPACITY 1024u

static lib_status ibmpc_machine_runtime_deliver_key(ibmpc_machine_runtime_instance *session,
    const kvm_types_input_event *event)
{
    ibmpc_hardware_adapter_keyboard_sequence sequence;
    lib_u8 native_scan_set;

    if (ibmpc_hardware_board_base_keyboard_get_native_scan_set(session->board, &native_scan_set) !=
            LIB_STATUS_OK ||
        ibmpc_hardware_adapter_keyboard_map_kvm_event_for_scan_set(event, native_scan_set,
            &sequence) != LIB_STATUS_OK)
        return LIB_STATUS_OK;
    return ibmpc_hardware_board_base_keyboard_receive_native_bytes(session->board,
        sequence.bytes, sequence.count);
}

static lib_status ibmpc_machine_runtime_deliver_mouse(ibmpc_machine_runtime_instance *session,
    lib_i32 delta_x, lib_i32 delta_y, lib_u8 buttons)
{
    ibmpc_hardware_adapter_mouse_report report;

    if (ibmpc_hardware_adapter_mouse_map_host_relative(delta_x, delta_y, buttons, &report) !=
            LIB_STATUS_OK)
        return LIB_STATUS_OK;
    return ibmpc_hardware_board_base_mouse_receive_relative(session->board,
        report.delta_x, report.delta_y, report.buttons);
}

lib_status ibmpc_machine_runtime_deliver_emulator_input(ibmpc_machine_runtime_instance *session,
    const kvm_types_input_event *event)
{
    if (event == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (session == LIB_NULL || !session->active) return LIB_STATUS_INVALID_ARGUMENT;
    if ((event->type == KVM_TYPES_EVENT_KEY || event->type == KVM_TYPES_EVENT_MOUSE) &&
        session->construction.profile.handle_input != LIB_NULL &&
        session->construction.profile.handle_input(session->construction.profile.context, event))
        return LIB_STATUS_OK;
    if (event->type == KVM_TYPES_EVENT_KEY) return ibmpc_machine_runtime_deliver_key(session, event);
    if (event->type == KVM_TYPES_EVENT_MOUSE) return ibmpc_machine_runtime_deliver_mouse(session,
        event->data.mouse.delta_x, event->data.mouse.delta_y,
        event->data.mouse.buttons);
    return LIB_STATUS_UNSUPPORTED;
}

lib_status ibmpc_machine_runtime_copy_emulator_frame(ibmpc_machine_runtime_instance *machine,
    kvm_types_window_frame_storage *frame, lib_bool *produced)
{
    lib_status status;

    if (machine == LIB_NULL || frame == LIB_NULL || produced == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    *produced = LIB_FALSE;
    status = ibmpc_machine_runtime_publish_display(machine, LIB_FALSE);
    if (status != LIB_STATUS_OK) return status;
    if (!machine->display_frame_pending) {
        return LIB_STATUS_OK;
    }
    status = ibmpc_hardware_adapter_frame_from_display(&machine->latest_snapshot,
        machine->display_generation, frame);
    if (status != LIB_STATUS_OK) return status;
    machine->display_frame_pending = LIB_FALSE;
    *produced = LIB_TRUE;
    return LIB_STATUS_OK;
}

lib_status ibmpc_machine_runtime_apply_cmos_seed(const ibmpc_machine_runtime_instance *session,
    ibmpc_hardware_board_base_plan_topology *topology)
{
    lib_size index;

    if (session == LIB_NULL || topology == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (!session->construction.cmos_seed_present) return LIB_STATUS_OK;
    if (!topology->rtc_cmos_present) return LIB_STATUS_INVALID_STATE;
    if (session->construction.cmos_seed_bytes != IBMPC_MACHINE_RUNTIME_CMOS_SEED_BYTES &&
        session->construction.cmos_seed_bytes != IBMPC_MACHINE_RUNTIME_EXTENDED_CMOS_SEED_BYTES) {
        return LIB_STATUS_INVALID_STATE;
    }
    if (session->construction.cmos_seed_bytes == IBMPC_MACHINE_RUNTIME_EXTENDED_CMOS_SEED_BYTES &&
        !topology->rtc_cmos.extended_registers) {
        return LIB_STATUS_INVALID_STATE;
    }
    /* A seed is a board configuration image, not a replacement RTC state:
     * copy only writable configuration bytes from 0Eh onward.  It is the sole
     * owner of board configuration, including the firmware checksum. */
    for (index = 0u; index < session->construction.cmos_seed_bytes - 0x0eu; ++index) {
        topology->rtc_cmos.defaults[index] = (ibmpc_hardware_board_base_rtc_default_byte) {
            (lib_u8)(0x0eu + index), session->construction.cmos_seed[0x0eu + index] };
    }
    topology->rtc_cmos.default_count = session->construction.cmos_seed_bytes - 0x0eu;
    topology->rtc_cmos.derive_configuration_checksum = LIB_FALSE;
    return LIB_STATUS_OK;
}

lib_status ibmpc_machine_runtime_get_speed(const ibmpc_machine_runtime_instance *session,
    ibmpc_machine_runtime_speed *out_speed)
{
    if (session == LIB_NULL || !session->active || out_speed == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    *out_speed = session->speed;
    return LIB_STATUS_OK;
}

lib_status ibmpc_machine_runtime_set_speed(ibmpc_machine_runtime_instance *session, ibmpc_machine_runtime_speed speed)
{
    if (session == LIB_NULL || !session->active ||
        (speed != IBMPC_MACHINE_RUNTIME_SPEED_STANDARD && speed != IBMPC_MACHINE_RUNTIME_SPEED_TURBO)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (ibmpc_machine_runtime_executor_state_is_active(&session->control)) return LIB_STATUS_INVALID_STATE;
    session->speed = speed;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_machine_runtime_insert_floppy_at(ibmpc_machine_runtime_instance *session, lib_size slot,
    const char *path, lib_storage_medium_mode mode)
{
    if (lib_text_length(path) >= IBMPC_MACHINE_RUNTIME_MEDIA_PATH_CAPACITY)
        return LIB_STATUS_LIMIT_EXCEEDED;
    return ibmpc_machine_media_fdd_insert_for(session->floppy[slot], path, mode);
}

lib_status ibmpc_machine_runtime_set_emulator_media(ibmpc_machine_runtime_instance *session, const char *path,
    lib_storage_medium_mode mode)
{
    if (session == LIB_NULL || !session->active) return LIB_STATUS_INVALID_STATE;
    if (session->construction.floppy_slot_count == 0u) return LIB_STATUS_UNSUPPORTED;
    if (ibmpc_machine_runtime_executor_state_is_active(&session->control)) return LIB_STATUS_INVALID_STATE;
    if (path != LIB_NULL && path[0] != '\0')
        return ibmpc_machine_runtime_insert_floppy_at(session, 0u, path, mode);
    return ibmpc_machine_media_fdd_remove_for(session->floppy[0u]);
}

lib_i32 ibmpc_machine_runtime_insert_fdd(ibmpc_machine_runtime_instance *session, const char *path)
{ return session != LIB_NULL && session->executor != LIB_NULL &&
    emulator_machine_set_removable_media(session->executor, path,
        LIB_STORAGE_MEDIUM_OVERLAY) ? 0 : -1; }

lib_i32 ibmpc_machine_runtime_eject_fdd(ibmpc_machine_runtime_instance *session)
{ return session != LIB_NULL && session->executor != LIB_NULL &&
    emulator_machine_set_removable_media(session->executor, LIB_NULL,
        LIB_STORAGE_MEDIUM_OVERLAY) ? 0 : -1; }

static lib_status ibmpc_machine_runtime_insert_hdd_at_startup(ibmpc_machine_runtime_instance *session,
    lib_size slot, const char *path, lib_storage_medium_mode mode)
{
    if (lib_text_length(path) >= IBMPC_MACHINE_RUNTIME_MEDIA_PATH_CAPACITY)
        return LIB_STATUS_LIMIT_EXCEEDED;
    lib_status status = ibmpc_machine_media_hdd_insert(session->fixed_disk[slot], path, mode);
    if (status != LIB_STATUS_OK || slot != 0u || !session->construction.fixed_geometry)
        return status;
    return ibmpc_machine_media_hdd_set_geometry(session->fixed_disk[slot],
        session->construction.cylinders, session->construction.heads,
        session->construction.sectors);
}

lib_status ibmpc_machine_runtime_storage_initialize(ibmpc_machine_runtime_instance *machine)
{
    ibmpc_hardware_board_base_plan_topology topology = {0};
    lib_status status;

    if (machine == LIB_NULL || machine->x86_core_base_machine_context != LIB_NULL) {
        return LIB_STATUS_INVALID_STATE;
    }
    status = ibmpc_hardware_board_base_plan_create(&machine->construction.core_config,
        &machine->board_plan);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_hardware_board_base_plan_set_controller_timing_rules(
        machine->board_plan,
        &machine->construction.timing_rules);
    if (status != LIB_STATUS_OK) goto fail;
    status = ibmpc_hardware_board_base_media_registry_create(&machine->media_registry);
    if (status != LIB_STATUS_OK) goto fail;
    status = ibmpc_hardware_board_base_display_provider_slot_create(&machine->display_provider);
    if (status != LIB_STATUS_OK) goto fail;
    if (machine->construction.display_snapshot_provider != LIB_NULL) {
        ibmpc_hardware_board_base_display_provider_slot_bind(machine->display_provider,
            machine->construction.display_snapshot_context,
            machine->construction.display_snapshot_provider);
        ibmpc_hardware_board_base_display_provider_slot_freeze(machine->display_provider);
    } else {
        ibmpc_machine_runtime_bind_display(machine);
    }
    topology = machine->construction.topology;
    status = ibmpc_machine_runtime_apply_cmos_seed(machine, &topology);
    if (status != LIB_STATUS_OK) goto fail;
    topology.display.text_glyphs = machine->construction.text_glyphs;
    status = ibmpc_hardware_board_base_plan_set_topology(machine->board_plan, &topology);
    if (status == LIB_STATUS_OK && (machine->construction.floppy_slot_count != 0u ||
        machine->construction.hdc_present)) {
        status = ibmpc_hardware_board_base_plan_bind_media_registry(machine->board_plan,
            machine->media_registry);
    }
    if (status == LIB_STATUS_OK) {
        status = ibmpc_hardware_board_base_plan_bind_display_provider(machine->board_plan,
            machine->display_provider);
    }
    if (status != LIB_STATUS_OK) goto fail;
    status = machine->construction.profile.configure == LIB_NULL ? LIB_STATUS_OK :
        machine->construction.profile.configure(machine->construction.profile.context,
            machine->board_plan);
    if (status != LIB_STATUS_OK) goto fail;
    status = ibmpc_hardware_board_base_create_from_plan(machine->board_plan,
        &machine->x86_core_base_machine_context, &machine->board);
    if (status == LIB_STATUS_OK && machine->construction.rtc_seed_present) {
        status = ibmpc_hardware_board_base_restore_rtc(machine->board,
            machine->construction.rtc_seed, sizeof(machine->construction.rtc_seed));
    }
    if (status == LIB_STATUS_OK && machine->construction.floppy_slot_count != 0u) {
        status = ibmpc_hardware_board_base_get_fdc_dma_request_binding(machine->board,
            &machine->fdc_dma_request);
    }
    if (status != LIB_STATUS_OK) goto fail;
    machine->display_generation = 0u;
    return LIB_STATUS_OK;

fail:
    ibmpc_machine_runtime_storage_finalize(machine);
    return status;
}

lib_status ibmpc_machine_runtime_storage_finalize(ibmpc_machine_runtime_instance *machine)
{
    if (machine == LIB_NULL) return LIB_STATUS_OK;
    lib_status status = x86_core_base_machine_destroy(machine->x86_core_base_machine_context);
    if (status != LIB_STATUS_OK) return status;
    machine->x86_core_base_machine_context = LIB_NULL;
    if (machine->board_plan != LIB_NULL &&
        machine->construction.profile.notify != LIB_NULL)
        machine->construction.profile.notify(machine->construction.profile.context,
            IBMPC_MACHINE_RUNTIME_PROFILE_BOARD_DETACHED);
    machine->board = LIB_NULL;
    ibmpc_hardware_board_base_display_provider_slot_destroy(machine->display_provider);
    machine->display_provider = LIB_NULL;
    ibmpc_hardware_board_base_media_registry_destroy(machine->media_registry);
    machine->media_registry = LIB_NULL;
    ibmpc_hardware_board_base_plan_destroy(machine->board_plan);
    machine->board_plan = LIB_NULL;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_machine_runtime_validate_media(const ibmpc_machine_runtime_config *config,
    const ibmpc_machine_runtime_construction *construction)
{
    const lib_size floppy = construction->floppy_slot_count;
    const lib_size fixed = construction->fixed_disk_slot_count;
    if (floppy > IBMPC_MACHINE_RUNTIME_FLOPPY_SLOT_COUNT ||
        fixed > IBMPC_MACHINE_RUNTIME_FIXED_DISK_SLOT_COUNT ||
        construction->hdc_present != (fixed != 0u) ||
        (floppy && ibmpc_hardware_board_base_floppy_geometry_get(construction->media_kind) == LIB_NULL) ||
        (!fixed && config->create_hdd_cylinders) ||
        (construction->fixed_geometry && (!fixed || !construction->cylinders ||
            !construction->heads || !construction->sectors)))
        return LIB_STATUS_INVALID_ARGUMENT;
    /* Reject requests for absent drives before opening any image. */
    for (lib_size i = floppy; i < IBMPC_MACHINE_RUNTIME_FLOPPY_SLOT_COUNT; ++i)
        if (config->floppy_image[i]) return LIB_STATUS_INVALID_ARGUMENT;
    for (lib_size i = fixed; i < IBMPC_MACHINE_RUNTIME_FIXED_DISK_SLOT_COUNT; ++i)
        if (config->fixed_disk_image[i]) return LIB_STATUS_INVALID_ARGUMENT;
    return LIB_STATUS_OK;
}

lib_status ibmpc_machine_runtime_create(const ibmpc_machine_runtime_config *config,
    const ibmpc_machine_runtime_construction *construction, ibmpc_machine_runtime_instance **out_session)
{
    ibmpc_machine_runtime_instance *session;
    lib_status status;

    if (out_session == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_session = LIB_NULL;
    if (config == LIB_NULL || construction == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    session = (ibmpc_machine_runtime_instance *)lib_allocate_zero(1u, sizeof(*session));
    if (session == LIB_NULL) {
        if (construction->profile.release != LIB_NULL)
            construction->profile.release(construction->profile.context);
        return LIB_STATUS_NO_MEMORY;
    }
    session->construction = *construction;
    status = ibmpc_machine_runtime_validate_media(config, construction);
    if (status != LIB_STATUS_OK) goto fail;
    status = ibmpc_machine_runtime_initialize(session);
    if (status != LIB_STATUS_OK) goto fail;
    for (lib_size slot = 0u; slot < construction->floppy_slot_count; ++slot) {
        if (config->floppy_image[slot] == LIB_NULL) continue;
        status = ibmpc_machine_runtime_insert_floppy_at(session, slot,
            config->floppy_image[slot], config->floppy_mode[slot]);
        if (status != LIB_STATUS_OK) goto fail;
    }
    for (lib_size slot = 0u; slot < construction->fixed_disk_slot_count; ++slot) {
        if (config->fixed_disk_image[slot] == LIB_NULL) continue;
        status = ibmpc_machine_runtime_insert_hdd_at_startup(session, slot,
            config->fixed_disk_image[slot], config->fixed_disk_mode[slot]);
        if (status != LIB_STATUS_OK) goto fail;
    }
    if (config->create_fdd && construction->floppy_slot_count != 0u)
        ibmpc_machine_media_fdd_create_for(session->floppy[0u]);
    if (config->create_hdd_cylinders != 0u) {
        status = ibmpc_machine_media_hdd_create(session->fixed_disk[0u], config->create_hdd_cylinders);
        if (status != LIB_STATUS_OK) goto fail;
    }
    status = ibmpc_machine_runtime_reset(session);
    if (status != LIB_STATUS_OK) goto fail;
    *out_session = session;
    return LIB_STATUS_OK;

fail:
    ibmpc_machine_runtime_destroy(session);
    return status;
}

lib_status ibmpc_machine_runtime_reconfigure_memory(ibmpc_machine_runtime_instance *session,
    lib_size memory_bytes)
{
    lib_status status;

    if (session == LIB_NULL || !session->construction.memory_reconfigurable ||
        (session->executor != LIB_NULL && emulator_machine_state_get(
            session->executor) != EMULATOR_MACHINE_STOPPED)) {
        return LIB_STATUS_INVALID_STATE;
    }
    status = x86_core_base_machine_reconfigure_memory(session->x86_core_base_machine_context, memory_bytes);
    if (status != LIB_STATUS_OK) return status;
    ibmpc_machine_runtime_debug_reset(&session->debug);
    return ibmpc_machine_runtime_publish_display(session, LIB_TRUE);
}

lib_status ibmpc_machine_runtime_destroy(ibmpc_machine_runtime_instance *session)
{
    if (session == LIB_NULL) return LIB_STATUS_OK;
    lib_status status = ibmpc_machine_runtime_finalize(session);
    if (status != LIB_STATUS_OK) return status;
    if (session->construction.profile.release != LIB_NULL)
        session->construction.profile.release(session->construction.profile.context);
    lib_release(session);
    return LIB_STATUS_OK;
}

lib_status ibmpc_machine_runtime_capture_cmos(ibmpc_machine_runtime_instance *session,
    lib_u8 *bytes, lib_size byte_count)
{
    lib_u8 image[IBMPC_MACHINE_RUNTIME_EXTENDED_CMOS_SEED_BYTES] = {0};
    lib_status status;
    lib_size expected;

    if (session == LIB_NULL || bytes == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (session->executor != LIB_NULL || session->board == LIB_NULL ||
        !session->construction.topology.rtc_cmos_present)
        return LIB_STATUS_INVALID_STATE;
    expected = session->construction.topology.rtc_cmos.extended_registers ?
        IBMPC_MACHINE_RUNTIME_EXTENDED_CMOS_SEED_BYTES : IBMPC_MACHINE_RUNTIME_CMOS_SEED_BYTES;
    if (byte_count != expected) return LIB_STATUS_INVALID_ARGUMENT;
    status = ibmpc_hardware_board_base_capture_cmos(session->board, image + 0x0eu,
        expected - 0x0eu);
    if (status == LIB_STATUS_OK) lib_memory_copy(bytes, image, expected);
    return status;
}

lib_status ibmpc_machine_runtime_capture_rtc(ibmpc_machine_runtime_instance *session,
    lib_u8 *bytes, lib_size byte_count)
{
    if (session == LIB_NULL || bytes == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (session->executor != LIB_NULL || session->board == LIB_NULL ||
        !session->construction.topology.rtc_cmos_present)
        return LIB_STATUS_INVALID_STATE;
    return ibmpc_hardware_board_base_capture_rtc(session->board, bytes, byte_count);
}

lib_status ibmpc_machine_runtime_get_reset_vector(const ibmpc_machine_runtime_instance *session,
    ibmpc_machine_runtime_reset_vector *out_vector)
{
    x86_core_base_machine_observation observation;
    lib_status status;

    if (session == LIB_NULL || out_vector == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (session->x86_core_base_machine_context == LIB_NULL) return LIB_STATUS_INVALID_STATE;
    status = x86_core_base_machine_capture_observation(session->x86_core_base_machine_context, &observation);
    if (status != LIB_STATUS_OK) return status;
    out_vector->cs = observation.cpu.cs;
    out_vector->ip = (lib_u16)observation.cpu.eip;
    return LIB_STATUS_OK;
}
