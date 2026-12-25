#include "emulator/machine/machine_interface.h"
#include "../../../nxvm-machine/runtime/support/session_checks_interface.h"
#include "nxvm-machine/runtime/machine_interface.h"
#include "../../../nxvm-hardware/board-base/support/controller_fixture_interface.h"
#include "lib/types/scalar_interface.h"
#include <stdio.h>

#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "test/nxvm-product/setup/session_ini_interface.h"

#define APP_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_ADDRESS 0x00007c00u
#define APP_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_BYTES 512u
#define APP_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_PARTITION_TABLE_OFFSET 446u
#define APP_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_PARTITION_LBA_OFFSET 8u
#define APP_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_INSTRUCTION_BUDGET 6000000u
#define APP_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_QUANTUM 128u

static lib_u32 app_nxvm_test_integration_hdd_hdc_hdd_boot_partition_lba(const nxvm_machine_runtime_instance *session)
{
    lib_u8 entry[4];
    nxvm_hardware_board_base_media_result result;

    if (session == LIB_NULL || nxvm_machine_test_runtime_support_session_read_disk(session, APP_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_PARTITION_TABLE_OFFSET +
        APP_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_PARTITION_LBA_OFFSET, entry, sizeof(entry), &result) !=
        LIB_STATUS_OK || result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) return 0u;
    return (lib_u32)entry[0u] | ((lib_u32)entry[1u] << 8u) |
        ((lib_u32)entry[2u] << 16u) | ((lib_u32)entry[3u] << 24u);
}

static lib_i32 app_nxvm_test_integration_hdd_hdc_hdd_boot_matches_partition_vbr(const nxvm_machine_runtime_instance *session)
{
    lib_u8 boot_sector[APP_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_BYTES];
    lib_u32 partition_lba;
    lib_u8 image[11];
    nxvm_hardware_board_base_media_result result;
    lib_size index;

    if (session == LIB_NULL || nxvm_machine_test_runtime_support_session_observe(session).core == LIB_NULL ||
        x86_core_base_machine_debug_read_memory(nxvm_machine_test_runtime_support_session_observe(session).core,
            APP_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_ADDRESS, boot_sector, sizeof(boot_sector)) !=
            LIB_STATUS_OK) {
        return 0;
    }
    partition_lba = app_nxvm_test_integration_hdd_hdc_hdd_boot_partition_lba(session);
    if (partition_lba == 0u) return 0;
    if (nxvm_machine_test_runtime_support_session_read_disk(session,
        (lib_size)partition_lba * APP_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_BYTES, image, sizeof(image),
        &result) != LIB_STATUS_OK || result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) return 0;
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
    nxvm_product_test_setup_ini_session ini_session;
    const x86_core_base_machine_run_budget budget = {
        APP_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_QUANTUM, 0u
    };
    nxvm_machine_runtime_instance *session = LIB_NULL;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_diagnostic diagnostic;
    lib_status run_status;
    lib_u32 executed = 0u;
    lib_i32 loaded = 0;

    if (argc != 3 || nxvm_product_test_setup_ini_session_open(argv[1], argv[2],
            &ini_session) != LIB_STATUS_OK) return 77;
    session = ini_session.session;
    if (!nxvm_machine_test_runtime_support_session_disk_info(session).present) goto fail;
    /* The canonical product INI intentionally supplies its normal floppy.
     * This probe's distinct subject is HDD firmware handoff, so remove that
     * declared removable medium through the production owner and reset before
     * executing.  It is not a second profile or boot-order configuration. */
    emulator_machine_driver driver;
    if (nxvm_machine_runtime_describe_emulator_driver(session, &driver) != LIB_STATUS_OK ||
        !driver.set_removable_media(driver.context, LIB_NULL, LIB_STORAGE_MEDIUM_OVERLAY) ||
        !nxvm_machine_test_runtime_support_session_reset(session)) goto fail;
    const nxvm_machine_test_runtime_support_session_view view = nxvm_machine_test_runtime_support_session_observe(session);
    while (executed < APP_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_INSTRUCTION_BUDGET) {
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
                    nxvm_hardware_test_board_base_support_hdc_observe(view.board).command_count);
            }
            goto fail;
        }
        if (result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT) {
            lib_bool advanced = LIB_FALSE;

            if (nxvm_machine_test_runtime_support_session_advance_wait(session, &result, &advanced) != LIB_STATUS_OK ||
                !advanced) goto fail;
        }
        executed += result.executed;
        if (nxvm_hardware_test_board_base_support_hdc_observe(view.board).command_count >= 2u &&
            nxvm_hardware_test_board_base_support_hdc_observe(view.board).last_command == 0x20u &&
            app_nxvm_test_integration_hdd_hdc_hdd_boot_matches_partition_vbr(session)) {
            loaded = 1;
            break;
        }
    }
    if (!loaded) {
        lib_u8 bytes[16] = {0};
        lib_u8 image_bytes[4] = {0};
        nxvm_hardware_board_base_media_result image_result;

        (void)x86_core_base_machine_debug_read_memory(view.core,
            APP_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_ADDRESS, bytes, sizeof(bytes));
        (void)nxvm_machine_test_runtime_support_session_read_disk(session, (lib_size)app_nxvm_test_integration_hdd_hdc_hdd_boot_partition_lba(session) *
            APP_NXVM_TEST_INTEGRATION_HDD_HDC_HDD_BOOT_BYTES, image_bytes, sizeof(image_bytes), &image_result);
        fprintf(stderr,
            "NXVM:HDC:SYSTEM-NO-HANDOFF count=%u command=%02X memory=%02X%02X%02X%02X expected=%02X%02X%02X%02X\n",
            nxvm_hardware_test_board_base_support_hdc_observe(view.board).command_count,
            nxvm_hardware_test_board_base_support_hdc_observe(view.board).last_command,
            bytes[0], bytes[1], bytes[2], bytes[3],
            image_bytes[0], image_bytes[1], image_bytes[2], image_bytes[3]);
        goto fail;
    }
    printf("NXVM:HDD-ONLY-BOOT:OK command=20 reads=%u instructions=%u\n",
        nxvm_hardware_test_board_base_support_hdc_observe(view.board).command_count, executed);
    nxvm_product_test_setup_ini_session_close(&ini_session);
    return 0;

fail:
    nxvm_product_test_setup_ini_session_close(&ini_session);
    return 1;
}
