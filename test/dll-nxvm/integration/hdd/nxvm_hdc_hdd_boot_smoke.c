#include "emulator/machine/machine_interface.h"
#include "../../../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "../../../ibmpc-hardware/board-base/support/controller_fixture_interface.h"
#include "lib/types/scalar_interface.h"
#include <stdio.h>

#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "test/ibmpc-machine/backend/setup/session_ini_interface.h"

#define DLL_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_ADDRESS 0x00007c00u
#define DLL_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_BYTES 512u
#define DLL_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_PARTITION_TABLE_OFFSET 446u
#define DLL_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_PARTITION_LBA_OFFSET 8u
#define DLL_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_INSTRUCTION_BUDGET 6000000u
#define DLL_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_QUANTUM 128u

static lib_u32 dll_nxvm_test_integration_hdd_hdc_hdd_boot_partition_lba(const ibmpc_machine_runtime_instance *session)
{
    lib_u8 entry[4];
    ibmpc_hardware_board_base_media_result result;

    if (session == LIB_NULL || ibmpc_machine_test_runtime_support_session_read_disk(session, DLL_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_PARTITION_TABLE_OFFSET +
        DLL_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_PARTITION_LBA_OFFSET, entry, sizeof(entry), &result) !=
        LIB_STATUS_OK || result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) return 0u;
    return (lib_u32)entry[0u] | ((lib_u32)entry[1u] << 8u) |
        ((lib_u32)entry[2u] << 16u) | ((lib_u32)entry[3u] << 24u);
}

static lib_i32 dll_nxvm_test_integration_hdd_hdc_hdd_boot_matches_partition_vbr(const ibmpc_machine_runtime_instance *session)
{
    lib_u8 boot_sector[DLL_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_BYTES];
    lib_u32 partition_lba;
    lib_u8 image[11];
    ibmpc_hardware_board_base_media_result result;
    lib_size index;

    if (session == LIB_NULL || ibmpc_machine_test_runtime_support_session_observe(session).core == LIB_NULL ||
        x86_core_base_machine_debug_read_memory(ibmpc_machine_test_runtime_support_session_observe(session).core,
            DLL_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_ADDRESS, boot_sector, sizeof(boot_sector)) !=
            LIB_STATUS_OK) {
        return 0;
    }
    partition_lba = dll_nxvm_test_integration_hdd_hdc_hdd_boot_partition_lba(session);
    if (partition_lba == 0u) return 0;
    if (ibmpc_machine_test_runtime_support_session_read_disk(session,
        (lib_size)partition_lba * DLL_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_BYTES, image, sizeof(image),
        &result) != LIB_STATUS_OK || result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) return 0;
    /* The VBR is already executing when this boundary is observed. Its BPB
       contains boot-time writable fields, so compare its stable identity. */
    for (index = 0u; index < 11u; ++index) {
        if (boot_sector[index] != image[index]) {
            return 0;
        }
    }
    return boot_sector[510] == 0x55u && boot_sector[511] == 0xaau;
}

lib_i32 main(lib_i32 argc, char **argv)
{
    ibmpc_machine_test_backend_setup_ini_session ini_session;
    const x86_core_base_machine_run_budget budget = {
        DLL_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_QUANTUM, 0u
    };
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_diagnostic diagnostic;
    lib_status run_status;
    lib_u32 executed = 0u;
    lib_i32 loaded = 0;

    if (argc != 3 || ibmpc_machine_test_backend_setup_ini_session_open(argv[1], argv[2],
            &ini_session) != LIB_STATUS_OK) return 77;
    session = ini_session.session;
    if (!ibmpc_machine_test_runtime_support_session_disk_info(session).present) goto fail;
    /* The canonical product INI intentionally supplies its normal floppy.
     * This probe's distinct subject is HDD firmware handoff, so remove that
     * declared removable medium through the production owner and reset before
     * executing.  It is not a second profile or boot-order configuration. */
    emulator_machine_driver driver;
    if (ibmpc_machine_runtime_describe_emulator_driver(session, &driver) != LIB_STATUS_OK ||
        !driver.set_removable_media(driver.context, LIB_NULL, LIB_STORAGE_MEDIUM_OVERLAY) ||
        !ibmpc_machine_test_runtime_support_session_reset(session)) goto fail;
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    while (executed < DLL_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_INSTRUCTION_BUDGET) {
        run_status = x86_core_base_machine_run(view.core, budget, &result);
        if (run_status != LIB_STATUS_OK ||
            result.reason == X86_CORE_BASE_MACHINE_STOP_FAULT) {
            if (x86_core_base_machine_get_cpu_diagnostic(view.core, &diagnostic) ==
                LIB_STATUS_OK && diagnostic.first_fault.valid) {
                fprintf(stderr,
                    "NXVM:HDC:SYSTEM-FAULT reason=%u cs=%04X ip=%08X opcode=%02X\n",
                    (lib_u32)result.reason, diagnostic.first_fault.point.cs,
                    diagnostic.first_fault.point.eip,
                    diagnostic.first_fault.point.bytes[0]);
            } else {
                fprintf(stderr,
                    "NXVM:HDC:SYSTEM-STOP reason=%u status=%u count=%u\n",
                    (lib_u32)result.reason, (lib_u32)run_status,
                    ibmpc_hardware_test_board_base_support_hdc_observe(view.board).command_count);
            }
            goto fail;
        }
        if (result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT) {
            lib_bool advanced = LIB_FALSE;

            if (ibmpc_machine_test_runtime_support_session_advance_wait(session, &result, &advanced) != LIB_STATUS_OK ||
                !advanced) goto fail;
        }
        executed += result.executed;
        if (ibmpc_hardware_test_board_base_support_hdc_observe(view.board).command_count >= 2u &&
            ibmpc_hardware_test_board_base_support_hdc_observe(view.board).last_command == 0x20u &&
            dll_nxvm_test_integration_hdd_hdc_hdd_boot_matches_partition_vbr(session)) {
            loaded = 1;
            break;
        }
    }
    if (!loaded) {
        lib_u8 bytes[16] = {0};
        lib_u8 image_bytes[4] = {0};
        ibmpc_hardware_board_base_media_result image_result;

        (void)x86_core_base_machine_debug_read_memory(view.core,
            DLL_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_ADDRESS, bytes, sizeof(bytes));
        (void)ibmpc_machine_test_runtime_support_session_read_disk(session, (lib_size)dll_nxvm_test_integration_hdd_hdc_hdd_boot_partition_lba(session) *
            DLL_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_BYTES, image_bytes, sizeof(image_bytes), &image_result);
        fprintf(stderr,
            "NXVM:HDC:SYSTEM-NO-HANDOFF count=%u command=%02X memory=%02X%02X%02X%02X expected=%02X%02X%02X%02X\n",
            ibmpc_hardware_test_board_base_support_hdc_observe(view.board).command_count,
            ibmpc_hardware_test_board_base_support_hdc_observe(view.board).last_command,
            bytes[0], bytes[1], bytes[2], bytes[3],
            image_bytes[0], image_bytes[1], image_bytes[2], image_bytes[3]);
        goto fail;
    }
    printf("NXVM:HDD-ONLY-BOOT:OK command=20 reads=%u instructions=%u\n",
        ibmpc_hardware_test_board_base_support_hdc_observe(view.board).command_count, executed);
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    return 0;

fail:
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    return 1;
}
