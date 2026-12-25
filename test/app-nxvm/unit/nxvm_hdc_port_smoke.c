#include "../../nxvm-machine/runtime/support/session_checks_interface.h"
#include "nxvm-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include "../../nxvm-hardware/board-base/support/controller_fixture_interface.h"
#include <stdio.h>

#include "x86-core-base/machine/machine_interface.h"
#include "app-nxvm/machine_config_interface.h"
#include "../support/rom/session_assets_interface.h"

#define HDC_DATA_PORT 0x01f0u
#define HDC_ERROR_PORT 0x01f1u
#define HDC_SECTOR_COUNT_PORT 0x01f2u
#define HDC_SECTOR_NUMBER_PORT 0x01f3u
#define HDC_CYLINDER_LOW_PORT 0x01f4u
#define HDC_CYLINDER_HIGH_PORT 0x01f5u
#define HDC_DRIVE_HEAD_PORT 0x01f6u
#define HDC_STATUS_COMMAND_PORT 0x01f7u
#define HDC_ALT_STATUS_CONTROL_PORT 0x03f6u

static lib_i32 vm_hdc_write(x86_core_base_machine_context *machine, lib_u16 port, lib_u32 value)
{
    return x86_core_base_machine_bus_write(machine, port, value) == LIB_STATUS_OK;
}

static lib_i32 vm_hdc_read(x86_core_base_machine_context *machine, lib_u16 port, lib_u32 *value)
{
    return x86_core_base_machine_bus_read(machine, port, value) == LIB_STATUS_OK;
}

static lib_i32 vm_hdc_complete_command(nxvm_hardware_board_base_state *board)
{
    if (board == LIB_NULL) return 0;
    nxvm_hardware_test_board_base_support_hdc_service(board);
    return 1;
}

static lib_i32 vm_hdc_program_chs(nxvm_machine_runtime_instance *session)
{
    const nxvm_machine_test_runtime_support_session_view view = nxvm_machine_test_runtime_support_session_observe(session);
    return vm_hdc_write(view.core, HDC_SECTOR_COUNT_PORT, 1u) &&
        vm_hdc_write(view.core, HDC_SECTOR_NUMBER_PORT, 1u) &&
        vm_hdc_write(view.core, HDC_CYLINDER_LOW_PORT, 0u) &&
        vm_hdc_write(view.core, HDC_CYLINDER_HIGH_PORT, 0u) &&
        vm_hdc_write(view.core, HDC_DRIVE_HEAD_PORT, 0u);
}

static lib_i32 vm_hdc_program_lba(nxvm_machine_runtime_instance *session, lib_u32 lba,
    lib_u8 sector_count)
{
    const nxvm_machine_test_runtime_support_session_view view = nxvm_machine_test_runtime_support_session_observe(session);
    return vm_hdc_write(view.core, HDC_SECTOR_COUNT_PORT,
            sector_count) &&
        vm_hdc_write(view.core, HDC_SECTOR_NUMBER_PORT,
            (lib_u8)lba) &&
        vm_hdc_write(view.core, HDC_CYLINDER_LOW_PORT,
            (lib_u8)(lba >> 8u)) &&
        vm_hdc_write(view.core, HDC_CYLINDER_HIGH_PORT,
            (lib_u8)(lba >> 16u)) &&
        vm_hdc_write(view.core, HDC_DRIVE_HEAD_PORT,
            0x40u | (lib_u8)(lba >> 24u));
}

static lib_i32 vm_hdc_drain_data(x86_core_base_machine_context *machine,
    nxvm_hardware_board_base_state *board, lib_u16 *first_word)
{
    lib_size index;
    lib_u32 value;

    for (index = 0u; index < 256u; ++index) {
        if (!vm_hdc_read(machine, HDC_DATA_PORT, &value)) return 0;
        if (index == 0u && first_word != LIB_NULL) *first_word = (lib_u16)value;
    }
    nxvm_hardware_test_board_base_support_hdc_service(board);
    return 1;
}

static lib_i32 vm_hdc_fill_data(x86_core_base_machine_context *machine,
    nxvm_hardware_board_base_state *board, lib_u16 first_word)
{
    lib_size index;

    for (index = 0u; index < 256u; ++index) {
        if (!vm_hdc_write(machine, HDC_DATA_PORT,
                index == 0u ? first_word : 0u)) return 0;
    }
    nxvm_hardware_test_board_base_support_hdc_service(board);
    return 1;
}

