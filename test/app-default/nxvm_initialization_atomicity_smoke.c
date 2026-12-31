#include "../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "support/profile_interface.h"
#include "support/rom/session_assets_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "lib/types/file_interface.h"

#include "../ibmpc-hardware/board-base/support/composition_fixture_interface.h"
#include "app-default/machine_config_interface.h"

static lib_i32 app_default_test_verify_recovery(void);

static lib_i32 app_default_test_verify_missing_firmware_rejection(void)
{
    const ibmpc_machine_runtime_config config = {
        .bios_count = 1u
    };
    const ibmpc_machine_runtime_assets missing_assets = {0};
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    lib_i32 failed;

    failed = app_default_test_support_machine_create_from_assets(&config, &missing_assets, &session) !=
        LIB_STATUS_INVALID_ARGUMENT || session != LIB_NULL;
    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    return failed;
}

static lib_i32 app_default_test_verify_default_constructor_output_contract(void)
{
    const ibmpc_machine_runtime_assets assets = {0};
    ibmpc_machine_runtime_instance *session = (ibmpc_machine_runtime_instance *)(lib_uptr)1u;
    const ibmpc_machine_runtime_config config = {.bios_count = 1u};

    if (app_default_test_support_machine_create_from_assets(LIB_NULL, &assets, &session) !=
        LIB_STATUS_INVALID_ARGUMENT || session != LIB_NULL) return 1;
    {
        ibmpc_machine_runtime_construction construction = {.profile.context = (void *)(lib_uptr)1u};

        if (app_default_machine_plan_create_default(LIB_NULL, &assets, &construction) != LIB_STATUS_INVALID_ARGUMENT ||
            construction.profile.context != LIB_NULL) return 1;
        if (app_default_machine_plan_create_default(&config, LIB_NULL, &construction) != LIB_STATUS_INVALID_ARGUMENT ||
            construction.profile.context != LIB_NULL) return 1;
    }
    return 0;
}

static lib_i32 app_default_test_profile_timing_is_materialized(const ibmpc_machine_runtime_instance *session,
    const ibmpc_hardware_board_base_pc_at_descriptor *profile)
{
    ibmpc_hardware_board_base_config expected = {0};
    if (profile == LIB_NULL) return LIB_FALSE;
    expected.ticks_per_instruction = profile->ticks_per_instruction;
    lib_memory_copy(&expected.instruction_timing, &profile->instruction_timing,
        sizeof(expected.instruction_timing));
    lib_memory_copy(&expected.transaction_contract, &profile->transaction_contract,
        sizeof(expected.transaction_contract));
    lib_memory_copy(&expected.clock_plan, &profile->clock_plan, sizeof(expected.clock_plan));
    lib_memory_copy(&expected.time_axis, &profile->time_axis, sizeof(expected.time_axis));
    expected.kbc_typematic_initial_ticks = profile->kbc_typematic_initial_ticks;
    expected.kbc_typematic_repeat_ticks = profile->kbc_typematic_repeat_ticks;
    expected.kbc_command_response_ticks = profile->kbc_command_response_ticks;
    expected.kbc_command_response_status_polls = profile->kbc_command_response_status_polls;
    return ibmpc_machine_test_runtime_support_session_plan_matches(session, &expected, &profile->controller_timing_rules);
}

static lib_i32 app_default_test_session_core_config_is_applied(const ibmpc_machine_runtime_instance *session,
    lib_size memory_bytes, x86_core_base_cpu_profile cpu_profile,
    x86_core_base_fpu_profile fpu_profile)
{
    lib_size observed_memory_bytes = 0u;
    x86_core_base_cpu_profile observed_cpu_profile;
    x86_core_base_fpu_profile observed_fpu_profile;

    if (session == LIB_NULL) return LIB_FALSE;
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    return view.core != LIB_NULL &&
        x86_core_base_machine_get_memory_bytes(view.core,
            &observed_memory_bytes) == LIB_STATUS_OK &&
        x86_core_base_machine_get_cpu_profile(view.core,
            &observed_cpu_profile) == LIB_STATUS_OK &&
        x86_core_base_machine_get_fpu_profile(view.core,
            &observed_fpu_profile) == LIB_STATUS_OK &&
        observed_memory_bytes == memory_bytes &&
        observed_cpu_profile == cpu_profile && observed_fpu_profile == fpu_profile;
}

