#include "../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/memory_interface.h"
#include "../ibmpc-hardware/board-base/support/controller_fixture_interface.h"
#include <stdio.h>

#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/memory_interface.h"
#include "support/rom/session_assets_interface.h"

#define APP_DEFAULT_TEST_FDC_READ_TRACK_IMAGE_BYTES (1440u * 1024u)

static lib_u8 app_default_test_fdc_read_track_image[APP_DEFAULT_TEST_FDC_READ_TRACK_IMAGE_BYTES];

static void app_default_test_fdc_read_track_boot_loop(void)
{
    lib_memory_set(app_default_test_fdc_read_track_image, 0, sizeof(app_default_test_fdc_read_track_image));
    app_default_test_fdc_read_track_image[0] = 0xebu;
    app_default_test_fdc_read_track_image[1] = 0xfeu;
    app_default_test_fdc_read_track_image[510u] = 0x55u;
    app_default_test_fdc_read_track_image[511u] = 0xaau;
}

static lib_bool app_default_test_fdc_read_track_write_dma2(x86_core_base_machine_context *machine)
{
    return x86_core_base_machine_bus_write(machine, 0x000cu, 0u) == LIB_STATUS_OK &&
        x86_core_base_machine_bus_write(machine, 0x0004u, 0x00u) == LIB_STATUS_OK &&
        x86_core_base_machine_bus_write(machine, 0x0004u, 0x05u) == LIB_STATUS_OK &&
        x86_core_base_machine_bus_write(machine, 0x0005u, 0xffu) == LIB_STATUS_OK &&
        x86_core_base_machine_bus_write(machine, 0x0005u, 0x23u) == LIB_STATUS_OK &&
        x86_core_base_machine_bus_write(machine, 0x0081u, 0u) == LIB_STATUS_OK &&
        x86_core_base_machine_bus_write(machine, 0x000bu, 0x86u) == LIB_STATUS_OK &&
        x86_core_base_machine_bus_write(machine, 0x000au, 0x02u) == LIB_STATUS_OK &&
        x86_core_base_machine_bus_write(machine, 0x00d4u, 0x00u) == LIB_STATUS_OK;
}

static lib_bool app_default_test_fdc_read_track_command(ibmpc_hardware_board_base_state *board, x86_core_base_machine_context *machine,
    const lib_u8 *bytes, lib_size count)
{
    lib_size index;

    for (index = 0u; index < count; ++index)
        if (x86_core_base_machine_bus_write(machine, 0x03f5u, bytes[index]) != LIB_STATUS_OK)
            return LIB_FALSE;
    return ibmpc_hardware_test_board_base_support_fdc_advance_ticks(board, 1u) &&
        ibmpc_hardware_test_board_base_support_fdc_advance_ticks(board, 1u);
}

static lib_bool app_default_test_fdc_read_track_read(x86_core_base_machine_context *machine, lib_u8 *bytes, lib_size count)
{
    lib_u32 value;
    for (lib_size index = 0u; index < count; ++index) {
        if (x86_core_base_machine_bus_read(machine, 0x03f5u, &value) != LIB_STATUS_OK)
            return LIB_FALSE;
        bytes[index] = (lib_u8)value;
    }
    return LIB_TRUE;
}

