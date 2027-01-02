#include "ibmpc-hardware/chips/hdc/hdc_words_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"
#include "ibmpc-hardware/chips/hdc/hdc_interface.h"

/* Original ATA command assertions, with chip-local records and registers. */
typedef struct ibmpc_hardware_test_chips_hdc_fixture_media {
    lib_u8 sector[2][512];
    lib_u8 ecc[2][4];
    lib_bool ecc_present[2];
    lib_u64 base;
    lib_u32 query_count, batches, cylinders;
    lib_u32 read_count;
    lib_u32 write_count;
    lib_bool present;
    lib_bool read_only, non_rotating;
    ibmpc_hardware_chips_hdc_record_result forced_read_result;
    ibmpc_hardware_chips_hdc_record_result forced_write_result;
} ibmpc_hardware_test_chips_hdc_fixture_media;

static ibmpc_hardware_chips_hdc_record_result ibmpc_hardware_test_chips_hdc_fixture_query(void *context, lib_u8 unit,
    ibmpc_hardware_chips_hdc_medium *out_info)
{
    ibmpc_hardware_test_chips_hdc_fixture_media *media = context;

    if (media == LIB_NULL || out_info == LIB_NULL) {
        return IBMPC_HARDWARE_CHIPS_HDC_RECORD_RANGE;
    }
    if (unit != 0u) return IBMPC_HARDWARE_CHIPS_HDC_RECORD_ABSENT;
    ++media->query_count;
    lib_memory_set(out_info, 0, sizeof(*out_info));
    out_info->present = media->present;
    out_info->geometry_known = LIB_TRUE;
    out_info->read_only = media->read_only;
    out_info->non_rotating = media->non_rotating;
    out_info->geometry.cylinders = media->cylinders ? media->cylinders : 1u;
    out_info->geometry.heads = 1u;
    out_info->geometry.sectors_per_track = 2u;
    out_info->geometry.bytes_per_sector = 512u;
    out_info->geometry.logical_sector_count = media->base + 2u;
    return media->present ? IBMPC_HARDWARE_CHIPS_HDC_RECORD_OK : IBMPC_HARDWARE_CHIPS_HDC_RECORD_ABSENT;
}

static ibmpc_hardware_chips_hdc_record_result ibmpc_hardware_test_chips_hdc_fixture_read_record(void *context, lib_u8 unit,
    lib_u64 sector, ibmpc_hardware_chips_hdc_record *buffer)
{
    ibmpc_hardware_test_chips_hdc_fixture_media *media = context;

    if (media == LIB_NULL || buffer == LIB_NULL || !media->present) {
        return IBMPC_HARDWARE_CHIPS_HDC_RECORD_ABSENT;
    }
    if (media->forced_read_result != IBMPC_HARDWARE_CHIPS_HDC_RECORD_OK) {
        buffer->data[0] = 0xedu;
        buffer->ecc_present = LIB_TRUE;
        return media->forced_read_result;
    }
    sector -= media->base;
    if (unit != 0u || sector >= 2u) {
        return IBMPC_HARDWARE_CHIPS_HDC_RECORD_RANGE;
    }
    ++media->read_count;
    lib_memory_copy(buffer->data, media->sector[sector], sizeof(media->sector[0]));
    lib_memory_copy(buffer->ecc, media->ecc[sector], sizeof(buffer->ecc));
    buffer->ecc_present = media->ecc_present[sector];
    return IBMPC_HARDWARE_CHIPS_HDC_RECORD_OK;
}

static ibmpc_hardware_chips_hdc_record_result ibmpc_hardware_test_chips_hdc_fixture_write_record(void *context, lib_u8 unit,
    lib_u64 sector, const ibmpc_hardware_chips_hdc_record *buffer)
{
    ibmpc_hardware_test_chips_hdc_fixture_media *media = context;

    if (media == LIB_NULL || buffer == LIB_NULL || !media->present) {
        return IBMPC_HARDWARE_CHIPS_HDC_RECORD_ABSENT;
    }
    if (media->read_only) return IBMPC_HARDWARE_CHIPS_HDC_RECORD_PROTECTED;
    if (media->forced_write_result != IBMPC_HARDWARE_CHIPS_HDC_RECORD_OK) {
        return media->forced_write_result;
    }
    sector -= media->base;
    if (unit != 0u || sector >= 2u) {
        return IBMPC_HARDWARE_CHIPS_HDC_RECORD_RANGE;
    }
    ++media->write_count;
    lib_memory_copy(media->sector[sector], buffer->data, sizeof(media->sector[0]));
    lib_memory_copy(media->ecc[sector], buffer->ecc, sizeof(buffer->ecc));
    media->ecc_present[sector] = buffer->ecc_present;
    return IBMPC_HARDWARE_CHIPS_HDC_RECORD_OK;
}


static ibmpc_hardware_chips_hdc_observation ibmpc_hardware_test_chips_hdc_observe(ibmpc_hardware_chips_hdc_device *hdc)
{
    ibmpc_hardware_chips_hdc_observation observation = {0};
    (void)ibmpc_hardware_chips_hdc_capture(hdc, &observation);
    return observation;
}

static void ibmpc_hardware_test_chips_hdc_service(ibmpc_hardware_chips_hdc_device *hdc)
{
    lib_u64 due;
    if (ibmpc_hardware_chips_hdc_next_due_tick(hdc, &due) == LIB_STATUS_OK) ibmpc_hardware_chips_hdc_advance_at(hdc, due);
}

static lib_bool ibmpc_hardware_test_chips_hdc_fixture_write(ibmpc_hardware_chips_hdc_device *hdc, ibmpc_hardware_chips_hdc_register reg,
    lib_u32 value)
{
    return ibmpc_hardware_chips_hdc_write(hdc, reg, value) == LIB_STATUS_OK;
}

