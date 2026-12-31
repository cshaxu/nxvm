#include "../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"
#include "../ibmpc-hardware/board-base/support/controller_fixture_interface.h"
#include <stdio.h>

#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "support/rom/session_assets_interface.h"
#include "lib/storage/file_interface.h"

static lib_bool app_default_test_fdc_command(ibmpc_hardware_board_base_state *board, x86_core_base_machine_context *machine,
    const lib_u8 *bytes, lib_size count)
{
    lib_size index;
    for (index = 0u; index < count; ++index)
        if (x86_core_base_machine_bus_write(machine, 0x03f5u, bytes[index]) != LIB_STATUS_OK)
            return LIB_FALSE;
    return ibmpc_hardware_test_board_base_support_fdc_advance_ticks(board, 1u) &&
        ibmpc_hardware_test_board_base_support_fdc_advance_ticks(board, 1u);
}

static lib_bool app_default_test_fdc_read_result(ibmpc_hardware_board_base_state *board, x86_core_base_machine_context *machine, lib_u8 *result,
    lib_size count)
{
    lib_size index;
    lib_u32 value;
    if (!ibmpc_hardware_test_board_base_support_fdc_advance_ticks(board, 1u)) return LIB_FALSE;
    for (index = 0u; index < count; ++index) {
        if (x86_core_base_machine_bus_read(machine, 0x03f4u, &value) != LIB_STATUS_OK ||
            (value & IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_READY_READ) !=
            IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_READY_READ) return LIB_FALSE;
        if (x86_core_base_machine_bus_read(machine, 0x03f5u, &value) != LIB_STATUS_OK) return LIB_FALSE;
        result[index] = (lib_u8)value;
    }
    return x86_core_base_machine_bus_read(machine, 0x03f4u, &value) == LIB_STATUS_OK &&
        (value & (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB | IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_DIO)) == 0u;
}