lib_i32 main(void)
{
    static const lib_u8 specify_dma[] = {0x03u, 0xdfu, 0x02u};
    static const lib_u8 read_track[] = {
        0x42u, 0x00u, 0x00u, 0x00u, 0x01u, 0x02u, 0x12u, 0x1bu, 0xffu
    };
    const ibmpc_machine_runtime_config config = {
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    x86_core_base_machine_context *machine;
    lib_u32 value;
    lib_u8 expected[512u * 18u] = {0};
    lib_u8 actual[sizeof(expected)] = {0};
    lib_u8 untouched[sizeof(actual)] = {0};
    lib_u8 result[7] = {0};
    lib_size index;
    char stage = '0';
    lib_i32 failed = 1;
    lib_bool advanced = LIB_FALSE;

    stage = '1';
    app_default_test_fdc_read_track_boot_loop();
    {
        ibmpc_machine_runtime_config fixture_config = config;
        if (app_default_test_support_rom_default_pc_at_session_create(&fixture_config, &session) != LIB_STATUS_OK ||
            session == LIB_NULL || ibmpc_machine_test_runtime_support_session_observe(session).core == LIB_NULL) goto done;
        if (ibmpc_machine_test_runtime_support_session_replace_floppy(session, app_default_test_fdc_read_track_image,
                sizeof(app_default_test_fdc_read_track_image)) != 0) goto done;
    }
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    machine = view.core;
    stage = '3';
    /* 1.44MB: 500 kbps. */
    if (x86_core_base_machine_bus_write(machine, 0x03f7u, 0x00u) != LIB_STATUS_OK) goto done;
    for (index = 0u; index < sizeof(expected); ++index) {
        expected[index] = (lib_u8)((index * 17u) ^ (index >> 4u));
        if (ibmpc_machine_test_runtime_support_session_write_floppy(session,
                index, &expected[index], 1u) != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) {
            goto done;
        }
    }
    /* DOR NRS/ENRQ without selected-drive ME0 must fail before DMA can touch
     * RAM. ME1 does not make selected drive 0 ready either. */
    if (x86_core_base_machine_bus_write(machine, 0x03f2u, 0x0cu) != LIB_STATUS_OK) goto done;
    stage = '4';
    if (!app_default_test_fdc_read_track_write_dma2(machine) ||
        !app_default_test_fdc_read_track_command(view.board, machine, specify_dma, sizeof(specify_dma)) ||
        !app_default_test_fdc_read_track_command(view.board, machine, read_track, sizeof(read_track)) ||
        !ibmpc_hardware_test_board_base_support_fdc_interrupt_matches(view.board, LIB_TRUE) ||
        !app_default_test_fdc_read_track_read(machine, result, sizeof(result)) ||
        result[0] != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_ABNORMAL || result[1] != 0x04u ||
        x86_core_base_machine_memory_read(view.core, 0x0500u, actual,
        sizeof(actual)) != LIB_STATUS_OK || lib_memory_compare(actual, untouched,
        sizeof(actual)) != 0 ||
        !app_default_test_fdc_read_track_command(view.board, machine, (const lib_u8[]){0x08u}, 1u) ||
        !app_default_test_fdc_read_track_read(machine, result, 2u) ||
        !ibmpc_hardware_test_board_base_support_fdc_interrupt_matches(view.board, LIB_FALSE) ||
        x86_core_base_machine_bus_write(machine, 0x03f2u, 0x2cu) != LIB_STATUS_OK ||
        !app_default_test_fdc_read_track_command(view.board, machine, read_track, sizeof(read_track)) ||
        !ibmpc_hardware_test_board_base_support_fdc_interrupt_matches(view.board, LIB_TRUE) ||
        !app_default_test_fdc_read_track_read(machine, result, sizeof(result)) ||
        result[0] != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_ABNORMAL || result[1] != 0x04u ||
        !app_default_test_fdc_read_track_command(view.board, machine, (const lib_u8[]){0x08u}, 1u) ||
        !app_default_test_fdc_read_track_read(machine, result, 2u) ||
        !ibmpc_hardware_test_board_base_support_fdc_interrupt_matches(view.board, LIB_FALSE) ||
        x86_core_base_machine_bus_write(machine, 0x03f2u, 0x1cu) != LIB_STATUS_OK ||
        !app_default_test_fdc_read_track_write_dma2(machine) ||
        !app_default_test_fdc_read_track_command(view.board, machine, read_track, sizeof(read_track)))
        goto done;
    stage = '5';
    /* Bound phase-level progression for the entire 18-sector transfer,
     * not merely 1024 events. Reaching this bound is never success. */
    for (index = 0u; index < sizeof(expected) * 16u + 1024u &&
            !ibmpc_hardware_test_board_base_support_fdc_interrupt_matches(view.board, LIB_TRUE);
            ++index) {
        if (x86_core_base_machine_advance_to_next_deadline(view.core,
                &advanced) != LIB_STATUS_OK || !advanced) goto done;
    }
    if (!ibmpc_hardware_test_board_base_support_fdc_interrupt_matches(view.board, LIB_TRUE) ||
        x86_core_base_machine_memory_read(view.core, 0x0500u, actual,
            sizeof(actual)) != LIB_STATUS_OK) {
        goto done;
    }
    if (lib_memory_compare(expected, actual, sizeof(expected)) != 0) goto done;
    stage = '6';
    if (ibmpc_hardware_test_board_base_support_fdc_interrupt_matches(view.board, LIB_TRUE)) {
        if (!app_default_test_fdc_read_track_read(machine, result, sizeof(result)) ||
            result[0] != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_NORMAL || result[1] != 0u ||
            result[2] != 0u || result[3] != 0u || result[4] != 0u ||
            result[5] != 0x13u || result[6] != 0x02u ||
            !app_default_test_fdc_read_track_command(view.board, machine,
                (const lib_u8[]){0x08u}, 1u) ||
            !app_default_test_fdc_read_track_read(machine, result, 2u) ||
            !ibmpc_hardware_test_board_base_support_fdc_interrupt_matches(view.board, LIB_FALSE)) goto done;
    } else {
        if (x86_core_base_machine_bus_read(machine, 0x03f4u, &value) != LIB_STATUS_OK ||
            value != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_RQM) goto done;
    }
    stage = '7';

    /* Non-MFM stays an owner-local no-data result, not a second command form. */
    if (!app_default_test_fdc_read_track_command(view.board, machine, (const lib_u8[]){
        0x02u, 0x00u, 0x00u, 0x00u, 0x01u, 0x02u, 0x12u, 0x1bu, 0xffu
    }, 9u) || !app_default_test_fdc_read_track_read(machine, result, sizeof(result)) ||
        result[0] != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_ABNORMAL || result[1] != 0x04u ||
        !app_default_test_fdc_read_track_command(view.board, machine, (const lib_u8[]){0x08u}, 1u) ||
        !app_default_test_fdc_read_track_read(machine, result, 2u) ||
        !ibmpc_hardware_test_board_base_support_fdc_interrupt_matches(view.board, LIB_FALSE)) goto done;

    stage = '8';
    failed = 0;
done:
    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    if (failed) {
        fprintf(stderr,
            "FDC read-track failed at %c, data=%02x/%02x result=%02x %02x %02x %02x %02x %02x %02x\n",
            stage, actual[512],
            expected[512], result[0], result[1], result[2], result[3], result[4],
            result[5], result[6]);
        return 1;
    }
    printf("FDC-MOTOR:PORT:OK\n");
    printf("FDC:READ-TRACK:OK\n");
    return 0;
}
