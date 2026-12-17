#include "lib/types/file_interface.h"
#include "lib/types/types_interface.h"
#include "x86-nxvm/board-base/machine_board_interface.h"
#include "x86-nxvm/board-base/dma_bus_interface.h"
#include "x86-nxvm/board-base/machine_board_state.h"
#include "x86-nxvm/board-base/media_interface.h"

typedef struct x86_nxvm_test_compaq_hdc_machine_fdc_media {
    lib_u8 byte;
} x86_nxvm_test_compaq_hdc_machine_fdc_media;

static x86_nxvm_board_media_result x86_nxvm_test_compaq_hdc_machine_fdc_query(void *opaque,
    x86_nxvm_board_media_info *out_info)
{
    if (opaque == LIB_NULL || out_info == LIB_NULL) return X86_NXVM_BOARD_MEDIA_RESULT_ABSENT;
    lib_memory_set(out_info, 0, sizeof(*out_info));
    out_info->present = LIB_TRUE;
    out_info->capabilities = X86_NXVM_BOARD_MEDIA_CAPABILITY_REMOVABLE |
        X86_NXVM_BOARD_MEDIA_CAPABILITY_GEOMETRY_KNOWN;
    out_info->geometry.cylinders = 1u;
    out_info->geometry.heads = 1u;
    out_info->geometry.sectors_per_track = 1u;
    out_info->geometry.bytes_per_sector = 512u;
    out_info->geometry.logical_sector_count = 1u;
    return X86_NXVM_BOARD_MEDIA_RESULT_OK;
}

static x86_nxvm_board_media_result x86_nxvm_test_compaq_hdc_machine_fdc_read(void *opaque,
    lib_u64 offset, void *buffer, lib_u32 byte_count)
{
    x86_nxvm_test_compaq_hdc_machine_fdc_media *media = opaque;

    if (media == LIB_NULL || buffer == LIB_NULL || offset >= 512u || byte_count != 1u) {
        return X86_NXVM_BOARD_MEDIA_RESULT_INVALID_RANGE;
    }
    *(lib_u8 *)buffer = media->byte;
    return X86_NXVM_BOARD_MEDIA_RESULT_OK;
}

static const x86_nxvm_board_media_provider x86_nxvm_test_compaq_hdc_machine_fdc_provider = {
    .query = x86_nxvm_test_compaq_hdc_machine_fdc_query,
    .read_bytes = x86_nxvm_test_compaq_hdc_machine_fdc_read,
};

static x86_nxvm_board_media_result x86_nxvm_test_compaq_hdc_machine_hdc_query(void *opaque,
    x86_nxvm_board_media_info *out_info)
{
    if (opaque == LIB_NULL || out_info == LIB_NULL) return X86_NXVM_BOARD_MEDIA_RESULT_ABSENT;
    lib_memory_set(out_info, 0, sizeof(*out_info));
    out_info->present = LIB_TRUE;
    out_info->capabilities = X86_NXVM_BOARD_MEDIA_CAPABILITY_GEOMETRY_KNOWN;
    out_info->geometry.cylinders = 1u;
    out_info->geometry.heads = 16u;
    out_info->geometry.sectors_per_track = 17u;
    out_info->geometry.bytes_per_sector = 512u;
    out_info->geometry.logical_sector_count = 272u;
    return X86_NXVM_BOARD_MEDIA_RESULT_OK;
}

static x86_nxvm_board_media_result x86_nxvm_test_compaq_hdc_machine_hdc_read(void *opaque,
    lib_u64 offset, void *buffer, lib_u32 byte_count)
{
    lib_u8 *sector = opaque;

    if (sector == LIB_NULL || buffer == LIB_NULL || offset != 0u || byte_count != 512u) {
        return X86_NXVM_BOARD_MEDIA_RESULT_INVALID_RANGE;
    }
    lib_memory_copy(buffer, sector, byte_count);
    return X86_NXVM_BOARD_MEDIA_RESULT_OK;
}

static const x86_nxvm_board_media_provider x86_nxvm_test_compaq_hdc_machine_hdc_provider = {
    .query = x86_nxvm_test_compaq_hdc_machine_hdc_query,
    .read_bytes = x86_nxvm_test_compaq_hdc_machine_hdc_read,
};

