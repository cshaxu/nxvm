#include "../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include <stdio.h>

#include "support/rom/session_assets_interface.h"

static lib_i32 dll_nxvm_test_verify(void)
{
    ibmpc_machine_runtime_config config = {
        .create_fdd = 1,
        .create_hdd_cylinders = 1u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    ibmpc_machine_runtime_reset_vector vector;
    ibmpc_machine_runtime_instance *session = LIB_NULL;

    if (dll_nxvm_test_support_rom_default_pc_at_session_create(&config, &session) != LIB_STATUS_OK ||
        ibmpc_machine_test_runtime_support_session_observe(session).core == LIB_NULL ||
        ibmpc_machine_runtime_get_reset_vector(session, &vector) != LIB_STATUS_OK ||
        vector.cs != 0xf000u || vector.ip != 0xfff0u) {
        ibmpc_machine_runtime_destroy(session);
        return 1;
    }
    return ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
}

static lib_i32 dll_nxvm_test_verify_created(void)
{
    ibmpc_machine_runtime_config config = {
        .create_fdd = 1,
        .create_hdd_cylinders = 1u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    ibmpc_machine_runtime_information information;
    ibmpc_machine_runtime_instance *session = LIB_NULL;

    if (dll_nxvm_test_support_rom_default_pc_at_session_create(&config, &session) != LIB_STATUS_OK ||
        ibmpc_machine_runtime_get_information(session, &information) != LIB_STATUS_OK ||
        !information.floppy_media_inserted || !information.fixed_disk_media_connected ||
        information.fixed_disk_cylinders != 1u || !information.fixed_disk_present ||
        information.cpu_profile != X86_CORE_BASE_CPU_PROFILE_80386 ||
        information.active || information.fault_valid) {
        ibmpc_machine_runtime_destroy(session);
        return 1;
    }
    return ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
}

static lib_i32 dll_nxvm_test_verify_selected_cpu_uses_the_resolved_topology(void)
{
    const ibmpc_machine_runtime_config config = {
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80286,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_80287
    };
    x86_core_base_cpu_profile profile;
    ibmpc_machine_runtime_instance *session = LIB_NULL;

    if (dll_nxvm_test_support_rom_default_pc_at_session_create(&config, &session) != LIB_STATUS_OK ||
        x86_core_base_machine_get_cpu_profile(ibmpc_machine_test_runtime_support_session_observe(session).core, &profile) != LIB_STATUS_OK ||
        profile != X86_CORE_BASE_CPU_PROFILE_80286) {
        ibmpc_machine_runtime_destroy(session);
        return 1;
    }
    return ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
}

static lib_i32 dll_nxvm_test_verify_initialize_once(void)
{
    ibmpc_machine_runtime_instance *session = LIB_NULL;

    if (dll_nxvm_test_support_rom_default_pc_at_session_create(LIB_NULL, &session) != LIB_STATUS_OK ||
        session == LIB_NULL || !ibmpc_machine_test_runtime_support_session_initialize_once(session)) {
        ibmpc_machine_runtime_destroy(session);
        return 1;
    }
    return ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
}

static lib_i32 dll_nxvm_test_verify_rejects_unattached_media_slots(void)
{
    ibmpc_machine_runtime_config second_disk = { .fixed_disk_image = { LIB_NULL, "disk.img" } };
    ibmpc_machine_runtime_config second_floppy = { .floppy_image = { LIB_NULL, "disk.img" } };
    ibmpc_machine_runtime_instance *session = LIB_NULL;

    if (dll_nxvm_test_support_rom_default_pc_at_session_create(&second_disk, &session) != LIB_STATUS_INVALID_ARGUMENT ||
        session != LIB_NULL || dll_nxvm_test_support_rom_default_pc_at_session_create(&second_floppy, &session) !=
        LIB_STATUS_INVALID_ARGUMENT || session != LIB_NULL) return 1;
    return 0;
}

lib_i32 main(lib_i32 argc, char **argv)
{
    (void)argc;
    (void)argv;
    if (dll_nxvm_test_verify() != 0 || dll_nxvm_test_verify_created() != 0 ||
        dll_nxvm_test_verify_selected_cpu_uses_the_resolved_topology() != 0 ||
        dll_nxvm_test_verify_initialize_once() != 0 || dll_nxvm_test_verify_rejects_unattached_media_slots() != 0)
        return 1;
    puts("NXVM-SESSION:OK");
    return 0;
}