static lib_bool ibmpc_hardware_test_chips_hdc_fixture_read(ibmpc_hardware_chips_hdc_device *hdc, ibmpc_hardware_chips_hdc_register reg,
    lib_u32 *out_value)
{
    return ibmpc_hardware_chips_hdc_read(hdc, reg, out_value) == LIB_STATUS_OK;
}

static lib_bool ibmpc_hardware_test_chips_hdc_fixture_command(ibmpc_hardware_chips_hdc_device *hdc, lib_u8 command)
{
    if (!ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, command)) return LIB_FALSE;
    ibmpc_hardware_test_chips_hdc_service(hdc);
    return LIB_TRUE;
}

static lib_bool ibmpc_hardware_test_chips_hdc_fixture_program_chs(ibmpc_hardware_chips_hdc_device *hdc)
{
    return ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, 1u) &&
        ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_NUMBER, 1u) &&
        ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_LOW, 0u) &&
        ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_HIGH, 0u) &&
        ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DRIVE_HEAD, 0u);
}

static lib_bool ibmpc_hardware_test_chips_hdc_read_data(ibmpc_hardware_chips_hdc_device *hdc, lib_u16 *first_word)
{
    lib_u32 word;

    for (lib_u32 index = 0u; index < 256u; ++index) {
        if (!ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DATA, &word)) return LIB_FALSE;
        if (index == 0u && first_word != LIB_NULL) *first_word = (lib_u16)word;
    }
    return LIB_TRUE;
}

static lib_bool ibmpc_hardware_test_chips_hdc_fixture_drain(ibmpc_hardware_chips_hdc_device *hdc, lib_u16 *first_word)
{
    if (!ibmpc_hardware_test_chips_hdc_read_data(hdc, first_word)) return LIB_FALSE;
    ibmpc_hardware_test_chips_hdc_service(hdc);
    return LIB_TRUE;
}

static lib_i32 ibmpc_hardware_test_chips_hdc_polled_read(lib_bool immediate, lib_bool masked)
{
    const ibmpc_hardware_chips_hdc_config config = {.protocol = IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO,
        .immediate_polled_read = immediate, .next_sector_ticks = 3u};
    ibmpc_hardware_test_chips_hdc_fixture_media media = {.present = LIB_TRUE};
    const ibmpc_hardware_chips_hdc_connection link = {.context = &media, .query = ibmpc_hardware_test_chips_hdc_fixture_query,
        .read = ibmpc_hardware_test_chips_hdc_fixture_read_record, .write = ibmpc_hardware_test_chips_hdc_fixture_write_record};
    ibmpc_hardware_chips_hdc_device *hdc = LIB_NULL;
    if (ibmpc_hardware_chips_hdc_create(&config, &link, &hdc) != LIB_STATUS_OK) return 1;
    lib_u64 due;
    lib_u8 data[512] = {0};
    media.sector[0][0] = 0x45u;
    media.sector[0][511] = 0x89u;
    const lib_i32 failed = !ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, masked ? IBMPC_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_NIEN : 0u) ||
        !ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, 2u) ||
        !ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0x20u) ||
        ibmpc_hardware_chips_hdc_read_words(hdc, data, 255u) || data[0] ||
        !ibmpc_hardware_chips_hdc_read_words(hdc, data, 256u) || data[0] != 0x45u || data[511] != 0x89u ||
        ibmpc_hardware_chips_hdc_read_words(hdc, data, 256u) ||
        ibmpc_hardware_chips_hdc_next_due_tick(hdc, &due) != LIB_STATUS_OK ||
        due != ibmpc_hardware_test_chips_hdc_observe(hdc).elapsed_ticks + (immediate && masked ? 0u : 3u);
    ibmpc_hardware_chips_hdc_destroy(hdc);
    return failed;
}

static lib_bool ibmpc_hardware_test_chips_hdc_fixture_fill(ibmpc_hardware_chips_hdc_device *hdc, lib_u16 first_word)
{
    for (lib_u32 index = 0u; index < 256u; ++index) {
        if (!ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DATA,
                index == 0u ? first_word : 0u)) return LIB_FALSE;
    }
    ibmpc_hardware_test_chips_hdc_service(hdc);
    return LIB_TRUE;
}

