#include "../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include "../ibmpc-hardware/board-base/support/controller_fixture_interface.h"
#include <stdio.h>

#include "x86-core-base/machine/machine_interface.h"
#include "app-default/machine_config_interface.h"
#include "support/rom/session_assets_interface.h"

#define APP_DEFAULT_TEST_HDC_DATA_PORT 0x01f0u
#define APP_DEFAULT_TEST_HDC_ERROR_PORT 0x01f1u
#define APP_DEFAULT_TEST_HDC_SECTOR_COUNT_PORT 0x01f2u
#define APP_DEFAULT_TEST_HDC_SECTOR_NUMBER_PORT 0x01f3u
#define APP_DEFAULT_TEST_HDC_CYLINDER_LOW_PORT 0x01f4u
#define APP_DEFAULT_TEST_HDC_CYLINDER_HIGH_PORT 0x01f5u
#define APP_DEFAULT_TEST_HDC_DRIVE_HEAD_PORT 0x01f6u
#define APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT 0x01f7u
#define APP_DEFAULT_TEST_HDC_ALT_STATUS_CONTROL_PORT 0x03f6u

static lib_i32 app_default_test_hdc_write(x86_core_base_machine_context *machine, lib_u16 port, lib_u32 value)
{
    return x86_core_base_machine_bus_write(machine, port, value) == LIB_STATUS_OK;
}

static lib_i32 app_default_test_hdc_read(x86_core_base_machine_context *machine, lib_u16 port, lib_u32 *value)
{
    return x86_core_base_machine_bus_read(machine, port, value) == LIB_STATUS_OK;
}

static lib_i32 app_default_test_hdc_complete_command(ibmpc_hardware_board_base_state *board)
{
    if (board == LIB_NULL) return 0;
    ibmpc_hardware_test_board_base_support_hdc_service(board);
    return 1;
}

static lib_i32 app_default_test_hdc_program_chs(ibmpc_machine_runtime_instance *session)
{
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    return app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_SECTOR_COUNT_PORT, 1u) &&
        app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_SECTOR_NUMBER_PORT, 1u) &&
        app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_CYLINDER_LOW_PORT, 0u) &&
        app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_CYLINDER_HIGH_PORT, 0u) &&
        app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_DRIVE_HEAD_PORT, 0u);
}

static lib_i32 app_default_test_hdc_program_lba(ibmpc_machine_runtime_instance *session, lib_u32 lba,
    lib_u8 sector_count)
{
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    return app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_SECTOR_COUNT_PORT,
            sector_count) &&
        app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_SECTOR_NUMBER_PORT,
            (lib_u8)lba) &&
        app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_CYLINDER_LOW_PORT,
            (lib_u8)(lba >> 8u)) &&
        app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_CYLINDER_HIGH_PORT,
            (lib_u8)(lba >> 16u)) &&
        app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_DRIVE_HEAD_PORT,
            0x40u | (lib_u8)(lba >> 24u));
}

static lib_i32 app_default_test_hdc_drain_data(x86_core_base_machine_context *machine,
    ibmpc_hardware_board_base_state *board, lib_u16 *first_word)
{
    lib_size index;
    lib_u32 value;

    for (index = 0u; index < 256u; ++index) {
        if (!app_default_test_hdc_read(machine, APP_DEFAULT_TEST_HDC_DATA_PORT, &value)) return 0;
        if (index == 0u && first_word != LIB_NULL) *first_word = (lib_u16)value;
    }
    ibmpc_hardware_test_board_base_support_hdc_service(board);
    return 1;
}

static lib_i32 app_default_test_hdc_fill_data(x86_core_base_machine_context *machine,
    ibmpc_hardware_board_base_state *board, lib_u16 first_word)
{
    lib_size index;

    for (index = 0u; index < 256u; ++index) {
        if (!app_default_test_hdc_write(machine, APP_DEFAULT_TEST_HDC_DATA_PORT,
                index == 0u ? first_word : 0u)) return 0;
    }
    ibmpc_hardware_test_board_base_support_hdc_service(board);
    return 1;
}

static lib_i32 app_default_test_hdc_profile_contract_is_valid(void)
{
    const ibmpc_hardware_board_base_pc_at_descriptor *profile =
        app_default_default_pc_at_descriptor_get();
    const ibmpc_hardware_board_base_hdc_config *hdc;

    if (profile == LIB_NULL) return 0;
    hdc = &profile->hdc;
    return hdc->protocol == IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO &&
        hdc->bus.task_file.data_port == APP_DEFAULT_TEST_HDC_DATA_PORT &&
        hdc->bus.task_file.error_features_port == APP_DEFAULT_TEST_HDC_ERROR_PORT &&
        hdc->bus.task_file.sector_count_port == APP_DEFAULT_TEST_HDC_SECTOR_COUNT_PORT &&
        hdc->bus.task_file.sector_number_port == APP_DEFAULT_TEST_HDC_SECTOR_NUMBER_PORT &&
        hdc->bus.task_file.cylinder_low_port == APP_DEFAULT_TEST_HDC_CYLINDER_LOW_PORT &&
        hdc->bus.task_file.cylinder_high_port == APP_DEFAULT_TEST_HDC_CYLINDER_HIGH_PORT &&
        hdc->bus.task_file.drive_head_port == APP_DEFAULT_TEST_HDC_DRIVE_HEAD_PORT &&
        hdc->bus.task_file.status_command_port == APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT &&
        hdc->bus.task_file.alternate_status_device_control_port == APP_DEFAULT_TEST_HDC_ALT_STATUS_CONTROL_PORT &&
        hdc->irq == 14u && hdc->service.command_ticks == 200u &&
        hdc->service.next_sector_ticks == 200u &&
        hdc->bus.task_file.lba28_supported;
}