static lib_i32 vm_hdc_profile_contract_is_valid(void)
{
    const nxvm_hardware_board_base_pc_at_descriptor *profile =
        vm_profile_default_pc_at_descriptor_get();
    const nxvm_hardware_board_base_hdc_config *hdc;

    if (profile == LIB_NULL) return 0;
    hdc = &profile->hdc;
    return hdc->protocol == NXVM_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO &&
        hdc->bus.task_file.data_port == HDC_DATA_PORT &&
        hdc->bus.task_file.error_features_port == HDC_ERROR_PORT &&
        hdc->bus.task_file.sector_count_port == HDC_SECTOR_COUNT_PORT &&
        hdc->bus.task_file.sector_number_port == HDC_SECTOR_NUMBER_PORT &&
        hdc->bus.task_file.cylinder_low_port == HDC_CYLINDER_LOW_PORT &&
        hdc->bus.task_file.cylinder_high_port == HDC_CYLINDER_HIGH_PORT &&
        hdc->bus.task_file.drive_head_port == HDC_DRIVE_HEAD_PORT &&
        hdc->bus.task_file.status_command_port == HDC_STATUS_COMMAND_PORT &&
        hdc->bus.task_file.alternate_status_device_control_port == HDC_ALT_STATUS_CONTROL_PORT &&
        hdc->irq == 14u && hdc->service.command_ticks == 200u &&
        hdc->service.next_sector_ticks == 200u &&
        hdc->bus.task_file.lba28_supported;
}

static lib_i32 vm_hdc_progress_probe(nxvm_machine_runtime_instance *session)
{
    lib_u32 value;
    lib_u16 word;

    const nxvm_machine_test_runtime_support_session_view view = nxvm_machine_test_runtime_support_session_observe(session);
    if (!vm_hdc_program_lba(session, 0u, 2u) ||
        !vm_hdc_write(view.core, HDC_STATUS_COMMAND_PORT, 0x20u) ||
        nxvm_hardware_test_board_base_support_hdc_observe(view.board).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_PENDING_COMMAND ||
        nxvm_hardware_test_board_base_support_hdc_observe(view.board).next_service_tick !=
            nxvm_hardware_test_board_base_support_hdc_observe(view.board).elapsed_ticks + 200u ||
        !vm_hdc_complete_command(view.board) ||
        !vm_hdc_drain_data(view.core, view.board, &word) ||
        !vm_hdc_read(view.core, HDC_SECTOR_COUNT_PORT, &value) ||
        value != 1u || !vm_hdc_read(view.core,
            HDC_SECTOR_NUMBER_PORT, &value) || value != 1u ||
        !nxvm_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !vm_hdc_read(view.core, HDC_STATUS_COMMAND_PORT, &value) ||
        nxvm_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !vm_hdc_drain_data(view.core, view.board, &word) ||
        !vm_hdc_read(view.core, HDC_SECTOR_COUNT_PORT, &value) ||
        value != 0u || !vm_hdc_read(view.core,
            HDC_SECTOR_NUMBER_PORT, &value) || value != 1u) return 0;
    if (!vm_hdc_program_lba(session, 3u, 2u) ||
        !vm_hdc_write(view.core, HDC_STATUS_COMMAND_PORT, 0x30u) ||
        !vm_hdc_complete_command(view.board) ||
        !vm_hdc_fill_data(view.core, view.board, 0x1357u) ||
        !vm_hdc_read(view.core, HDC_SECTOR_COUNT_PORT, &value) ||
        value != 1u || !vm_hdc_fill_data(view.core, view.board, 0x2468u) ||
        !vm_hdc_read(view.core, HDC_SECTOR_COUNT_PORT, &value) ||
        value != 0u || !vm_hdc_program_lba(session, 3u, 2u) ||
        !vm_hdc_write(view.core, HDC_STATUS_COMMAND_PORT, 0x20u) ||
        !vm_hdc_complete_command(view.board) ||
        !vm_hdc_drain_data(view.core, view.board, &word) || word != 0x1357u ||
        !vm_hdc_drain_data(view.core, view.board, &word) || word != 0x2468u) return 0;
    return 1;
}

