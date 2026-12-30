#include "lib/types/memory_interface.h"
#include "ibmpc-machine/runtime/preparation_interface.h"

lib_status ibmpc_machine_runtime_asset_copy(lib_u8 *destination,
    lib_size expected, ibmpc_machine_runtime_asset_bytes source)
{
    if (destination == LIB_NULL || source.data == LIB_NULL || source.bytes != expected) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    lib_memory_copy(destination, source.data, expected);
    return LIB_STATUS_OK;
}

static lib_status ibmpc_machine_runtime_prepare_text_glyphs(ibmpc_machine_runtime_construction *candidate,
    ibmpc_machine_runtime_asset_bytes source)
{
    lib_size character;

    if (source.data == LIB_NULL && source.bytes == 0u) return LIB_STATUS_OK;
    if (source.data == LIB_NULL || source.bytes != IBMPC_MACHINE_RUNTIME_TEXT_CHARACTER_GENERATOR_BYTES) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    for (character = 0u; character < IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_COUNT; ++character) {
        lib_memory_copy(&candidate->text_glyphs.bytes[character * IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_DEFAULT_ROWS],
            &source.data[character * 8u], 8u);
        lib_memory_copy(&candidate->text_glyphs.bytes[character * IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_DEFAULT_ROWS + 8u],
            &source.data[IBMPC_MACHINE_RUNTIME_TEXT_GLYPH_ROW_PLANE_BYTES + character * 8u], 8u);
    }
    candidate->text_glyphs.present = LIB_TRUE;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_machine_runtime_prepare_cmos(ibmpc_machine_runtime_construction *candidate,
    ibmpc_machine_runtime_asset_bytes source)
{
    if (source.data == LIB_NULL && source.bytes == 0u) return LIB_STATUS_OK;
    if (source.bytes != IBMPC_MACHINE_RUNTIME_CMOS_SEED_BYTES &&
        source.bytes != IBMPC_MACHINE_RUNTIME_EXTENDED_CMOS_SEED_BYTES) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (ibmpc_machine_runtime_asset_copy(candidate->cmos_seed, source.bytes,
            source) != LIB_STATUS_OK) return LIB_STATUS_INVALID_ARGUMENT;
    candidate->cmos_seed_bytes = source.bytes;
    candidate->cmos_seed_present = LIB_TRUE;
    return LIB_STATUS_OK;
}

lib_status ibmpc_machine_runtime_floppy_select(const ibmpc_machine_runtime_config *config,
    ibmpc_hardware_board_base_floppy_kind default_kind, lib_u32 allowed_kinds,
    ibmpc_hardware_board_base_floppy_kind *out_media)
{
    const ibmpc_machine_runtime_floppy_format format = config == LIB_NULL ?
        IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_PROFILE_DEFAULT : config->floppy_format;
    ibmpc_hardware_board_base_floppy_kind kind;

    if (out_media == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    switch (format) {
    case IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_PROFILE_DEFAULT: kind = default_kind; break;
    case IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_360K: kind = IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_360K; break;
    case IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_720K: kind = IBMPC_HARDWARE_BOARD_BASE_FLOPPY_35_720K; break;
    case IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_1200K: kind = IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_1200K; break;
    case IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_1440K: kind = IBMPC_HARDWARE_BOARD_BASE_FLOPPY_35_1440K; break;
    default: return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (kind < IBMPC_HARDWARE_BOARD_BASE_FLOPPY_35_1440K || kind > IBMPC_HARDWARE_BOARD_BASE_FLOPPY_35_720K ||
        (allowed_kinds & (1u << kind)) == 0u) return LIB_STATUS_INVALID_ARGUMENT;
    *out_media = kind;
    return LIB_STATUS_OK;
}

lib_status ibmpc_machine_runtime_construction_begin(const ibmpc_machine_runtime_config *config,
    const ibmpc_machine_runtime_assets *assets, ibmpc_machine_runtime_construction *out_construction)
{
    if (out_construction == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_construction = (ibmpc_machine_runtime_construction){0};
    if (config == LIB_NULL || assets == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return LIB_STATUS_OK;
}

lib_status ibmpc_machine_runtime_construction_finish(ibmpc_machine_runtime_construction *candidate,
    const ibmpc_machine_runtime_config *config, const ibmpc_machine_runtime_assets *assets,
    lib_status status, ibmpc_machine_runtime_construction *out_construction)
{
    if (out_construction != LIB_NULL) *out_construction = (ibmpc_machine_runtime_construction){0};
    if (candidate == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (config == LIB_NULL || assets == LIB_NULL || out_construction == LIB_NULL) {
        status = LIB_STATUS_INVALID_ARGUMENT;
    }
    if (status == LIB_STATUS_OK)
        status = ibmpc_machine_runtime_prepare_cmos(candidate, assets->cmos_seed);
    if (status == LIB_STATUS_OK)
        status = ibmpc_machine_runtime_prepare_text_glyphs(candidate, assets->font);
    if (status == LIB_STATUS_OK && config->floppy_image[1u] != LIB_NULL &&
        candidate->floppy_slot_count < 2u) status = LIB_STATUS_INVALID_ARGUMENT;
    if (status != LIB_STATUS_OK) {
        if (candidate->profile.release != LIB_NULL)
            candidate->profile.release(candidate->profile.context);
        return status;
    }
    *out_construction = *candidate;
    return LIB_STATUS_OK;
}

lib_status ibmpc_machine_runtime_require_service(ibmpc_machine_runtime_construction *construction,
    lib_u32 service_rate, lib_u32 required_capabilities, lib_bool strict_data_reload,
    lib_u32 service_poll_ticks)
{
    if (construction == LIB_NULL || service_rate == 0u) return LIB_STATUS_INVALID_ARGUMENT;
    ibmpc_hardware_board_base_config *config = &construction->core_config;
    const x86_core_base_cpu_instruction_timing *cost = &config->instruction_timing;
    /* The service clock is an explicit execution choice independent of
     * the configured CPU, firmware and nominal board rate. */
    lib_u32 required = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE |
        (service_poll_ticks ? X86_CORE_BASE_MACHINE_CAP_POLL_INTERVAL : 0u);
    const lib_bool mobile = config->cpu_profile == X86_CORE_BASE_CPU_PROFILE_AM386SXLV ||
        config->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX;
    if (mobile) {
        if (config->time_axis.kind != X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL ||
            config->time_axis.ticks_per_second != service_rate) return LIB_STATUS_UNSUPPORTED;
        required |= config->cpu_profile == X86_CORE_BASE_CPU_PROFILE_AM386SXLV ?
            X86_CORE_BASE_MACHINE_CAP_SXLV_EXTERNAL_SMI :
            X86_CORE_BASE_MACHINE_CAP_SX_EXTERNAL_SMI | X86_CORE_BASE_MACHINE_CAP_STOP_CLOCK;
    } else if (config->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80386 ||
        config->time_axis.kind != X86_CORE_BASE_MACHINE_TIME_AXIS_UNQUALIFIED ||
        config->time_axis.ticks_per_second != 0u || cost->base_ticks != 1u)
        return LIB_STATUS_UNSUPPORTED;

    const lib_bool sx = config->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX;
    if (strict_data_reload != sx || config->protected_data_reload_policy !=
        (sx ? X86_CORE_BASE_CPU_PROTECTED_DATA_RELOAD_VISIBLE_CACHE_OR_REAL_ADDRESS :
            X86_CORE_BASE_CPU_PROTECTED_DATA_RELOAD_STRICT)) return LIB_STATUS_UNSUPPORTED;
    if (required_capabilities != required || (config->required_capabilities & ~required) ||
        (required_capabilities & ~x86_core_base_machine_execution_capabilities()) != 0u ||
        config->retirement_time_contract != X86_CORE_BASE_MACHINE_RETIREMENT_TIME_DETERMINISTIC ||
        config->retirement_qualification != LIB_NULL ||
        config->fpu_profile != X86_CORE_BASE_FPU_PROFILE_NONE ||
        config->service_reset != X86_CORE_BASE_MACHINE_SERVICE_RESET_32 ||
        config->ticks_per_instruction != 1u || cost->base_ticks > 1u ||
        cost->prefix_surcharge || cost->taken_branch_surcharge || cost->data_memory_surcharge ||
        cost->io_surcharge || cost->rep_iteration_surcharge || config->cpu_80386_cr_mov_ignores_mod)
        return LIB_STATUS_UNSUPPORTED;

    /* Commit the execution copy only after all requirements agree. */
    if (config->cpu_profile == X86_CORE_BASE_CPU_PROFILE_AM386SXLV)
        config->service_reset = X86_CORE_BASE_MACHINE_SERVICE_RESET_24;
    if (sx) config->protected_data_reload_policy = X86_CORE_BASE_CPU_PROTECTED_DATA_RELOAD_STRICT;
    config->required_capabilities = required_capabilities;
    config->service_poll_ticks = service_poll_ticks;
    construction->configured_cpu = config->cpu_profile;
    construction->configured_fpu = config->fpu_profile;
    config->cpu_profile = X86_CORE_BASE_CPU_PROFILE_DEFAULT;
    config->fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE;
    config->ticks_per_instruction = 0u;
    config->instruction_timing.base_ticks = 0u;
    config->retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE;
    config->time_axis = (x86_core_base_machine_time_axis){
        X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, service_rate};
    return LIB_STATUS_OK;
}
