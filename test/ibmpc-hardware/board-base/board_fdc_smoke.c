#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
#include "dma_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "fdc_fixture.h"
#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/board-base/dma_bus_interface.h"
#include "ibmpc-hardware/board-base/fdc.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "ibmpc-hardware/board-base/media_interface.h"

typedef struct ibmpc_hardware_test_board_base_fdc_fixture_media {
    lib_u8 bytes[1536];
    lib_u8 sector_count;
    lib_u8 cylinder_count;
    lib_u8 head_count;
    lib_u64 generation;
    lib_u32 query_count;
    lib_u32 read_count;
    lib_u32 write_count;
    lib_u32 format_count;
    ibmpc_hardware_board_base_media_address_mark marks[3];
    lib_u8 present;
    lib_u8 read_only;
    ibmpc_hardware_board_base_media_result forced_read_result;
    ibmpc_hardware_board_base_media_result forced_write_result;
    ibmpc_hardware_board_base_media_result forced_format_result;
} ibmpc_hardware_test_board_base_fdc_fixture_media;

static ibmpc_hardware_board_base_media_result ibmpc_hardware_test_board_base_fdc_fixture_query(void *context,
    ibmpc_hardware_board_base_media_info *out_info)
{
    ibmpc_hardware_test_board_base_fdc_fixture_media *media = context;

    if (media == LIB_NULL || out_info == LIB_NULL) {
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    }
    ++media->query_count;
    lib_memory_set(out_info, 0, sizeof(*out_info));
    out_info->generation = media->generation;
    out_info->present = media->present;
    out_info->capabilities = IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_REMOVABLE |
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_GEOMETRY_KNOWN |
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_CHANGE_DETECTABLE |
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_FORMATTABLE |
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_ADDRESS_MARKS;
    if (media->read_only) out_info->capabilities |= IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_READ_ONLY;
    out_info->geometry.cylinders = media->cylinder_count;
    out_info->geometry.heads = media->head_count;
    out_info->geometry.sectors_per_track = media->sector_count;
    out_info->geometry.bytes_per_sector = 512u;
    out_info->geometry.logical_sector_count = media->sector_count * media->cylinder_count * media->head_count;
    return media->present ? IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK : IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
}