static lib_i32 ibmpc_hardware_test_chips_hdc_fixture_pio_interrupts(ibmpc_hardware_chips_hdc_protocol protocol, lib_bool write)
{
    const ibmpc_hardware_chips_hdc_config config = {.protocol = protocol,
        .extension = protocol == IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_XEBEC_XT ? &ibmpc_hardware_chips_hdc_xebec :
            protocol == IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_IBM_WD1003_ST506 ? &ibmpc_hardware_chips_hdc_wd1003 : LIB_NULL, .command_ticks = 3u};
    ibmpc_hardware_test_chips_hdc_fixture_media media = {.present = LIB_TRUE};
    const ibmpc_hardware_chips_hdc_connection connection = {.context = &media, .query = ibmpc_hardware_test_chips_hdc_fixture_query,
        .read = ibmpc_hardware_test_chips_hdc_fixture_read_record, .write = ibmpc_hardware_test_chips_hdc_fixture_write_record};
    ibmpc_hardware_chips_hdc_device *hdc = LIB_NULL;
    lib_u32 status = 0u;
    lib_i32 failed = 0;

    if (ibmpc_hardware_chips_hdc_create(&config, &connection, &hdc) != LIB_STATUS_OK) return 1;
    /* IBM AT / ATA PIO notification. */
    if (!ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, 2u) ||
        !ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND,
            write ? 0x31u : 0x21u)) failed = 1;
    for (lib_u32 phase = 0u; phase < 2u; ++phase) {
        const ibmpc_hardware_chips_hdc_observation before = ibmpc_hardware_test_chips_hdc_observe(hdc);
        const ibmpc_hardware_chips_hdc_register registers[] = {
            IBMPC_HARDWARE_CHIPS_HDC_REGISTER_ERROR_FEATURES, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT,
            IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_NUMBER, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_LOW,
            IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_HIGH, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DRIVE_HEAD,
            IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND};
        ibmpc_hardware_chips_hdc_observation after;
        failed |= before.phase != (phase == 0u ? IBMPC_HARDWARE_CHIPS_HDC_PHASE_PENDING_COMMAND :
            write ? IBMPC_HARDWARE_CHIPS_HDC_PHASE_DATA_WRITE : IBMPC_HARDWARE_CHIPS_HDC_PHASE_DATA_READ);
        for (lib_size reg = 0u; reg < sizeof(registers) / sizeof(registers[0]); ++reg)
            failed |= !ibmpc_hardware_test_chips_hdc_fixture_write(hdc, registers[reg], 0x90u);
        after = ibmpc_hardware_test_chips_hdc_observe(hdc);
        failed |= after.phase != before.phase || after.status != before.status ||
            after.sector_count != before.sector_count ||
            after.sector_number != before.sector_number ||
            after.cylinder_low != before.cylinder_low ||
            after.cylinder_high != before.cylinder_high ||
            after.drive_head != before.drive_head || after.data_index != before.data_index;
        if (phase == 0u) ibmpc_hardware_test_chips_hdc_service(hdc);
    }
    if (ibmpc_hardware_chips_hdc_irq_pending(hdc) != !write) failed = 1;
    for (lib_u32 sector = 0u; sector < 2u; ++sector) {
        if (!ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
            (status & 0x08u) == 0u || ibmpc_hardware_chips_hdc_irq_pending(hdc) ||
            !(write ? ibmpc_hardware_test_chips_hdc_fixture_fill(hdc, 0x5a5au) : ibmpc_hardware_test_chips_hdc_fixture_drain(hdc, LIB_NULL)) ||
            ibmpc_hardware_chips_hdc_irq_pending(hdc) != (sector == 0u || write)) failed = 1;
    }
    ibmpc_hardware_chips_hdc_observation snapshot = ibmpc_hardware_test_chips_hdc_observe(hdc);
    if (snapshot.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_IDLE ||
        snapshot.sector_count != 0u ||
        media.read_count != (write ? 0u : 2u) ||
        media.write_count != (write ? 2u : 0u)) failed = 1;

    ibmpc_hardware_chips_hdc_reset(hdc);
    if (!ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0x02u) ||
        !ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc) || !ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0x20u) ||
        ibmpc_hardware_chips_hdc_irq_pending(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0u) ||
        !ibmpc_hardware_chips_hdc_irq_pending(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        ibmpc_hardware_chips_hdc_irq_pending(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0x04u) ||
        ibmpc_hardware_chips_hdc_capture(hdc, &snapshot) != LIB_STATUS_OK ||
        snapshot.status != 0x80u ||
        snapshot.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_IDLE ||
        !ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0u) ||
        ibmpc_hardware_test_chips_hdc_observe(hdc).status != 0x50u || ibmpc_hardware_chips_hdc_irq_pending(hdc)) failed = 1;
    ibmpc_hardware_chips_hdc_destroy(hdc);
    if (failed) lib_c_fprintf(lib_c_stderr, "HDC PIO interrupt protocol=%u write=%u failed\n",
        (lib_u32)protocol, (lib_u32)write);
    return failed;
}

static lib_i32 ibmpc_hardware_test_chips_hdc_fixture_identify_capability(lib_bool lba)
{
    const ibmpc_hardware_chips_hdc_config config = {.protocol = IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO,
        .lba28_supported = lba};
    ibmpc_hardware_test_chips_hdc_fixture_media media = {.present = LIB_TRUE};
    const ibmpc_hardware_chips_hdc_connection connection = {.context = &media, .query = ibmpc_hardware_test_chips_hdc_fixture_query,
        .read = ibmpc_hardware_test_chips_hdc_fixture_read_record, .write = ibmpc_hardware_test_chips_hdc_fixture_write_record};
    ibmpc_hardware_chips_hdc_device *hdc = LIB_NULL;
    ibmpc_hardware_chips_hdc_observation snapshot;
    lib_u32 value = 0u, reads;
    lib_i32 failed = 0;

    if (ibmpc_hardware_chips_hdc_create(&config, &connection, &hdc) != LIB_STATUS_OK) return 1;
    if (!ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, 2u) ||
        !ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0x20u)) failed = 1;
    media.forced_read_result = IBMPC_HARDWARE_CHIPS_HDC_RECORD_RANGE;
    if (!ibmpc_hardware_test_chips_hdc_fixture_drain(hdc, LIB_NULL) ||
        ibmpc_hardware_chips_hdc_capture(hdc, &snapshot) != LIB_STATUS_OK ||
        snapshot.error != 0x10u ||
        snapshot.sectors_remaining != 1u) failed = 1;
    reads = media.read_count;
    media.forced_read_result = IBMPC_HARDWARE_CHIPS_HDC_RECORD_OK;
    if (!ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0xecu) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &value)) failed = 1;
    for (lib_u32 index = 0u; index < 256u; ++index) {
        if (!ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DATA, &value) ||
            (index == 49u && value != (lba ? 0x0200u : 0u)) || (index == 217u && value != 0u)) failed = 1;
    }
    ibmpc_hardware_test_chips_hdc_service(hdc);
    snapshot = ibmpc_hardware_test_chips_hdc_observe(hdc);
    if (snapshot.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_IDLE ||
        snapshot.sectors_remaining != 0u ||
        media.read_count != reads || ibmpc_hardware_chips_hdc_irq_pending(hdc)) failed = 1;
    ibmpc_hardware_chips_hdc_destroy(hdc);
    if (failed) lib_c_fprintf(lib_c_stderr, "HDC Identify LBA=%u failed\n", (lib_u32)lba);
    return failed;
}


