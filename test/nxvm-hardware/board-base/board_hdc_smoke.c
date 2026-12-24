#include "lib/types/file_interface.h"
#include "hdc_fixture.h"
#include "nxvm-hardware/board-base/machine_board_interface.h"
#include "lib/types/memory_interface.h"
#include "nxvm-hardware/board-base/hdc.h"
#include "nxvm-hardware/board-base/machine_board_state.h"
#include "nxvm-hardware/board-base/media_interface.h"

typedef struct nxvm_hardware_test_board_base_hdc_fixture_media {
    lib_u8 sector[2][512];
    lib_u64 generation;
    lib_u32 query_count;
    lib_u32 read_count;
    lib_u32 write_count;
    lib_u8 present;
    lib_u8 read_only;
    nxvm_hardware_board_base_media_result forced_read_result;
    nxvm_hardware_board_base_media_result forced_write_result;
    lib_u32 format_count;
    nxvm_hardware_board_base_media_track formatted;
    lib_u8 ecc[2][4];
    lib_bool ecc_present[2];
} nxvm_hardware_test_board_base_hdc_fixture_media;

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_hdc_fixture_query(void *context,
    nxvm_hardware_board_base_media_info *out_info)
{
    nxvm_hardware_test_board_base_hdc_fixture_media *media = context;

    if (media == LIB_NULL || out_info == LIB_NULL) {
        return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    }
    ++media->query_count;
    lib_memory_set(out_info, 0, sizeof(*out_info));
    out_info->generation = media->generation;
    out_info->present = media->present;
    out_info->capabilities = NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_GEOMETRY_KNOWN |
        NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_CHANGE_DETECTABLE |
        NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_FORMATTABLE;
    if (media->read_only) out_info->capabilities |= NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_READ_ONLY;
    out_info->geometry.cylinders = 1u;
    out_info->geometry.heads = 1u;
    out_info->geometry.sectors_per_track = 2u;
    out_info->geometry.bytes_per_sector = 512u;
    out_info->geometry.logical_sector_count = 2u;
    return media->present ? NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK : NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
}

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_hdc_fixture_read(void *context,
    lib_u64 offset, void *buffer, lib_u32 byte_count)
{
    nxvm_hardware_test_board_base_hdc_fixture_media *media = context;

    if (media == LIB_NULL || buffer == LIB_NULL || !media->present) {
        return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    }
    if (media->forced_read_result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) {
        return media->forced_read_result;
    }
    if ((offset != 0u && offset != 512u) || byte_count != sizeof(media->sector[0])) {
        return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    }
    ++media->read_count;
    lib_memory_copy(buffer, media->sector[offset / 512u], sizeof(media->sector[0]));
    return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_hdc_fixture_write(void *context,
    lib_u64 offset, const void *buffer, lib_u32 byte_count)
{
    nxvm_hardware_test_board_base_hdc_fixture_media *media = context;

    if (media == LIB_NULL || buffer == LIB_NULL || !media->present) {
        return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    }
    if (media->read_only) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY;
    if (media->forced_write_result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) {
        return media->forced_write_result;
    }
    if ((offset != 0u && offset != 512u) || byte_count != sizeof(media->sector[0])) {
        return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    }
    ++media->write_count;
    lib_memory_copy(media->sector[offset / 512u], buffer, sizeof(media->sector[0]));
    media->ecc_present[offset / 512u] = LIB_FALSE;
    return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_hdc_fixture_read_record(void *context,
    lib_u64 sector, nxvm_hardware_board_base_media_record *record)
{
    nxvm_hardware_test_board_base_hdc_fixture_media *media = context;
    nxvm_hardware_board_base_media_result result;

    if (sector >= 2u) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    result = nxvm_hardware_test_board_base_hdc_fixture_read(context, sector * 512u, record->data, 512u);
    if (result == NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) {
        lib_memory_copy(record->ecc, media->ecc[sector], sizeof(record->ecc));
        record->ecc_present = media->ecc_present[sector];
    }
    return result;
}

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_hdc_fixture_write_record(void *context,
    lib_u64 sector, const nxvm_hardware_board_base_media_record *record)
{
    nxvm_hardware_test_board_base_hdc_fixture_media *media = context;
    nxvm_hardware_board_base_media_result result;

    if (sector >= 2u) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    result = nxvm_hardware_test_board_base_hdc_fixture_write(context, sector * 512u, record->data, 512u);
    if (result == NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) {
        lib_memory_copy(media->ecc[sector], record->ecc, sizeof(record->ecc));
        media->ecc_present[sector] = record->ecc_present;
    }
    return result;
}

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_hdc_fixture_format(void *context,
    const nxvm_hardware_board_base_media_track *track)
{
    nxvm_hardware_test_board_base_hdc_fixture_media *media = context;
    ++media->format_count;
    media->formatted = *track;
    if (track->fill_payload) lib_memory_set(media->sector, track->fill, sizeof(media->sector));
    return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static const nxvm_hardware_board_base_media_provider nxvm_hardware_test_board_base_hdc_fixture_provider = {
    .query = nxvm_hardware_test_board_base_hdc_fixture_query,
    .read_bytes = nxvm_hardware_test_board_base_hdc_fixture_read,
    .write_bytes = nxvm_hardware_test_board_base_hdc_fixture_write,
    .format_track = nxvm_hardware_test_board_base_hdc_fixture_format,
    .read_record = nxvm_hardware_test_board_base_hdc_fixture_read_record,
    .write_record = nxvm_hardware_test_board_base_hdc_fixture_write_record,
};

static lib_i32 nxvm_hardware_test_board_base_hdc_write(x86_core_base_machine_context *machine, lib_u16 port,
    lib_u32 value)
{
    return x86_core_base_machine_bus_write(machine, port, value) == LIB_STATUS_OK;
}

static lib_i32 nxvm_hardware_test_board_base_hdc_read(x86_core_base_machine_context *machine, lib_u16 port,
    lib_u32 *out_value)
{
    return x86_core_base_machine_bus_read(machine, port, out_value) == LIB_STATUS_OK;
}

static lib_i32 nxvm_hardware_test_board_base_hdc_command(x86_core_base_machine_context *machine, nxvm_hardware_board_base_state *board,
    const nxvm_hardware_board_base_hdc_task_file_config *config, lib_u8 command)
{
    if (!nxvm_hardware_test_board_base_hdc_write(machine, config->status_command_port, command)) return 0;
    nxvm_hardware_test_board_base_hdc_service(board->hdc);
    return 1;
}

static lib_i32 nxvm_hardware_test_board_base_hdc_program_chs(x86_core_base_machine_context *machine,
    const nxvm_hardware_board_base_hdc_task_file_config *config)
{
    return nxvm_hardware_test_board_base_hdc_write(machine, config->sector_count_port, 1u) &&
        nxvm_hardware_test_board_base_hdc_write(machine, config->sector_number_port, 1u) &&
        nxvm_hardware_test_board_base_hdc_write(machine, config->cylinder_low_port, 0u) &&
        nxvm_hardware_test_board_base_hdc_write(machine, config->cylinder_high_port, 0u) &&
        nxvm_hardware_test_board_base_hdc_write(machine, config->drive_head_port, 0u);
}

static lib_i32 nxvm_hardware_test_board_base_hdc_drain(x86_core_base_machine_context *machine, nxvm_hardware_board_base_state *board,
    const nxvm_hardware_board_base_hdc_task_file_config *config, lib_u16 *first_word)
{
    lib_u32 word;

    for (lib_u32 index = 0u; index < 256u; ++index) {
        if (!nxvm_hardware_test_board_base_hdc_read(machine, config->data_port, &word)) return 0;
        if (index == 0u && first_word != LIB_NULL) *first_word = (lib_u16)word;
    }
    nxvm_hardware_test_board_base_hdc_service(board->hdc);
    return 1;
}

static lib_i32 nxvm_hardware_test_board_base_hdc_drain_long(x86_core_base_machine_context *machine,
    nxvm_hardware_board_base_state *board, const nxvm_hardware_board_base_hdc_task_file_config *config,
    lib_u16 *first_word)
{
    lib_u32 byte;
    if (!nxvm_hardware_test_board_base_hdc_drain(machine, board, config, first_word)) return 0;
    if (nxvm_hardware_test_board_base_hdc_observe(board->hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_DATA_READ ||
        nxvm_hardware_test_board_base_hdc_observe(board->hdc).data_index != 512u) return 0;
    for (lib_u32 index = 0u; index < 4u; ++index)
        if (!nxvm_hardware_test_board_base_hdc_read(machine, config->data_port, &byte) || byte > 0xffu)
            return 0;
    nxvm_hardware_test_board_base_hdc_service(board->hdc);
    return nxvm_hardware_test_board_base_hdc_observe(board->hdc).phase == NXVM_HARDWARE_CHIPS_HDC_PHASE_IDLE;
}

static lib_i32 nxvm_hardware_test_board_base_hdc_fill(x86_core_base_machine_context *machine, nxvm_hardware_board_base_state *board,
    const nxvm_hardware_board_base_hdc_task_file_config *config, lib_u16 first_word)
{
    for (lib_u32 index = 0u; index < 256u; ++index) {
        if (!nxvm_hardware_test_board_base_hdc_write(machine, config->data_port,
                index == 0u ? first_word : 0u)) return 0;
    }
    nxvm_hardware_test_board_base_hdc_service(board->hdc);
    return 1;
}

static lib_i32 nxvm_hardware_test_board_base_hdc_test_ibm_wd1003(void)
{
    const nxvm_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
        .ticks_per_instruction = 1u
    };
    const nxvm_hardware_board_base_hdc_task_file_config hdc_config = {
            .data_port = 0x01f0u, .error_features_port = 0x01f1u,
            .sector_count_port = 0x01f2u, .sector_number_port = 0x01f3u,
            .cylinder_low_port = 0x01f4u, .cylinder_high_port = 0x01f5u,
            .drive_head_port = 0x01f6u, .status_command_port = 0x01f7u,
            .alternate_status_device_control_port = 0x03f6u,
            .lba28_supported = LIB_FALSE, .clock_ticks_per_second = 8000000u
    };
    const nxvm_hardware_board_base_hdc_config hdc_plan = {
        .protocol = NXVM_HARDWARE_BOARD_BASE_HDC_PROTOCOL_IBM_WD1003_ST506, .model = &nxvm_hardware_board_base_wd1003,
        .irq = 14u, .bus.task_file = hdc_config
    };
    nxvm_hardware_test_board_base_hdc_fixture_media media = {
        .generation = 1u, .present = LIB_TRUE,
        .forced_read_result = NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK,
        .forced_write_result = NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK
    };
    nxvm_hardware_board_base_media_registry *registry = LIB_NULL;
    nxvm_hardware_board_base_hdc_topology topology = {0};
    x86_core_base_machine_context *machine = LIB_NULL;
    nxvm_hardware_board_base_state *board = LIB_NULL;
    lib_u32 status = 0u;
    lib_u16 word = 0u;
    lib_i32 failed = 0;

    media.sector[0][0] = 0x78u;
    media.sector[0][1] = 0x56u;
    if (nxvm_hardware_board_base_media_registry_create(&registry) != LIB_STATUS_OK ||
        nxvm_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK ||
        nxvm_hardware_board_base_media_registry_bind(registry, 1u, &media,
            &nxvm_hardware_test_board_base_hdc_fixture_provider) != LIB_STATUS_OK ||
        nxvm_hardware_board_base_media_registry_freeze(registry) != LIB_STATUS_OK) {
        failed = 1;
    } else {
        topology.media_registry = registry;
        topology.media_id = 1u;
            topology.config = hdc_plan;
        if (nxvm_hardware_board_base_configure_hdc(board, &topology) != LIB_STATUS_OK ||
            x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
            nxvm_hardware_test_board_base_hdc_observe(board->hdc).error != NXVM_HARDWARE_CHIPS_HDC_ERROR_DIAGNOSTIC_OK ||
            !nxvm_hardware_test_board_base_hdc_program_chs(machine, &hdc_config) ||
            !nxvm_hardware_test_board_base_hdc_write(machine, hdc_config.drive_head_port, 0xa0u) ||
            !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0x22u) ||
            !nxvm_hardware_test_board_base_hdc_read(machine, hdc_config.status_command_port, &status) ||
            status != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_DSC | NXVM_HARDWARE_CHIPS_HDC_STATUS_DRQ) ||
            nxvm_hardware_test_board_base_hdc_observe(board->hdc).error != 0u ||
            !nxvm_hardware_test_board_base_hdc_drain_long(machine, board, &hdc_config, &word) || word != 0x5678u ||
            !nxvm_hardware_test_board_base_hdc_write(machine, hdc_config.sector_count_port, 1u) ||
            !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0x20u) ||
            !nxvm_hardware_test_board_base_hdc_read(machine, hdc_config.status_command_port, &status) ||
            status != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_DSC |
                NXVM_HARDWARE_CHIPS_HDC_STATUS_DRQ) ||
            !nxvm_hardware_test_board_base_hdc_drain(machine, board, &hdc_config, &word) || word != 0x5678u ||
            !nxvm_hardware_test_board_base_hdc_write(machine,
                hdc_config.alternate_status_device_control_port, 0x08u) ||
            nxvm_hardware_test_board_base_hdc_observe(board->hdc).fixed_disk_register != 0x08u ||
            nxvm_hardware_test_board_base_hdc_observe(board->hdc).drive_head != 0xa0u ||
            x86_core_base_machine_bus_read(machine, hdc_config.alternate_status_device_control_port,
                &status) != LIB_STATUS_UNSUPPORTED ||
            !nxvm_hardware_test_board_base_hdc_program_chs(machine, &hdc_config) ||
            !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0x91u) ||
            !nxvm_hardware_test_board_base_hdc_read(machine, hdc_config.status_command_port, &status) ||
            status != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_DSC) ||
            !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0x10u) ||
            nxvm_hardware_test_board_base_hdc_observe(board->hdc).step_rate_selector != 0u ||
            nxvm_hardware_test_board_base_hdc_observe(board->hdc).step_rate_ticks != 280u ||
            nxvm_hardware_test_board_base_hdc_observe(board->hdc).step_pulse_limit != 1023u ||
            !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0x7fu) ||
            nxvm_hardware_test_board_base_hdc_observe(board->hdc).step_rate_selector != 15u ||
            nxvm_hardware_test_board_base_hdc_observe(board->hdc).step_rate_ticks != 60000u ||
            nxvm_hardware_test_board_base_hdc_observe(board->hdc).step_pulse_limit != 0u ||
            !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0x90u) ||
            nxvm_hardware_test_board_base_hdc_observe(board->hdc).step_rate_selector != 15u ||
            nxvm_hardware_test_board_base_hdc_observe(board->hdc).step_rate_ticks != 60000u ||
            nxvm_hardware_test_board_base_hdc_observe(board->hdc).step_pulse_limit != 1023u ||
            !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0xecu) ||
            !nxvm_hardware_test_board_base_hdc_read(machine, hdc_config.status_command_port, &status) ||
            status != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_ERR) ||
            nxvm_hardware_test_board_base_hdc_observe(board->hdc).error != NXVM_HARDWARE_CHIPS_HDC_ERROR_ABORT) {
            failed = 1;
        }
    }
    if (!failed) {
        if (!nxvm_hardware_test_board_base_hdc_program_chs(machine, &hdc_config) ||
            !nxvm_hardware_test_board_base_hdc_write(machine, hdc_config.sector_count_port, 2u) ||
            !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0x91u) ||
            !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0x50u) ||
            nxvm_hardware_board_base_hdc_irq_pending(board->hdc)) failed = 1;
        for (lib_u32 index = 0u; index < 255u; ++index)
            if (!nxvm_hardware_test_board_base_hdc_write(machine, hdc_config.data_port,
                    index == 0u ? 0x0200u : index == 1u ? 0x0180u : 0u)) failed = 1;
        if (media.format_count != 0u ||
            !nxvm_hardware_test_board_base_hdc_write(machine, hdc_config.data_port, 0u)) failed = 1;
        nxvm_hardware_test_board_base_hdc_service(board->hdc);
        if (media.format_count != 1u || media.formatted.ids[0] != 1u ||
            media.formatted.ids[1] != 0u || !media.formatted.bad[1] ||
            !media.formatted.fill_payload || media.sector[0][0] != 0u ||
            !nxvm_hardware_board_base_hdc_irq_pending(board->hdc) ||
            !nxvm_hardware_board_base_pic_irq_source_is_asserted(board->hdc->connect.irq_source)) failed = 1;
    }
    if (!failed) {
        nxvm_hardware_test_board_base_hdc_write(machine, hdc_config.sector_number_port, 2u);
        nxvm_hardware_test_board_base_hdc_write(machine, hdc_config.sector_count_port, 1u);
        nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0x32u);
        for (lib_u32 index = 0u; index < 256u; ++index)
            nxvm_hardware_test_board_base_hdc_write(machine, hdc_config.data_port, 0x4a4au);
        if (media.ecc_present[1] || nxvm_hardware_test_board_base_hdc_observe(board->hdc).data_index != 512u)
            failed = 1;
        for (lib_u32 index = 0u; index < 4u; ++index)
            nxvm_hardware_test_board_base_hdc_write(machine, hdc_config.data_port, 0x21u + index);
        nxvm_hardware_test_board_base_hdc_service(board->hdc);
        if (!media.ecc_present[1] || media.ecc[1][3] != 0x24u ||
            !nxvm_hardware_board_base_hdc_irq_pending(board->hdc)) failed = 1;
        nxvm_hardware_test_board_base_hdc_write(machine, hdc_config.sector_count_port, 1u);
        nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0x22u);
        nxvm_hardware_test_board_base_hdc_read(machine, hdc_config.status_command_port, &status);
        for (lib_u32 index = 0u; index < 256u; ++index) {
            nxvm_hardware_test_board_base_hdc_read(machine, hdc_config.data_port, &status);
            if (status != 0x4a4au) failed = 1;
        }
        if (nxvm_hardware_test_board_base_hdc_observe(board->hdc).data_index != 512u) failed = 1;
        for (lib_u32 index = 0u; index < 4u; ++index) {
            nxvm_hardware_test_board_base_hdc_read(machine, hdc_config.data_port, &status);
            if (status != 0x21u + index) failed = 1;
        }
        nxvm_hardware_test_board_base_hdc_service(board->hdc);
        if (nxvm_hardware_test_board_base_hdc_observe(board->hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_IDLE) failed = 1;
    }
    x86_core_base_machine_destroy(machine);
    nxvm_hardware_board_base_media_registry_destroy(registry);
    return failed;
}