static ibmpc_hardware_board_base_media_result ibmpc_hardware_test_board_base_fdc_fixture_read(void *context,
    lib_u64 offset, void *buffer, lib_u32 byte_count)
{
    ibmpc_hardware_test_board_base_fdc_fixture_media *media = context;

    if (media == LIB_NULL || buffer == LIB_NULL || !media->present) {
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    }
    if (media->forced_read_result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) {
        return media->forced_read_result;
    }
    if (offset >= (lib_u64)media->sector_count * media->cylinder_count * media->head_count * 512u ||
        offset >= sizeof(media->bytes) || byte_count != 1u) {
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    }
    ++media->read_count;
    *(lib_u8 *)buffer = media->bytes[offset];
    return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static ibmpc_hardware_board_base_media_result ibmpc_hardware_test_board_base_fdc_fixture_write(void *context,
    lib_u64 offset, const void *buffer, lib_u32 byte_count)
{
    ibmpc_hardware_test_board_base_fdc_fixture_media *media = context;

    if (media == LIB_NULL || buffer == LIB_NULL || !media->present) {
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    }
    if (media->read_only) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY;
    if (media->forced_write_result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) {
        return media->forced_write_result;
    }
    if (offset >= (lib_u64)media->sector_count * media->cylinder_count * media->head_count * 512u ||
        offset >= sizeof(media->bytes) || byte_count != 1u) {
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    }
    ++media->write_count;
    media->bytes[offset] = *(const lib_u8 *)buffer;
    return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static ibmpc_hardware_board_base_media_result ibmpc_hardware_test_board_base_fdc_fixture_format(void *context,
    lib_u64 logical_sector, lib_u32 sector_count, lib_u8 fill)
{
    ibmpc_hardware_test_board_base_fdc_fixture_media *media = context;

    if (media == LIB_NULL || !media->present) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    if (media->read_only) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY;
    if (media->forced_format_result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) {
        return media->forced_format_result;
    }
    if (logical_sector >= (lib_u64)media->sector_count * media->cylinder_count * media->head_count ||
        logical_sector >= 3u || sector_count != 1u) {
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    }
    ++media->format_count;
    ++media->generation;
    lib_memory_set(media->bytes + logical_sector * 512u, fill, 512u);
    return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static ibmpc_hardware_board_base_media_result ibmpc_hardware_test_board_base_fdc_fixture_get_mark(void *context,
    lib_u64 logical_sector, ibmpc_hardware_board_base_media_address_mark *out_mark)
{
    ibmpc_hardware_test_board_base_fdc_fixture_media *media = context;

    if (media == LIB_NULL || out_mark == LIB_NULL || !media->present)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    if (logical_sector >= (lib_u64)media->sector_count * media->cylinder_count * media->head_count ||
        logical_sector >= 3u) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    *out_mark = media->marks[logical_sector];
    return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static ibmpc_hardware_board_base_media_result ibmpc_hardware_test_board_base_fdc_fixture_set_mark(void *context,
    lib_u64 logical_sector, ibmpc_hardware_board_base_media_address_mark mark)
{
    ibmpc_hardware_test_board_base_fdc_fixture_media *media = context;

    if (media == LIB_NULL || !media->present) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    if (media->read_only) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY;
    if (logical_sector >= (lib_u64)media->sector_count * media->cylinder_count * media->head_count ||
        logical_sector >= 3u || (mark != IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DATA &&
        mark != IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA))
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    media->marks[logical_sector] = mark;
    return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static const ibmpc_hardware_board_base_media_provider ibmpc_hardware_test_board_base_fdc_fixture_provider = {
    .query = ibmpc_hardware_test_board_base_fdc_fixture_query,
    .read_bytes = ibmpc_hardware_test_board_base_fdc_fixture_read,
    .write_bytes = ibmpc_hardware_test_board_base_fdc_fixture_write,
    .format_sectors = ibmpc_hardware_test_board_base_fdc_fixture_format,
    .get_address_mark = ibmpc_hardware_test_board_base_fdc_fixture_get_mark,
    .set_address_mark = ibmpc_hardware_test_board_base_fdc_fixture_set_mark,
};

static void ibmpc_hardware_test_board_base_fdc_wait_payload(ibmpc_hardware_board_base_fdc *fdc)
{
    /* Direct payload consumers must wait for RQM, just as the guest does.
     * A byte gate can precede at most four unrelated head-unload deadlines. */
    for (lib_u8 event = 0u; event < IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT + 1u; ++event) {
        if ((ibmpc_hardware_chips_fdc8272_read_status(fdc->chip) & (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_NDM | IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_RQM)) !=
            IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_NDM) return;
        lib_test_assert(ibmpc_hardware_test_board_base_fdc_advance_due(fdc));
    }
    lib_test_assert((ibmpc_hardware_chips_fdc8272_read_status(fdc->chip) & IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_RQM) != 0u);
}

static void ibmpc_hardware_test_board_base_fdc_submit(ibmpc_hardware_board_base_fdc *fdc, x86_core_base_machine_context *port,
    const lib_u8 *bytes, lib_size count)
{
    lib_size index;

    for (index = 0u; index < count; ++index) {
        ibmpc_hardware_test_board_base_fdc_wait_payload(fdc);
        ibmpc_hardware_test_board_base_fdc_port_write(port, 0x03f5u, bytes[index]);
    }
    ibmpc_hardware_test_board_base_fdc_advance(fdc);
}

static lib_bool ibmpc_hardware_test_board_base_fdc_command(ibmpc_hardware_board_base_fdc *fdc, x86_core_base_machine_context *port,
    const lib_u8 *bytes, lib_size count)
{
    ibmpc_hardware_test_board_base_fdc_submit(fdc, port, bytes, count);
    return ibmpc_hardware_test_board_base_fdc_finish_seeks(fdc) && ibmpc_hardware_test_board_base_fdc_finish_command_wait(fdc);
}

/* A failed observation is a fixture failure, never an all-zero success. */
static ibmpc_hardware_chips_fdc8272_observation ibmpc_hardware_test_board_base_observe(ibmpc_hardware_board_base_fdc *fdc)
{
    ibmpc_hardware_chips_fdc8272_observation value;
    if (ibmpc_hardware_chips_fdc8272_capture(fdc->chip, &value) != LIB_STATUS_OK) {
        lib_c_fprintf(lib_c_stderr, "%s", "FDC observation failed\n");
        lib_test_assert(LIB_FALSE);
    }
    return value;
}

static void ibmpc_hardware_test_board_base_fdc_write_dma2(x86_core_base_machine_context *port, lib_u16 address,
    lib_u16 count)
{
    ibmpc_hardware_test_board_base_fdc_port_write(port, 0x000cu, 0u);
    ibmpc_hardware_test_board_base_fdc_port_write(port, 0x0004u, address & 0xffu);
    ibmpc_hardware_test_board_base_fdc_port_write(port, 0x0004u, address >> 8u);
    ibmpc_hardware_test_board_base_fdc_port_write(port, 0x0005u, count & 0xffu);
    ibmpc_hardware_test_board_base_fdc_port_write(port, 0x0005u, count >> 8u);
    ibmpc_hardware_test_board_base_fdc_port_write(port, 0x0081u, 0u);
    ibmpc_hardware_test_board_base_fdc_port_write(port, 0x000bu, 0x46u);
    ibmpc_hardware_test_board_base_fdc_port_write(port, 0x000au, 0x02u);
    ibmpc_hardware_test_board_base_fdc_port_write(port, 0x00d4u, 0x00u);
}

static lib_i32 ibmpc_hardware_test_board_base_fdc_read_result(ibmpc_hardware_board_base_fdc *fdc, x86_core_base_machine_context *port,
    lib_u8 *result, lib_size count)
{
    lib_size index;

    ibmpc_hardware_test_board_base_fdc_advance(fdc);
    for (index = 0u; index < count; ++index) {
        if ((ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f4u) & IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_READY_READ) !=
            IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_READY_READ) return LIB_FALSE;
        result[index] = (lib_u8)ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f5u);
    }
    return (ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f4u) & (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB | IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_DIO)) == 0u;
}

static lib_i32 ibmpc_hardware_test_board_base_fdc_service_limits(ibmpc_hardware_board_base_fdc *fdc,
    x86_core_base_machine_context *port, ibmpc_hardware_board_base_state *board, ibmpc_hardware_test_board_base_fdc_fixture_media *media)
{
    static const struct {
        lib_u8 rate;
        lib_u64 read[2], write[2], cadence[2];
    } rates[] = {
        {IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_500, {216u, 104u}, {248u, 120u}, {256u, 128u}},
        {IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_300, {360u, 174u}, {414u, 200u}, {427u, 214u}},
        {IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_250, {432u, 208u}, {496u, 240u}, {512u, 256u}}
    };
    static const lib_u8 commands[] = {6u, 5u, 17u};
    const lib_u64 saved_frequency = fdc->connect.config.clock_ticks_per_second;
    const lib_u32 saved_writes = media->write_count;
    lib_u32 expected_reads = media->read_count;
    lib_i32 failed = 0;
    lib_u8 result[7];

    fdc->connect.config.clock_ticks_per_second = 8000000u;
    for (lib_size rate = 0u; rate < sizeof(rates) / sizeof(rates[0]); ++rate) {
        for (lib_size command = 0u; command < sizeof(commands); ++command) {
            for (lib_u8 mode = 0u; mode < 4u; ++mode) {
                const lib_bool ndma = (mode & 1u) != 0u;
                const lib_u8 encoding = mode >> 1u;
                const lib_u64 duration = commands[command] == 5u ?
                    rates[rate].write[encoding] : rates[rate].read[encoding];
                lib_u64 due;
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc->connect.config.dor_port, 0u);
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc->connect.config.control_port, rates[rate].rate);
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc->connect.config.dor_port, 0x1cu);
                ibmpc_hardware_board_base_fdc_advance_at(fdc, ibmpc_hardware_test_board_base_observe(fdc).reset_due_tick);
                for (lib_u8 drive = 0u; drive < 4u; ++drive) {
                    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port,
                        (const lib_u8[]){8u}, 1u) ||
                        !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 2u);
                }
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port,
                    (const lib_u8[]){3u, 0xf0u, ndma}, 3u);
                if (!ndma) ibmpc_hardware_test_board_base_fdc_write_dma2(port, 0x0600u, 511u);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port,
                    (const lib_u8[]){commands[command] | (encoding ? 0x40u : 0u),
                    0u, 0u, 0u, 1u, 2u, 1u, 0x1bu, 1u}, 9u);
                const lib_u64 origin = ibmpc_hardware_test_board_base_observe(fdc).elapsed_ticks;
                failed |= ibmpc_hardware_board_base_fdc_next_due_tick(fdc, &due) != LIB_STATUS_OK ||
                    due != origin + duration ||
                    ibmpc_hardware_test_board_base_observe(fdc).drq != !ndma ||
                    ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source) != ndma;
                /* DOR masks board outputs, not the chip cause or its deadline. */
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc->connect.config.dor_port, 0x14u);
                failed |= ibmpc_hardware_test_board_base_observe(fdc).drq != !ndma || ibmpc_hardware_test_board_base_observe(fdc).irq != ndma ||
                    ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source) ||
                    ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma);
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc->connect.config.dor_port, 0x1cu);
                failed |= ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source) != ndma ||
                    ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma) != !ndma ||
                    ibmpc_hardware_board_base_fdc_next_due_tick(fdc, &due) != LIB_STATUS_OK ||
                    due != origin + duration;
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc->connect.config.dor_port, 0x14u);
                ibmpc_hardware_board_base_fdc_advance_at(fdc, due - 1u);
                (void)ibmpc_hardware_test_board_base_fdc_port_read(port, fdc->connect.config.status_port);
                failed |= (ibmpc_hardware_test_board_base_observe(fdc).msr & 0xf0u) != (ndma ?
                    commands[command] == 6u ? 0xf0u : 0xb0u : 0x10u);
                ibmpc_hardware_board_base_fdc_advance_at(fdc, due);
                ibmpc_hardware_test_board_base_fdc_advance(fdc);
                failed |= !ibmpc_hardware_test_board_base_observe(fdc).irq || ibmpc_hardware_test_board_base_observe(fdc).drq ||
                    ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source) ||
                    ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma);
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc->connect.config.dor_port, 0x1cu);
                failed |= !ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source);
                failed |= ibmpc_hardware_test_board_base_observe(fdc).drq ||
                    !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 7u) ||
                    result[0] != 0x40u || result[1] != 0x10u ||
                    result[3] != 0u || result[4] != 0u || result[5] != 1u ||
                    ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source) ||
                    media->read_count != expected_reads || media->write_count != saved_writes;
                /* A serviced read instead exposes the independent byte gate. */
                if (command == 0u) {
                    if (!ndma) ibmpc_hardware_test_board_base_fdc_write_dma2(port, 0x0600u, 511u);
                    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port,
                        (const lib_u8[]){6u | (encoding ? 0x40u : 0u),
                        0u, 0u, 0u, 1u, 2u, 1u, 0x1bu, 1u}, 9u);
                    if (ndma) (void)ibmpc_hardware_test_board_base_fdc_port_read(port, fdc->connect.config.data_port);
                    else ibmpc_hardware_test_board_base_dma_transfers(board->shared_dma, port, port, 1u, 2u);
                    failed |= ibmpc_hardware_board_base_fdc_next_due_tick(fdc, &due) != LIB_STATUS_OK ||
                        due != ibmpc_hardware_test_board_base_observe(fdc).elapsed_ticks + rates[rate].cadence[encoding] ||
                        media->read_count != ++expected_reads;
                    ibmpc_hardware_test_board_base_fdc_port_write(port, fdc->connect.config.dor_port, 0x14u);
                    ibmpc_hardware_board_base_fdc_advance_at(fdc, due);
                    failed |= ibmpc_hardware_test_board_base_observe(fdc).drq != !ndma || ibmpc_hardware_test_board_base_observe(fdc).irq != ndma ||
                        ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma) ||
                        ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source);
                    ibmpc_hardware_test_board_base_fdc_port_write(port, fdc->connect.config.dor_port, 0x1cu);
                    failed |= ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma) != !ndma ||
                        ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source) != ndma;
                    ibmpc_hardware_test_board_base_fdc_port_write(port, fdc->connect.config.dor_port, 0u);
                    failed |= ibmpc_hardware_test_board_base_observe(fdc).irq || ibmpc_hardware_test_board_base_observe(fdc).drq ||
                        ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma) ||
                        ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source);
                }
            }
        }
    }
    fdc->connect.config.clock_ticks_per_second = saved_frequency;
    ibmpc_hardware_test_board_base_fdc_port_write(port, fdc->connect.config.control_port, IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_250);
    ibmpc_hardware_test_board_base_fdc_port_write(port, fdc->connect.config.dor_port, 0u);
    if (failed) lib_c_fprintf(lib_c_stderr, "FDC board service limits failed\n");
    return failed;
}

/* S12 supersedes the S10 characterization: READY is a pin, whereas absent
 * media, motor and selection prevent a record from being delivered. */