lib_i32 main(void)
{
    const x86_nxvm_board_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_CPU_PROFILE_80386,
        .fpu_profile = X86_FPU_PROFILE_NONE,
        .ticks_per_instruction = 1u
    };
    const x86_nxvm_board_dma_wiring dma_wiring = { .fdc_channel = 2u,
        .controller_count = X86_NXVM_BOARD_DMA_CONTROLLER_COUNT,
        .cascade_channel = X86_NXVM_BOARD_DMA_CASCADE_CHANNEL };
    const x86_nxvm_board_fdc_config fdc_config = {
        .dor_port = 0x03f2u, .status_port = 0x03f4u, .data_port = 0x03f5u,
        .direction_port = 0x03f7u, .control_port = 0x03f7u,
        .irq = 6u, .dma_channel = 2u
    };
    const x86_nxvm_board_fdc_drive_bindings drives = {
        {11u, X86_NXVM_BOARD_MEDIA_ID_INVALID, X86_NXVM_BOARD_MEDIA_ID_INVALID,
            X86_NXVM_BOARD_MEDIA_ID_INVALID}, 0x01u, 0x01u, {0u, 0u, 0u, 0u}, 0u, {0}
    };
    const x86_nxvm_board_hdc_config hdc_config = {
        .protocol = X86_NXVM_BOARD_HDC_PROTOCOL_COMPAQ_WD_40MB, .irq = 14u,
        .bus.task_file = {
            .data_port = 0x01f0u, .error_features_port = 0x01f1u,
            .sector_count_port = 0x01f2u, .sector_number_port = 0x01f3u,
            .cylinder_low_port = 0x01f4u, .cylinder_high_port = 0x01f5u,
            .drive_head_port = 0x01f6u, .status_command_port = 0x01f7u,
            .alternate_status_device_control_port = 0x03f6u,
            .drive_address_port = 0x03f7u, .lba28_supported = LIB_FALSE}
    };
    x86_nxvm_test_compaq_hdc_machine_fdc_media fdc_media = {.byte = 0x5au};
    lib_u8 hdc_sector[512] = {0};
    x86_nxvm_board_media_registry *media = LIB_NULL;
    x86_nxvm_board_dma_request_binding dma_request = {0};
    x86_nxvm_board_fdc_topology fdc_topology = {0};
    x86_nxvm_board_hdc_topology hdc_topology = {0};
    x86_core_machine *machine = LIB_NULL;
    x86_nxvm_board_state *board = LIB_NULL;
    lib_u32 drive_address;
    lib_i32 failed = 0;

    if (x86_nxvm_board_media_registry_create(&media) != LIB_STATUS_OK ||
        x86_nxvm_board_create(&config, &machine, &board) != LIB_STATUS_OK ||
        x86_nxvm_board_media_registry_bind(media, 11u, &fdc_media,
            &x86_nxvm_test_compaq_hdc_machine_fdc_provider) != LIB_STATUS_OK ||
        x86_nxvm_board_media_registry_bind(media, 12u, hdc_sector,
            &x86_nxvm_test_compaq_hdc_machine_hdc_provider) != LIB_STATUS_OK ||
        x86_nxvm_board_media_registry_freeze(media) != LIB_STATUS_OK ||
        x86_nxvm_board_configure_dma(board, &dma_wiring, &dma_request) != LIB_STATUS_OK) {
        failed = 0x01;
    } else {
        fdc_topology.media_registry = media;
        fdc_topology.drives = drives;
        fdc_topology.dma_request = dma_request;
        fdc_topology.config = fdc_config;
        hdc_topology.media_registry = media;
        hdc_topology.media_id = 12u;
        hdc_topology.config = hdc_config;
        if (x86_nxvm_board_configure_fdc(board, &fdc_topology) != LIB_STATUS_OK ||
            x86_nxvm_board_configure_hdc(board, &hdc_topology) != LIB_STATUS_OK ||
            x86_core_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
            x86_core_machine_reset(machine) != LIB_STATUS_OK) {
            failed = 0x02;
        } else {
            failed = x86_core_machine_bus_write(machine, 0x01f6u, 0x2au) !=
                LIB_STATUS_OK ||
                x86_core_machine_bus_read(machine, 0x03f7u, &drive_address) !=
                LIB_STATUS_OK || (drive_address & 0x7fu) != 0x76u ? 0x04 : 0;
        }
    }
    x86_core_machine_destroy(machine);
    x86_nxvm_board_media_registry_destroy(media);
    if (failed) {
        lib_c_fprintf(lib_c_stderr, "COMPAQ-HDC-MACHINE:FAIL:%x\n", failed);
        return 1;
    }
    lib_c_printf("%s\n", "COMPAQ-HDC-MACHINE:OK");
    return 0;
}
