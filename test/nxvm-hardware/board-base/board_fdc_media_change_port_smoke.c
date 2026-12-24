#include "lib/types/file_interface.h"
#include "fdc_fixture.h"
#include "nxvm-hardware/board-base/machine_board_interface.h"
#include "lib/types/memory_interface.h"
#include "nxvm-hardware/board-base/dma_bus_interface.h"
#include "nxvm-hardware/board-base/fdc.h"
#include "nxvm-hardware/board-base/machine_board_state.h"
#include "nxvm-hardware/board-base/media_interface.h"

typedef struct nxvm_hardware_test_board_base_fdc_change_media {
    lib_u64 generation;
    lib_u8 present;
} nxvm_hardware_test_board_base_fdc_change_media;

static void nxvm_hardware_test_board_base_fdc_change_require(lib_i32 *failed,
    lib_i32 *first_failure, lib_i32 step, lib_i32 condition)
{
    if (!condition) return;
    *failed = 1;
    if (*first_failure == 0) *first_failure = step;
}

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_fdc_change_query(void *context,
    nxvm_hardware_board_base_media_info *out_info)
{
    nxvm_hardware_test_board_base_fdc_change_media *media = context;

    if (media == LIB_NULL || out_info == LIB_NULL) {
        return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    }
    lib_memory_set(out_info, 0, sizeof(*out_info));
    out_info->generation = media->generation;
    out_info->present = media->present;
    out_info->capabilities = NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_REMOVABLE |
        NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_GEOMETRY_KNOWN |
        NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_CHANGE_DETECTABLE;
    out_info->geometry.cylinders = 1u;
    out_info->geometry.heads = 1u;
    out_info->geometry.sectors_per_track = 1u;
    out_info->geometry.bytes_per_sector = 512u;
    out_info->geometry.logical_sector_count = 1u;
    return media->present ? NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK : NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
}

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_fdc_change_read(void *context,
    lib_u64 offset, void *buffer, lib_u32 byte_count)
{
    nxvm_hardware_test_board_base_fdc_change_media *media = context;

    if (media == LIB_NULL || buffer == LIB_NULL || !media->present) {
        return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    }
    if (offset >= 512u || byte_count != 1u) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    *(lib_u8 *)buffer = 0x5au;
    return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static const nxvm_hardware_board_base_media_provider nxvm_hardware_test_board_base_fdc_change_provider = {
    .query = nxvm_hardware_test_board_base_fdc_change_query,
    .read_bytes = nxvm_hardware_test_board_base_fdc_change_read,
};

static void nxvm_hardware_test_board_base_fdc_change_command(nxvm_hardware_board_base_fdc *fdc, x86_core_base_machine_context *port,
    const lib_u8 *bytes, lib_size count)
{
    lib_size index;

    for (index = 0u; index < count; ++index) {
        nxvm_hardware_test_board_base_fdc_port_write(port, 0x03f5u, bytes[index]);
    }
    nxvm_hardware_test_board_base_fdc_advance(fdc);
}

static lib_bool nxvm_hardware_test_board_base_fdc_change_ack_irq(nxvm_hardware_board_base_fdc *fdc, x86_core_base_machine_context *port)
{
    if (!nxvm_hardware_test_board_base_fdc_finish_seeks(fdc)) return LIB_FALSE;
    nxvm_hardware_test_board_base_fdc_change_command(fdc, port, (const lib_u8[]){0x08u}, 1u);
    (void)nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f5u);
    (void)nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f5u);
    return LIB_TRUE;
}

static lib_bool nxvm_hardware_test_board_base_fdc_change_drain_reset(nxvm_hardware_board_base_fdc *fdc, x86_core_base_machine_context *port)
{
    lib_u8 drive;

    for (drive = 0u; drive < NXVM_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT; ++drive) {
        if (!nxvm_hardware_test_board_base_fdc_change_ack_irq(fdc, port)) return LIB_FALSE;
    }
    return LIB_TRUE;
}