static lib_i32 ibmpc_hardware_test_board_base_fdc_readiness_matrix(x86_core_base_machine_context *machine, ibmpc_hardware_board_base_state *board,
    ibmpc_hardware_test_board_base_fdc_fixture_media *media)
{
    ibmpc_hardware_board_base_fdc *fdc = board->fdc;
    x86_core_base_machine_context *port = machine;
    static const struct {
        lib_u8 bytes[9];
        lib_u8 count;
        lib_u8 msr;
    } commands[] = {
        {{0x46u, 0u, 0u, 0u, 1u, 2u, 1u, 0x1bu, 0xffu}, 9u,
            IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB},
        {{0x4cu, 0u, 0u, 0u, 1u, 2u, 1u, 0x1bu, 0xffu}, 9u,
            IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB},
        {{0x45u, 0u, 0u, 0u, 1u, 2u, 1u, 0x1bu, 0xffu}, 9u,
            IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB},
        {{0x49u, 0u, 0u, 0u, 1u, 2u, 1u, 0x1bu, 0xffu}, 9u,
            IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB},
        {{0x51u, 0u, 0u, 0u, 1u, 2u, 1u, 0x1bu, 1u}, 9u,
            IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB},
        {{0x59u, 0u, 0u, 0u, 1u, 2u, 1u, 0x1bu, 1u}, 9u,
            IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB},
        {{0x5du, 0u, 0u, 0u, 1u, 2u, 1u, 0x1bu, 1u}, 9u,
            IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB},
        {{0x42u, 0u, 0u, 0u, 1u, 2u, 1u, 0x1bu, 0xffu}, 9u,
            IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB},
        {{0x4du, 0u, 2u, 1u, 0x1bu, 0xa5u}, 6u,
            IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB},
        {{0x4au, 0u}, 2u, IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_RESULT}
    };
    static const struct {
        lib_bool present;
        lib_u8 dor;
        lib_u8 ready;
        lib_u8 installed;
        lib_bool admitted;
    } inputs[] = {
        {LIB_TRUE,  0x1cu, 0x0fu, 1u, LIB_TRUE},
        {LIB_FALSE, 0x1cu, 0x0fu, 1u, LIB_FALSE},
        {LIB_TRUE,  0x0cu, 0x0fu, 1u, LIB_FALSE},
        {LIB_TRUE,  0x1du, 0x0fu, 1u, LIB_FALSE},
        {LIB_TRUE,  0x1cu, 0u,    1u, LIB_FALSE},
        {LIB_TRUE,  0x1cu, 0x0fu, 0u, LIB_FALSE}
    };
    const ibmpc_hardware_board_base_fdc_config saved_config = fdc->connect.config;
    const ibmpc_hardware_board_base_fdc_drive_bindings saved_drives = fdc->connect.drives;
    const lib_bool saved_present = media->present;
    const lib_size input_count = sizeof(inputs) / sizeof(inputs[0]);
    lib_i32 failed = 0;

    for (lib_size variant = 0u; variant < 2u * input_count; ++variant) {
        const lib_size input = variant % input_count;
        const lib_bool during_transfer = variant >= input_count;
        const lib_size initial = during_transfer ? 0u : input;
        for (lib_size command = 0u; command < sizeof(commands) / sizeof(commands[0]); ++command) {
            lib_u8 result[7] = {0};
            lib_bool mismatch;

            if (during_transfer && commands[command].msr == IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_RESULT)
                continue;
            ibmpc_hardware_board_base_fdc_reset(fdc);
            fdc->connect.config.ready_mask = inputs[initial].ready;
            fdc->connect.drives.installed_mask = inputs[initial].installed;
            media->present = inputs[initial].present;
            media->marks[0] = (commands[command].bytes[0] & 0x1fu) == 0x0cu ?
                IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA :
                IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DATA;
            ibmpc_hardware_test_board_base_fdc_port_write(port, 0x03f2u, inputs[initial].dor);
            failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port,
                (const lib_u8[]){0x03u, 0xdfu, 0x02u}, 3u);
            ibmpc_hardware_test_board_base_fdc_write_dma2(port, 0x0600u, 511u);
            failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, commands[command].bytes,
                commands[command].count);
            if (during_transfer) {
                failed |= ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f4u) != commands[command].msr;
                fdc->connect.config.ready_mask = inputs[input].ready;
                fdc->connect.drives.installed_mask = inputs[input].installed;
                media->present = inputs[input].present;
                ibmpc_hardware_test_board_base_fdc_port_write(port, 0x03f2u, inputs[input].dor);
                ibmpc_hardware_test_board_base_fdc_advance(fdc);
            }
            if (!inputs[input].admitted) {
                const lib_bool not_ready = inputs[input].ready == 0u;
                ibmpc_hardware_test_board_base_fdc_advance(fdc);
                mismatch = !ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source) ||
                    !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
                    result[0] != (not_ready ? 0x48u : 0x40u) ||
                    result[1] != (not_ready ? 0u : 0x04u) ||
                    result[2] != 0u || ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source);
            } else {
                mismatch = ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f4u) != commands[command].msr ||
                    ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source) !=
                        (commands[command].msr == IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_RESULT);
            }
            mismatch |= ibmpc_hardware_board_base_dma_has_pending_request(
                board->shared_dma) !=
                (inputs[input].admitted &&
                    commands[command].msr != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_RESULT);
            if (mismatch) {
                lib_c_fprintf(lib_c_stderr, "FDC readiness variant=%zu command=%02x st=%02x/%02x/%02x irq=%u msr=%02x dma=%u\n",
                    variant, commands[command].bytes[0], result[0], result[1], result[2],
                    ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source),
                    ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f4u),
                    ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma));
                failed = 1;
            }
        }
    }
    ibmpc_hardware_board_base_fdc_reset(fdc);
    fdc->connect.config = saved_config;
    fdc->connect.drives = saved_drives;
    media->present = saved_present;
    return failed;
}


static lib_i32 ibmpc_hardware_test_board_base_fdc_result_identity(ibmpc_hardware_board_base_fdc *fdc,
    x86_core_base_machine_context *port, ibmpc_hardware_test_board_base_fdc_fixture_media *media)
{
    const lib_bool saved_present = media->present;
    lib_i32 failed = 0;

    media->present = LIB_FALSE;
    for (lib_u8 identity = 0u; identity < 8u; ++identity) {
        lib_u8 result[7];
        const lib_u8 drive = identity & 3u;
        ibmpc_hardware_board_base_fdc_reset(fdc);
        ibmpc_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x0cu | drive | (0x10u << drive));
        failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port,
            (const lib_u8[]){0x4au, identity}, 2u);
        if (!ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
            result[0] != (0x40u | identity) || result[1] != 0x04u) {
            lib_c_fprintf(lib_c_stderr, "FDC ST0 identity=%u failed\n", identity);
            failed = 1;
        }
    }
    media->present = saved_present;
    ibmpc_hardware_board_base_fdc_reset(fdc);
    return failed;
}