static lib_status ibmpc_hardware_test_chips_hdc_fixture_transfer(void *context, lib_bool to_memory, lib_u8 *data, lib_u32 bytes)
{
    if (bytes != 1024u) return LIB_STATUS_INVALID_ARGUMENT;
    if (to_memory) lib_memory_copy(context, data, bytes);
    else lib_memory_copy(data, context, bytes);
    return LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_chips_hdc_fixture_dma_identify(ibmpc_hardware_chips_hdc_device *hdc, lib_u32 mode,
    lib_u32 rotation)
{
    lib_i32 failed = 0;
    if (!ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0xecu)) return 1;
    for (lib_u32 i = 0; i < 256u; ++i) {
        lib_u32 word;
        if (!ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DATA, &word)) return 1;
        if (i == 49u) failed |= (word & 0x100u) == 0u;
        if (i == 63u) failed |= word != mode;
        if (i == 169u) failed |= word != 0u;
        if (i == 217u) failed |= word != rotation;
    }
    ibmpc_hardware_test_chips_hdc_service(hdc);
    return failed;
}

static lib_i32 ibmpc_hardware_test_chips_hdc_fixture_dma(void)
{
    const ibmpc_hardware_chips_hdc_config config = {.protocol = IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO,
        .command_ticks = 3u, .ata_dma = LIB_TRUE};
    ibmpc_hardware_test_chips_hdc_fixture_media media = {.present = LIB_TRUE};
    const ibmpc_hardware_chips_hdc_connection connection = {.context = &media, .query = ibmpc_hardware_test_chips_hdc_fixture_query,
        .read = ibmpc_hardware_test_chips_hdc_fixture_read_record, .write = ibmpc_hardware_test_chips_hdc_fixture_write_record};
    ibmpc_hardware_chips_hdc_device *hdc;
    lib_u8 staging[1024], data[1024] = {0};
    lib_u32 status;
    lib_bool serviced;
    lib_u64 due;
    lib_i32 failed = 0;
    if (ibmpc_hardware_chips_hdc_create(&config, &connection, &hdc) != LIB_STATUS_OK) return 1;
    failed |= ibmpc_hardware_test_chips_hdc_fixture_dma_identify(hdc, 0x0407u, 0u);
    media.non_rotating = LIB_TRUE;
    ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_ERROR_FEATURES, 3u);
    ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, 0x21u);
    ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0xefu);
    ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status);
    failed |= (status & IBMPC_HARDWARE_CHIPS_HDC_STATUS_ERR) != 0u;
    failed |= ibmpc_hardware_test_chips_hdc_fixture_dma_identify(hdc, 0x0207u, 1u);
    data[0] = 5u;
    data[1023] = 7u;
    for (lib_u32 n = 0; n < 2u; ++n) {
        ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc);
        ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, 2u);
        ibmpc_hardware_test_chips_hdc_fixture_command(hdc, n ? 0xc8u : 0xcau);
        failed |= ibmpc_hardware_chips_hdc_irq_pending(hdc);
        failed |= ibmpc_hardware_chips_hdc_next_due_tick(hdc, &due) == LIB_STATUS_OK;
        failed |= ibmpc_hardware_chips_hdc_service_ata_dma(hdc, staging, sizeof(staging),
            ibmpc_hardware_test_chips_hdc_fixture_transfer, data, &serviced) != LIB_STATUS_OK || !serviced;
        failed |= !ibmpc_hardware_chips_hdc_irq_pending(hdc);
        ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status);
        failed |= (status & IBMPC_HARDWARE_CHIPS_HDC_STATUS_ERR) != 0u;
        failed |= data[0] != 5u || data[1023] != 7u;
        lib_memory_set(data, 0, sizeof(data));
    }
    failed |= media.read_count != 2u || media.write_count != 2u;
    ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc);
    ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0xcau);
    failed |= ibmpc_hardware_chips_hdc_service_ata_dma(hdc, staging, sizeof(staging),
        ibmpc_hardware_test_chips_hdc_fixture_transfer, data, &serviced) != LIB_STATUS_INVALID_ARGUMENT;
    failed |= ibmpc_hardware_test_chips_hdc_observe(hdc).error != IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT || media.write_count != 2u;

    ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc);
    ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0xc8u);
    ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, IBMPC_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_SRST);
    failed |= ibmpc_hardware_chips_hdc_service_ata_dma(hdc, staging, sizeof(staging),
        ibmpc_hardware_test_chips_hdc_fixture_transfer, data, &serviced) != LIB_STATUS_OK || serviced;
    failed |= ibmpc_hardware_chips_hdc_irq_pending(hdc);
    ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0u);
    failed |= ibmpc_hardware_test_chips_hdc_fixture_dma_identify(hdc, 0x0407u, 1u);
    ibmpc_hardware_chips_hdc_destroy(hdc);
    return failed;
}

static void ibmpc_hardware_test_chips_hdc_fixture_ext_task(ibmpc_hardware_chips_hdc_device *hdc, lib_u64 lba, lib_u16 count)
{
    ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DRIVE_HEAD, 0xe0u);
    for (lib_u32 byte = 2u; byte; --byte) {
        const lib_u32 shift = (byte - 1u) * 24u;
        ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, count >> ((byte - 1u) * 8u));
        ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_NUMBER, (lib_u8)(lba >> shift));
        ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_LOW, (lib_u8)(lba >> (shift + 8u)));
        ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_HIGH, (lib_u8)(lba >> (shift + 16u)));
    }
}

static lib_u32 ibmpc_hardware_test_chips_hdc_prefix(void *context, lib_u8 unit, lib_u64 sector,
    lib_u32 count, lib_u8 *data, lib_bool read)
{
    ibmpc_hardware_test_chips_hdc_fixture_media *media = context;
    if (unit || sector != media->base || count != 2u) return 0u;
    ++media->batches;
    if (read) {
        lib_memory_copy(data, media->sector, sizeof(media->sector));
        return count;
    }
    lib_memory_copy(media->sector[0], data, 512u);
    ++media->write_count;
    return 1u;
}

