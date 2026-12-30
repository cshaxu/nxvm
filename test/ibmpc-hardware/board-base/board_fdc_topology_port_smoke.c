#include "lib/types/file_interface.h"
#include "fdc_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/board-base/dma_bus_interface.h"
#include "ibmpc-hardware/board-base/fdc.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "ibmpc-hardware/board-base/media_interface.h"

typedef struct ibmpc_hardware_test_board_base_fdc_topology_media {
    lib_u8 byte;
    lib_u32 read_count;
} ibmpc_hardware_test_board_base_fdc_topology_media;

static ibmpc_hardware_board_base_media_result ibmpc_hardware_test_board_base_fdc_topology_query(void *context,
    ibmpc_hardware_board_base_media_info *out_info)
{
    if (context == LIB_NULL || out_info == LIB_NULL) {
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    }
    lib_memory_set(out_info, 0, sizeof(*out_info));
    out_info->present = LIB_TRUE;
    out_info->capabilities = IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_REMOVABLE |
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_GEOMETRY_KNOWN;
    out_info->geometry.cylinders = 1u;
    out_info->geometry.heads = 1u;
    out_info->geometry.sectors_per_track = 1u;
    out_info->geometry.bytes_per_sector = 512u;
    out_info->geometry.logical_sector_count = 1u;
    return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static ibmpc_hardware_board_base_media_result ibmpc_hardware_test_board_base_fdc_topology_read(void *context,
    lib_u64 offset, void *buffer, lib_u32 byte_count)
{
    ibmpc_hardware_test_board_base_fdc_topology_media *media = context;

    if (media == LIB_NULL || buffer == LIB_NULL || offset >= 512u || byte_count != 1u) {
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    }
    *(lib_u8 *)buffer = media->byte;
    ++media->read_count;
    return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static const ibmpc_hardware_board_base_media_provider ibmpc_hardware_test_board_base_fdc_topology_provider = {
    .query = ibmpc_hardware_test_board_base_fdc_topology_query,
    .read_bytes = ibmpc_hardware_test_board_base_fdc_topology_read,
};

static void ibmpc_hardware_test_board_base_fdc_topology_command(ibmpc_hardware_board_base_fdc *fdc, x86_core_base_machine_context *port,
    const lib_u8 *bytes, lib_size count)
{
    lib_size index;

    for (index = 0u; index < count; ++index) {
        ibmpc_hardware_test_board_base_fdc_port_write(port, 0x03f5u, bytes[index]);
    }
    ibmpc_hardware_test_board_base_fdc_advance(fdc);
    lib_test_assert(ibmpc_hardware_test_board_base_fdc_finish_command_wait(fdc));
}

static lib_i32 ibmpc_hardware_test_board_base_fdc_topology_result(ibmpc_hardware_board_base_fdc *fdc, x86_core_base_machine_context *port,
    lib_u8 *result, lib_size count)
{
    lib_size index;

    ibmpc_hardware_test_board_base_fdc_advance(fdc);
    for (index = 0u; index < count; ++index) {
        result[index] = (lib_u8)ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f5u);
    }
    return (ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f4u) & (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB | IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_DIO)) == 0u;
}

static lib_i32 ibmpc_hardware_test_board_base_fdc_topology_read_sector(ibmpc_hardware_board_base_fdc *fdc, x86_core_base_machine_context *port,
    lib_u8 unit, lib_u8 expected, lib_u8 *result)
{
    const lib_u8 command[] = {0x66u, unit, 0u, 0u, 1u, 2u, 1u, 0x1bu, 0xffu};
    lib_u32 index;

    ibmpc_hardware_test_board_base_fdc_topology_command(fdc, port, command, sizeof(command));
    if (ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f5u) != expected) return 0;
    for (index = 1u; index < 512u; ++index) {
        if (!ibmpc_hardware_test_board_base_fdc_advance_ticks(fdc, 256u)) return 0;
        (void)ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f5u);
    }
    return ibmpc_hardware_test_board_base_fdc_topology_result(fdc, port, result, 7u) &&
        result[0] == unit && result[1] == 0u;
}