static lib_i32 ibmpc_hardware_test_board_base_fdc_write_terminal(x86_core_base_machine_context *machine, ibmpc_hardware_board_base_state *board,
    ibmpc_hardware_test_board_base_fdc_fixture_media *media)
{
    ibmpc_hardware_board_base_fdc *fdc = board->fdc;
    x86_core_base_machine_context *port = machine;
    const ibmpc_hardware_board_base_fdc_config saved_config = fdc->connect.config;
    enum { FINISH, RESET, MOTOR_OFF, WRITE_FAILURE };
    static const struct { lib_u16 length; lib_u8 action; } cases[] = {
        {1u, FINISH}, {511u, FINISH}, {512u, FINISH},
        {1u, RESET}, {1u, MOTOR_OFF}, {1u, WRITE_FAILURE}
    };
    lib_u8 source[512];
    lib_i32 failed = 0;

    lib_memory_set(source, 0xa5u, sizeof(source));
    failed |= x86_core_base_machine_memory_write(machine,
        0x0600u, source, sizeof(source)) != LIB_STATUS_OK;
    fdc->connect.config.ready_mask = 0x0fu;
    fdc->drive_cylinder[0] = 0u;
    media->sector_count = 3u;
    for (lib_u8 deleted = 0u; deleted < 2u; ++deleted) {
        for (lib_u8 timed = 0u; timed < 2u; ++timed) {
            fdc->connect.config.clock_ticks_per_second = timed ? 8000000u : 0u;
            for (lib_size index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
                const lib_u16 length = cases[index].length;
                lib_u8 result[7];
                const lib_u32 writes = media->write_count;
                lib_memory_set(media->bytes, 0x5au, sizeof(media->bytes));
                ibmpc_hardware_board_base_fdc_reset(fdc);
                ibmpc_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x1cu);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x03u, 0xdfu, 2u}, 3u);
                ibmpc_hardware_test_board_base_fdc_port_write(port, 0x03f7u, IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_500);
                ibmpc_hardware_test_board_base_fdc_write_dma2(port, 0x0600u, length - 1u);
                ibmpc_hardware_test_board_base_fdc_port_write(port, 0x000bu, 0x4au);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){
                    deleted ? 0x49u : 0x45u, 0u, 0u, 0u, 1u, 2u, 3u, 0x1bu, 0xffu}, 9u);
                for (lib_u16 byte = 0u; byte < length; ++byte) {
                    ibmpc_hardware_test_board_base_dma_transfers(board->shared_dma,
                        machine, port, 1u, 2u);
                    if (byte + 1u < length)
                        ibmpc_hardware_board_base_fdc_advance_at(fdc, ibmpc_hardware_test_board_base_observe(fdc).next_dma_byte_tick);
                }
                failed |= media->write_count - writes != length;
                if (cases[index].action != FINISH) {
                    const lib_u64 due = ibmpc_hardware_test_board_base_observe(fdc).next_dma_byte_tick;
                    if (cases[index].action == RESET)
                        ibmpc_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0u);
                    else if (cases[index].action == MOTOR_OFF)
                        ibmpc_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x0cu);
                    else media->forced_write_result = IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY;
                    ibmpc_hardware_board_base_fdc_advance_at(fdc, due);
                    if (cases[index].action == RESET)
                        failed |= (ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f4u) & IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB) != 0u ||
                            ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source);
                    else failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 7u) ||
                        result[0] != 0x40u || result[1] !=
                            (cases[index].action == MOTOR_OFF ? 0x04u : 0x02u);
                    failed |= media->write_count - writes != length ||
                        ibmpc_hardware_test_board_base_observe(fdc).dma_byte_gate_pending ||
                        ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma);
                    media->forced_write_result = IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
                    for (lib_u16 byte = 0u; byte < sizeof(media->bytes); ++byte)
                        failed |= media->bytes[byte] != (byte < length ? 0xa5u : 0x5au);
                    if (failed) lib_c_fprintf(lib_c_stderr, "FDC WRITE TC interruption=%u\n", cases[index].action);
                    continue;
                }
                for (lib_u16 byte = length; byte < 512u; ++byte) {
                    const lib_u64 due = ibmpc_hardware_test_board_base_observe(fdc).next_dma_byte_tick;
                    const lib_u32 before = media->write_count;
                    failed |= ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f4u) != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB ||
                        ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma) ||
                        (ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f4u) & IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_RQM) != 0u;
                    ibmpc_hardware_board_base_fdc_advance_at(fdc, due - 1u);
                    failed |= media->write_count != before;
                    ibmpc_hardware_board_base_fdc_advance_at(fdc, due);
                    failed |= media->write_count != before + 1u;
                }
                failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 7u) ||
                    result[0] != 0u || result[1] != 0u || result[2] != 0u ||
                    media->write_count - writes != 512u || ibmpc_hardware_test_board_base_observe(fdc).dma_byte_gate_pending ||
                    media->marks[0] != (deleted ? IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA :
                        IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DATA);
                for (lib_u16 byte = 0u; byte < sizeof(media->bytes); ++byte)
                    failed |= media->bytes[byte] != (byte < length ? 0xa5u :
                        (byte < 512u ? 0u : 0x5au));
                if (failed) lib_c_fprintf(lib_c_stderr, "FDC WRITE TC deleted=%u timed=%u length=%u\n",
                    deleted, timed, length);
            }
        }
    }
    media->sector_count = 1u;
    media->marks[0] = IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DATA;
    fdc->connect.config = saved_config;
    ibmpc_hardware_board_base_fdc_reset(fdc);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_fdc_terminal_id(x86_core_base_machine_context *machine, ibmpc_hardware_board_base_state *board,
    ibmpc_hardware_test_board_base_fdc_fixture_media *media)
{
    static const lib_u8 commands[] = {0x46u, 0x4cu, 0x45u, 0x49u};
    ibmpc_hardware_board_base_fdc *fdc = board->fdc;
    x86_core_base_machine_context *port = machine;
    const ibmpc_hardware_board_base_fdc_config saved_config = fdc->connect.config;
    lib_i32 failed = 0;

    fdc->connect.config.clock_ticks_per_second = 0u;
    ibmpc_hardware_test_board_base_fdc_port_write(port, 0x03f7u, IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_500);
    fdc->connect.config.ready_mask = 0x0fu;
    fdc->drive_cylinder[0] = 0u;
    media->head_count = 2u;
    for (lib_size command = 0u; command < sizeof(commands); ++command) {
        for (lib_u8 variant = 0u; variant < 16u; ++variant) {
            const lib_u16 length = (variant & 1u) != 0u ? 512u : 1u;
            const lib_bool multi_track = (variant & 2u) != 0u;
            const lib_u8 head = (variant >> 2u) & 1u;
            const lib_bool at_eot = (variant & 8u) != 0u;
            lib_u8 result[7];

            ibmpc_hardware_board_base_fdc_reset(fdc);
            media->marks[head] = commands[command] == 0x4cu ?
                IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA : IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DATA;
            ibmpc_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x1cu);
            failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x03u, 0xdfu, 2u}, 3u);
            ibmpc_hardware_test_board_base_fdc_write_dma2(port, 0x0600u, length - 1u);
            if (command >= 2u) ibmpc_hardware_test_board_base_fdc_port_write(port, 0x000bu, 0x4au);
            failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){
                commands[command] | (multi_track ? 0x80u : 0u), head << 2u,
                0u, head, 1u, 2u, at_eot ? 1u : 2u, 0x1bu, 0xffu}, 9u);
            for (lib_u16 byte = 0u; byte < length; ++byte) {
                ibmpc_hardware_test_board_base_dma_transfers(board->shared_dma,
                    machine, port, 1u, 2u);
                if (byte + 1u < length)
                    ibmpc_hardware_board_base_fdc_advance_at(fdc, ibmpc_hardware_test_board_base_observe(fdc).next_dma_byte_tick);
            }
            for (lib_u16 byte = length; byte < 512u &&
                command >= 2u; ++byte)
                ibmpc_hardware_board_base_fdc_advance_at(fdc, ibmpc_hardware_test_board_base_observe(fdc).next_dma_byte_tick);
            if (!ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 7u) ||
                result[0] != (head << 2u) || result[1] != 0u || result[2] != 0u ||
                result[3] != (at_eot && (!multi_track || head != 0u) ? 1u : 0u) ||
                result[4] != (at_eot && multi_track ? head ^ 1u : head) ||
                result[5] != (at_eot ? 1u : 2u) || result[6] != 2u ||
                fdc->drive_cylinder[0] != 0u || ibmpc_hardware_test_board_base_observe(fdc).pcn[0] != 0u) {
                lib_c_fprintf(lib_c_stderr, "FDC TC ID command=%02x variant=%u CHRN=%u/%u/%u/%u\n",
                    commands[command], variant, result[3], result[4], result[5], result[6]);
                failed = 1;
            }
        }
    }
    media->head_count = 1u;
    media->marks[0] = IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DATA;
    fdc->connect.config = saved_config;
    ibmpc_hardware_board_base_fdc_reset(fdc);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_fdc_multi_track_dma(x86_core_base_machine_context *machine,
    ibmpc_hardware_board_base_state *board, ibmpc_hardware_test_board_base_fdc_fixture_media *media)
{
    ibmpc_hardware_board_base_fdc *fdc = board->fdc;
    const ibmpc_hardware_board_base_fdc_config saved_config = fdc->connect.config;
    lib_u8 bytes[1024], result[7];
    lib_i32 failed = 0;

    fdc->connect.config.clock_ticks_per_second = 0u;
    media->head_count = 2u;
    media->sector_count = 1u;
    fdc->drive_cylinder[0] = 0u;
    for (lib_u8 writing = 0u; writing < 2u; ++writing) {
        const lib_u32 reads = media->read_count, writes = media->write_count;
        ibmpc_hardware_board_base_fdc_reset(fdc);
        ibmpc_hardware_test_board_base_fdc_port_write(machine, 0x03f2u, 0x1cu);
        ibmpc_hardware_test_board_base_fdc_port_write(machine, 0x03f7u, IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_500);
        failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, machine,
            (const lib_u8[]){3u, 0xdfu, 2u}, 3u);
        lib_memory_set(media->bytes, 0x12u, 512u);
        lib_memory_set(media->bytes + 512u, 0x34u, 512u);
        media->marks[0] = media->marks[1] = IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DATA;
        lib_memory_set(bytes, writing ? 0x56u : 0u, 512u);
        lib_memory_set(bytes + 512u, writing ? 0x78u : 0u, 512u);
        failed |= x86_core_base_machine_memory_write(machine, 0x0600u, bytes, sizeof(bytes)) != LIB_STATUS_OK;
        ibmpc_hardware_test_board_base_fdc_write_dma2(machine, 0x0600u, sizeof(bytes) - 1u);
        if (writing) ibmpc_hardware_test_board_base_fdc_port_write(machine, 0x000bu, 0x4au);
        failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, machine,
            (const lib_u8[]){writing ? 0xc5u : 0xc6u, 0u, 0u, 0u,
                1u, 2u, 1u, 0x1bu, 0xffu}, 9u);
        for (lib_u16 byte = 0u; byte < sizeof(bytes); ++byte) {
            ibmpc_hardware_test_board_base_dma_transfers(board->shared_dma, machine, machine, 1u, 2u);
            if (byte + 1u < sizeof(bytes))
                ibmpc_hardware_board_base_fdc_advance_at(fdc, ibmpc_hardware_test_board_base_observe(fdc).next_dma_byte_tick);
        }
        failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, machine, result, 7u) ||
            result[0] != 4u || result[1] != 0u || result[2] != 0u ||
            result[3] != 1u || result[4] != 0u || result[5] != 1u ||
            media->read_count - reads != (writing ? 0u : 1024u) ||
            media->write_count - writes != (writing ? 1024u : 0u);
        failed |= x86_core_base_machine_memory_read(machine, 0x0600u, bytes, sizeof(bytes)) != LIB_STATUS_OK;
        for (lib_u16 byte = 0u; byte < sizeof(bytes); ++byte)
            failed |= (writing ? media->bytes[byte] : bytes[byte]) !=
                (writing ? (byte < 512u ? 0x56u : 0x78u) : (byte < 512u ? 0x12u : 0x34u));
    }
    media->head_count = 1u;
    fdc->connect.config = saved_config;
    ibmpc_hardware_board_base_fdc_reset(fdc);
    if (failed) lib_c_fprintf(lib_c_stderr, "FDC MT DMA2 two-sided payload failed\n");
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_fdc_no_implied_seek(ibmpc_hardware_board_base_fdc *fdc,
    x86_core_base_machine_context *port, ibmpc_hardware_test_board_base_fdc_fixture_media *media)
{
    const lib_u8 commands[] = {0x46u, 0x45u, 0x4cu, 0x49u, 0x51u, 0x59u, 0x5du, 0x42u};
    const lib_u32 reads = media->read_count;
    const lib_u32 writes = media->write_count;
    lib_u8 result[7];
    lib_i32 failed = 0;

    fdc->drive_cylinder[0] = 0u;
    media->cylinder_count = 2u;
    for (lib_size index = 0u; index < sizeof(commands); ++index) {
        ibmpc_hardware_board_base_fdc_reset(fdc);
        ibmpc_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x1cu);
        failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port,
            (const lib_u8[]){commands[index], 0u, 1u, 0u, 1u, 2u, 1u, 0x1bu, 1u}, 9u);
        failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 7u) ||
            result[0] != 0x40u || result[1] != 0x04u ||
            result[2] != (commands[index] == 0x42u ? 0u : 0x10u) ||
            result[3] != (commands[index] == 0x42u ? 1u : 0u) ||
            fdc->drive_cylinder[0] != 0u || ibmpc_hardware_test_board_base_observe(fdc).pcn[0] != 0u;
    }
    failed |= media->read_count != reads || media->write_count != writes;
    /* READ ID must ignore the previous command's requested cylinder. */
    failed |= ibmpc_hardware_test_board_base_observe(fdc).cylinder != 1u;
    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x4au, 0u}, 2u);
    failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 7u) ||
        result[0] != 0u || result[3] != 0u;
    media->cylinder_count = 1u;
    ibmpc_hardware_board_base_fdc_reset(fdc);
    if (failed) lib_c_fprintf(lib_c_stderr, "%s", "FDC data command implied a seek or READ ID used stale C\n");
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_fdc_seek_pins(ibmpc_hardware_board_base_fdc *fdc, x86_core_base_machine_context *port)
{
    const ibmpc_hardware_board_base_fdc_drive_bindings saved_drives = fdc->connect.drives;
    const ibmpc_hardware_board_base_fdc_config saved_config = fdc->connect.config;
    lib_u8 result[2];
    lib_i32 failed = 0;

    fdc->connect.drives.installed_mask = 1u;
    fdc->connect.drives.cylinder_count[0] = 40u;
    fdc->connect.drives.track_zero_active_low_mask = 0u;
    fdc->connect.config.ready_mask = 0x0fu;
    fdc->connect.config.clock_ticks_per_second = 8000000u;
    ibmpc_hardware_test_board_base_fdc_port_write(port, 0x03f7u, IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_500);
    fdc->drive_cylinder[0] = 0u;
    ibmpc_hardware_board_base_fdc_reset(fdc);
    ibmpc_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x1cu);
    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x03u, 0xdfu, 0x02u}, 3u);
    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x0fu, 0u, 100u}, 3u);
    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x08u}, 1u);
    failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 2u) ||
        result[0] != 0x20u || result[1] != 100u || fdc->drive_cylinder[0] != 39u;

    /* Reset changes PCN, not the drive's physical position or Track0. */
    ibmpc_hardware_board_base_fdc_reset(fdc);
    failed |= ibmpc_hardware_test_board_base_observe(fdc).pcn[0] != 0u || fdc->drive_cylinder[0] != 39u;
    ibmpc_hardware_test_board_base_fdc_port_write(port, 0x03f2u, 0x1cu);
    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x04u, 0u}, 2u);
    failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 1u) || (result[0] & 0x10u);
    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x07u, 0u}, 2u);
    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x08u}, 1u);
    failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 2u) ||
        result[0] != 0x20u || result[1] != 0u ||
        fdc->drive_cylinder[0] != 0u;

    /* No Track0 within 77 pulses is EC; a second command can finish. */
    fdc->connect.drives.cylinder_count[0] = 80u;
    fdc->drive_cylinder[0] = 79u;
    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x07u, 0u}, 2u);
    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x08u}, 1u);
    failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 2u) ||
        result[0] != 0x70u || result[1] != 0u ||
        fdc->drive_cylinder[0] != 2u;
    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x07u, 0u}, 2u);
    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x08u}, 1u);
    failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 2u) ||
        result[0] != 0x20u || fdc->drive_cylinder[0] != 0u;

    /* READY loss aborts at the current PCN, not at the requested target. */
    ibmpc_hardware_test_board_base_fdc_submit(fdc, port, (const lib_u8[]){0x0fu, 0u, 5u}, 3u);
    failed |= !ibmpc_hardware_test_board_base_fdc_advance_due(fdc);
    failed |= !ibmpc_hardware_test_board_base_fdc_advance_due(fdc);
    fdc->connect.config.ready_mask = 0x0eu;
    ibmpc_hardware_test_board_base_fdc_advance(fdc);
    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x08u}, 1u);
    failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 2u) ||
        result[0] != 0x68u || result[1] != 2u || fdc->drive_cylinder[0] != 2u;
    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x0fu, 4u, 9u}, 3u);
    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x08u}, 1u);
    failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 2u) ||
        result[0] != 0x6cu || result[1] != 2u || fdc->drive_cylinder[0] != 2u;

    /* DOR routes STEP to mechanism zero even when the chip counts unit one. */
    fdc->connect.config.ready_mask = 0x0fu;
    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x0fu, 5u, 1u}, 3u);
    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x08u}, 1u);
    failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 2u) ||
        result[0] != 0x25u || result[1] != 1u || fdc->drive_cylinder[0] != 3u;
    fdc->connect.drives = saved_drives;
    fdc->connect.config = saved_config;
    ibmpc_hardware_board_base_fdc_reset(fdc);
    if (failed) lib_c_fprintf(lib_c_stderr, "%s", "FDC PCN/Track0/READY qualification failed\n");
    return failed;
}