static lib_i32 ibmpc_hardware_test_chips_hdc_crossing(lib_bool lba)
{
    const ibmpc_hardware_chips_hdc_config config = {.protocol = IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO,
        .command_ticks = 3u, .lba28_supported = LIB_TRUE, .ata_dma = LIB_TRUE};
    ibmpc_hardware_test_chips_hdc_fixture_media media = {.present = LIB_TRUE, .base = 1u, .cylinders = 2u};
    const ibmpc_hardware_chips_hdc_connection connection = {.context = &media, .query = ibmpc_hardware_test_chips_hdc_fixture_query,
        .read = ibmpc_hardware_test_chips_hdc_fixture_read_record, .transfer = ibmpc_hardware_test_chips_hdc_prefix};
    ibmpc_hardware_chips_hdc_device *hdc;
    lib_u8 staging[1024], data[1024];
    lib_bool serviced;
    if (ibmpc_hardware_chips_hdc_create(&config, &connection, &hdc) != LIB_STATUS_OK) return 1;
    media.sector[1][511] = 0x52u;
    ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc);
    ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DRIVE_HEAD, lba ? 0xe0u : 0xa0u);
    ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_NUMBER, lba ? 1u : 2u);
    ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, 2u);
    ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0xc8u);
    lib_i32 failed = ibmpc_hardware_chips_hdc_service_ata_dma(hdc, staging, sizeof(staging),
        ibmpc_hardware_test_chips_hdc_fixture_transfer, data, &serviced) != LIB_STATUS_OK || !serviced;
    const ibmpc_hardware_chips_hdc_observation end = ibmpc_hardware_test_chips_hdc_observe(hdc);
    failed |= media.batches != 1u || media.read_count || data[1023] != 0x52u ||
        end.sector_number != (lba ? 2u : 1u) || end.cylinder_low != (lba ? 0u : 1u) ||
        end.sector_count || !end.irq_pending;
    ibmpc_hardware_chips_hdc_destroy(hdc);
    return failed;
}

static lib_i32 ibmpc_hardware_test_chips_hdc_fixture_ext(lib_bool batch)
{
    const ibmpc_hardware_chips_hdc_config config = {.protocol = IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO,
        .command_ticks = 3u, .lba28_supported = LIB_TRUE, .lba48_supported = LIB_TRUE, .ata_dma = LIB_TRUE};
    ibmpc_hardware_test_chips_hdc_fixture_media media = {.present = LIB_TRUE, .base = ((lib_u64)0x1235u << 32u) - 1u};
    const ibmpc_hardware_chips_hdc_connection connection = {.context = &media, .query = ibmpc_hardware_test_chips_hdc_fixture_query,
        .read = ibmpc_hardware_test_chips_hdc_fixture_read_record, .write = ibmpc_hardware_test_chips_hdc_fixture_write_record,
        .transfer = batch ? ibmpc_hardware_test_chips_hdc_prefix : LIB_NULL};
    ibmpc_hardware_chips_hdc_device *hdc;
    lib_u32 high, low;
    lib_u8 staging[1024], data[1024] = {0};
    lib_bool serviced;
    lib_i32 failed = 0;
    if (ibmpc_hardware_chips_hdc_create(&config, &connection, &hdc) != LIB_STATUS_OK) return 1;
    ibmpc_hardware_test_chips_hdc_fixture_ext_task(hdc, media.base, 0x1234u);
    ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0x80u);
    ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, &high);
    ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0u);
    ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, &low);
    failed |= high != 0x12u || low != 0x34u;
    data[0] = 0xacu;
    data[1023] = 0xbdu;
    for (lib_u32 pass = 0u; pass < 2u; ++pass) {
        ibmpc_hardware_test_chips_hdc_fixture_ext_task(hdc, media.base, 2u);
        ibmpc_hardware_test_chips_hdc_fixture_command(hdc, pass ? 0x25u : 0x35u);
        failed |= ibmpc_hardware_chips_hdc_service_ata_dma(hdc, staging, sizeof(staging),
            ibmpc_hardware_test_chips_hdc_fixture_transfer, data, &serviced) != LIB_STATUS_OK || !serviced;
        failed |= !ibmpc_hardware_chips_hdc_irq_pending(hdc) || ibmpc_hardware_test_chips_hdc_observe(hdc).sectors_remaining;
        failed |= data[0] != 0xacu || data[1023] != 0xbdu;
        lib_memory_set(data, 0, sizeof(data));
    }
    failed |= media.batches != (batch ? 2u : 0u) || media.read_count != (batch ? 0u : 2u) ||
        ibmpc_hardware_test_chips_hdc_observe(hdc).sector_number;
    ibmpc_hardware_test_chips_hdc_fixture_ext_task(hdc, media.base + 1u, 2u);
    ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0x34u);
    failed |= ibmpc_hardware_test_chips_hdc_observe(hdc).error != IBMPC_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND || media.write_count != 2u;
    media.forced_write_result = IBMPC_HARDWARE_CHIPS_HDC_RECORD_BAD_TRACK;
    ibmpc_hardware_test_chips_hdc_fixture_ext_task(hdc, media.base, 2u);
    ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0x35u);
    failed |= ibmpc_hardware_chips_hdc_service_ata_dma(hdc, staging, sizeof(staging),
        ibmpc_hardware_test_chips_hdc_fixture_transfer, data, &serviced) != LIB_STATUS_IO_ERROR || !serviced;
    const ibmpc_hardware_chips_hdc_observation failure = ibmpc_hardware_test_chips_hdc_observe(hdc);
    failed |= failure.error != 0x80u || !ibmpc_hardware_chips_hdc_irq_pending(hdc);
    if (batch) failed |= media.batches != 3u || media.write_count != 3u ||
        failure.sector_count != 1u || failure.sector_number != 0u;
    else failed |= media.write_count != 2u || failure.sector_count != 2u || failure.sector_number != 0xffu;
    ibmpc_hardware_test_chips_hdc_fixture_ext_task(hdc, 0u, 0u);
    ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0x25u);
    failed |= ibmpc_hardware_test_chips_hdc_observe(hdc).sectors_remaining != 65536u;
    ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, IBMPC_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_SRST);
    ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0x80u);
    ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, &high);
    failed |= high || ibmpc_hardware_test_chips_hdc_observe(hdc).sectors_remaining || ibmpc_hardware_chips_hdc_irq_pending(hdc);
    ibmpc_hardware_chips_hdc_destroy(hdc);
    return failed;
}