static lib_status nxvm_hardware_test_board_base_dma_sink(void *context, lib_bool to_memory, lib_u8 *data, lib_u32 bytes)
{
    if (!to_memory || bytes != 512u) return LIB_STATUS_INVALID_ARGUMENT;
    lib_memory_copy(context, data, bytes);
    return LIB_STATUS_OK;
}

lib_i32 main(void)
{
    const nxvm_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
        .ticks_per_instruction = 1u
    };
    const nxvm_hardware_board_base_hdc_task_file_config hdc_config = {
            .data_port = 0x01f0u, .error_features_port = 0x01f1u,
            .sector_count_port = 0x01f2u, .sector_number_port = 0x01f3u,
            .cylinder_low_port = 0x01f4u, .cylinder_high_port = 0x01f5u,
            .drive_head_port = 0x01f6u, .status_command_port = 0x01f7u,
            .alternate_status_device_control_port = 0x03f6u,
            .lba28_supported = LIB_TRUE, .ata_dma = LIB_TRUE
    };
    const nxvm_hardware_board_base_hdc_config hdc_plan = {
        .protocol = NXVM_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO,
        .irq = 14u, .service = {7u, 3u}, .bus.task_file = hdc_config
    };
    nxvm_hardware_test_board_base_hdc_fixture_media media = {
        .generation = 1u, .present = LIB_TRUE,
        .forced_read_result = NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK,
        .forced_write_result = NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK
    };
    nxvm_hardware_test_board_base_hdc_fixture_media slave = {
        .generation = 1u, .present = LIB_TRUE,
        .forced_read_result = NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK,
        .forced_write_result = NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK
    };
    nxvm_hardware_board_base_media_registry *registry = LIB_NULL;
    nxvm_hardware_board_base_hdc_topology topology = {0};
    x86_core_base_machine_context *machine = LIB_NULL;
    nxvm_hardware_board_base_state *board = LIB_NULL;
    nxvm_hardware_board_base_hdc *hdc;
    lib_u32 status = 0u;
    lib_u32 error = 0u;
    lib_u16 word = 0u;
    lib_u32 queries_before;
    lib_u32 reads_before;
    lib_i32 failed = 0;

    nxvm_hardware_board_base_hdc_task_file_config secondary = hdc_config;
    secondary.alternate_status_device_control_port = 0x0376u;
    if (!nxvm_hardware_board_base_hdc_has_primary_ports(&hdc_config) ||
        nxvm_hardware_board_base_hdc_has_primary_ports(&secondary)) return 1;

    media.sector[0][0] = 0x34u;
    media.sector[0][1] = 0x12u;
    slave.sector[0][0] = 0x78u;
    slave.sector[0][1] = 0x56u;
    if (nxvm_hardware_board_base_media_registry_create(&registry) != LIB_STATUS_OK ||
        nxvm_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK) failed |= 0x01;
    if (!failed) {
        hdc = board->hdc;
        if (hdc == LIB_NULL ||
            nxvm_hardware_board_base_media_registry_bind(registry, 1u, &media,
                &nxvm_hardware_test_board_base_hdc_fixture_provider) != LIB_STATUS_OK ||
            nxvm_hardware_board_base_media_registry_bind(registry, 2u, &slave,
                &nxvm_hardware_test_board_base_hdc_fixture_provider) != LIB_STATUS_OK ||
            nxvm_hardware_board_base_media_registry_freeze(registry) != LIB_STATUS_OK ||
            nxvm_hardware_board_base_media_registry_bind(registry, 3u, &media,
                &nxvm_hardware_test_board_base_hdc_fixture_provider) != LIB_STATUS_INVALID_STATE) {
            failed |= 0x02;
        } else {
            topology.media_registry = registry;
            topology.media_id = 1u;
            topology.config = (nxvm_hardware_board_base_hdc_config) {0};
            if (nxvm_hardware_board_base_configure_hdc(board, &topology) !=
                LIB_STATUS_INVALID_ARGUMENT) {
                failed |= 0x04;
            }
            topology.config = hdc_plan;
            topology.slave_media_id = 2u;
            if (!failed && (nxvm_hardware_board_base_configure_hdc(board, &topology) != LIB_STATUS_OK ||
                x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
                x86_core_base_machine_reset(machine) != LIB_STATUS_OK)) {
                failed |= 0x04;
            } else {
                if (nxvm_hardware_test_board_base_hdc_observe(hdc).error != 0x01u || nxvm_hardware_test_board_base_hdc_observe(hdc).sector_count != 1u ||
                    nxvm_hardware_test_board_base_hdc_observe(hdc).sector_number != 1u ||
                    !nxvm_hardware_test_board_base_hdc_write(machine,
                        hdc_config.alternate_status_device_control_port,
                        NXVM_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_NIEN) ||
                    !nxvm_hardware_test_board_base_hdc_program_chs(machine, &hdc_config) ||
                    !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0x20u) ||
                    !nxvm_hardware_test_board_base_hdc_read(machine,
                        hdc_config.alternate_status_device_control_port, &status) ||
                    status != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY |
                        NXVM_HARDWARE_CHIPS_HDC_STATUS_DSC | NXVM_HARDWARE_CHIPS_HDC_STATUS_DRQ) ||
                    nxvm_hardware_board_base_hdc_irq_pending(hdc) ||
                    !nxvm_hardware_test_board_base_hdc_write(machine,
                        hdc_config.alternate_status_device_control_port, 0u) ||
                    !nxvm_hardware_board_base_hdc_irq_pending(hdc) ||
                    !nxvm_hardware_test_board_base_hdc_read(machine, hdc_config.status_command_port, &status) ||
                    nxvm_hardware_board_base_hdc_irq_pending(hdc) ||
                    !nxvm_hardware_test_board_base_hdc_drain(machine, board, &hdc_config, &word) ||
                    word != 0x1234u ||
                    !nxvm_hardware_test_board_base_hdc_read(machine, hdc_config.status_command_port, &status) ||
                    !nxvm_hardware_test_board_base_hdc_program_chs(machine, &hdc_config) ||
                    !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0x20u) ||
                    !nxvm_hardware_board_base_hdc_irq_pending(hdc) ||
                    !nxvm_hardware_test_board_base_hdc_read(machine, hdc_config.status_command_port,
                        &status) ||
                    !nxvm_hardware_test_board_base_hdc_drain(machine, board, &hdc_config, &word) ||
                    word != 0x1234u) failed |= 0x400;

                if (!nxvm_hardware_test_board_base_hdc_program_chs(machine, &hdc_config) ||
                    !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0x20u) ||
                    !nxvm_hardware_test_board_base_hdc_drain(machine, board, &hdc_config, &word) || word != 0x1234u ||
                    media.read_count != 3u) failed |= 0x08;

                if (!nxvm_hardware_test_board_base_hdc_program_chs(machine, &hdc_config) ||
                    !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0x30u) ||
                    !nxvm_hardware_test_board_base_hdc_fill(machine, board, &hdc_config, 0xa55au) ||
                    media.write_count != 1u || media.sector[0][0] != 0x5au ||
                    media.sector[0][1] != 0xa5u) failed |= 0x10;

                queries_before = media.query_count;
                ++media.generation;
                if (!nxvm_hardware_test_board_base_hdc_program_chs(machine, &hdc_config) ||
                    !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0x20u) ||
                    !nxvm_hardware_test_board_base_hdc_drain(machine, board, &hdc_config, &word) || word != 0xa55au ||
                    media.query_count <= queries_before) failed |= 0x20;

                media.forced_read_result = NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
                if (!nxvm_hardware_test_board_base_hdc_program_chs(machine, &hdc_config) ||
                    !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0x20u) ||
                    !nxvm_hardware_test_board_base_hdc_read(machine, hdc_config.status_command_port, &status) ||
                    !nxvm_hardware_test_board_base_hdc_read(machine, hdc_config.error_features_port, &error) ||
                    status != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_ERR) ||
                    error != NXVM_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND) failed |= 0x40;
                media.forced_read_result = NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;

                reads_before = media.read_count;
                media.forced_read_result = NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
                if (!nxvm_hardware_test_board_base_hdc_program_chs(machine, &hdc_config) ||
                    !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0x30u) ||
                    nxvm_hardware_test_board_base_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_DATA_WRITE ||
                    !nxvm_hardware_test_board_base_hdc_fill(machine, board, &hdc_config, 0xa55au) ||
                    media.read_count != reads_before || media.write_count != 2u ||
                    media.sector[0][0] != 0x5au || media.sector[0][1] != 0xa5u) {
                    failed |= 0x10000;
                }
                media.forced_read_result = NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;

                media.read_only = LIB_TRUE;
                if (!nxvm_hardware_test_board_base_hdc_program_chs(machine, &hdc_config) ||
                    !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0x30u) ||
                    !nxvm_hardware_test_board_base_hdc_fill(machine, board, &hdc_config, 0xbeefu) ||
                    !nxvm_hardware_test_board_base_hdc_read(machine, hdc_config.status_command_port, &status) ||
                    !nxvm_hardware_test_board_base_hdc_read(machine, hdc_config.error_features_port, &error) ||
                    status != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_ERR) ||
                    error != NXVM_HARDWARE_CHIPS_HDC_ERROR_ABORT) failed |= 0x80;
                media.read_only = LIB_FALSE;
                media.present = LIB_FALSE;
                if (!nxvm_hardware_test_board_base_hdc_program_chs(machine, &hdc_config) ||
                    !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0x20u) ||
                    !nxvm_hardware_test_board_base_hdc_read(machine, hdc_config.status_command_port, &status) ||
                    status != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_ERR)) {
                    failed |= 0x100;
                }
                media.present = LIB_TRUE;
                if (!nxvm_hardware_test_board_base_hdc_program_chs(machine, &hdc_config) ||
                    !nxvm_hardware_test_board_base_hdc_write(machine, hdc_config.drive_head_port, 0xb0u) ||
                    !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0x20u) ||
                    !nxvm_hardware_test_board_base_hdc_drain(machine, board, &hdc_config, &word) || word != 0x5678u ||
                    !nxvm_hardware_test_board_base_hdc_program_chs(machine, &hdc_config) ||
                    !nxvm_hardware_test_board_base_hdc_write(machine, hdc_config.drive_head_port, 0xf0u) ||
                    !nxvm_hardware_test_board_base_hdc_write(machine, hdc_config.sector_number_port, 0u) ||
                    !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0x20u) ||
                    !nxvm_hardware_test_board_base_hdc_drain(machine, board, &hdc_config, &word) || word != 0x5678u ||
                    !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0xecu) ||
                    !nxvm_hardware_test_board_base_hdc_drain(machine, board, &hdc_config, &word) || word != 0x0040u ||
                    slave.read_count != 2u) failed |= 0x20000;
                lib_u8 scratch[512], received[512];
                lib_bool serviced;
                if (!nxvm_hardware_test_board_base_hdc_program_chs(machine, &hdc_config) ||
                    !nxvm_hardware_test_board_base_hdc_write(machine, hdc_config.drive_head_port, 0xb0u) ||
                    !nxvm_hardware_test_board_base_hdc_command(machine, board, &hdc_config, 0xc8u) ||
                    nxvm_hardware_board_base_service_ata_dma(board, scratch, sizeof(scratch),
                        nxvm_hardware_test_board_base_dma_sink, received, &serviced) != LIB_STATUS_OK || !serviced ||
                    lib_memory_compare(received, slave.sector[0], sizeof(received)) ||
                    slave.read_count != 3u) failed |= 0x40000;
            }
        }
    }
    x86_core_base_machine_destroy(machine);
    nxvm_hardware_board_base_media_registry_destroy(registry);
    failed |= nxvm_hardware_test_board_base_hdc_test_ibm_wd1003();
    if (failed) {
        lib_c_fprintf(lib_c_stderr, "ATA-NIEN:PORT:FAIL bits=%x status=%02x error=%02x word=%04x\n",
            failed, status, error, word);
        return 1;
    }
    lib_c_printf("%s\n", "ATA-NIEN:PORT:OK");
    lib_c_printf("%s\n", "CORE-HDC-MEDIA:OK");
    lib_c_printf("%s\n", "IBM-WD1003:OK");
    return 0;
}