static lib_bool ibmpc_hardware_test_board_base_fdc_competing_deadline(void *context,
    lib_u64 now, lib_u64 *out_tick)
{
    (void)context;
    *out_tick = now + 1u;
    return LIB_TRUE;
}

static lib_bool ibmpc_hardware_test_board_base_fdc_deadline(ibmpc_hardware_board_base_state *board,
    lib_u64 gate)
{
    const lib_bool timed = board->timing_declarations_copied;
    const lib_bool explicit_dma = board->dma_clock_explicit;
    const ibmpc_hardware_board_base_profile_binding profile = board->profile_binding;
    board->timing_declarations_copied = LIB_TRUE;
    board->dma_clock_explicit = LIB_TRUE;
    lib_bool failed = !ibmpc_hardware_board_base_isolated_floppy_dma(board, gate - 1u, gate) ||
        ibmpc_hardware_board_base_isolated_floppy_dma(board, gate, gate);
    board->profile_binding.next_deadline = ibmpc_hardware_test_board_base_fdc_competing_deadline;
    failed |= ibmpc_hardware_board_base_isolated_floppy_dma(board, gate - 1u, gate);
    board->profile_binding = profile;
    board->dma_clock_explicit = explicit_dma;
    board->timing_declarations_copied = timed;
    return failed;
}