static lib_i32 app_default_test_verify_create_materialization(
    const ibmpc_hardware_board_base_pc_at_descriptor *profile)
{
    const ibmpc_machine_runtime_config overrides = {
        .memory_bytes = 32u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_80387
    };
    ibmpc_machine_runtime_instance *default_session = LIB_NULL;
    ibmpc_machine_runtime_instance *configured_session = LIB_NULL;
    ibmpc_hardware_test_board_base_support_plan_observation observed;
    lib_i32 failed = 1;

    if (app_default_test_support_rom_default_pc_at_session_create(LIB_NULL, &default_session) != LIB_STATUS_OK ||
        default_session == LIB_NULL || !ibmpc_machine_test_runtime_support_session_has_plan(default_session))
        goto done;
    observed = ibmpc_machine_test_runtime_support_session_capture_plan(default_session);
    if (observed.memory_bytes != profile->default_memory_bytes ||
        observed.cpu_profile != profile->cpu_profile ||
        observed.fpu_profile != profile->fpu_profile ||
        !app_default_test_profile_timing_is_materialized(default_session,
            profile) || !app_default_test_session_core_config_is_applied(default_session,
            profile->default_memory_bytes, profile->cpu_profile,
            profile->fpu_profile)) goto done;
    if (app_default_test_support_rom_default_pc_at_session_create(&overrides, &configured_session) !=
        LIB_STATUS_OK || configured_session == LIB_NULL ||
        !ibmpc_machine_test_runtime_support_session_has_plan(configured_session)) goto done;
    observed = ibmpc_machine_test_runtime_support_session_capture_plan(configured_session);
    const ibmpc_machine_test_runtime_support_session_view configured_session_view = ibmpc_machine_test_runtime_support_session_observe(configured_session);
    if (observed.memory_bytes != overrides.memory_bytes ||
        observed.cpu_profile != overrides.cpu_profile ||
        observed.fpu_profile != overrides.fpu_profile ||
        configured_session_view.construction->core_config.memory_bytes != overrides.memory_bytes ||
        configured_session_view.construction->core_config.cpu_profile != overrides.cpu_profile ||
        configured_session_view.construction->core_config.fpu_profile != overrides.fpu_profile ||
        !app_default_test_profile_timing_is_materialized(configured_session,
            profile) || !app_default_test_session_core_config_is_applied(configured_session,
            overrides.memory_bytes, overrides.cpu_profile, overrides.fpu_profile))
        goto done;
    failed = 0;
done:
    failed |= ibmpc_machine_runtime_destroy(configured_session) != LIB_STATUS_OK;
    ibmpc_machine_runtime_destroy(default_session);
    return failed;
}

static lib_i32 app_default_test_verify_invalid_media_slot(
    const ibmpc_hardware_board_base_pc_at_descriptor *profile)
{
    const ibmpc_machine_runtime_config config = {
        .memory_bytes = profile->default_memory_bytes,
        .cpu_profile = profile->cpu_profile,
        .fpu_profile = profile->fpu_profile,
        .floppy_image = { LIB_NULL, "invalid-second-slot" }
    };
    ibmpc_machine_runtime_instance *session = LIB_NULL;

    if (app_default_test_support_rom_default_pc_at_session_create(&config, &session) != LIB_STATUS_INVALID_ARGUMENT ||
        session != LIB_NULL) {
        ibmpc_machine_runtime_destroy(session);
        return 1;
    }
    return app_default_test_verify_recovery();
}

static lib_i32 app_default_test_verify_recovery(void)
{
    ibmpc_machine_runtime_instance *session = LIB_NULL;

    if (app_default_test_support_rom_default_pc_at_session_create(LIB_NULL, &session) != LIB_STATUS_OK ||
        session == LIB_NULL || !ibmpc_machine_test_runtime_support_session_active(session) || ibmpc_machine_test_runtime_support_session_observe(session).core == LIB_NULL) {
        ibmpc_machine_runtime_destroy(session);
        return 1;
    }
    return ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
}

lib_i32 main(void)
{
    const ibmpc_hardware_board_base_pc_at_descriptor *profile =
        app_default_default_pc_at_descriptor_get();
    if (profile == LIB_NULL || app_default_test_verify_create_materialization(profile) != 0 ||
        app_default_test_verify_invalid_media_slot(profile) != 0 ||
        app_default_test_verify_recovery() != 0 || app_default_test_verify_missing_firmware_rejection() != 0 ||
        app_default_test_verify_default_constructor_output_contract() != 0) {
        return 1;
    }
    lib_c_printf("SESSION-INITIALIZATION-ATOMICITY:OK\n");
    lib_c_printf("SESSION-CONFIG-MATERIALIZATION:OK\n");
    lib_c_printf("SESSION-CONSTRUCTION-TRANSACTION:OK\n");
    lib_c_printf("SESSION-FIRMWARE-REJECTION:OK\n");
    return 0;
}