static lib_i32 app_default_test_hdc_progress_probe(ibmpc_machine_runtime_instance *session)
{
    lib_u32 value;
    lib_u16 word;

    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    if (!app_default_test_hdc_program_lba(session, 0u, 2u) ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, 0x20u) ||
        ibmpc_hardware_test_board_base_support_hdc_observe(view.board).phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_PENDING_COMMAND ||
        ibmpc_hardware_test_board_base_support_hdc_observe(view.board).next_service_tick !=
            ibmpc_hardware_test_board_base_support_hdc_observe(view.board).elapsed_ticks + 200u ||
        !app_default_test_hdc_complete_command(view.board) ||
        !app_default_test_hdc_drain_data(view.core, view.board, &word) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_SECTOR_COUNT_PORT, &value) ||
        value != 1u || !app_default_test_hdc_read(view.core,
            APP_DEFAULT_TEST_HDC_SECTOR_NUMBER_PORT, &value) || value != 1u ||
        !ibmpc_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, &value) ||
        ibmpc_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !app_default_test_hdc_drain_data(view.core, view.board, &word) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_SECTOR_COUNT_PORT, &value) ||
        value != 0u || !app_default_test_hdc_read(view.core,
            APP_DEFAULT_TEST_HDC_SECTOR_NUMBER_PORT, &value) || value != 1u) return 0;
    if (!app_default_test_hdc_program_lba(session, 3u, 2u) ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, 0x30u) ||
        !app_default_test_hdc_complete_command(view.board) ||
        !app_default_test_hdc_fill_data(view.core, view.board, 0x1357u) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_SECTOR_COUNT_PORT, &value) ||
        value != 1u || !app_default_test_hdc_fill_data(view.core, view.board, 0x2468u) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_SECTOR_COUNT_PORT, &value) ||
        value != 0u || !app_default_test_hdc_program_lba(session, 3u, 2u) ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, 0x20u) ||
        !app_default_test_hdc_complete_command(view.board) ||
        !app_default_test_hdc_drain_data(view.core, view.board, &word) || word != 0x1357u ||
        !app_default_test_hdc_drain_data(view.core, view.board, &word) || word != 0x2468u) return 0;
    return 1;
}