int main(void)
{
    static const lib_u8 specify_non_dma[] = {0x03u, 0xdfu, 0x03u};
    lib_u8 sense_drive[] = {0x04u, 0u};
    static const lib_u8 read_absent[] = {0xe6u, 2u, 0u, 0u, 1u, 2u, 1u, 0x1bu, 0xffu};
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
        .ticks_per_instruction = 1u
    };
    const ibmpc_hardware_board_base_fdc_config fdc_config = {
        .dor_port = 0x03f2u, .status_port = 0x03f4u, .data_port = 0x03f5u,
        .direction_port = 0x03f7u, .control_port = 0x03f7u,
        .irq = 6u, .dma_channel = 2u, .ready_mask = 0x0fu,
        .dor_readable = LIB_TRUE,
        .model = IBMPC_HARDWARE_CHIPS_FDC8272_MODEL_SMC_FDC37C665IR,
        .clock_ticks_per_second = 8000000u
    };
    const ibmpc_hardware_board_base_fdc_drive_bindings drives = {
        {11u, 12u, IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID, IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID}, 0x03u, 0x03u,
        {0u, 0u, 0u, 0u}, 0u, {0}
    };
    const ibmpc_hardware_board_base_dma_wiring dma_wiring = { .fdc_channel = 2u,
        .controller_count = IBMPC_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT,
        .cascade_channel = IBMPC_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL };
    ibmpc_hardware_test_board_base_fdc_topology_media drive0 = {.byte = 0xa1u};
    ibmpc_hardware_test_board_base_fdc_topology_media drive1 = {.byte = 0xb2u};
    ibmpc_hardware_board_base_media_registry *media = LIB_NULL;
    ibmpc_hardware_board_base_dma_request_binding dma_request = {0};
    ibmpc_hardware_board_base_fdc_topology topology = {0};
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    ibmpc_hardware_board_base_fdc *fdc = LIB_NULL;
    lib_u8 diagnostic_phase = 0u;
    lib_u8 reset_drive;
    x86_core_base_machine_context *port = LIB_NULL;
    lib_u8 result[7] = {0};
    lib_i32 failed = 0;

    if (ibmpc_hardware_board_base_media_registry_create(&media) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK) failed |= 0x01;
    if (!failed) {
        fdc = board->fdc;
        port = machine;
        if (fdc == LIB_NULL || port == LIB_NULL ||
            ibmpc_hardware_board_base_media_registry_bind(media, 11u, &drive0,
                &ibmpc_hardware_test_board_base_fdc_topology_provider) != LIB_STATUS_OK ||
            ibmpc_hardware_board_base_media_registry_bind(media, 12u, &drive1,
                &ibmpc_hardware_test_board_base_fdc_topology_provider) != LIB_STATUS_OK ||
            ibmpc_hardware_board_base_media_registry_freeze(media) != LIB_STATUS_OK ||
            ibmpc_hardware_board_base_media_registry_bind(media, 13u, &drive0,
                &ibmpc_hardware_test_board_base_fdc_topology_provider) != LIB_STATUS_INVALID_STATE ||
            ibmpc_hardware_board_base_configure_dma(board, &dma_wiring, &dma_request) !=
                LIB_STATUS_OK) {
            failed |= 0x02;
        } else {
            topology.media_registry = media;
            topology.drives = drives;
            topology.dma_request = dma_request;
            topology.config = fdc_config;
            if (ibmpc_hardware_board_base_configure_fdc(board, &topology) != LIB_STATUS_OK ||
                x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
                x86_core_base_machine_reset(machine) != LIB_STATUS_OK) {
                failed |= 0x04;
            } else {
                failed |= fdc->data.ccr != IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_250;
                failed |= ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.dor_port) != 0u;
                ibmpc_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x1cu);
                failed |= ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.dor_port) != 0x1cu;
                failed |= ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.dor_port) != 0x1cu;
                failed |= ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source) ? 0x08 : 0;
                failed |= !ibmpc_hardware_test_board_base_fdc_advance_due(fdc) ? 0x08 : 0;
                failed |= !ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source) ? 0x08 : 0;
                for (reset_drive = 0u; reset_drive < IBMPC_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT;
                    ++reset_drive) {
                    ibmpc_hardware_test_board_base_fdc_topology_command(fdc, port,
                        (const lib_u8[]){0x08u}, 1u);
                    failed |= (!ibmpc_hardware_test_board_base_fdc_topology_result(fdc, port, result, 2u) ||
                        result[0] != (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_READY_CHANGE | reset_drive) ||
                        result[1] != 0u || ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source)) ? 0x08 : 0;
                }
                ibmpc_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x1cu);
                ibmpc_hardware_test_board_base_fdc_topology_command(fdc, port,
                    (const lib_u8[]){0x08u}, 1u);
                failed |= (!ibmpc_hardware_test_board_base_fdc_topology_result(fdc, port, result, 1u) ||
                    result[0] != 0x80u ||
                    ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source)) ? 0x08 : 0;
                ibmpc_hardware_test_board_base_fdc_topology_command(fdc, port, specify_non_dma,
                    sizeof(specify_non_dma));
                ibmpc_hardware_test_board_base_fdc_topology_command(fdc, port, sense_drive,
                    sizeof(sense_drive));
                failed |= (!ibmpc_hardware_test_board_base_fdc_topology_result(fdc, port, result, 1u) ||
                    result[0] != 0x38u ||
                    !ibmpc_hardware_test_board_base_fdc_topology_read_sector(fdc, port, 0u, 0xa1u, result) ||
                    drive0.read_count != 512u || drive1.read_count != 0u) ? 0x10 : 0;

                ibmpc_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x2du);
                failed |= ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.dor_port) != 0x2du;
                sense_drive[1] = 1u;
                ibmpc_hardware_test_board_base_fdc_topology_command(fdc, port, sense_drive,
                    sizeof(sense_drive));
                failed |= (!ibmpc_hardware_test_board_base_fdc_topology_result(fdc, port, result, 1u) ||
                    result[0] != 0x39u ||
                    !ibmpc_hardware_test_board_base_fdc_topology_read_sector(fdc, port, 1u, 0xb2u, result) ||
                    drive0.read_count != 512u || drive1.read_count != 512u) ? 0x20 : 0;

                ibmpc_hardware_test_board_base_fdc_topology_command(fdc, port,
                    (const lib_u8[]){0xe6u, 0u, 0u, 0u, 1u, 2u, 1u, 0x1bu, 0xffu}, 9u);
                failed |= (!ibmpc_hardware_test_board_base_fdc_topology_result(fdc, port, result, 7u) ||
                    result[0] != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_ABNORMAL || result[1] != 0x04u ||
                    drive0.read_count != 512u || drive1.read_count != 512u) ? 0x40 : 0;

                ibmpc_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x4eu);
                sense_drive[1] = 2u;
                ibmpc_hardware_test_board_base_fdc_topology_command(fdc, port, sense_drive,
                    sizeof(sense_drive));
                failed |= (!ibmpc_hardware_test_board_base_fdc_topology_result(fdc, port, result, 1u) ||
                    result[0] != 0x22u) ? 0x80 : 0;
                ibmpc_hardware_test_board_base_fdc_topology_command(fdc, port,
                    (const lib_u8[]){0x07u, 2u}, 2u);
                for (lib_u8 step = 0u; step < 77u &&
                        (ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f4u) & 0x04u) != 0u; ++step)
                    failed |= !ibmpc_hardware_test_board_base_fdc_advance_due(fdc) ? 0x100 : 0;
                ibmpc_hardware_test_board_base_fdc_topology_command(fdc, port,
                    (const lib_u8[]){0x08u}, 1u);
                failed |= (!ibmpc_hardware_test_board_base_fdc_topology_result(fdc, port, result, 2u) ||
                    result[0] != (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_ABNORMAL |
                        IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_SEEK_END | IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_EQUIPMENT_CHECK | 2u) ||
                    result[1] != 0u) ? 0x100 : 0;
                ibmpc_hardware_test_board_base_fdc_topology_command(fdc, port,
                    (const lib_u8[]){0x0fu, 2u, 1u}, 3u);
                failed |= !ibmpc_hardware_test_board_base_fdc_advance_due(fdc) ? 0x200 : 0;
                ibmpc_hardware_test_board_base_fdc_topology_command(fdc, port,
                    (const lib_u8[]){0x08u}, 1u);
                failed |= (!ibmpc_hardware_test_board_base_fdc_topology_result(fdc, port, result, 2u) ||
                    result[0] != (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_SEEK_END | 2u) ||
                    result[1] != 1u) ? 0x200 : 0;
                ibmpc_hardware_test_board_base_fdc_topology_command(fdc, port, read_absent, sizeof(read_absent));
                failed |= (!ibmpc_hardware_test_board_base_fdc_topology_result(fdc, port, result, 7u) ||
                    result[0] != 0x42u || result[1] != 0x04u ||
                    drive0.read_count != 512u || drive1.read_count != 512u) ? 0x400 : 0;
                ibmpc_hardware_board_base_fdc_reset(fdc);
                failed |= ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.dor_port) != 0u;
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.dor_port, 0x1cu);
                ibmpc_hardware_test_board_base_fdc_topology_command(fdc, port,
                    (const lib_u8[]){0x12u, 0x80u}, 2u);
                failed |= (ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.status_port) & 0xd0u) != 0x80u;
                ibmpc_hardware_test_board_base_fdc_topology_command(fdc, port,
                    (const lib_u8[]){0x94u}, 1u);
                failed |= !ibmpc_hardware_test_board_base_fdc_topology_result(fdc, port, result, 1u) ||
                    result[0] != 0x10u;
            }
        }
    }
    if (fdc != LIB_NULL) {
        ibmpc_hardware_chips_fdc8272_observation observation;
        if (ibmpc_hardware_chips_fdc8272_capture(fdc->chip, &observation) == LIB_STATUS_OK)
            diagnostic_phase = observation.phase;
    }
    x86_core_base_machine_destroy(machine);
    ibmpc_hardware_board_base_media_registry_destroy(media);
    if (failed) {
        lib_c_fprintf(lib_c_stderr, "FDC-TOPOLOGY:FAIL:%x:reads=%u,%u:phase=%u\n",
            failed, drive0.read_count, drive1.read_count,
            diagnostic_phase);
        return 1;
    }
    lib_c_printf("%s\n", "FDC:PORT:OK");
    return 0;
}
