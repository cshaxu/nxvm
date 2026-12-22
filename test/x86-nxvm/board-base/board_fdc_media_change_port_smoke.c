#include "lib/types/file_interface.h"
#include "fdc_fixture.h"
#include "x86-nxvm/board-base/machine_board_interface.h"
#include "lib/types/memory_interface.h"
#include "x86-nxvm/board-base/dma_bus_interface.h"
#include "x86-nxvm/board-base/fdc.h"
#include "x86-nxvm/board-base/machine_board_state.h"
#include "x86-nxvm/board-base/media_interface.h"

typedef struct x86_nxvm_test_fdc_change_media {
    lib_u64 generation;
    lib_u8 present;
} x86_nxvm_test_fdc_change_media;

static void x86_nxvm_test_fdc_change_require(lib_i32 *failed,
    lib_i32 *first_failure, lib_i32 step, lib_i32 condition)
{
    if (!condition) return;
    *failed = 1;
    if (*first_failure == 0) *first_failure = step;
}

static x86_nxvm_board_media_result x86_nxvm_test_fdc_change_query(void *context,
    x86_nxvm_board_media_info *out_info)
{
    x86_nxvm_test_fdc_change_media *media = context;

    if (media == LIB_NULL || out_info == LIB_NULL) {
        return X86_NXVM_BOARD_MEDIA_RESULT_INVALID_RANGE;
    }
    lib_memory_set(out_info, 0, sizeof(*out_info));
    out_info->generation = media->generation;
    out_info->present = media->present;
    out_info->capabilities = X86_NXVM_BOARD_MEDIA_CAPABILITY_REMOVABLE |
        X86_NXVM_BOARD_MEDIA_CAPABILITY_GEOMETRY_KNOWN |
        X86_NXVM_BOARD_MEDIA_CAPABILITY_CHANGE_DETECTABLE;
    out_info->geometry.cylinders = 1u;
    out_info->geometry.heads = 1u;
    out_info->geometry.sectors_per_track = 1u;
    out_info->geometry.bytes_per_sector = 512u;
    out_info->geometry.logical_sector_count = 1u;
    return media->present ? X86_NXVM_BOARD_MEDIA_RESULT_OK : X86_NXVM_BOARD_MEDIA_RESULT_ABSENT;
}

static x86_nxvm_board_media_result x86_nxvm_test_fdc_change_read(void *context,
    lib_u64 offset, void *buffer, lib_u32 byte_count)
{
    x86_nxvm_test_fdc_change_media *media = context;

    if (media == LIB_NULL || buffer == LIB_NULL || !media->present) {
        return X86_NXVM_BOARD_MEDIA_RESULT_ABSENT;
    }
    if (offset >= 512u || byte_count != 1u) return X86_NXVM_BOARD_MEDIA_RESULT_INVALID_RANGE;
    *(lib_u8 *)buffer = 0x5au;
    return X86_NXVM_BOARD_MEDIA_RESULT_OK;
}

static const x86_nxvm_board_media_provider x86_nxvm_test_fdc_change_provider = {
    .query = x86_nxvm_test_fdc_change_query,
    .read_bytes = x86_nxvm_test_fdc_change_read,
};

static void x86_nxvm_test_fdc_change_command(x86_nxvm_board_fdc *fdc, x86_core_machine *port,
    const lib_u8 *bytes, lib_size count)
{
    lib_size index;

    for (index = 0u; index < count; ++index) {
        test_fdc_port_write(port, 0x03f5u, bytes[index]);
    }
    test_fdc_advance(fdc);
}

static lib_bool x86_nxvm_test_fdc_change_ack_irq(x86_nxvm_board_fdc *fdc, x86_core_machine *port)
{
    if (!test_fdc_finish_seeks(fdc)) return LIB_FALSE;
    x86_nxvm_test_fdc_change_command(fdc, port, (const lib_u8[]){0x08u}, 1u);
    (void)test_fdc_port_read(port, 0x03f5u);
    (void)test_fdc_port_read(port, 0x03f5u);
    return LIB_TRUE;
}