lib_i32 main(void)
{
    static const lib_u8 specify_non_dma[] = {0x03u, 0xdfu, 0x03u};
    static const lib_u8 read_sector[] = {
        0x46u, 0x00u, 0x00u, 0x00u, 0x01u, 0x02u, 0x01u, 0x1bu, 0xffu
    };
    static const lib_u8 read_sector_dma_terminal[] = {
        0xe6u, 0x00u, 0x00u, 0x00u, 0x01u, 0x02u, 0x0fu, 0x2au, 0xffu
    };
    static const lib_u8 write_sector[] = {
        0x45u, 0x00u, 0x00u, 0x00u, 0x01u, 0x02u, 0x01u, 0x1bu, 0xffu
    };
    static const lib_u8 read_deleted_sector[] = {
        0x4cu, 0x00u, 0x00u, 0x00u, 0x01u, 0x02u, 0x01u, 0x1bu, 0xffu
    };
    static const lib_u8 write_deleted_sector[] = {
        0x49u, 0x00u, 0x00u, 0x00u, 0x01u, 0x02u, 0x01u, 0x1bu, 0xffu
    };
    static const lib_u8 scan_equal[] = {
        0x11u, 0x00u, 0x00u, 0x00u, 0x01u, 0x02u, 0x01u, 0x1bu, 0xffu
    };
    static const lib_u8 scan_low_or_equal[] = {
        0x19u, 0x00u, 0x00u, 0x00u, 0x01u, 0x02u, 0x01u, 0x1bu, 0xffu
    };
    static const lib_u8 scan_high_or_equal[] = {
        0x1du, 0x00u, 0x00u, 0x00u, 0x01u, 0x02u, 0x01u, 0x1bu, 0xffu
    };
    static const lib_u8 scan_equal_skip[] = {
        0x31u, 0x00u, 0x00u, 0x00u, 0x01u, 0x02u, 0x01u, 0x1bu, 0xffu
    };
    static const lib_u8 format_track[] = {
        0x4du, 0x00u, 0x02u, 0x01u, 0x1bu, 0xa5u
    };
    static const lib_u8 format_id[] = {0x00u, 0x00u, 0x01u, 0x02u};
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
        .clock_ticks_per_second = 8000000u,
        .diagnostic_port = 0x03f1u, .diagnostic_read_value = 0x50u,
        .initial_ccr_configured = LIB_TRUE, .initial_ccr = IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_500
    };
    const ibmpc_hardware_board_base_fdc_drive_bindings drives = {
        {1u, IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID, IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID,
            IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID}, 0x01u, 0x01u, {0u, 0u, 0u, 0u}, 0u, {0}
    };
    const ibmpc_hardware_board_base_dma_wiring dma_wiring = { .fdc_channel = 2u,
        .controller_count = IBMPC_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT,
        .cascade_channel = IBMPC_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL };
    ibmpc_hardware_test_board_base_fdc_fixture_media fixture = {
        .generation = 1u, .present = LIB_TRUE, .sector_count = 1u, .cylinder_count = 1u, .head_count = 1u,
        .forced_read_result = IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK,
        .forced_write_result = IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK,
        .forced_format_result = IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK
    };
    ibmpc_hardware_board_base_media_registry *media = LIB_NULL;
    ibmpc_hardware_board_base_dma_request_binding dma_request = {0};
    ibmpc_hardware_board_base_fdc_topology topology = {0};
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    ibmpc_hardware_board_base_fdc *fdc;
    x86_core_base_machine_context *port;
    lib_u8 result[7];
    lib_u8 scan_dma[512];
    lib_u64 ndma_gate_tick;
    lib_u32 fallback_read_count;
    lib_i32 failed = 0;

    fixture.bytes[0] = 0x4au;
    if (ibmpc_hardware_board_base_media_registry_create(&media) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK) failed |= 0x01;
    if (!failed) {
        fdc = board->fdc;
        port = machine;
        if (fdc == LIB_NULL || port == LIB_NULL ||
            ibmpc_hardware_board_base_media_registry_bind(media, 1u, &fixture,
                &ibmpc_hardware_test_board_base_fdc_fixture_provider) != LIB_STATUS_OK ||
            ibmpc_hardware_board_base_media_registry_freeze(media) != LIB_STATUS_OK ||
            ibmpc_hardware_board_base_media_registry_bind(media, 2u, &fixture,
                &ibmpc_hardware_test_board_base_fdc_fixture_provider) != LIB_STATUS_INVALID_STATE ||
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
                failed |= fdc->data.ccr != IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_500;
                failed |= ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.diagnostic_port) != 0x50u;
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.dor_port, 0x1cu);
                failed |= ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source) ||
                    !ibmpc_hardware_test_board_base_observe(fdc).reset_pending || ibmpc_hardware_test_board_base_observe(fdc).reset_due_tick != 8192u;
                ibmpc_hardware_board_base_fdc_advance_at(fdc, 8191u);
                failed |= ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source);
                ibmpc_hardware_board_base_fdc_advance_at(fdc, 8192u);
                failed |= !ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source);
                for (lib_u8 reset_drive = 0u;
                    reset_drive < IBMPC_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT; ++reset_drive) {
                    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port,
                        (const lib_u8[]){0x08u}, 1u);
                    failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 2u) ||
                        result[0] != (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_READY_CHANGE | reset_drive) ||
                        result[1] != 0u || ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source);
                }
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x08u}, 1u);
                failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 1u) ||
                    result[0] != 0x80u || ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source);
                /* A new Recalibrate supersedes an undrained reset notice;
                   Sense Interrupt must report the completed operation. */
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.dor_port, 0u);
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.dor_port, 0x1cu);
                ibmpc_hardware_board_base_fdc_advance_at(fdc, ibmpc_hardware_test_board_base_observe(fdc).reset_due_tick);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port,
                    (const lib_u8[]){0x07u, 0u}, 2u);
                ibmpc_hardware_test_board_base_fdc_advance(fdc);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port,
                    (const lib_u8[]){0x08u}, 1u);
                failed |= ibmpc_hardware_test_board_base_observe(fdc).reset_sense_mask != 0u ||
                    !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 2u) ||
                    result[0] != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_SEEK_END || result[1] != 0u;
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, specify_non_dma,
                    sizeof(specify_non_dma));
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.control_port, IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_250);

                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x10u}, 1u);
                failed |= ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source) ||
                    !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 1u) ||
                    result[0] != 0x80u || (ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f4u) & IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB) != 0u;

                /* Chip-local tests own SPECIFY retention; this checks DOR
                   wiring and all four post-reset SIS results through ports. */
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.dor_port, 0x18u);
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.dor_port, 0x1cu);
                ibmpc_hardware_board_base_fdc_advance_at(fdc, ibmpc_hardware_test_board_base_observe(fdc).reset_due_tick);
                for (lib_u8 reset_drive = 0u;
                    reset_drive < IBMPC_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT; ++reset_drive) {
                    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port,
                        (const lib_u8[]){0x08u}, 1u);
                    failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 2u) ||
                        result[0] != (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_READY_CHANGE | reset_drive) ||
                        result[1] != 0u || ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source);
                }
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, specify_non_dma,
                    sizeof(specify_non_dma));


                /* An installed empty drive can seek: media availability
                   controls sector transfer, not the mechanical completion. */
                fdc->connect.drives.installed_mask |= 0x02u;
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.dor_port, 0x2du);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x07u, 1u}, 2u);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x08u}, 1u);
                failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 2u);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port,
                    (const lib_u8[]){0x0fu, 0x01u, 0x01u}, 3u);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x08u}, 1u);
                if (!ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 2u) ||
                    result[0] != (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_NORMAL |
                    IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_SEEK_END | 1u) || result[1] != 1u) failed |= 0x100;
                /* ST3 observes the selected drive's Track-0 input, not the
                   controller's most recently completed seek. */
                fdc->drive_cylinder[0u] = 0u;
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.dor_port, 0x2du);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port,
                    (const lib_u8[]){0x04u, 0x01u}, 2u);
                if (!ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 1u) ||
                    result[0] != 0x21u) failed |= 0x200;
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.dor_port, 0x1cu);

                for (lib_u32 index = 0u; index < sizeof(read_sector); ++index) {
                    ibmpc_hardware_test_board_base_fdc_wait_payload(fdc);
                    ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.data_port, read_sector[index]);
                }
                failed |= ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.status_port) != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB ||
                    ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source);
                ibmpc_hardware_test_board_base_fdc_advance(fdc);
                failed |= !ibmpc_hardware_test_board_base_fdc_finish_command_wait(fdc);
                failed |= (ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f4u) & IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_PROCESS_READ) != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_PROCESS_READ;
                failed |= ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.data_port) != 0x4au;
                for (lib_u32 index = 1u; index < 512u; ++index) {
                    ibmpc_hardware_test_board_base_fdc_wait_payload(fdc);
                    (void)ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.data_port);
                }
                failed |= ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.status_port) != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB ||
                    ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source);
                ibmpc_hardware_test_board_base_fdc_advance(fdc);
                failed |= ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f4u) != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_RESULT ||
                    !ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source) ||
                    !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
                    result[0] != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_NORMAL ||
                    ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source);
                fixture.read_count = 0u;

                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, read_sector, sizeof(read_sector));
                failed |= ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.data_port) != 0x4au;
                for (lib_u32 index = 1u; index < 512u; ++index) {
                    ibmpc_hardware_test_board_base_fdc_wait_payload(fdc);
                    (void)ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.data_port);
                }
                ibmpc_hardware_test_board_base_fdc_advance(fdc);
                failed |= !ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source) ||
                    !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
                    result[0] != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_NORMAL || fixture.read_count != 512u ||
                    ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source);

                fixture.marks[0] = IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA;
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, read_sector, sizeof(read_sector));
                for (lib_u32 index = 0u; index < 512u; ++index) {
                    ibmpc_hardware_test_board_base_fdc_wait_payload(fdc);
                    (void)ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.data_port);
                }
                failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
                    (result[2] & IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_CONTROL_MARK) == 0u;
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, read_deleted_sector,
                    sizeof(read_deleted_sector));
                for (lib_u32 index = 0u; index < 512u; ++index) {
                    ibmpc_hardware_test_board_base_fdc_wait_payload(fdc);
                    (void)ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.data_port);
                }
                failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
                    (result[2] & IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_CONTROL_MARK) != 0u;

                fixture.marks[0] = IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DATA;
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, write_deleted_sector,
                    sizeof(write_deleted_sector));
                for (lib_u32 index = 0u; index < 512u; ++index) {
                    ibmpc_hardware_test_board_base_fdc_wait_payload(fdc);
                    ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.data_port,
                        index == 0u ? 0x6bu : 0u);
                }
                failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
                    result[0] != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_NORMAL ||
                    fixture.marks[0] != IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA ||
                    fixture.bytes[0] != 0x6bu;

                fixture.write_count = 0u;
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, write_sector, sizeof(write_sector));
                for (lib_u32 index = 0u; index < 512u; ++index) {
                    ibmpc_hardware_test_board_base_fdc_wait_payload(fdc);
                    ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.data_port,
                        index == 0u ? 0x5au : 0u);
                }
                failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
                    result[0] != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_NORMAL || fixture.write_count != 512u ||
                    fixture.bytes[0] != 0x5au;

                /* Scan commands receive comparison bytes through the same
                   host-to-controller path as a write, but never mutate media.
                   Intel 6-233 defines FFh as the largest comparison value. */
                fixture.marks[0] = IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DATA;
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, scan_equal, sizeof(scan_equal));
                for (lib_u32 index = 0u; index < 512u; ++index) {
                    ibmpc_hardware_test_board_base_fdc_wait_payload(fdc);
                    ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.data_port,
                        index == 0u ? 0x5au : 0u);
                }
                failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
                    (result[2] & (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_SCAN_MATCH | IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_SCAN_MISMATCH)) !=
                        IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_SCAN_MATCH || fixture.bytes[0] != 0x5au;
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, scan_low_or_equal,
                    sizeof(scan_low_or_equal));
                for (lib_u32 index = 0u; index < 512u; ++index) {
                    ibmpc_hardware_test_board_base_fdc_wait_payload(fdc);
                    ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.data_port,
                        index == 0u ? 0x60u : 0xffu);
                }
                failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
                    (result[2] & (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_SCAN_MATCH | IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_SCAN_MISMATCH)) !=
                        0u;
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, scan_high_or_equal,
                    sizeof(scan_high_or_equal));
                for (lib_u32 index = 0u; index < 512u; ++index) {
                    ibmpc_hardware_test_board_base_fdc_wait_payload(fdc);
                    ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.data_port,
                        index == 0u ? 0x50u : 0u);
                }
                failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
                    (result[2] & (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_SCAN_MATCH | IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_SCAN_MISMATCH)) !=
                        0u;
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, scan_equal, sizeof(scan_equal));
                for (lib_u32 index = 0u; index < 512u; ++index) {
                    ibmpc_hardware_test_board_base_fdc_wait_payload(fdc);
                    ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.data_port,
                        index == 0u ? 0x50u : 0u);
                }
                failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
                    (result[2] & (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_SCAN_MATCH | IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_SCAN_MISMATCH)) !=
                        IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_SCAN_MISMATCH;
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, scan_equal, sizeof(scan_equal));
                for (lib_u32 index = 0u; index < 512u; ++index) {
                    ibmpc_hardware_test_board_base_fdc_wait_payload(fdc);
                    ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.data_port, 0xffu);
                }
                failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
                    (result[2] & (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_SCAN_MATCH | IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_SCAN_MISMATCH)) !=
                        IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_SCAN_MISMATCH;
                fixture.marks[0] = IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA;
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, scan_equal, sizeof(scan_equal));
                for (lib_u32 index = 0u; index < 512u; ++index) {
                    ibmpc_hardware_test_board_base_fdc_wait_payload(fdc);
                    ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.data_port,
                        index == 0u ? 0x5au : 0u);
                }
                failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
                    (result[2] & (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_SCAN_MATCH | IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_CONTROL_MARK)) !=
                        (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_SCAN_MATCH | IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_CONTROL_MARK);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, scan_equal_skip,
                    sizeof(scan_equal_skip));
                failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
                    (result[2] & (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_SCAN_MATCH | IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_SCAN_MISMATCH |
                    IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_CONTROL_MARK)) != (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_SCAN_MISMATCH | IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_CONTROL_MARK);
                fixture.marks[0] = IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DATA;

                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, format_track, sizeof(format_track));
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, format_id, sizeof(format_id));
                failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
                    result[0] != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_NORMAL || fixture.format_count != 1u ||
                    fixture.generation != 2u || fixture.bytes[511] != 0xa5u;

                /* A real STEP acknowledges media change; SEEK to the existing
                   PCN produces no pulse and cannot clear the drive's latch. */
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port,
                    (const lib_u8[]){0x0fu, 0x00u, 0x01u}, 3u);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x08u}, 1u);
                failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 2u);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port,
                    (const lib_u8[]){0x0fu, 0x00u, 0x00u}, 3u);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, (const lib_u8[]){0x08u}, 1u);
                failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 2u);
                ibmpc_hardware_board_base_fdc_refresh(fdc);
                failed |= (ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.direction_port) & IBMPC_HARDWARE_BOARD_BASE_VFDC_DIR_DC) != 0u;
                ++fixture.generation;
                ibmpc_hardware_board_base_fdc_refresh(fdc);
                failed |= (ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.direction_port) & IBMPC_HARDWARE_BOARD_BASE_VFDC_DIR_DC) == 0u;

                /* MFM data service exposes one byte, withdraws DRQ, and cannot
                   expose the next byte before the 16-us (128-tick) gate. */
                fixture.read_count = 0u;
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.control_port, 0u);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port,
                    (const lib_u8[]){0x03u, 0xdfu, 0x02u}, 3u);
                ibmpc_hardware_test_board_base_fdc_write_dma2(port, 0x0600u, 1u);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, read_sector, sizeof(read_sector));
                const lib_u64 byte_origin = ibmpc_hardware_test_board_base_observe(fdc).elapsed_ticks;
                ibmpc_hardware_board_base_fdc_advance_at(fdc, byte_origin + 100u);
                failed |= !ibmpc_hardware_board_base_dma_channel_exclusive(board->shared_dma, 2u) ||
                    ibmpc_hardware_board_base_dma_channel_exclusive(board->shared_dma, 1u);
                failed |= !ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma);
                ibmpc_hardware_test_board_base_dma_transfers(board->shared_dma,
                    machine, machine, 1u, 2u);
                failed |= fixture.read_count != 1u ||
                    ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma);
                failed |= !ibmpc_hardware_chips_fdc8272_dma_byte_active(fdc->chip, byte_origin + 128u) ||
                    ibmpc_hardware_chips_fdc8272_dma_byte_active(fdc->chip, byte_origin + 129u);
                failed |= ibmpc_hardware_test_board_base_fdc_deadline(board, byte_origin + 128u);
                ibmpc_hardware_board_base_fdc_advance_at(fdc, byte_origin + 127u);
                failed |= ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma);
                ibmpc_hardware_board_base_fdc_advance_at(fdc, byte_origin + 128u);
                failed |= !ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma);
                ibmpc_hardware_test_board_base_dma_transfers(board->shared_dma,
                    machine, machine, 1u, 2u);
                failed |= fixture.read_count != 2u || ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f4u) != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB || ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source) ||
                    ibmpc_hardware_test_board_base_observe(fdc).dma_byte_gate_pending || ibmpc_hardware_test_board_base_observe(fdc).next_dma_byte_tick != 0u;
                ibmpc_hardware_board_base_fdc_advance_at(fdc, byte_origin + 229u);
                failed |= ibmpc_hardware_chips_fdc8272_dma_byte_active(fdc->chip, byte_origin + 229u);
                failed |= !ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source);
                result[0] = (lib_u8)ibmpc_hardware_test_board_base_fdc_port_read(port,
                    fdc_config.data_port);
                failed |= ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source) || ibmpc_hardware_test_board_base_observe(fdc).interrupt_pending ||
                    result[0] != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_NORMAL;
                for (lib_u8 result_index = 1u; result_index < sizeof(result);
                    ++result_index) {
                    result[result_index] = (lib_u8)ibmpc_hardware_test_board_base_fdc_port_read(port,
                        fdc_config.data_port);
                }
                failed |= (ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.status_port) &
                    (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB | IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_DIO)) != 0u;
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.dor_port, 0u);
                failed |= ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma) || ibmpc_hardware_test_board_base_observe(fdc).dma_byte_gate_pending;

                /* Scan consumes guest comparison bytes through DMA2's
                   memory-to-device direction, then reports through the same
                   seven-byte IRQ result phase. */
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.dor_port, 0x1cu);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port,
                    (const lib_u8[]){0x03u, 0xdfu, 0x02u}, 3u);
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.control_port, 0u);
                lib_memory_set(scan_dma, 0xa5u, sizeof(scan_dma));
                failed |= x86_core_base_machine_memory_write(machine,
                    0x0600u, scan_dma, sizeof(scan_dma)) != LIB_STATUS_OK;
                ibmpc_hardware_test_board_base_fdc_write_dma2(port, 0x0600u, 511u);
                ibmpc_hardware_test_board_base_fdc_port_write(port, 0x000bu, 0x4au);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, scan_equal, sizeof(scan_equal));
                for (lib_u32 index = 0u; index < sizeof(scan_dma); ++index) {
                    ibmpc_hardware_test_board_base_dma_transfers(board->shared_dma,
                        machine, machine, 1u, 2u);
                    if (index + 1u < sizeof(scan_dma)) {
                        ibmpc_hardware_board_base_fdc_advance_at(fdc,
                        ibmpc_hardware_test_board_base_observe(fdc).elapsed_ticks + 8u * 32u);
                    }
                }
                failed |= ibmpc_hardware_test_board_base_observe(fdc).dma_byte_gate_pending;
                ibmpc_hardware_test_board_base_fdc_advance(fdc);
                failed |= !ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source) ||
                    !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
                    (result[2] & (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_SCAN_MATCH | IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_SCAN_MISMATCH)) !=
                        IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST2_SCAN_MATCH;

                /* Intel 8272A transfers until DMA asserts TC.  EOT is the
                   controller's sector-search limit, not an upfront medium
                   geometry rejection: a one-sector DMA request remains
                   successful even when firmware's provisional EOT exceeds
                   the inserted medium's last sector. */
                fixture.read_count = 0u;
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.dor_port, 0x1cu);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port,
                    (const lib_u8[]){0x03u, 0xdfu, 0x02u}, 3u);
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.control_port,
                    IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_300);
                ibmpc_hardware_test_board_base_fdc_write_dma2(port, 0x0600u, 511u);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, read_sector_dma_terminal,
                    sizeof(read_sector_dma_terminal));
                for (lib_u32 index = 0u; index < 512u; ++index) {
                    ibmpc_hardware_test_board_base_dma_transfers(board->shared_dma,
                        machine, machine, 1u, 2u);
                    if (index + 1u < 512u) ibmpc_hardware_board_base_fdc_advance_at(fdc,
                        ibmpc_hardware_test_board_base_observe(fdc).elapsed_ticks + 214u);
                }
                ibmpc_hardware_test_board_base_fdc_advance(fdc);
                failed |= fixture.read_count != 512u ||
                    !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
                    result[0] != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_NORMAL;
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.dor_port, 0u);
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.dor_port, 0x1cu);
                ibmpc_hardware_board_base_fdc_advance_at(fdc, ibmpc_hardware_test_board_base_observe(fdc).reset_due_tick);
                for (lib_u8 reset_drive = 0u;
                    reset_drive < IBMPC_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT; ++reset_drive) {
                    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port,
                        (const lib_u8[]){0x08u}, 1u);
                    failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 2u) ||
                        result[0] != (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_READY_CHANGE | reset_drive) ||
                        result[1] != 0u || ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source);
                }
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, specify_non_dma,
                    sizeof(specify_non_dma));
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.control_port, IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_250);

                fixture.forced_read_result = IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, read_sector, sizeof(read_sector));
                (void)ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.data_port);
                failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
                    (result[1] & 0x04u) == 0u;
                fixture.forced_read_result = IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
                fixture.read_only = LIB_TRUE;
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, write_sector, sizeof(write_sector));
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.data_port, 0x33u);
                failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
                    (result[1] & 0x02u) == 0u;
                fixture.read_only = LIB_FALSE;
                fixture.present = LIB_FALSE;
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, read_sector, sizeof(read_sector));
                failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
                    (result[1] & 0x04u) == 0u;

                /* The same MFM byte-service interval applies when the host
                   services 3F5h directly rather than through DMA2. */
                fixture.present = LIB_TRUE;
                fixture.read_count = 0u;
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.control_port, 0u);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, specify_non_dma,
                    sizeof(specify_non_dma));
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, read_sector, sizeof(read_sector));
                const lib_u64 ndma_byte_origin = ibmpc_hardware_test_board_base_observe(fdc).elapsed_ticks;
                ibmpc_hardware_board_base_fdc_advance_at(fdc, ibmpc_hardware_test_board_base_observe(fdc).elapsed_ticks + 1u);
                failed |= ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.data_port) != 0xa5u ||
                    fixture.read_count != 1u || (ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f4u) & IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_RQM) != 0u;
                failed |= ibmpc_hardware_board_base_fdc_next_due_tick(fdc, &ndma_gate_tick) != LIB_STATUS_OK;
                failed |= ndma_gate_tick != ndma_byte_origin +
                    8u * 16u;
                ibmpc_hardware_board_base_fdc_advance_at(fdc, ndma_gate_tick - 1u);
                failed |= (ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.status_port) & IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_RQM) != 0u ||
                    fixture.read_count != 1u;
                ibmpc_hardware_board_base_fdc_advance_at(fdc, ndma_gate_tick);
                failed |= (ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.status_port) &
                    IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_PROCESS_READ) != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_PROCESS_READ;
                (void)ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.data_port);
                failed |= fixture.read_count != 2u;
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.dor_port, 0u);
                failed |= ibmpc_hardware_board_base_fdc_next_due_tick(fdc, &ndma_gate_tick) != LIB_STATUS_INVALID_STATE;

                /* Scan is host-to-controller execution too.  This FM command
                   uses the 32-us byte gate, and DOR reset cancels it. */
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.dor_port, 0x1cu);
                ibmpc_hardware_board_base_fdc_advance_at(fdc, ibmpc_hardware_test_board_base_observe(fdc).reset_due_tick);
                for (lib_u8 reset_drive = 0u;
                    reset_drive < IBMPC_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT; ++reset_drive) {
                    failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port,
                        (const lib_u8[]){0x08u}, 1u);
                    failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, 2u) ||
                        result[0] != (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_READY_CHANGE | reset_drive) ||
                        result[1] != 0u || ibmpc_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source);
                }
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, specify_non_dma,
                    sizeof(specify_non_dma));
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.control_port, 0u);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, scan_equal, sizeof(scan_equal));
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.data_port, 0x5au);
                failed |= ibmpc_hardware_board_base_fdc_next_due_tick(fdc, &ndma_gate_tick) != LIB_STATUS_OK;
                failed |= (ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f4u) & IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_RQM) != 0u ||
                    ndma_gate_tick != ibmpc_hardware_test_board_base_observe(fdc).elapsed_ticks +
                    8u * 32u;
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.dor_port, 0u);
                failed |= (ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f4u) & IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB) != 0u ||
                    ibmpc_hardware_board_base_fdc_next_due_tick(fdc, &ndma_gate_tick) != LIB_STATUS_INVALID_STATE;

                /* An unqualified service-time conversion is still a complete
                   logical DRQ/DACK handshake: single-mode DMA may consume
                   successive bytes without a fabricated delay. */
                fdc->connect.config.clock_ticks_per_second = 0u;
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.control_port, IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_500);
                ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.dor_port, 0x1cu);
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port,
                    (const lib_u8[]){0x03u, 0xdfu, 0x02u}, 3u);
                ibmpc_hardware_test_board_base_fdc_write_dma2(port, 0x0600u, 1u);
                fallback_read_count = fixture.read_count;
                failed |= !ibmpc_hardware_test_board_base_fdc_command(fdc, port, read_sector, sizeof(read_sector));
                ibmpc_hardware_test_board_base_dma_transfers(board->shared_dma,
                    machine, machine, 1u, 2u);
                failed |= fixture.read_count != fallback_read_count + 1u ||
                    !ibmpc_hardware_test_board_base_observe(fdc).dma_byte_gate_pending ||
                    ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma);
                ibmpc_hardware_board_base_fdc_advance_at(fdc, ibmpc_hardware_test_board_base_observe(fdc).next_dma_byte_tick);
                failed |= !ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma);
                ibmpc_hardware_test_board_base_dma_transfers(board->shared_dma,
                    machine, machine, 1u, 2u);
                failed |= fixture.read_count != fallback_read_count + 2u || ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f4u) != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB;
                ibmpc_hardware_test_board_base_fdc_advance(fdc);
                failed |= !ibmpc_hardware_test_board_base_fdc_read_result(fdc, port, result, sizeof(result)) ||
                    result[0] != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_ST0_NORMAL || result[1] != 0u ||
                    result[2] != 0u;
            }
        }
    }
    if (!failed) failed |= ibmpc_hardware_test_board_base_fdc_readiness_matrix(machine, board, &fixture);
    if (!failed) failed |= ibmpc_hardware_test_board_base_fdc_result_identity(fdc, port, &fixture);
    if (!failed) failed |= ibmpc_hardware_test_board_base_fdc_write_terminal(machine, board, &fixture);
    if (!failed) failed |= ibmpc_hardware_test_board_base_fdc_terminal_id(machine, board, &fixture);
    if (!failed) failed |= ibmpc_hardware_test_board_base_fdc_no_implied_seek(fdc, port, &fixture);
    if (!failed) failed |= ibmpc_hardware_test_board_base_fdc_seek_pins(fdc, port);
    if (!failed) failed |= ibmpc_hardware_test_board_base_fdc_multi_track_dma(machine, board, &fixture);
    if (!failed) failed |= ibmpc_hardware_test_board_base_fdc_service_limits(fdc, port, board, &fixture);
    x86_core_base_machine_destroy(machine);
    ibmpc_hardware_board_base_media_registry_destroy(media);
    if (failed) {
        lib_c_fprintf(lib_c_stderr, "8272A-SCAN:FAIL %x\n", failed);
        return 1;
    }
    lib_c_printf("%s\n", "CORE-FDC-MEDIA:OK");
    lib_c_printf("%s\n", "FDC-SERVICE:OK");
    lib_c_printf("%s\n", "FDC-DMA-CADENCE:OK");
    lib_c_printf("%s\n", "FDC-NDMA-CADENCE:OK");
    lib_c_printf("%s\n", "8272A-DELETED-DATA:OK");
    lib_c_printf("%s\n", "8272A-SCAN:OK");
    lib_c_printf("%s\n", "FDC-reset:OK");
    lib_c_printf("%s\n", "FDC-8272-command:OK");
    lib_c_printf("%s\n", "FDC-readiness-matrix:OK");
    lib_c_printf("%s\n", "FDC-ST0-identity:OK");
    lib_c_printf("%s\n", "FDC-PCN-Track0-READY:OK");
    return 0;
}
