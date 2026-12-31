#include "../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "../ibmpc-machine/runtime/support/guest_input_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include <stdio.h>

#include "x86-core-base/machine/entry_plan_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "support/rom/session_assets_interface.h"

#define APP_DEFAULT_TEST_KBC_AUX_BOOT_BUDGET 500000u
#define APP_DEFAULT_TEST_KBC_AUX_COUNT_ADDRESS 0x0500u
#define APP_DEFAULT_TEST_KBC_AUX_BYTES_ADDRESS 0x0510u

static const lib_u8 app_default_test_kbc_aux_boot_code[] = {
    0xfau, 0x31u, 0xc0u, 0x8eu, 0xd8u,
    0xc7u, 0x06u, 0xd0u, 0x01u, 0x80u, 0x7cu,
    0xc7u, 0x06u, 0xd2u, 0x01u, 0x00u, 0x00u,
    /* PIC ICWs: master 08h, slave 70h, cascade IRQ2.  A unit entry plan
     * intentionally bypasses ROM POST, so it establishes this guest state. */
    0xb0u, 0x11u, 0xe6u, 0x20u, 0xe6u, 0xa0u,
    0xb0u, 0x08u, 0xe6u, 0x21u,
    0xb0u, 0x70u, 0xe6u, 0xa1u,
    0xb0u, 0x04u, 0xe6u, 0x21u,
    0xb0u, 0x02u, 0xe6u, 0xa1u,
    0xb0u, 0x01u, 0xe6u, 0x21u, 0xe6u, 0xa1u,
    0xb0u, 0xfbu, 0xe6u, 0x21u,
    0xb0u, 0xefu, 0xe6u, 0xa1u,
    0xfbu, 0xb0u, 0xd4u, 0xe6u, 0x64u,
    0xb0u, 0xf4u, 0xe6u, 0x60u,
    0xf4u, 0xebu, 0xfdu
};

static const lib_u8 app_default_test_kbc_aux_irq12_handler[] = {
    0x50u, 0x53u, 0xe4u, 0x60u, 0x8bu, 0x1eu, 0x00u, 0x05u,
    0x88u, 0x87u, 0x10u, 0x05u, 0x43u, 0x89u, 0x1eu, 0x00u, 0x05u,
    0xb0u, 0x20u, 0xe6u, 0xa0u, 0xe6u, 0x20u, 0x5bu, 0x58u, 0xcfu
};

static lib_i32 app_default_test_kbc_aux_read_count(ibmpc_machine_runtime_instance *session, lib_u16 *out_count)
{
    return x86_core_base_machine_memory_read(ibmpc_machine_test_runtime_support_session_observe(session).core,
        APP_DEFAULT_TEST_KBC_AUX_COUNT_ADDRESS, out_count, sizeof(*out_count)) == LIB_STATUS_OK;
}

static lib_i32 app_default_test_kbc_aux_run_until_count(ibmpc_machine_runtime_instance *session, lib_u16 expected)
{
    x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    lib_u32 instruction;
    lib_u16 count = 0u;

    for (instruction = 0u; instruction < APP_DEFAULT_TEST_KBC_AUX_BOOT_BUDGET; ++instruction) {
        if (x86_core_base_machine_run(ibmpc_machine_test_runtime_support_session_observe(session).core, budget, &result) != LIB_STATUS_OK ||
            result.reason == X86_CORE_BASE_MACHINE_STOP_FAULT) return 0;
        if (!app_default_test_kbc_aux_read_count(session, &count)) return 0;
        if (count >= expected) return 1;
    }
    return 0;
}

lib_i32 main(void)
{
    const ibmpc_machine_runtime_config config = {
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    const x86_core_base_machine_entry_plan_preload preloads[] = {
        { 0x7c00u, app_default_test_kbc_aux_boot_code, sizeof(app_default_test_kbc_aux_boot_code) },
        { 0x7c80u, app_default_test_kbc_aux_irq12_handler, sizeof(app_default_test_kbc_aux_irq12_handler) }
    };
    const x86_core_base_machine_entry_plan plan = {
        .state = {.ip = 0x7c00u, .sp = 0x7000u, .eflags = 0x0200u},
        .entry_physical = 0x7c00u,
        .entry_route = X86_CORE_BASE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM,
        .preloads = preloads,
        .preload_count = sizeof(preloads) / sizeof(preloads[0])
    };
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    lib_u8 bytes[4] = {0};
    lib_u16 count = 0u;
    lib_i32 passed = 0;
    lib_i32 stage = 0;
    lib_status create_status;
    lib_status plan_status = LIB_STATUS_OK;

    create_status = app_default_test_support_rom_default_pc_at_session_create(&config, &session);
    if (create_status != LIB_STATUS_OK || session == LIB_NULL ||
        ibmpc_machine_test_runtime_support_session_observe(session).core == LIB_NULL ||
        (plan_status = x86_core_base_machine_apply_entry_plan(ibmpc_machine_test_runtime_support_session_observe(session).core,
            &plan)) != LIB_STATUS_OK) { stage = 1; goto done; }
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    if (!app_default_test_kbc_aux_run_until_count(session, 1u) ||
        !app_default_test_kbc_aux_read_count(session, &count) || count != 1u ||
        x86_core_base_machine_memory_read(view.core, APP_DEFAULT_TEST_KBC_AUX_BYTES_ADDRESS,
            bytes, 1u) != LIB_STATUS_OK || bytes[0] != 0xfau) { stage = 2; goto done; }
    {
        ibmpc_machine_test_runtime_support_guest_input_event event = {0};

        event.kind = IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_GUEST_INPUT_RELATIVE_MOUSE;
        event.data.relative_mouse.delta_x = 5;
        event.data.relative_mouse.delta_y = 3;
        event.data.relative_mouse.buttons = 0x01u;
        if (ibmpc_machine_test_runtime_support_submit_host_input(session, &event) != LIB_STATUS_OK) { stage = 3; goto done; }
    }
    if (!app_default_test_kbc_aux_read_count(session, &count) || count != 1u) goto done;
    if (!app_default_test_kbc_aux_run_until_count(session, 4u) ||
        x86_core_base_machine_memory_read(view.core, APP_DEFAULT_TEST_KBC_AUX_BYTES_ADDRESS,
            bytes, sizeof(bytes)) != LIB_STATUS_OK || bytes[0] != 0xfau ||
        bytes[1] != 0x29u || bytes[2] != 0x05u || bytes[3] != 0xfdu) { stage = 4; goto done; }
    passed = 1;
done:
    passed = ibmpc_machine_runtime_destroy(session) == LIB_STATUS_OK && passed;
    if (!passed) {
        fprintf(stderr, "KBC-AUX-UNIT:stage=%d create=%d plan=%d count=%u bytes=%02X/%02X/%02X/%02X\n",
            stage, create_status, plan_status, count, bytes[0], bytes[1], bytes[2], bytes[3]);
        return 1;
    }
    printf("AUX:GUEST:OK\n");
    return 0;
}