int main(void)
{
    static const lib_u8 recalibrate_0[] = {0x07u, 0x00u};
    static const lib_u8 recalibrate_1[] = {0x07u, 0x01u};
    static const lib_u8 sense_1[] = {0x04u, 0x01u};
    static const lib_u8 specify_dma[] = {0x03u, 0xdfu, 0x02u};
    static const lib_u8 read_0[] = {0xe6u, 0x00u, 0x00u, 0x00u, 0x01u,
        0x02u, 0x01u, 0x1bu, 0xffu};
    const nxvm_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
        .ticks_per_instruction = 1u
    };
    const nxvm_hardware_board_base_fdc_config fdc_config = {
        .dor_port = 0x03f2u, .status_port = 0x03f4u, .data_port = 0x03f5u,
        .direction_port = 0x03f7u, .control_port = 0x03f7u,
        .irq = 6u, .dma_channel = 2u, .ready_mask = 0x0fu
    };
    const nxvm_hardware_board_base_fdc_drive_bindings drives = {
        {21u, 22u, NXVM_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID, NXVM_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID}, 0x03u, 0x03u,
        {0u, 0u, 0u, 0u}, 0u, {0}
    };
    const nxvm_hardware_board_base_dma_wiring dma_wiring = { .fdc_channel = 2u,
        .controller_count = NXVM_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT,
        .cascade_channel = NXVM_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL };
    nxvm_hardware_test_board_base_fdc_change_media drive0 = {.generation = 10u, .present = LIB_FALSE};
    nxvm_hardware_test_board_base_fdc_change_media drive1 = {.generation = 30u, .present = LIB_TRUE};
    nxvm_hardware_board_base_media_registry *media = LIB_NULL;
    nxvm_hardware_board_base_dma_request_binding dma_request = {0};
    nxvm_hardware_board_base_fdc_topology topology = {0};
    x86_core_base_machine_context *machine = LIB_NULL;
    nxvm_hardware_board_base_state *board = LIB_NULL;
    nxvm_hardware_board_base_fdc *fdc;
    nxvm_hardware_board_base_dma_bus *dma;
    x86_core_base_machine_context *port;
    lib_u8 status;
    lib_i32 failed = 0;
    lib_i32 first_failure = 0;

    if (nxvm_hardware_board_base_media_registry_create(&media) != LIB_STATUS_OK ||
        nxvm_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK) failed = 1;
    if (!failed) {
        fdc = board->fdc;
        dma = board->shared_dma;
        port = machine;
        if (fdc == LIB_NULL || dma == LIB_NULL || port == LIB_NULL ||
            nxvm_hardware_board_base_media_registry_bind(media, 21u, &drive0,
                &nxvm_hardware_test_board_base_fdc_change_provider) != LIB_STATUS_OK ||
            nxvm_hardware_board_base_media_registry_bind(media, 22u, &drive1,
                &nxvm_hardware_test_board_base_fdc_change_provider) != LIB_STATUS_OK ||
            nxvm_hardware_board_base_media_registry_freeze(media) != LIB_STATUS_OK ||
            nxvm_hardware_board_base_configure_dma(board, &dma_wiring, &dma_request) !=
                LIB_STATUS_OK) {
            failed = 1;
        } else {
            topology.media_registry = media;
            topology.drives = drives;
            topology.dma_request = dma_request;
            topology.config = fdc_config;
            if (nxvm_hardware_board_base_configure_fdc(board, &topology) != LIB_STATUS_OK ||
                x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
                (drive0.present = LIB_TRUE, x86_core_base_machine_reset(machine)) != LIB_STATUS_OK) {
                failed = 1;
            } else {
                nxvm_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x1cu);
                /* Legacy DOR writes do not install a read endpoint. */
                lib_u32 dor = 0xa5u;
                failed |= x86_core_base_machine_bus_read(port, 0x03f2u, &dor) !=
                    LIB_STATUS_UNSUPPORTED || dor != 0xa5u;
                nxvm_hardware_test_board_base_fdc_change_require(&failed, &first_failure, 1,
                    (nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f7u) & NXVM_HARDWARE_BOARD_BASE_VFDC_DIR_DC) != 0u);
                failed |= !nxvm_hardware_test_board_base_fdc_change_drain_reset(fdc, port);
                nxvm_hardware_test_board_base_fdc_change_command(fdc, port, recalibrate_0,
                    sizeof(recalibrate_0));
                failed |= !nxvm_hardware_test_board_base_fdc_change_ack_irq(fdc, port);
                nxvm_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x2du);
                nxvm_hardware_test_board_base_fdc_change_command(fdc, port, recalibrate_1,
                    sizeof(recalibrate_1));
                failed |= !nxvm_hardware_test_board_base_fdc_change_ack_irq(fdc, port);

                nxvm_hardware_test_board_base_fdc_change_command(fdc, port, specify_dma,
                    sizeof(specify_dma));
                /* These boards tie READY high: media changes affect DIR,
                 * not the controller's independent READY-change interrupt. */
                drive1.present = LIB_FALSE;
                (void)nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f7u);
                nxvm_hardware_test_board_base_fdc_change_require(&failed, &first_failure, 2,
                    !nxvm_hardware_test_board_base_fdc_interrupt_matches(fdc, LIB_FALSE) ||
                    (nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f7u) & NXVM_HARDWARE_BOARD_BASE_VFDC_DIR_DC) == 0u);
                nxvm_hardware_test_board_base_fdc_change_command(fdc, port, (const lib_u8[]){0x08u}, 1u);
                status = (lib_u8)nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f5u);
                nxvm_hardware_test_board_base_fdc_change_require(&failed, &first_failure, 3,
                    status != 0x80u ||
                    (nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f4u) &
                        (NXVM_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB | NXVM_HARDWARE_TEST_BOARD_BASE_FDC_MSR_DIO)) != 0u ||
                    !nxvm_hardware_test_board_base_fdc_interrupt_matches(fdc, LIB_FALSE));
                drive1.present = LIB_TRUE;
                (void)nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f7u);
                nxvm_hardware_test_board_base_fdc_change_require(&failed, &first_failure, 4,
                    !nxvm_hardware_test_board_base_fdc_interrupt_matches(fdc, LIB_FALSE));
                failed |= !nxvm_hardware_test_board_base_fdc_change_ack_irq(fdc, port);

                ++drive0.generation;
                (void)nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f7u);
                nxvm_hardware_test_board_base_fdc_change_require(&failed, &first_failure, 5,
                    !nxvm_hardware_test_board_base_fdc_interrupt_matches(fdc, LIB_FALSE));
                nxvm_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x1cu);
                (void)nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f7u);
                nxvm_hardware_test_board_base_fdc_change_require(&failed, &first_failure, 6,
                    (nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f7u) & NXVM_HARDWARE_BOARD_BASE_VFDC_DIR_DC) == 0u);
                /* A real step clears the drive change latch; a no-motion
                 * recalibration at Track0 cannot do so. */
                nxvm_hardware_test_board_base_fdc_change_command(fdc, port,
                    (const lib_u8[]){0x0fu, 0u, 1u}, 3u);
                failed |= !nxvm_hardware_test_board_base_fdc_change_ack_irq(fdc, port);
                nxvm_hardware_test_board_base_fdc_change_command(fdc, port, recalibrate_0,
                    sizeof(recalibrate_0));
                failed |= !nxvm_hardware_test_board_base_fdc_change_ack_irq(fdc, port);
                (void)nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f7u);
                nxvm_hardware_test_board_base_fdc_change_require(&failed, &first_failure, 7,
                    (nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f7u) & NXVM_HARDWARE_BOARD_BASE_VFDC_DIR_DC) != 0u);

                ++drive1.generation;
                (void)nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f7u);
                nxvm_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x2du);
                (void)nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f7u);
                nxvm_hardware_test_board_base_fdc_change_require(&failed, &first_failure, 8,
                    (nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f7u) & NXVM_HARDWARE_BOARD_BASE_VFDC_DIR_DC) == 0u);
                drive1.present = LIB_FALSE;
                ++drive1.generation;
                (void)nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f7u);
                nxvm_hardware_test_board_base_fdc_change_require(&failed, &first_failure, 9,
                    !nxvm_hardware_test_board_base_fdc_interrupt_matches(fdc, LIB_FALSE));
                failed |= !nxvm_hardware_test_board_base_fdc_change_ack_irq(fdc, port);
                status = 0u;
                nxvm_hardware_test_board_base_fdc_change_command(fdc, port, sense_1, sizeof(sense_1));
                status = (lib_u8)nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f5u);
                nxvm_hardware_test_board_base_fdc_change_require(&failed, &first_failure, 10,
                    (nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f7u) & NXVM_HARDWARE_BOARD_BASE_VFDC_DIR_DC) == 0u ||
                    status != 0x39u);

                drive1.present = LIB_TRUE;
                (void)nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f7u);
                nxvm_hardware_test_board_base_fdc_change_require(&failed, &first_failure, 11,
                    !nxvm_hardware_test_board_base_fdc_interrupt_matches(fdc, LIB_FALSE));
                nxvm_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x00u);
                nxvm_hardware_test_board_base_fdc_change_require(&failed, &first_failure, 12,
                    !nxvm_hardware_test_board_base_fdc_interrupt_matches(fdc, LIB_FALSE) ||
                    nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f4u) != NXVM_HARDWARE_TEST_BOARD_BASE_FDC_MSR_RQM);
                nxvm_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x1cu);
                failed |= !nxvm_hardware_test_board_base_fdc_change_drain_reset(fdc, port);
                nxvm_hardware_test_board_base_fdc_change_command(fdc, port, specify_dma, sizeof(specify_dma));
                nxvm_hardware_test_board_base_fdc_change_command(fdc, port, read_0, sizeof(read_0));
                nxvm_hardware_test_board_base_fdc_change_require(&failed, &first_failure, 13,
                    (nxvm_hardware_test_board_base_fdc_port_read(port, 8u) & 0x40u) == 0u);
                nxvm_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x0cu);
                nxvm_hardware_test_board_base_fdc_change_require(&failed, &first_failure, 14,
                    (nxvm_hardware_test_board_base_fdc_port_read(port, 8u) & 0x40u) != 0u ||
                    nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f4u) != NXVM_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB);
                nxvm_hardware_test_board_base_fdc_advance(fdc);
                for (lib_u8 index = 0u; index < 7u; ++index) {
                    const lib_u8 value = (lib_u8)nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f5u);
                    nxvm_hardware_test_board_base_fdc_change_require(&failed, &first_failure, 14,
                        (index == 0u && value != 0x40u) ||
                        (index == 1u && value != 0x04u));
                }
                nxvm_hardware_test_board_base_fdc_change_require(&failed, &first_failure, 14,
                    nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f4u) != NXVM_HARDWARE_TEST_BOARD_BASE_FDC_MSR_RQM ||
                    nxvm_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source));
                nxvm_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x1cu);
                failed |= !nxvm_hardware_test_board_base_fdc_change_drain_reset(fdc, port);
                nxvm_hardware_test_board_base_fdc_change_command(fdc, port, read_0, sizeof(read_0));
                nxvm_hardware_test_board_base_fdc_change_require(&failed, &first_failure, 15,
                    (nxvm_hardware_test_board_base_fdc_port_read(port, 8u) & 0x40u) == 0u);
                nxvm_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x00u);
                nxvm_hardware_test_board_base_fdc_change_require(&failed, &first_failure, 16,
                    (nxvm_hardware_test_board_base_fdc_port_read(port, 8u) & 0x40u) != 0u ||
                    !nxvm_hardware_test_board_base_fdc_interrupt_matches(fdc, LIB_FALSE) ||
                    nxvm_hardware_test_board_base_fdc_port_read(port, 0x03f4u) != NXVM_HARDWARE_TEST_BOARD_BASE_FDC_MSR_RQM);
                nxvm_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x1cu);
                failed |= !nxvm_hardware_test_board_base_fdc_change_drain_reset(fdc, port);
                nxvm_hardware_test_board_base_fdc_change_command(fdc, port, recalibrate_0,
                    sizeof(recalibrate_0));
                failed |= !nxvm_hardware_test_board_base_fdc_finish_seeks(fdc);
                nxvm_hardware_test_board_base_fdc_change_require(&failed, &first_failure, 17,
                    !nxvm_hardware_test_board_base_fdc_interrupt_matches(fdc, LIB_TRUE));
                nxvm_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x00u);
                nxvm_hardware_test_board_base_fdc_change_require(&failed, &first_failure, 17,
                    !nxvm_hardware_test_board_base_fdc_interrupt_matches(fdc, LIB_FALSE));
            }
        }
    }
    x86_core_base_machine_destroy(machine);
    nxvm_hardware_board_base_media_registry_destroy(media);
    if (failed) {
        lib_c_fprintf(lib_c_stderr, "FDC-MEDIA-CHANGE:FAIL:step=%d\n",
            first_failure);
        return 1;
    }
    lib_c_printf("%s\n", "FDC:PORT:OK");
    return 0;
}