lib_i32 main(void)
{
    ibmpc_machine_runtime_config config = {0};
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    ibmpc_machine_runtime_instance *no_media = LIB_NULL;
    ibmpc_hardware_board_base_media_info media_info = {0};
    ibmpc_hardware_board_base_media_result media_result = {0};
    lib_u32 value;
    lib_u32 invalid_lba;
    lib_u16 word = 0u;
    lib_i32 failed = 0;

    config.create_hdd_cylinders = 2u;
    if (!app_default_test_hdc_profile_contract_is_valid() ||
        app_default_test_support_rom_default_pc_at_session_create(&config, &session) != LIB_STATUS_OK ||
        session == LIB_NULL) goto fail;
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    if (view.core == LIB_NULL) goto fail;
    const ibmpc_hardware_board_base_media_info disk =
        ibmpc_machine_test_runtime_support_session_disk_info(session);
    invalid_lba = (lib_u32)disk.geometry.cylinders * disk.geometry.heads *
        disk.geometry.sectors_per_track;
    if (ibmpc_machine_test_runtime_support_session_query_disk(session,
            &media_info, &media_result) != LIB_STATUS_OK ||
        media_result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK || !media_info.present ||
        media_info.geometry.cylinders != 2u ||
        !ibmpc_hardware_test_board_base_support_hdc_binding_is_present(view.board) ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, 0xecu) ||
        !app_default_test_hdc_complete_command(view.board) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_ALT_STATUS_CONTROL_PORT, &value) ||
        value != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC |
            IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRQ) || !ibmpc_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, &value) ||
        ibmpc_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !app_default_test_hdc_drain_data(view.core, view.board, &word) || word != 0x0040u ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, &value) ||
        value != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC) ||
        !app_default_test_hdc_program_chs(session) ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, 0x30u) ||
        !app_default_test_hdc_complete_command(view.board) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, &value) ||
        value != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC |
            IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRQ) ||
        !app_default_test_hdc_fill_data(view.core, view.board, 0xa55au) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, &value) ||
        value != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC) ||
        !app_default_test_hdc_program_chs(session) ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, 0x20u) ||
        !app_default_test_hdc_complete_command(view.board) ||
        !app_default_test_hdc_drain_data(view.core, view.board, &word) || word != 0xa55au ||
        !app_default_test_hdc_program_lba(session, 1u, 1u) ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, 0x30u) ||
        !app_default_test_hdc_complete_command(view.board) ||
        !app_default_test_hdc_fill_data(view.core, view.board, 0x5aa5u) ||
        !app_default_test_hdc_program_lba(session, 1u, 1u) ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, 0x20u) ||
        !app_default_test_hdc_complete_command(view.board) ||
        !app_default_test_hdc_drain_data(view.core, view.board, &word) || word != 0x5aa5u ||
        !app_default_test_hdc_program_lba(session, 0u, 0u) ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, 0x20u) ||
        !app_default_test_hdc_complete_command(view.board) ||
        ibmpc_hardware_test_board_base_support_hdc_observe(view.board).sectors_remaining != 256u ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_ALT_STATUS_CONTROL_PORT, &value) ||
        !ibmpc_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, &value) ||
        ibmpc_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_DATA_PORT, &value) ||
        ibmpc_hardware_test_board_base_support_hdc_observe(view.board).sectors_remaining != 256u ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_ALT_STATUS_CONTROL_PORT, 0x04u) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, &value) ||
        value != IBMPC_HARDWARE_CHIPS_HDC_STATUS_BSY || ibmpc_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, 0x20u) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, &value) ||
        value != IBMPC_HARDWARE_CHIPS_HDC_STATUS_BSY ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_ALT_STATUS_CONTROL_PORT, 0x00u) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, &value) ||
        value != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC) ||
        !app_default_test_hdc_program_lba(session, invalid_lba, 1u) ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, 0x20u) ||
        !app_default_test_hdc_complete_command(view.board) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, &value) ||
        value != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_ERR) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_ERROR_PORT, &value) ||
        value != IBMPC_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_DRIVE_HEAD_PORT, 0x10u) ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, 0xecu) ||
        !app_default_test_hdc_complete_command(view.board) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, &value) ||
        value != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_ERR) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_ERROR_PORT, &value) ||
        value != IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, 0x99u) ||
        !app_default_test_hdc_complete_command(view.board) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, &value) ||
        value != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_ERR) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_ERROR_PORT, &value) ||
        value != IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_ALT_STATUS_CONTROL_PORT, 0x04u) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, &value) ||
        value != IBMPC_HARDWARE_CHIPS_HDC_STATUS_BSY ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_ALT_STATUS_CONTROL_PORT, 0x00u) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, &value) ||
        value != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC) ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_ALT_STATUS_CONTROL_PORT,
            IBMPC_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_NIEN) ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, 0xecu) ||
        !app_default_test_hdc_complete_command(view.board) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_ALT_STATUS_CONTROL_PORT, &value) ||
        value != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC |
            IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRQ) || ibmpc_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_ALT_STATUS_CONTROL_PORT, 0x00u) ||
        !ibmpc_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, &value) ||
        ibmpc_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !app_default_test_hdc_drain_data(view.core, view.board, &word) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, &value) ||
        !app_default_test_hdc_write(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, 0xecu) ||
        !app_default_test_hdc_complete_command(view.board) ||
        !ibmpc_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !app_default_test_hdc_read(view.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, &value) ||
        !app_default_test_hdc_drain_data(view.core, view.board, &word)) {
        failed = 1;
    }
    if (!failed && !app_default_test_hdc_progress_probe(session)) failed = 1;
    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    session = LIB_NULL;

    if (failed || app_default_test_support_rom_default_pc_at_session_create(LIB_NULL, &no_media) != LIB_STATUS_OK ||
        no_media == LIB_NULL || !app_default_test_hdc_program_chs(no_media)) goto fail;
    const ibmpc_machine_test_runtime_support_session_view empty = ibmpc_machine_test_runtime_support_session_observe(no_media);
    if (!app_default_test_hdc_write(empty.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, 0x20u) ||
        !app_default_test_hdc_complete_command(empty.board) ||
        !app_default_test_hdc_read(empty.core, APP_DEFAULT_TEST_HDC_STATUS_COMMAND_PORT, &value) ||
        value != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_ERR) ||
        !app_default_test_hdc_read(empty.core, APP_DEFAULT_TEST_HDC_ERROR_PORT, &value) ||
        value != IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT) {
        failed = 1;
    }
    failed |= ibmpc_machine_runtime_destroy(no_media) != LIB_STATUS_OK;
    if (failed) return 1;
    printf("ATA-NIEN:VM-PORT:OK\n");
    printf("ATA-PIO-PROGRESS:PORT:OK lba=%04X irq=14\n",
        0x5aa5u);
    return 0;

fail:
    ibmpc_machine_runtime_destroy(session);
    ibmpc_machine_runtime_destroy(no_media);
    return 1;
}