lib_i32 main(void)
{
    const ibmpc_hardware_chips_hdc_config config = {.protocol = IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO,
        .lba28_supported = LIB_TRUE, .command_ticks = 7u, .next_sector_ticks = 3u,
        .ata_power_on_cylinder_low = 0xaau, .ata_power_on_cylinder_high = 0x55u};
    ibmpc_hardware_test_chips_hdc_fixture_media media = {.present = LIB_TRUE};
    const ibmpc_hardware_chips_hdc_connection connection = {.context = &media, .query = ibmpc_hardware_test_chips_hdc_fixture_query,
        .read = ibmpc_hardware_test_chips_hdc_fixture_read_record, .write = ibmpc_hardware_test_chips_hdc_fixture_write_record};
    ibmpc_hardware_chips_hdc_device *hdc = LIB_NULL;
    lib_u32 status = 0u, error = 0u, queries_before, reads_before;
    lib_u16 word = 0u;
    lib_i32 failed = 0;
    failed |= ibmpc_hardware_test_chips_hdc_polled_read(LIB_TRUE, LIB_TRUE) | ibmpc_hardware_test_chips_hdc_polled_read(LIB_TRUE, LIB_FALSE) |
        ibmpc_hardware_test_chips_hdc_polled_read(LIB_FALSE, LIB_TRUE);
    media.sector[0][0] = 0x34u;
    media.sector[0][1] = 0x12u;
    if (ibmpc_hardware_chips_hdc_create(&config, &connection, &hdc) != LIB_STATUS_OK) return 1;
    if (!ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_LOW, &status) || status != 0xaau ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_HIGH, &status) || status != 0x55u ||
        !ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, IBMPC_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_SRST) ||
        !ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0u) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_LOW, &status) || status != 0u ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_HIGH, &status) || status != 0u ||
        !ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0x90u) || !ibmpc_hardware_chips_hdc_irq_pending(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        status != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_ERROR_FEATURES, &error) ||
        error != IBMPC_HARDWARE_CHIPS_HDC_ERROR_DIAGNOSTIC_OK) {
        ibmpc_hardware_chips_hdc_destroy(hdc);
        return 1;
    }
    ibmpc_hardware_chips_hdc_observation snapshot = ibmpc_hardware_test_chips_hdc_observe(hdc);
    if (snapshot.error != 0x01u || snapshot.sector_count != 1u ||
        snapshot.sector_number != 1u ||
        !ibmpc_hardware_test_chips_hdc_fixture_write(hdc,
            IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL,
            IBMPC_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_NIEN) ||
        !ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0x20u) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc,
            IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, &status) ||
        status != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY |
            IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC | IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRQ) ||
        ibmpc_hardware_chips_hdc_irq_pending(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_write(hdc,
            IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0u) ||
        !ibmpc_hardware_chips_hdc_irq_pending(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        ibmpc_hardware_chips_hdc_irq_pending(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_drain(hdc, &word) ||
        word != 0x1234u ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        !ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0x20u) ||
        !ibmpc_hardware_chips_hdc_irq_pending(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND,
            &status) ||
        !ibmpc_hardware_test_chips_hdc_fixture_drain(hdc, &word) ||
        word != 0x1234u) failed |= 0x400;

    if (!ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0x20u) ||
        !ibmpc_hardware_test_chips_hdc_fixture_drain(hdc, &word) || word != 0x1234u ||
        media.read_count != 3u) failed |= 0x08;

    if (!ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0x30u) ||
        !ibmpc_hardware_test_chips_hdc_fixture_fill(hdc, 0xa55au) ||
        media.write_count != 1u || media.sector[0][0] != 0x5au ||
        media.sector[0][1] != 0xa5u) failed |= 0x10;

    queries_before = media.query_count;
    /* Re-query the current medium on each command. */
    if (!ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0x20u) ||
        !ibmpc_hardware_test_chips_hdc_fixture_drain(hdc, &word) || word != 0xa55au ||
        media.query_count <= queries_before) failed |= 0x20;

    media.forced_read_result = IBMPC_HARDWARE_CHIPS_HDC_RECORD_RANGE;
    if (!ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0x20u) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_ERROR_FEATURES, &error) ||
        status != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_ERR) ||
        error != IBMPC_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND) failed |= 0x40;
    media.forced_read_result = IBMPC_HARDWARE_CHIPS_HDC_RECORD_OK;

    reads_before = media.read_count;
    media.forced_read_result = IBMPC_HARDWARE_CHIPS_HDC_RECORD_FAILURE;
    if (!ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0x30u) ||
        ibmpc_hardware_test_chips_hdc_observe(hdc).phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_DATA_WRITE ||
        !ibmpc_hardware_test_chips_hdc_fixture_fill(hdc, 0xa55au) ||
        media.read_count != reads_before || media.write_count != 2u ||
        media.sector[0][0] != 0x5au || media.sector[0][1] != 0xa5u) {
        failed |= 0x10000;
    }
    media.forced_read_result = IBMPC_HARDWARE_CHIPS_HDC_RECORD_OK;

    media.read_only = LIB_TRUE;
    if (!ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0x30u) ||
        !ibmpc_hardware_test_chips_hdc_fixture_fill(hdc, 0xbeefu) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_ERROR_FEATURES, &error) ||
        status != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_ERR) ||
        error != IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT) failed |= 0x80;
    media.read_only = LIB_FALSE;

    if (!ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, 0x20u) ||
        ibmpc_hardware_chips_hdc_capture(hdc, &snapshot) != LIB_STATUS_OK ||
        snapshot.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_PENDING_COMMAND ||
        snapshot.status != IBMPC_HARDWARE_CHIPS_HDC_STATUS_BSY ||
        snapshot.next_service_tick != snapshot.elapsed_ticks + 7u ||
        ibmpc_hardware_chips_hdc_irq_pending(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_NUMBER, 0u) ||
        ibmpc_hardware_test_chips_hdc_observe(hdc).sector_number != 1u) {
        failed |= 0x200;
    }
    ibmpc_hardware_test_chips_hdc_service(hdc);
    snapshot = ibmpc_hardware_test_chips_hdc_observe(hdc);
    failed |= snapshot.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_DATA_READ ||
        snapshot.sector_number != 1u ||
        snapshot.status != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY |
            IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC | IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRQ) ||
        !ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, 0x30u) ||
        ibmpc_hardware_chips_hdc_capture(hdc, &snapshot) != LIB_STATUS_OK ||
        snapshot.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_DATA_READ ||
        snapshot.status != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY |
            IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC | IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRQ) ||
        !ibmpc_hardware_chips_hdc_irq_pending(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status);
    for (lib_u32 index = 0u; index < 256u; ++index) {
        failed |= !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DATA, &status);
        if (index == 0u) failed |= status != 0xa55au;
    }
    snapshot = ibmpc_hardware_test_chips_hdc_observe(hdc);
    failed |= snapshot.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_PENDING_READ_SECTOR ||
        snapshot.status != IBMPC_HARDWARE_CHIPS_HDC_STATUS_BSY ||
        snapshot.next_service_tick != snapshot.elapsed_ticks + 3u ||
        ibmpc_hardware_chips_hdc_irq_pending(hdc);
    ibmpc_hardware_test_chips_hdc_service(hdc);
    snapshot = ibmpc_hardware_test_chips_hdc_observe(hdc);
    failed |= snapshot.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_IDLE ||
        snapshot.status != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY |
            IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC) || ibmpc_hardware_chips_hdc_irq_pending(hdc);

    if (!ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, 0x30u)) {
        failed |= 0x800;
    }
    ibmpc_hardware_test_chips_hdc_service(hdc);
    failed |= ibmpc_hardware_test_chips_hdc_observe(hdc).phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_DATA_WRITE ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status);
    for (lib_u32 index = 0u; index < 256u; ++index) {
        failed |= !ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DATA,
            index == 0u ? 0x5aa5u : 0u);
    }
    snapshot = ibmpc_hardware_test_chips_hdc_observe(hdc);
    failed |= snapshot.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_PENDING_WRITE_SECTOR ||
        snapshot.status != IBMPC_HARDWARE_CHIPS_HDC_STATUS_BSY ||
        snapshot.next_service_tick != snapshot.elapsed_ticks + 3u ||
        ibmpc_hardware_chips_hdc_irq_pending(hdc);
    ibmpc_hardware_test_chips_hdc_service(hdc);
    failed |= ibmpc_hardware_test_chips_hdc_observe(hdc).phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_IDLE ||
        media.sector[0][0] != 0xa5u || media.sector[0][1] != 0x5au ||
        !ibmpc_hardware_chips_hdc_irq_pending(hdc);

    media.sector[1][0] = 0x78u;
    media.sector[1][1] = 0x56u;
    if (!ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, 2u) ||
        !ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0x20u) ||
        !ibmpc_hardware_chips_hdc_irq_pending(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        ibmpc_hardware_chips_hdc_irq_pending(hdc)) failed |= 0x4000;
    for (lib_u32 index = 0u; index < 256u; ++index) {
        failed |= !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DATA, &status);
        if (index == 0u) failed |= status != 0x5aa5u;
    }
    snapshot = ibmpc_hardware_test_chips_hdc_observe(hdc);
    failed |= snapshot.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_PENDING_READ_SECTOR ||
        snapshot.status != IBMPC_HARDWARE_CHIPS_HDC_STATUS_BSY || ibmpc_hardware_chips_hdc_irq_pending(hdc);
    ibmpc_hardware_test_chips_hdc_service(hdc);
    snapshot = ibmpc_hardware_test_chips_hdc_observe(hdc);
    failed |= snapshot.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_DATA_READ ||
        snapshot.sector_number != 2u || snapshot.sector_count != 1u ||
        !ibmpc_hardware_chips_hdc_irq_pending(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, &status) ||
        !ibmpc_hardware_chips_hdc_irq_pending(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        ibmpc_hardware_chips_hdc_irq_pending(hdc);
    for (lib_u32 index = 0u; index < 256u; ++index) {
        failed |= !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DATA, &status);
        if (index == 0u) failed |= status != 0x5678u;
    }
    snapshot = ibmpc_hardware_test_chips_hdc_observe(hdc);
    failed |= snapshot.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_PENDING_READ_SECTOR ||
        snapshot.status != IBMPC_HARDWARE_CHIPS_HDC_STATUS_BSY || ibmpc_hardware_chips_hdc_irq_pending(hdc);
    ibmpc_hardware_test_chips_hdc_service(hdc);
    snapshot = ibmpc_hardware_test_chips_hdc_observe(hdc);
    failed |= snapshot.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_IDLE ||
        snapshot.sector_count != 0u || ibmpc_hardware_chips_hdc_irq_pending(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        ibmpc_hardware_chips_hdc_irq_pending(hdc);

    if (!ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, 2u) ||
        !ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0x30u) ||
        ibmpc_hardware_chips_hdc_irq_pending(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        ibmpc_hardware_chips_hdc_irq_pending(hdc)) failed |= 0x8000;
    for (lib_u32 index = 0u; index < 256u; ++index) {
        failed |= !ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DATA,
            index == 0u ? 0x2211u : 0u);
    }
    snapshot = ibmpc_hardware_test_chips_hdc_observe(hdc);
    failed |= snapshot.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_PENDING_WRITE_SECTOR ||
        snapshot.status != IBMPC_HARDWARE_CHIPS_HDC_STATUS_BSY ||
        ibmpc_hardware_chips_hdc_irq_pending(hdc);
    ibmpc_hardware_test_chips_hdc_service(hdc);
    snapshot = ibmpc_hardware_test_chips_hdc_observe(hdc);
    failed |= snapshot.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_DATA_WRITE ||
        snapshot.sector_number != 2u || snapshot.sector_count != 1u ||
        media.write_count != 4u || media.sector[0][0] != 0x11u ||
        media.sector[0][1] != 0x22u || !ibmpc_hardware_chips_hdc_irq_pending(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc,
            IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, &status) ||
        !ibmpc_hardware_chips_hdc_irq_pending(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        ibmpc_hardware_chips_hdc_irq_pending(hdc);
    for (lib_u32 index = 0u; index < 256u; ++index) {
        failed |= !ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DATA,
            index == 0u ? 0x4433u : 0u);
    }
    snapshot = ibmpc_hardware_test_chips_hdc_observe(hdc);
    failed |= snapshot.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_PENDING_WRITE_SECTOR ||
        snapshot.status != IBMPC_HARDWARE_CHIPS_HDC_STATUS_BSY ||
        ibmpc_hardware_chips_hdc_irq_pending(hdc);
    ibmpc_hardware_test_chips_hdc_service(hdc);
    snapshot = ibmpc_hardware_test_chips_hdc_observe(hdc);
    failed |= snapshot.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_IDLE ||
        snapshot.sector_count != 0u || media.write_count != 5u ||
        media.sector[1][0] != 0x33u || media.sector[1][1] != 0x44u ||
        !ibmpc_hardware_chips_hdc_irq_pending(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        ibmpc_hardware_chips_hdc_irq_pending(hdc);
    if (!ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, 0xecu) ||
        ibmpc_hardware_chips_hdc_capture(hdc, &snapshot) != LIB_STATUS_OK ||
        snapshot.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_PENDING_COMMAND ||
        snapshot.status != IBMPC_HARDWARE_CHIPS_HDC_STATUS_BSY) {
        failed |= 0x1000;
    }
    ibmpc_hardware_test_chips_hdc_service(hdc);
    failed |= ibmpc_hardware_test_chips_hdc_observe(hdc).phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_DATA_READ ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DATA, &status) ||
        status != 0x0040u;
    for (lib_u32 index = 1u; index < 256u; ++index) {
        failed |= !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DATA, &status);
    }
    failed |= ibmpc_hardware_test_chips_hdc_observe(hdc).phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_PENDING_READ_SECTOR;
    ibmpc_hardware_test_chips_hdc_service(hdc);
    failed |= ibmpc_hardware_test_chips_hdc_observe(hdc).phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_IDLE ||
        ibmpc_hardware_chips_hdc_irq_pending(hdc);

    if (!ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_write(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, 0x20u) ||
        ibmpc_hardware_test_chips_hdc_observe(hdc).phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_PENDING_COMMAND ||
        !ibmpc_hardware_test_chips_hdc_fixture_write(hdc,
            IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL,
            IBMPC_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_SRST) ||
        ibmpc_hardware_chips_hdc_capture(hdc, &snapshot) != LIB_STATUS_OK ||
        snapshot.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_IDLE ||
        snapshot.status != IBMPC_HARDWARE_CHIPS_HDC_STATUS_BSY ||
        !ibmpc_hardware_test_chips_hdc_fixture_write(hdc,
            IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0u) ||
        ibmpc_hardware_chips_hdc_capture(hdc, &snapshot) != LIB_STATUS_OK ||
        snapshot.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_IDLE ||
        snapshot.status != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY |
            IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC) || ibmpc_hardware_chips_hdc_irq_pending(hdc)) {
        failed |= 0x2000;
    }

    media.present = LIB_FALSE;
    if (!ibmpc_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !ibmpc_hardware_test_chips_hdc_fixture_command(hdc, 0x20u) ||
        !ibmpc_hardware_test_chips_hdc_fixture_read(hdc, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        status != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_ERR)) {
        failed |= 0x100;
    }
    ibmpc_hardware_chips_hdc_destroy(hdc);
    for (lib_u32 write = 0u; write < 2u; ++write) {
        failed |= ibmpc_hardware_test_chips_hdc_fixture_pio_interrupts(IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO, (lib_bool)write);
        failed |= ibmpc_hardware_test_chips_hdc_fixture_pio_interrupts(IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_IBM_WD1003_ST506, (lib_bool)write);
    }
    failed |= ibmpc_hardware_test_chips_hdc_fixture_dma();
    failed |= ibmpc_hardware_test_chips_hdc_crossing(LIB_FALSE);
    failed |= ibmpc_hardware_test_chips_hdc_crossing(LIB_TRUE);
    failed |= ibmpc_hardware_test_chips_hdc_fixture_ext(LIB_FALSE);
    failed |= ibmpc_hardware_test_chips_hdc_fixture_ext(LIB_TRUE);
    failed |= ibmpc_hardware_test_chips_hdc_fixture_identify_capability(LIB_FALSE);
    failed |= ibmpc_hardware_test_chips_hdc_fixture_identify_capability(LIB_TRUE);
    if (failed) lib_c_fprintf(lib_c_stderr,
        "HDC ATA command cases failed: bits=%x status=%02x error=%02x word=%04x\n",
        failed, status, error, word);
    return failed != 0;
}