lib_i32 main(void)
{
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    x86_core_base_machine_context *machine;
    lib_u32 value;
    lib_u8 result[7];
    static const lib_u8 specify_non_dma[] = { 0x03u, 0xdfu, 0x03u };
    static const lib_u8 read_sector[] = {
        0x66u, 0x00u, 0x00u, 0x00u, 0x01u, 0x02u, 0x01u, 0x1bu, 0xffu
    };
    static const lib_u8 write_sector[] = {
        0xc5u, 0x00u, 0x00u, 0x00u, 0x01u, 0x02u, 0x01u, 0x1bu, 0xffu
    };
    static const lib_u8 format_track[] = {
        0x4du, 0x00u, 0x02u, 0x01u, 0x1bu, 0xa5u
    };
    lib_u8 format_id[] = { 0x00u, 0x00u, 0x01u, 0x02u };
    lib_i32 failed = 1;
    lib_u32 stage = 1u;
    static lib_u8 protected_image[80u * 2u * 18u * 512u];
    lib_storage_file_writer *writer = LIB_NULL;
    const char *protected_path = "fdc-write-protect.img";

    if (app_default_test_support_rom_default_pc_at_session_create(LIB_NULL, &session) != LIB_STATUS_OK ||
        session == LIB_NULL || !ibmpc_machine_test_runtime_support_session_active(session) ||
        ibmpc_machine_test_runtime_support_session_observe(session).core == LIB_NULL) goto done;
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    machine = view.core;
    /* The HLT-only fixture firmware does not perform BIOS PIC initialization. */
    if (x86_core_base_machine_bus_write(machine, 0x0020u, 0x11u) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0x0021u, 0x08u) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0x0021u, 0x04u) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0x0021u, 0x01u) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0x03f2u, 0x1cu) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0x03f7u, 0x00u) != LIB_STATUS_OK) goto done;
    /* 1.44MB: 500 kbps. */

    /* No image is an FDC result, not a host or BIOS shortcut. */
    stage = 2u;
    if (!app_default_test_fdc_command(view.board, machine, read_sector, sizeof(read_sector)) ||
        x86_core_base_machine_bus_read(machine, 0x03f4u, &value) != LIB_STATUS_OK ||
        (value & IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_DIO) == 0u ||
        !app_default_test_fdc_read_result(view.board, machine, result, sizeof(result)) ||
        (result[0] & IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_ABNORMAL) == 0u) goto done;

    ibmpc_machine_test_runtime_support_session_create_floppy(session);
    stage = 3u;
    ibmpc_hardware_test_board_base_support_fdc_refresh(view.board);
    if (x86_core_base_machine_bus_read(machine, 0x03f7u, &value) != LIB_STATUS_OK ||
        (value & 0x80u) == 0u) goto done;
    /* A real STEP clears disk-change; SEEK to the current PCN does not. */
    if (!app_default_test_fdc_command(view.board, machine, (const lib_u8[]){ 0x0fu, 0x00u, 0x01u }, 3u) ||
        !app_default_test_fdc_command(view.board, machine, (const lib_u8[]){ 0x08u }, 1u) ||
        !app_default_test_fdc_read_result(view.board, machine, result, 2u) ||
        !app_default_test_fdc_command(view.board, machine, (const lib_u8[]){ 0x0fu, 0x00u, 0x00u }, 3u) ||
        !app_default_test_fdc_command(view.board, machine, (const lib_u8[]){ 0x08u }, 1u) ||
        !app_default_test_fdc_read_result(view.board, machine, result, 2u)) goto done;
    ibmpc_hardware_test_board_base_support_fdc_refresh(view.board);
    if (x86_core_base_machine_bus_read(machine, 0x03f7u, &value) != LIB_STATUS_OK ||
        (value & 0x80u) != 0u) goto done;

    stage = 4u;
    if (!app_default_test_fdc_command(view.board, machine, specify_non_dma, sizeof(specify_non_dma)) ||
        !app_default_test_fdc_command(view.board, machine, format_track, sizeof(format_track)) ||
        !app_default_test_fdc_command(view.board, machine, format_id, sizeof(format_id)) ||
        !ibmpc_hardware_test_board_base_support_fdc_advance_ticks(view.board, 1u) ||
        !ibmpc_hardware_test_board_base_support_controller_scan_interrupt(view.board) ||
        !app_default_test_fdc_read_result(view.board, machine, result, sizeof(result)) ||
        result[0] != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_NORMAL ||
        !app_default_test_fdc_command(view.board, machine, (const lib_u8[]){ 0x08u }, 1u) ||
        !app_default_test_fdc_read_result(view.board, machine, result, 1u) ||
        result[0] != 0x80u) goto done;

    /* Protection is a real medium access mode, not a private flag mutation. */
    stage = 5u;
    lib_memory_set(protected_image, 0xa5u, sizeof(protected_image));
    if (lib_storage_file_writer_open(protected_path,
            LIB_STORAGE_FILE_WRITER_TRUNCATE, &writer) != LIB_STATUS_OK ||
        lib_storage_file_writer_write(writer, protected_image,
            sizeof(protected_image)) != LIB_STATUS_OK) goto done;
    if (lib_storage_file_writer_close(&writer) != LIB_STATUS_OK) {
        writer = LIB_NULL;
        goto done;
    }
    writer = LIB_NULL;
    if (ibmpc_machine_test_runtime_support_session_insert_floppy(session, protected_path,
            LIB_STORAGE_MEDIUM_READONLY)) goto done;
    if (!app_default_test_fdc_command(view.board, machine, write_sector, sizeof(write_sector)) ||
        x86_core_base_machine_bus_write(machine, 0x03f5u, 0x5au) != LIB_STATUS_OK ||
        !app_default_test_fdc_read_result(view.board, machine, result, sizeof(result)) ||
        (result[1] & 0x02u) == 0u) goto done;
    if (ibmpc_machine_test_runtime_support_session_eject_floppy(session) ||
        ibmpc_machine_test_runtime_support_session_insert_floppy(session, protected_path,
            LIB_STORAGE_MEDIUM_OVERLAY)) goto done;

    /* Reserved rate is rejected; restore this medium's 500-kbps rate. */
    stage = 6u;
    if (x86_core_base_machine_bus_write(machine, 0x03f7u, 0x03u) != LIB_STATUS_OK ||
        !app_default_test_fdc_command(view.board, machine, read_sector, sizeof(read_sector)) ||
        !app_default_test_fdc_read_result(view.board, machine, result, sizeof(result)) ||
        (result[1] & 0x04u) == 0u ||
        x86_core_base_machine_bus_write(machine, 0x03f7u, 0x00u) != LIB_STATUS_OK) goto done;

    if (!app_default_test_fdc_command(view.board, machine, read_sector, sizeof(read_sector)) ||
        x86_core_base_machine_bus_read(machine, 0x03f4u, &value) != LIB_STATUS_OK || (value &
        (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_RQM | IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_DIO | IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_NDM)) !=
        (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_RQM | IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_DIO | IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_NDM) ||
        x86_core_base_machine_bus_read(machine, 0x03f5u, &value) != LIB_STATUS_OK || value != 0xa5u)
        goto done;
    for (lib_u16 index = 1u; index < 512u; ++index)
        if (x86_core_base_machine_bus_read(machine, 0x03f5u, &value) != LIB_STATUS_OK) goto done;
    if (!app_default_test_fdc_read_result(view.board, machine, result, sizeof(result)) ||
        result[0] != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_NORMAL) goto done;
    failed = 0;
done:
    if (writer != LIB_NULL) (void)lib_storage_file_writer_close(&writer);
    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    (void)remove(protected_path);
    if (failed) {
        lib_c_printf("FDC-PORT:FAIL:%u\n", stage);
        return 1;
    }
    puts("FDC-PORT:OK");
    return 0;
}