lib_i32 main(void)
{
    nxvm_machine_runtime_config config = {0};
    nxvm_machine_runtime_instance *session = LIB_NULL;
    nxvm_machine_runtime_instance *no_media = LIB_NULL;
    nxvm_hardware_board_base_media_info media_info = {0};
    nxvm_hardware_board_base_media_result media_result = {0};
    lib_u32 value;
    lib_u32 invalid_lba;
    lib_u16 word = 0u;
    lib_i32 failed = 0;

    config.create_hdd_cylinders = 2u;
    if (!vm_hdc_profile_contract_is_valid() ||
        vm_test_default_pc_at_session_create(&config, &session) != LIB_STATUS_OK ||
        session == LIB_NULL || nxvm_machine_test_runtime_support_session_observe(session).core == LIB_NULL) goto fail;
    const nxvm_machine_test_runtime_support_session_view view = nxvm_machine_test_runtime_support_session_observe(session);
    invalid_lba = (lib_u32)nxvm_machine_test_runtime_support_session_disk_info(session).geometry.cylinders * nxvm_machine_test_runtime_support_session_disk_info(session).geometry.heads *
        nxvm_machine_test_runtime_support_session_disk_info(session).geometry.sectors_per_track;
    if (nxvm_machine_test_runtime_support_session_query_disk(session,
            &media_info, &media_result) != LIB_STATUS_OK ||
        media_result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK || !media_info.present ||
        media_info.geometry.cylinders != 2u ||
        !nxvm_hardware_test_board_base_support_hdc_binding_is_present(view.board) ||
        !vm_hdc_write(view.core, HDC_STATUS_COMMAND_PORT, 0xecu) ||
        !vm_hdc_complete_command(view.board) ||
        !vm_hdc_read(view.core, HDC_ALT_STATUS_CONTROL_PORT, &value) ||
        value != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_DSC |
            NXVM_HARDWARE_CHIPS_HDC_STATUS_DRQ) || !nxvm_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !vm_hdc_read(view.core, HDC_STATUS_COMMAND_PORT, &value) ||
        nxvm_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !vm_hdc_drain_data(view.core, view.board, &word) || word != 0x0040u ||
        !vm_hdc_read(view.core, HDC_STATUS_COMMAND_PORT, &value) ||
        value != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_DSC) ||
        !vm_hdc_program_chs(session) ||
        !vm_hdc_write(view.core, HDC_STATUS_COMMAND_PORT, 0x30u) ||
        !vm_hdc_complete_command(view.board) ||
        !vm_hdc_read(view.core, HDC_STATUS_COMMAND_PORT, &value) ||
        value != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_DSC |
            NXVM_HARDWARE_CHIPS_HDC_STATUS_DRQ) ||
        !vm_hdc_fill_data(view.core, view.board, 0xa55au) ||
        !vm_hdc_read(view.core, HDC_STATUS_COMMAND_PORT, &value) ||
        value != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_DSC) ||
        !vm_hdc_program_chs(session) ||
        !vm_hdc_write(view.core, HDC_STATUS_COMMAND_PORT, 0x20u) ||
        !vm_hdc_complete_command(view.board) ||
        !vm_hdc_drain_data(view.core, view.board, &word) || word != 0xa55au ||
        !vm_hdc_program_lba(session, 1u, 1u) ||
        !vm_hdc_write(view.core, HDC_STATUS_COMMAND_PORT, 0x30u) ||
        !vm_hdc_complete_command(view.board) ||
        !vm_hdc_fill_data(view.core, view.board, 0x5aa5u) ||
        !vm_hdc_program_lba(session, 1u, 1u) ||
        !vm_hdc_write(view.core, HDC_STATUS_COMMAND_PORT, 0x20u) ||
        !vm_hdc_complete_command(view.board) ||
        !vm_hdc_drain_data(view.core, view.board, &word) || word != 0x5aa5u ||
        !vm_hdc_program_lba(session, 0u, 0u) ||
        !vm_hdc_write(view.core, HDC_STATUS_COMMAND_PORT, 0x20u) ||
        !vm_hdc_complete_command(view.board) ||
        nxvm_hardware_test_board_base_support_hdc_observe(view.board).sectors_remaining != 256u ||
        !vm_hdc_read(view.core, HDC_ALT_STATUS_CONTROL_PORT, &value) ||
        !nxvm_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !vm_hdc_read(view.core, HDC_STATUS_COMMAND_PORT, &value) ||
        nxvm_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !vm_hdc_read(view.core, HDC_DATA_PORT, &value) ||
        nxvm_hardware_test_board_base_support_hdc_observe(view.board).sectors_remaining != 256u ||
        !vm_hdc_write(view.core, HDC_ALT_STATUS_CONTROL_PORT, 0x04u) ||
        !vm_hdc_read(view.core, HDC_STATUS_COMMAND_PORT, &value) ||
        value != NXVM_HARDWARE_CHIPS_HDC_STATUS_BSY || nxvm_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !vm_hdc_write(view.core, HDC_STATUS_COMMAND_PORT, 0x20u) ||
        !vm_hdc_read(view.core, HDC_STATUS_COMMAND_PORT, &value) ||
        value != NXVM_HARDWARE_CHIPS_HDC_STATUS_BSY ||
        !vm_hdc_write(view.core, HDC_ALT_STATUS_CONTROL_PORT, 0x00u) ||
        !vm_hdc_read(view.core, HDC_STATUS_COMMAND_PORT, &value) ||
        value != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_DSC) ||
        !vm_hdc_program_lba(session, invalid_lba, 1u) ||
        !vm_hdc_write(view.core, HDC_STATUS_COMMAND_PORT, 0x20u) ||
        !vm_hdc_complete_command(view.board) ||
        !vm_hdc_read(view.core, HDC_STATUS_COMMAND_PORT, &value) ||
        value != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_ERR) ||
        !vm_hdc_read(view.core, HDC_ERROR_PORT, &value) ||
        value != NXVM_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND ||
        !vm_hdc_write(view.core, HDC_DRIVE_HEAD_PORT, 0x10u) ||
        !vm_hdc_write(view.core, HDC_STATUS_COMMAND_PORT, 0xecu) ||
        !vm_hdc_complete_command(view.board) ||
        !vm_hdc_read(view.core, HDC_STATUS_COMMAND_PORT, &value) ||
        value != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_ERR) ||
        !vm_hdc_read(view.core, HDC_ERROR_PORT, &value) ||
        value != NXVM_HARDWARE_CHIPS_HDC_ERROR_ABORT ||
        !vm_hdc_write(view.core, HDC_STATUS_COMMAND_PORT, 0x99u) ||
        !vm_hdc_complete_command(view.board) ||
        !vm_hdc_read(view.core, HDC_STATUS_COMMAND_PORT, &value) ||
        value != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_ERR) ||
        !vm_hdc_read(view.core, HDC_ERROR_PORT, &value) ||
        value != NXVM_HARDWARE_CHIPS_HDC_ERROR_ABORT ||
        !vm_hdc_write(view.core, HDC_ALT_STATUS_CONTROL_PORT, 0x04u) ||
        !vm_hdc_read(view.core, HDC_STATUS_COMMAND_PORT, &value) ||
        value != NXVM_HARDWARE_CHIPS_HDC_STATUS_BSY ||
        !vm_hdc_write(view.core, HDC_ALT_STATUS_CONTROL_PORT, 0x00u) ||
        !vm_hdc_read(view.core, HDC_STATUS_COMMAND_PORT, &value) ||
        value != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_DSC) ||
        !vm_hdc_write(view.core, HDC_ALT_STATUS_CONTROL_PORT,
            NXVM_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_NIEN) ||
        !vm_hdc_write(view.core, HDC_STATUS_COMMAND_PORT, 0xecu) ||
        !vm_hdc_complete_command(view.board) ||
        !vm_hdc_read(view.core, HDC_ALT_STATUS_CONTROL_PORT, &value) ||
        value != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_DSC |
            NXVM_HARDWARE_CHIPS_HDC_STATUS_DRQ) || nxvm_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !vm_hdc_write(view.core, HDC_ALT_STATUS_CONTROL_PORT, 0x00u) ||
        !nxvm_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !vm_hdc_read(view.core, HDC_STATUS_COMMAND_PORT, &value) ||
        nxvm_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !vm_hdc_drain_data(view.core, view.board, &word) ||
        !vm_hdc_read(view.core, HDC_STATUS_COMMAND_PORT, &value) ||
        !vm_hdc_write(view.core, HDC_STATUS_COMMAND_PORT, 0xecu) ||
        !vm_hdc_complete_command(view.board) ||
        !nxvm_hardware_test_board_base_support_hdc_irq_pending(view.board) ||
        !vm_hdc_read(view.core, HDC_STATUS_COMMAND_PORT, &value) ||
        !vm_hdc_drain_data(view.core, view.board, &word)) {
        failed = 1;
    }
    if (!failed && !vm_hdc_progress_probe(session)) failed = 1;
    failed |= nxvm_machine_runtime_destroy(session) != LIB_STATUS_OK;
    session = LIB_NULL;

    if (failed || vm_test_default_pc_at_session_create(LIB_NULL, &no_media) != LIB_STATUS_OK ||
        no_media == LIB_NULL || !vm_hdc_program_chs(no_media) ||
        !vm_hdc_write(nxvm_machine_test_runtime_support_session_observe(no_media).core, HDC_STATUS_COMMAND_PORT, 0x20u) ||
        !vm_hdc_complete_command(nxvm_machine_test_runtime_support_session_observe(no_media).board) ||
        !vm_hdc_read(nxvm_machine_test_runtime_support_session_observe(no_media).core, HDC_STATUS_COMMAND_PORT, &value) ||
        value != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_ERR) ||
        !vm_hdc_read(nxvm_machine_test_runtime_support_session_observe(no_media).core, HDC_ERROR_PORT, &value) ||
        value != NXVM_HARDWARE_CHIPS_HDC_ERROR_ABORT) {
        failed = 1;
    }
    failed |= nxvm_machine_runtime_destroy(no_media) != LIB_STATUS_OK;
    if (failed) return 1;
    printf("ATA-NIEN:VM-PORT:OK\n");
    printf("ATA-PIO-PROGRESS:PORT:OK lba=%04X irq=14\n",
        0x5aa5u);
    return 0;

fail:
    nxvm_machine_runtime_destroy(session);
    nxvm_machine_runtime_destroy(no_media);
    return 1;
}