static lib_bool x86_nxvm_test_fdc_change_drain_reset(x86_nxvm_board_fdc *fdc, x86_core_machine *port)
{
    lib_u8 drive;

    for (drive = 0u; drive < X86_NXVM_BOARD_FDC_DRIVE_COUNT; ++drive) {
        if (!x86_nxvm_test_fdc_change_ack_irq(fdc, port)) return LIB_FALSE;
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
    const x86_nxvm_board_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_CPU_PROFILE_8086,
        .fpu_profile = X86_FPU_PROFILE_NONE,
        .ticks_per_instruction = 1u
    };
    const x86_nxvm_board_fdc_config fdc_config = {
        .dor_port = 0x03f2u, .status_port = 0x03f4u, .data_port = 0x03f5u,
        .direction_port = 0x03f7u, .control_port = 0x03f7u,
        .irq = 6u, .dma_channel = 2u, .ready_mask = 0x0fu
    };
    const x86_nxvm_board_fdc_drive_bindings drives = {
        {21u, 22u, X86_NXVM_BOARD_MEDIA_ID_INVALID, X86_NXVM_BOARD_MEDIA_ID_INVALID}, 0x03u, 0x03u,
        {0u, 0u, 0u, 0u}, 0u, {0}
    };
    const x86_nxvm_board_dma_wiring dma_wiring = { .fdc_channel = 2u,
        .controller_count = X86_NXVM_BOARD_DMA_CONTROLLER_COUNT,
        .cascade_channel = X86_NXVM_BOARD_DMA_CASCADE_CHANNEL };
    x86_nxvm_test_fdc_change_media drive0 = {.generation = 10u, .present = LIB_FALSE};
    x86_nxvm_test_fdc_change_media drive1 = {.generation = 30u, .present = LIB_TRUE};
    x86_nxvm_board_media_registry *media = LIB_NULL;
    x86_nxvm_board_dma_request_binding dma_request = {0};
    x86_nxvm_board_fdc_topology topology = {0};
    x86_core_machine *machine = LIB_NULL;
    x86_nxvm_board_state *board = LIB_NULL;
    x86_nxvm_board_fdc *fdc;
    x86_nxvm_board_dma_bus *dma;
    x86_core_machine *port;
    lib_u8 status;
    lib_i32 failed = 0;
    lib_i32 first_failure = 0;

    if (x86_nxvm_board_media_registry_create(&media) != LIB_STATUS_OK ||
        x86_nxvm_board_create(&config, &machine, &board) != LIB_STATUS_OK) failed = 1;
    if (!failed) {
        fdc = board->fdc;
        dma = board->shared_dma;
        port = machine;
        if (fdc == LIB_NULL || dma == LIB_NULL || port == LIB_NULL ||
            x86_nxvm_board_media_registry_bind(media, 21u, &drive0,
                &x86_nxvm_test_fdc_change_provider) != LIB_STATUS_OK ||
            x86_nxvm_board_media_registry_bind(media, 22u, &drive1,
                &x86_nxvm_test_fdc_change_provider) != LIB_STATUS_OK ||
            x86_nxvm_board_media_registry_freeze(media) != LIB_STATUS_OK ||
            x86_nxvm_board_configure_dma(board, &dma_wiring, &dma_request) !=
                LIB_STATUS_OK) {
            failed = 1;
        } else {
            topology.media_registry = media;
            topology.drives = drives;
            topology.dma_request = dma_request;
            topology.config = fdc_config;
            if (x86_nxvm_board_configure_fdc(board, &topology) != LIB_STATUS_OK ||
                x86_core_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
                (drive0.present = LIB_TRUE, x86_core_machine_reset(machine)) != LIB_STATUS_OK) {
                failed = 1;
            } else {
                test_fdc_port_write(port, 0x03f2u, 0x1cu);
                /* Legacy DOR writes do not install a read endpoint. */
                lib_u32 dor = 0xa5u;
                failed |= x86_core_machine_bus_read(port, 0x03f2u, &dor) !=
                    LIB_STATUS_UNSUPPORTED || dor != 0xa5u;
                x86_nxvm_test_fdc_change_require(&failed, &first_failure, 1,
                    (test_fdc_port_read(port, 0x03f7u) & VFDC_DIR_DC) != 0u);
                failed |= !x86_nxvm_test_fdc_change_drain_reset(fdc, port);
                x86_nxvm_test_fdc_change_command(fdc, port, recalibrate_0,
                    sizeof(recalibrate_0));
                failed |= !x86_nxvm_test_fdc_change_ack_irq(fdc, port);
                test_fdc_port_write(port, 0x03f2u, 0x2du);
                x86_nxvm_test_fdc_change_command(fdc, port, recalibrate_1,
                    sizeof(recalibrate_1));
                failed |= !x86_nxvm_test_fdc_change_ack_irq(fdc, port);

                x86_nxvm_test_fdc_change_command(fdc, port, specify_dma,
                    sizeof(specify_dma));
                /* These boards tie READY high: media changes affect DIR,
                 * not the controller's independent READY-change interrupt. */
                drive1.present = LIB_FALSE;
                (void)test_fdc_port_read(port, 0x03f7u);
                x86_nxvm_test_fdc_change_require(&failed, &first_failure, 2,
                    !test_fdc_interrupt_matches(fdc, LIB_FALSE) ||
                    (test_fdc_port_read(port, 0x03f7u) & VFDC_DIR_DC) == 0u);
                x86_nxvm_test_fdc_change_command(fdc, port, (const lib_u8[]){0x08u}, 1u);
                status = (lib_u8)test_fdc_port_read(port, 0x03f5u);
                x86_nxvm_test_fdc_change_require(&failed, &first_failure, 3,
                    status != 0x80u ||
                    (test_fdc_port_read(port, 0x03f4u) &
                        (TEST_FDC_MSR_CB | TEST_FDC_MSR_DIO)) != 0u ||
                    !test_fdc_interrupt_matches(fdc, LIB_FALSE));
                drive1.present = LIB_TRUE;
                (void)test_fdc_port_read(port, 0x03f7u);
                x86_nxvm_test_fdc_change_require(&failed, &first_failure, 4,
                    !test_fdc_interrupt_matches(fdc, LIB_FALSE));
                failed |= !x86_nxvm_test_fdc_change_ack_irq(fdc, port);

                ++drive0.generation;
                (void)test_fdc_port_read(port, 0x03f7u);
                x86_nxvm_test_fdc_change_require(&failed, &first_failure, 5,
                    !test_fdc_interrupt_matches(fdc, LIB_FALSE));
                test_fdc_port_write(port, 0x03f2u, 0x1cu);
                (void)test_fdc_port_read(port, 0x03f7u);
                x86_nxvm_test_fdc_change_require(&failed, &first_failure, 6,
                    (test_fdc_port_read(port, 0x03f7u) & VFDC_DIR_DC) == 0u);
                /* A real step clears the drive change latch; a no-motion
                 * recalibration at Track0 cannot do so. */
                x86_nxvm_test_fdc_change_command(fdc, port,
                    (const lib_u8[]){0x0fu, 0u, 1u}, 3u);
                failed |= !x86_nxvm_test_fdc_change_ack_irq(fdc, port);
                x86_nxvm_test_fdc_change_command(fdc, port, recalibrate_0,
                    sizeof(recalibrate_0));
                failed |= !x86_nxvm_test_fdc_change_ack_irq(fdc, port);
                (void)test_fdc_port_read(port, 0x03f7u);
                x86_nxvm_test_fdc_change_require(&failed, &first_failure, 7,
                    (test_fdc_port_read(port, 0x03f7u) & VFDC_DIR_DC) != 0u);

                ++drive1.generation;
                (void)test_fdc_port_read(port, 0x03f7u);
                test_fdc_port_write(port, 0x03f2u, 0x2du);
                (void)test_fdc_port_read(port, 0x03f7u);
                x86_nxvm_test_fdc_change_require(&failed, &first_failure, 8,
                    (test_fdc_port_read(port, 0x03f7u) & VFDC_DIR_DC) == 0u);
                drive1.present = LIB_FALSE;
                ++drive1.generation;
                (void)test_fdc_port_read(port, 0x03f7u);
                x86_nxvm_test_fdc_change_require(&failed, &first_failure, 9,
                    !test_fdc_interrupt_matches(fdc, LIB_FALSE));
                failed |= !x86_nxvm_test_fdc_change_ack_irq(fdc, port);
                status = 0u;
                x86_nxvm_test_fdc_change_command(fdc, port, sense_1, sizeof(sense_1));
                status = (lib_u8)test_fdc_port_read(port, 0x03f5u);
                x86_nxvm_test_fdc_change_require(&failed, &first_failure, 10,
                    (test_fdc_port_read(port, 0x03f7u) & VFDC_DIR_DC) == 0u ||
                    status != 0x39u);

                drive1.present = LIB_TRUE;
                (void)test_fdc_port_read(port, 0x03f7u);
                x86_nxvm_test_fdc_change_require(&failed, &first_failure, 11,
                    !test_fdc_interrupt_matches(fdc, LIB_FALSE));
                test_fdc_port_write(port, 0x03f2u, 0x00u);
                x86_nxvm_test_fdc_change_require(&failed, &first_failure, 12,
                    !test_fdc_interrupt_matches(fdc, LIB_FALSE) ||
                    test_fdc_port_read(port, 0x03f4u) != TEST_FDC_MSR_RQM);
                test_fdc_port_write(port, 0x03f2u, 0x1cu);
                failed |= !x86_nxvm_test_fdc_change_drain_reset(fdc, port);
                x86_nxvm_test_fdc_change_command(fdc, port, specify_dma, sizeof(specify_dma));
                x86_nxvm_test_fdc_change_command(fdc, port, read_0, sizeof(read_0));
                x86_nxvm_test_fdc_change_require(&failed, &first_failure, 13,
                    (test_fdc_port_read(port, 8u) & 0x40u) == 0u);
                test_fdc_port_write(port, 0x03f2u, 0x0cu);
                x86_nxvm_test_fdc_change_require(&failed, &first_failure, 14,
                    (test_fdc_port_read(port, 8u) & 0x40u) != 0u ||
                    test_fdc_port_read(port, 0x03f4u) != TEST_FDC_MSR_CB);
                test_fdc_advance(fdc);
                for (lib_u8 index = 0u; index < 7u; ++index) {
                    const lib_u8 value = (lib_u8)test_fdc_port_read(port, 0x03f5u);
                    x86_nxvm_test_fdc_change_require(&failed, &first_failure, 14,
                        (index == 0u && value != 0x40u) ||
                        (index == 1u && value != 0x04u));
                }
                x86_nxvm_test_fdc_change_require(&failed, &first_failure, 14,
                    test_fdc_port_read(port, 0x03f4u) != TEST_FDC_MSR_RQM ||
                    x86_nxvm_board_pic_irq_source_is_asserted(fdc->connect.irq_source));
                test_fdc_port_write(port, 0x03f2u, 0x1cu);
                failed |= !x86_nxvm_test_fdc_change_drain_reset(fdc, port);
                x86_nxvm_test_fdc_change_command(fdc, port, read_0, sizeof(read_0));
                x86_nxvm_test_fdc_change_require(&failed, &first_failure, 15,
                    (test_fdc_port_read(port, 8u) & 0x40u) == 0u);
                test_fdc_port_write(port, 0x03f2u, 0x00u);
                x86_nxvm_test_fdc_change_require(&failed, &first_failure, 16,
                    (test_fdc_port_read(port, 8u) & 0x40u) != 0u ||
                    !test_fdc_interrupt_matches(fdc, LIB_FALSE) ||
                    test_fdc_port_read(port, 0x03f4u) != TEST_FDC_MSR_RQM);
                test_fdc_port_write(port, 0x03f2u, 0x1cu);
                failed |= !x86_nxvm_test_fdc_change_drain_reset(fdc, port);
                x86_nxvm_test_fdc_change_command(fdc, port, recalibrate_0,
                    sizeof(recalibrate_0));
                failed |= !test_fdc_finish_seeks(fdc);
                x86_nxvm_test_fdc_change_require(&failed, &first_failure, 17,
                    !test_fdc_interrupt_matches(fdc, LIB_TRUE));
                test_fdc_port_write(port, 0x03f2u, 0x00u);
                x86_nxvm_test_fdc_change_require(&failed, &first_failure, 17,
                    !test_fdc_interrupt_matches(fdc, LIB_FALSE));
            }
        }
    }
    x86_core_machine_destroy(machine);
    x86_nxvm_board_media_registry_destroy(media);
    if (failed) {
        lib_c_fprintf(lib_c_stderr, "FDC-MEDIA-CHANGE:FAIL:step=%d\n",
            first_failure);
        return 1;
    }
    lib_c_printf("%s\n", "FDC:PORT:OK");
    return 0;
}
