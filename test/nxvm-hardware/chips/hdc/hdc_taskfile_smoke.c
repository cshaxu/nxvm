#include "nxvm-hardware/chips/hdc/hdc_words_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"
#include "nxvm-hardware/chips/hdc/hdc_interface.h"

/* Original ATA command assertions, with chip-local records and registers. */
typedef struct nxvm_hardware_test_chips_hdc_fixture_media {
    lib_u8 sector[2][512];
    lib_u8 ecc[2][4];
    lib_bool ecc_present[2];
    lib_u64 base;
    lib_u32 query_count;
    lib_u32 read_count;
    lib_u32 write_count;
    lib_bool present;
    lib_bool read_only, non_rotating;
    nxvm_hardware_chips_hdc_record_result forced_read_result;
    nxvm_hardware_chips_hdc_record_result forced_write_result;
} nxvm_hardware_test_chips_hdc_fixture_media;

static nxvm_hardware_chips_hdc_record_result nxvm_hardware_test_chips_hdc_fixture_query(void *context, lib_u8 unit,
    nxvm_hardware_chips_hdc_medium *out_info)
{
    nxvm_hardware_test_chips_hdc_fixture_media *media = context;

    if (media == LIB_NULL || out_info == LIB_NULL) {
        return NXVM_HARDWARE_CHIPS_HDC_RECORD_RANGE;
    }
    if (unit != 0u) return NXVM_HARDWARE_CHIPS_HDC_RECORD_ABSENT;
    ++media->query_count;
    lib_memory_set(out_info, 0, sizeof(*out_info));
    out_info->present = media->present;
    out_info->geometry_known = LIB_TRUE;
    out_info->read_only = media->read_only;
    out_info->non_rotating = media->non_rotating;
    out_info->geometry.cylinders = 1u;
    out_info->geometry.heads = 1u;
    out_info->geometry.sectors_per_track = 2u;
    out_info->geometry.bytes_per_sector = 512u;
    out_info->geometry.logical_sector_count = media->base + 2u;
    return media->present ? NXVM_HARDWARE_CHIPS_HDC_RECORD_OK : NXVM_HARDWARE_CHIPS_HDC_RECORD_ABSENT;
}

static nxvm_hardware_chips_hdc_record_result nxvm_hardware_test_chips_hdc_fixture_read_record(void *context, lib_u8 unit,
    lib_u64 sector, nxvm_hardware_chips_hdc_record *buffer)
{
    nxvm_hardware_test_chips_hdc_fixture_media *media = context;

    if (media == LIB_NULL || buffer == LIB_NULL || !media->present) {
        return NXVM_HARDWARE_CHIPS_HDC_RECORD_ABSENT;
    }
    if (media->forced_read_result != NXVM_HARDWARE_CHIPS_HDC_RECORD_OK) {
        buffer->data[0] = 0xedu;
        buffer->ecc_present = LIB_TRUE;
        return media->forced_read_result;
    }
    sector -= media->base;
    if (unit != 0u || sector >= 2u) {
        return NXVM_HARDWARE_CHIPS_HDC_RECORD_RANGE;
    }
    ++media->read_count;
    lib_memory_copy(buffer->data, media->sector[sector], sizeof(media->sector[0]));
    lib_memory_copy(buffer->ecc, media->ecc[sector], sizeof(buffer->ecc));
    buffer->ecc_present = media->ecc_present[sector];
    return NXVM_HARDWARE_CHIPS_HDC_RECORD_OK;
}

static nxvm_hardware_chips_hdc_record_result nxvm_hardware_test_chips_hdc_fixture_write_record(void *context, lib_u8 unit,
    lib_u64 sector, const nxvm_hardware_chips_hdc_record *buffer)
{
    nxvm_hardware_test_chips_hdc_fixture_media *media = context;

    if (media == LIB_NULL || buffer == LIB_NULL || !media->present) {
        return NXVM_HARDWARE_CHIPS_HDC_RECORD_ABSENT;
    }
    if (media->read_only) return NXVM_HARDWARE_CHIPS_HDC_RECORD_PROTECTED;
    if (media->forced_write_result != NXVM_HARDWARE_CHIPS_HDC_RECORD_OK) {
        return media->forced_write_result;
    }
    sector -= media->base;
    if (unit != 0u || sector >= 2u) {
        return NXVM_HARDWARE_CHIPS_HDC_RECORD_RANGE;
    }
    ++media->write_count;
    lib_memory_copy(media->sector[sector], buffer->data, sizeof(media->sector[0]));
    lib_memory_copy(media->ecc[sector], buffer->ecc, sizeof(buffer->ecc));
    media->ecc_present[sector] = buffer->ecc_present;
    return NXVM_HARDWARE_CHIPS_HDC_RECORD_OK;
}


static nxvm_hardware_chips_hdc_observation nxvm_hardware_test_chips_hdc_observe(nxvm_hardware_chips_hdc_device *hdc)
{
    nxvm_hardware_chips_hdc_observation observation = {0};
    (void)nxvm_hardware_chips_hdc_capture(hdc, &observation);
    return observation;
}

static void nxvm_hardware_test_chips_hdc_service(nxvm_hardware_chips_hdc_device *hdc)
{
    lib_u64 due;
    if (nxvm_hardware_chips_hdc_next_due_tick(hdc, &due) == LIB_STATUS_OK) nxvm_hardware_chips_hdc_advance_at(hdc, due);
}

static lib_bool nxvm_hardware_test_chips_hdc_fixture_write(nxvm_hardware_chips_hdc_device *hdc, nxvm_hardware_chips_hdc_register reg,
    lib_u32 value)
{
    return nxvm_hardware_chips_hdc_write(hdc, reg, value) == LIB_STATUS_OK;
}

static lib_bool nxvm_hardware_test_chips_hdc_fixture_read(nxvm_hardware_chips_hdc_device *hdc, nxvm_hardware_chips_hdc_register reg,
    lib_u32 *out_value)
{
    return nxvm_hardware_chips_hdc_read(hdc, reg, out_value) == LIB_STATUS_OK;
}

static lib_bool nxvm_hardware_test_chips_hdc_fixture_command(nxvm_hardware_chips_hdc_device *hdc, lib_u8 command)
{
    if (!nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, command)) return LIB_FALSE;
    nxvm_hardware_test_chips_hdc_service(hdc);
    return LIB_TRUE;
}

static lib_bool nxvm_hardware_test_chips_hdc_fixture_program_chs(nxvm_hardware_chips_hdc_device *hdc)
{
    return nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, 1u) &&
        nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_NUMBER, 1u) &&
        nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_LOW, 0u) &&
        nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_HIGH, 0u) &&
        nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_DRIVE_HEAD, 0u);
}

static lib_bool nxvm_hardware_test_chips_hdc_read_data(nxvm_hardware_chips_hdc_device *hdc, lib_u16 *first_word)
{
    lib_u32 word;

    for (lib_u32 index = 0u; index < 256u; ++index) {
        if (!nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_DATA, &word)) return LIB_FALSE;
        if (index == 0u && first_word != LIB_NULL) *first_word = (lib_u16)word;
    }
    return LIB_TRUE;
}

static lib_bool nxvm_hardware_test_chips_hdc_fixture_drain(nxvm_hardware_chips_hdc_device *hdc, lib_u16 *first_word)
{
    if (!nxvm_hardware_test_chips_hdc_read_data(hdc, first_word)) return LIB_FALSE;
    nxvm_hardware_test_chips_hdc_service(hdc);
    return LIB_TRUE;
}

static lib_i32 nxvm_hardware_test_chips_hdc_polled_read(lib_bool immediate, lib_bool masked)
{
    const nxvm_hardware_chips_hdc_config config = {.protocol = NXVM_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO,
        .immediate_polled_read = immediate, .next_sector_ticks = 3u};
    nxvm_hardware_test_chips_hdc_fixture_media media = {.present = LIB_TRUE};
    const nxvm_hardware_chips_hdc_connection link = {.context = &media, .query = nxvm_hardware_test_chips_hdc_fixture_query,
        .read = nxvm_hardware_test_chips_hdc_fixture_read_record, .write = nxvm_hardware_test_chips_hdc_fixture_write_record};
    nxvm_hardware_chips_hdc_device *hdc = LIB_NULL;
    if (nxvm_hardware_chips_hdc_create(&config, &link, &hdc) != LIB_STATUS_OK) return 1;
    lib_u64 due;
    lib_u8 data[512] = {0};
    media.sector[0][0] = 0x45u;
    media.sector[0][511] = 0x89u;
    const lib_i32 failed = !nxvm_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, masked ? NXVM_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_NIEN : 0u) ||
        !nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, 2u) ||
        !nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0x20u) ||
        nxvm_hardware_chips_hdc_read_words(hdc, data, 255u) || data[0] ||
        !nxvm_hardware_chips_hdc_read_words(hdc, data, 256u) || data[0] != 0x45u || data[511] != 0x89u ||
        nxvm_hardware_chips_hdc_read_words(hdc, data, 256u) ||
        nxvm_hardware_chips_hdc_next_due_tick(hdc, &due) != LIB_STATUS_OK ||
        due != nxvm_hardware_test_chips_hdc_observe(hdc).elapsed_ticks + (immediate && masked ? 0u : 3u);
    nxvm_hardware_chips_hdc_destroy(hdc);
    return failed;
}

static lib_bool nxvm_hardware_test_chips_hdc_fixture_fill(nxvm_hardware_chips_hdc_device *hdc, lib_u16 first_word)
{
    for (lib_u32 index = 0u; index < 256u; ++index) {
        if (!nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_DATA,
                index == 0u ? first_word : 0u)) return LIB_FALSE;
    }
    nxvm_hardware_test_chips_hdc_service(hdc);
    return LIB_TRUE;
}

static lib_i32 nxvm_hardware_test_chips_hdc_fixture_pio_interrupts(nxvm_hardware_chips_hdc_protocol protocol, lib_bool write)
{
    const nxvm_hardware_chips_hdc_config config = {.protocol = protocol,
        .extension = protocol == NXVM_HARDWARE_CHIPS_HDC_PROTOCOL_XEBEC_XT ? &nxvm_hardware_chips_hdc_xebec :
            protocol == NXVM_HARDWARE_CHIPS_HDC_PROTOCOL_IBM_WD1003_ST506 ? &nxvm_hardware_chips_hdc_wd1003 : LIB_NULL, .command_ticks = 3u};
    nxvm_hardware_test_chips_hdc_fixture_media media = {.present = LIB_TRUE};
    const nxvm_hardware_chips_hdc_connection connection = {.context = &media, .query = nxvm_hardware_test_chips_hdc_fixture_query,
        .read = nxvm_hardware_test_chips_hdc_fixture_read_record, .write = nxvm_hardware_test_chips_hdc_fixture_write_record};
    nxvm_hardware_chips_hdc_device *hdc = LIB_NULL;
    lib_u32 status = 0u;
    lib_i32 failed = 0;

    if (nxvm_hardware_chips_hdc_create(&config, &connection, &hdc) != LIB_STATUS_OK) return 1;
    /* IBM AT / ATA PIO notification. */
    if (!nxvm_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, 2u) ||
        !nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND,
            write ? 0x31u : 0x21u)) failed = 1;
    for (lib_u32 phase = 0u; phase < 2u; ++phase) {
        const nxvm_hardware_chips_hdc_observation before = nxvm_hardware_test_chips_hdc_observe(hdc);
        const nxvm_hardware_chips_hdc_register registers[] = {
            NXVM_HARDWARE_CHIPS_HDC_REGISTER_ERROR_FEATURES, NXVM_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT,
            NXVM_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_NUMBER, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_LOW,
            NXVM_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_HIGH, NXVM_HARDWARE_CHIPS_HDC_REGISTER_DRIVE_HEAD,
            NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND};
        nxvm_hardware_chips_hdc_observation after;
        failed |= before.phase != (phase == 0u ? NXVM_HARDWARE_CHIPS_HDC_PHASE_PENDING_COMMAND :
            write ? NXVM_HARDWARE_CHIPS_HDC_PHASE_DATA_WRITE : NXVM_HARDWARE_CHIPS_HDC_PHASE_DATA_READ);
        for (lib_size reg = 0u; reg < sizeof(registers) / sizeof(registers[0]); ++reg)
            failed |= !nxvm_hardware_test_chips_hdc_fixture_write(hdc, registers[reg], 0x90u);
        after = nxvm_hardware_test_chips_hdc_observe(hdc);
        failed |= after.phase != before.phase || after.status != before.status ||
            after.sector_count != before.sector_count ||
            after.sector_number != before.sector_number ||
            after.cylinder_low != before.cylinder_low ||
            after.cylinder_high != before.cylinder_high ||
            after.drive_head != before.drive_head || after.data_index != before.data_index;
        if (phase == 0u) nxvm_hardware_test_chips_hdc_service(hdc);
    }
    if (nxvm_hardware_chips_hdc_irq_pending(hdc) != !write) failed = 1;
    for (lib_u32 sector = 0u; sector < 2u; ++sector) {
        if (!nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
            (status & 0x08u) == 0u || nxvm_hardware_chips_hdc_irq_pending(hdc) ||
            !(write ? nxvm_hardware_test_chips_hdc_fixture_fill(hdc, 0x5a5au) : nxvm_hardware_test_chips_hdc_fixture_drain(hdc, LIB_NULL)) ||
            nxvm_hardware_chips_hdc_irq_pending(hdc) != (sector == 0u || write)) failed = 1;
    }
    if (nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_IDLE ||
        nxvm_hardware_test_chips_hdc_observe(hdc).sector_count != 0u ||
        media.read_count != (write ? 0u : 2u) ||
        media.write_count != (write ? 2u : 0u)) failed = 1;

    nxvm_hardware_chips_hdc_reset(hdc);
    if (!nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0x02u) ||
        !nxvm_hardware_test_chips_hdc_fixture_program_chs(hdc) || !nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0x20u) ||
        nxvm_hardware_chips_hdc_irq_pending(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0u) ||
        !nxvm_hardware_chips_hdc_irq_pending(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        nxvm_hardware_chips_hdc_irq_pending(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0x04u) ||
        nxvm_hardware_test_chips_hdc_observe(hdc).status != 0x80u ||
        nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_IDLE ||
        !nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0u) ||
        nxvm_hardware_test_chips_hdc_observe(hdc).status != 0x50u || nxvm_hardware_chips_hdc_irq_pending(hdc)) failed = 1;
    nxvm_hardware_chips_hdc_destroy(hdc);
    if (failed) lib_c_fprintf(lib_c_stderr, "HDC PIO interrupt protocol=%u write=%u failed\n",
        (lib_u32)protocol, (lib_u32)write);
    return failed;
}

static lib_i32 nxvm_hardware_test_chips_hdc_fixture_identify_capability(lib_bool lba)
{
    const nxvm_hardware_chips_hdc_config config = {.protocol = NXVM_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO,
        .lba28_supported = lba};
    nxvm_hardware_test_chips_hdc_fixture_media media = {.present = LIB_TRUE};
    const nxvm_hardware_chips_hdc_connection connection = {.context = &media, .query = nxvm_hardware_test_chips_hdc_fixture_query,
        .read = nxvm_hardware_test_chips_hdc_fixture_read_record, .write = nxvm_hardware_test_chips_hdc_fixture_write_record};
    nxvm_hardware_chips_hdc_device *hdc = LIB_NULL;
    lib_u32 value = 0u, reads;
    lib_i32 failed = 0;

    if (nxvm_hardware_chips_hdc_create(&config, &connection, &hdc) != LIB_STATUS_OK) return 1;
    if (!nxvm_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, 2u) ||
        !nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0x20u)) failed = 1;
    media.forced_read_result = NXVM_HARDWARE_CHIPS_HDC_RECORD_RANGE;
    if (!nxvm_hardware_test_chips_hdc_fixture_drain(hdc, LIB_NULL) ||
        nxvm_hardware_test_chips_hdc_observe(hdc).error != 0x10u ||
        nxvm_hardware_test_chips_hdc_observe(hdc).sectors_remaining != 1u) failed = 1;
    reads = media.read_count;
    media.forced_read_result = NXVM_HARDWARE_CHIPS_HDC_RECORD_OK;
    if (!nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0xecu) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &value)) failed = 1;
    for (lib_u32 index = 0u; index < 256u; ++index) {
        if (!nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_DATA, &value) ||
            (index == 49u && value != (lba ? 0x0200u : 0u)) || (index == 217u && value != 0u)) failed = 1;
    }
    nxvm_hardware_test_chips_hdc_service(hdc);
    if (nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_IDLE ||
        nxvm_hardware_test_chips_hdc_observe(hdc).sectors_remaining != 0u ||
        media.read_count != reads || nxvm_hardware_chips_hdc_irq_pending(hdc)) failed = 1;
    nxvm_hardware_chips_hdc_destroy(hdc);
    if (failed) lib_c_fprintf(lib_c_stderr, "HDC Identify LBA=%u failed\n", (lib_u32)lba);
    return failed;
}


static lib_status nxvm_hardware_test_chips_hdc_fixture_transfer(void *context, lib_bool to_memory, lib_u8 *data, lib_u32 bytes)
{
    if (bytes != 1024u) return LIB_STATUS_INVALID_ARGUMENT;
    if (to_memory) lib_memory_copy(context, data, bytes);
    else lib_memory_copy(data, context, bytes);
    return LIB_STATUS_OK;
}

static lib_i32 nxvm_hardware_test_chips_hdc_fixture_dma_identify(nxvm_hardware_chips_hdc_device *hdc, lib_u32 mode,
    lib_u32 rotation)
{
    lib_i32 failed = 0;
    if (!nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0xecu)) return 1;
    for (lib_u32 i = 0; i < 256u; ++i) {
        lib_u32 word;
        if (!nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_DATA, &word)) return 1;
        if (i == 49u) failed |= (word & 0x100u) == 0u;
        if (i == 63u) failed |= word != mode;
        if (i == 169u) failed |= word != 0u;
        if (i == 217u) failed |= word != rotation;
    }
    nxvm_hardware_test_chips_hdc_service(hdc);
    return failed;
}

static lib_i32 nxvm_hardware_test_chips_hdc_fixture_dma(void)
{
    const nxvm_hardware_chips_hdc_config config = {.protocol = NXVM_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO,
        .command_ticks = 3u, .ata_dma = LIB_TRUE};
    nxvm_hardware_test_chips_hdc_fixture_media media = {.present = LIB_TRUE};
    const nxvm_hardware_chips_hdc_connection connection = {.context = &media, .query = nxvm_hardware_test_chips_hdc_fixture_query,
        .read = nxvm_hardware_test_chips_hdc_fixture_read_record, .write = nxvm_hardware_test_chips_hdc_fixture_write_record};
    nxvm_hardware_chips_hdc_device *hdc;
    lib_u8 staging[1024], data[1024] = {0};
    lib_u32 status;
    lib_bool serviced;
    lib_u64 due;
    lib_i32 failed = 0;
    if (nxvm_hardware_chips_hdc_create(&config, &connection, &hdc) != LIB_STATUS_OK) return 1;
    failed |= nxvm_hardware_test_chips_hdc_fixture_dma_identify(hdc, 0x0407u, 0u);
    media.non_rotating = LIB_TRUE;
    nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_ERROR_FEATURES, 3u);
    nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, 0x21u);
    nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0xefu);
    nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status);
    failed |= (status & NXVM_HARDWARE_CHIPS_HDC_STATUS_ERR) != 0u;
    failed |= nxvm_hardware_test_chips_hdc_fixture_dma_identify(hdc, 0x0207u, 1u);
    data[0] = 5u;
    data[1023] = 7u;
    for (lib_u32 n = 0; n < 2u; ++n) {
        nxvm_hardware_test_chips_hdc_fixture_program_chs(hdc);
        nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, 2u);
        nxvm_hardware_test_chips_hdc_fixture_command(hdc, n ? 0xc8u : 0xcau);
        failed |= nxvm_hardware_chips_hdc_irq_pending(hdc);
        failed |= nxvm_hardware_chips_hdc_next_due_tick(hdc, &due) == LIB_STATUS_OK;
        failed |= nxvm_hardware_chips_hdc_service_ata_dma(hdc, staging, sizeof(staging),
            nxvm_hardware_test_chips_hdc_fixture_transfer, data, &serviced) != LIB_STATUS_OK || !serviced;
        failed |= !nxvm_hardware_chips_hdc_irq_pending(hdc);
        nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status);
        failed |= (status & NXVM_HARDWARE_CHIPS_HDC_STATUS_ERR) != 0u;
        failed |= data[0] != 5u || data[1023] != 7u;
        lib_memory_set(data, 0, sizeof(data));
    }
    failed |= media.read_count != 2u || media.write_count != 2u;
    nxvm_hardware_test_chips_hdc_fixture_program_chs(hdc);
    nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0xcau);
    failed |= nxvm_hardware_chips_hdc_service_ata_dma(hdc, staging, sizeof(staging),
        nxvm_hardware_test_chips_hdc_fixture_transfer, data, &serviced) != LIB_STATUS_INVALID_ARGUMENT;
    failed |= nxvm_hardware_test_chips_hdc_observe(hdc).error != NXVM_HARDWARE_CHIPS_HDC_ERROR_ABORT || media.write_count != 2u;

    nxvm_hardware_test_chips_hdc_fixture_program_chs(hdc);
    nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0xc8u);
    nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, NXVM_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_SRST);
    failed |= nxvm_hardware_chips_hdc_service_ata_dma(hdc, staging, sizeof(staging),
        nxvm_hardware_test_chips_hdc_fixture_transfer, data, &serviced) != LIB_STATUS_OK || serviced;
    failed |= nxvm_hardware_chips_hdc_irq_pending(hdc);
    nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0u);
    failed |= nxvm_hardware_test_chips_hdc_fixture_dma_identify(hdc, 0x0407u, 1u);
    nxvm_hardware_chips_hdc_destroy(hdc);
    return failed;
}

static void nxvm_hardware_test_chips_hdc_fixture_ext_task(nxvm_hardware_chips_hdc_device *hdc, lib_u64 lba, lib_u16 count)
{
    nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_DRIVE_HEAD, 0xe0u);
    for (lib_u32 byte = 2u; byte; --byte) {
        const lib_u32 shift = (byte - 1u) * 24u;
        nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, count >> ((byte - 1u) * 8u));
        nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_NUMBER, (lib_u8)(lba >> shift));
        nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_LOW, (lib_u8)(lba >> (shift + 8u)));
        nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_HIGH, (lib_u8)(lba >> (shift + 16u)));
    }
}

static lib_i32 nxvm_hardware_test_chips_hdc_fixture_ext(void)
{
    const nxvm_hardware_chips_hdc_config config = {.protocol = NXVM_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO,
        .command_ticks = 3u, .lba28_supported = LIB_TRUE, .lba48_supported = LIB_TRUE, .ata_dma = LIB_TRUE};
    nxvm_hardware_test_chips_hdc_fixture_media media = {.present = LIB_TRUE, .base = ((lib_u64)0x1235u << 32u) - 1u};
    const nxvm_hardware_chips_hdc_connection connection = {.context = &media, .query = nxvm_hardware_test_chips_hdc_fixture_query,
        .read = nxvm_hardware_test_chips_hdc_fixture_read_record, .write = nxvm_hardware_test_chips_hdc_fixture_write_record};
    nxvm_hardware_chips_hdc_device *hdc;
    lib_u32 high, low;
    lib_u8 staging[1024], data[1024] = {0};
    lib_bool serviced;
    lib_i32 failed = 0;
    if (nxvm_hardware_chips_hdc_create(&config, &connection, &hdc) != LIB_STATUS_OK) return 1;
    nxvm_hardware_test_chips_hdc_fixture_ext_task(hdc, media.base, 0x1234u);
    nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0x80u);
    nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, &high);
    nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0u);
    nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, &low);
    failed |= high != 0x12u || low != 0x34u;
    data[0] = 0xacu;
    data[1023] = 0xbdu;
    for (lib_u32 pass = 0u; pass < 2u; ++pass) {
        nxvm_hardware_test_chips_hdc_fixture_ext_task(hdc, media.base, 2u);
        nxvm_hardware_test_chips_hdc_fixture_command(hdc, pass ? 0x25u : 0x35u);
        failed |= nxvm_hardware_chips_hdc_service_ata_dma(hdc, staging, sizeof(staging),
            nxvm_hardware_test_chips_hdc_fixture_transfer, data, &serviced) != LIB_STATUS_OK || !serviced;
        failed |= !nxvm_hardware_chips_hdc_irq_pending(hdc) || nxvm_hardware_test_chips_hdc_observe(hdc).sectors_remaining;
        failed |= data[0] != 0xacu || data[1023] != 0xbdu;
        lib_memory_set(data, 0, sizeof(data));
    }
    nxvm_hardware_test_chips_hdc_fixture_ext_task(hdc, media.base + 1u, 2u);
    nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0x34u);
    failed |= nxvm_hardware_test_chips_hdc_observe(hdc).error != NXVM_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND || media.write_count != 2u;
    nxvm_hardware_test_chips_hdc_fixture_ext_task(hdc, 0u, 0u);
    nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0x25u);
    failed |= nxvm_hardware_test_chips_hdc_observe(hdc).sectors_remaining != 65536u;
    nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, NXVM_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_SRST);
    nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0x80u);
    nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, &high);
    failed |= high || nxvm_hardware_test_chips_hdc_observe(hdc).sectors_remaining || nxvm_hardware_chips_hdc_irq_pending(hdc);
    nxvm_hardware_chips_hdc_destroy(hdc);
    return failed;
}


lib_i32 main(void)
{
    const nxvm_hardware_chips_hdc_config config = {.protocol = NXVM_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO,
        .lba28_supported = LIB_TRUE, .command_ticks = 7u, .next_sector_ticks = 3u,
        .ata_power_on_cylinder_low = 0xaau, .ata_power_on_cylinder_high = 0x55u};
    nxvm_hardware_test_chips_hdc_fixture_media media = {.present = LIB_TRUE};
    const nxvm_hardware_chips_hdc_connection connection = {.context = &media, .query = nxvm_hardware_test_chips_hdc_fixture_query,
        .read = nxvm_hardware_test_chips_hdc_fixture_read_record, .write = nxvm_hardware_test_chips_hdc_fixture_write_record};
    nxvm_hardware_chips_hdc_device *hdc = LIB_NULL;
    lib_u32 status = 0u, error = 0u, queries_before, reads_before;
    lib_u16 word = 0u;
    lib_i32 failed = 0;
    failed |= nxvm_hardware_test_chips_hdc_polled_read(LIB_TRUE, LIB_TRUE) | nxvm_hardware_test_chips_hdc_polled_read(LIB_TRUE, LIB_FALSE) |
        nxvm_hardware_test_chips_hdc_polled_read(LIB_FALSE, LIB_TRUE);
    media.sector[0][0] = 0x34u;
    media.sector[0][1] = 0x12u;
    if (nxvm_hardware_chips_hdc_create(&config, &connection, &hdc) != LIB_STATUS_OK) return 1;
    if (!nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_LOW, &status) || status != 0xaau ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_HIGH, &status) || status != 0x55u ||
        !nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, NXVM_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_SRST) ||
        !nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0u) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_LOW, &status) || status != 0u ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_HIGH, &status) || status != 0u ||
        !nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0x90u) || !nxvm_hardware_chips_hdc_irq_pending(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        status != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_DSC) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_ERROR_FEATURES, &error) ||
        error != NXVM_HARDWARE_CHIPS_HDC_ERROR_DIAGNOSTIC_OK) {
        nxvm_hardware_chips_hdc_destroy(hdc);
        return 1;
    }
    if (nxvm_hardware_test_chips_hdc_observe(hdc).error != 0x01u || nxvm_hardware_test_chips_hdc_observe(hdc).sector_count != 1u ||
        nxvm_hardware_test_chips_hdc_observe(hdc).sector_number != 1u ||
        !nxvm_hardware_test_chips_hdc_fixture_write(hdc,
            NXVM_HARDWARE_CHIPS_HDC_REGISTER_CONTROL,
            NXVM_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_NIEN) ||
        !nxvm_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0x20u) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc,
            NXVM_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, &status) ||
        status != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY |
            NXVM_HARDWARE_CHIPS_HDC_STATUS_DSC | NXVM_HARDWARE_CHIPS_HDC_STATUS_DRQ) ||
        nxvm_hardware_chips_hdc_irq_pending(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_write(hdc,
            NXVM_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0u) ||
        !nxvm_hardware_chips_hdc_irq_pending(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        nxvm_hardware_chips_hdc_irq_pending(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_drain(hdc, &word) ||
        word != 0x1234u ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        !nxvm_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0x20u) ||
        !nxvm_hardware_chips_hdc_irq_pending(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND,
            &status) ||
        !nxvm_hardware_test_chips_hdc_fixture_drain(hdc, &word) ||
        word != 0x1234u) failed |= 0x400;

    if (!nxvm_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0x20u) ||
        !nxvm_hardware_test_chips_hdc_fixture_drain(hdc, &word) || word != 0x1234u ||
        media.read_count != 3u) failed |= 0x08;

    if (!nxvm_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0x30u) ||
        !nxvm_hardware_test_chips_hdc_fixture_fill(hdc, 0xa55au) ||
        media.write_count != 1u || media.sector[0][0] != 0x5au ||
        media.sector[0][1] != 0xa5u) failed |= 0x10;

    queries_before = media.query_count;
    /* Re-query the current medium on each command. */
    if (!nxvm_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0x20u) ||
        !nxvm_hardware_test_chips_hdc_fixture_drain(hdc, &word) || word != 0xa55au ||
        media.query_count <= queries_before) failed |= 0x20;

    media.forced_read_result = NXVM_HARDWARE_CHIPS_HDC_RECORD_RANGE;
    if (!nxvm_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0x20u) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_ERROR_FEATURES, &error) ||
        status != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_ERR) ||
        error != NXVM_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND) failed |= 0x40;
    media.forced_read_result = NXVM_HARDWARE_CHIPS_HDC_RECORD_OK;

    reads_before = media.read_count;
    media.forced_read_result = NXVM_HARDWARE_CHIPS_HDC_RECORD_FAILURE;
    if (!nxvm_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0x30u) ||
        nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_DATA_WRITE ||
        !nxvm_hardware_test_chips_hdc_fixture_fill(hdc, 0xa55au) ||
        media.read_count != reads_before || media.write_count != 2u ||
        media.sector[0][0] != 0x5au || media.sector[0][1] != 0xa5u) {
        failed |= 0x10000;
    }
    media.forced_read_result = NXVM_HARDWARE_CHIPS_HDC_RECORD_OK;

    media.read_only = LIB_TRUE;
    if (!nxvm_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0x30u) ||
        !nxvm_hardware_test_chips_hdc_fixture_fill(hdc, 0xbeefu) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_ERROR_FEATURES, &error) ||
        status != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_ERR) ||
        error != NXVM_HARDWARE_CHIPS_HDC_ERROR_ABORT) failed |= 0x80;
    media.read_only = LIB_FALSE;

    if (!nxvm_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, 0x20u) ||
        nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_PENDING_COMMAND ||
        nxvm_hardware_test_chips_hdc_observe(hdc).status != NXVM_HARDWARE_CHIPS_HDC_STATUS_BSY ||
        nxvm_hardware_test_chips_hdc_observe(hdc).next_service_tick != nxvm_hardware_test_chips_hdc_observe(hdc).elapsed_ticks + 7u ||
        nxvm_hardware_chips_hdc_irq_pending(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_NUMBER, 0u) ||
        nxvm_hardware_test_chips_hdc_observe(hdc).sector_number != 1u) {
        failed |= 0x200;
    }
    nxvm_hardware_test_chips_hdc_service(hdc);
    failed |= nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_DATA_READ ||
        nxvm_hardware_test_chips_hdc_observe(hdc).sector_number != 1u ||
        nxvm_hardware_test_chips_hdc_observe(hdc).status != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY |
            NXVM_HARDWARE_CHIPS_HDC_STATUS_DSC | NXVM_HARDWARE_CHIPS_HDC_STATUS_DRQ) ||
        !nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, 0x30u) ||
        nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_DATA_READ ||
        nxvm_hardware_test_chips_hdc_observe(hdc).status != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY |
            NXVM_HARDWARE_CHIPS_HDC_STATUS_DSC | NXVM_HARDWARE_CHIPS_HDC_STATUS_DRQ) ||
        !nxvm_hardware_chips_hdc_irq_pending(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status);
    for (lib_u32 index = 0u; index < 256u; ++index) {
        failed |= !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_DATA, &status);
        if (index == 0u) failed |= status != 0xa55au;
    }
    failed |= nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_PENDING_READ_SECTOR ||
        nxvm_hardware_test_chips_hdc_observe(hdc).status != NXVM_HARDWARE_CHIPS_HDC_STATUS_BSY ||
        nxvm_hardware_test_chips_hdc_observe(hdc).next_service_tick != nxvm_hardware_test_chips_hdc_observe(hdc).elapsed_ticks + 3u ||
        nxvm_hardware_chips_hdc_irq_pending(hdc);
    nxvm_hardware_test_chips_hdc_service(hdc);
    failed |= nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_IDLE ||
        nxvm_hardware_test_chips_hdc_observe(hdc).status != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY |
            NXVM_HARDWARE_CHIPS_HDC_STATUS_DSC) || nxvm_hardware_chips_hdc_irq_pending(hdc);

    if (!nxvm_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, 0x30u)) {
        failed |= 0x800;
    }
    nxvm_hardware_test_chips_hdc_service(hdc);
    failed |= nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_DATA_WRITE ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status);
    for (lib_u32 index = 0u; index < 256u; ++index) {
        failed |= !nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_DATA,
            index == 0u ? 0x5aa5u : 0u);
    }
    failed |= nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_PENDING_WRITE_SECTOR ||
        nxvm_hardware_test_chips_hdc_observe(hdc).status != NXVM_HARDWARE_CHIPS_HDC_STATUS_BSY ||
        nxvm_hardware_test_chips_hdc_observe(hdc).next_service_tick != nxvm_hardware_test_chips_hdc_observe(hdc).elapsed_ticks + 3u ||
        nxvm_hardware_chips_hdc_irq_pending(hdc);
    nxvm_hardware_test_chips_hdc_service(hdc);
    failed |= nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_IDLE ||
        media.sector[0][0] != 0xa5u || media.sector[0][1] != 0x5au ||
        !nxvm_hardware_chips_hdc_irq_pending(hdc);

    media.sector[1][0] = 0x78u;
    media.sector[1][1] = 0x56u;
    if (!nxvm_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, 2u) ||
        !nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0x20u) ||
        !nxvm_hardware_chips_hdc_irq_pending(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        nxvm_hardware_chips_hdc_irq_pending(hdc)) failed |= 0x4000;
    for (lib_u32 index = 0u; index < 256u; ++index) {
        failed |= !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_DATA, &status);
        if (index == 0u) failed |= status != 0x5aa5u;
    }
    failed |= nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_PENDING_READ_SECTOR ||
        nxvm_hardware_test_chips_hdc_observe(hdc).status != NXVM_HARDWARE_CHIPS_HDC_STATUS_BSY || nxvm_hardware_chips_hdc_irq_pending(hdc);
    nxvm_hardware_test_chips_hdc_service(hdc);
    failed |= nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_DATA_READ ||
        nxvm_hardware_test_chips_hdc_observe(hdc).sector_number != 2u || nxvm_hardware_test_chips_hdc_observe(hdc).sector_count != 1u ||
        !nxvm_hardware_chips_hdc_irq_pending(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, &status) ||
        !nxvm_hardware_chips_hdc_irq_pending(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        nxvm_hardware_chips_hdc_irq_pending(hdc);
    for (lib_u32 index = 0u; index < 256u; ++index) {
        failed |= !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_DATA, &status);
        if (index == 0u) failed |= status != 0x5678u;
    }
    failed |= nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_PENDING_READ_SECTOR ||
        nxvm_hardware_test_chips_hdc_observe(hdc).status != NXVM_HARDWARE_CHIPS_HDC_STATUS_BSY || nxvm_hardware_chips_hdc_irq_pending(hdc);
    nxvm_hardware_test_chips_hdc_service(hdc);
    failed |= nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_IDLE ||
        nxvm_hardware_test_chips_hdc_observe(hdc).sector_count != 0u || nxvm_hardware_chips_hdc_irq_pending(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        nxvm_hardware_chips_hdc_irq_pending(hdc);

    if (!nxvm_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT, 2u) ||
        !nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0x30u) ||
        nxvm_hardware_chips_hdc_irq_pending(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        nxvm_hardware_chips_hdc_irq_pending(hdc)) failed |= 0x8000;
    for (lib_u32 index = 0u; index < 256u; ++index) {
        failed |= !nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_DATA,
            index == 0u ? 0x2211u : 0u);
    }
    failed |= nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_PENDING_WRITE_SECTOR ||
        nxvm_hardware_test_chips_hdc_observe(hdc).status != NXVM_HARDWARE_CHIPS_HDC_STATUS_BSY ||
        nxvm_hardware_chips_hdc_irq_pending(hdc);
    nxvm_hardware_test_chips_hdc_service(hdc);
    failed |= nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_DATA_WRITE ||
        nxvm_hardware_test_chips_hdc_observe(hdc).sector_number != 2u || nxvm_hardware_test_chips_hdc_observe(hdc).sector_count != 1u ||
        media.write_count != 4u || media.sector[0][0] != 0x11u ||
        media.sector[0][1] != 0x22u || !nxvm_hardware_chips_hdc_irq_pending(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc,
            NXVM_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, &status) ||
        !nxvm_hardware_chips_hdc_irq_pending(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        nxvm_hardware_chips_hdc_irq_pending(hdc);
    for (lib_u32 index = 0u; index < 256u; ++index) {
        failed |= !nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_DATA,
            index == 0u ? 0x4433u : 0u);
    }
    failed |= nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_PENDING_WRITE_SECTOR ||
        nxvm_hardware_test_chips_hdc_observe(hdc).status != NXVM_HARDWARE_CHIPS_HDC_STATUS_BSY ||
        nxvm_hardware_chips_hdc_irq_pending(hdc);
    nxvm_hardware_test_chips_hdc_service(hdc);
    failed |= nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_IDLE ||
        nxvm_hardware_test_chips_hdc_observe(hdc).sector_count != 0u || media.write_count != 5u ||
        media.sector[1][0] != 0x33u || media.sector[1][1] != 0x44u ||
        !nxvm_hardware_chips_hdc_irq_pending(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        nxvm_hardware_chips_hdc_irq_pending(hdc);
    if (!nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, 0xecu) ||
        nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_PENDING_COMMAND ||
        nxvm_hardware_test_chips_hdc_observe(hdc).status != NXVM_HARDWARE_CHIPS_HDC_STATUS_BSY) {
        failed |= 0x1000;
    }
    nxvm_hardware_test_chips_hdc_service(hdc);
    failed |= nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_DATA_READ ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_DATA, &status) ||
        status != 0x0040u;
    for (lib_u32 index = 1u; index < 256u; ++index) {
        failed |= !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_DATA, &status);
    }
    failed |= nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_PENDING_READ_SECTOR;
    nxvm_hardware_test_chips_hdc_service(hdc);
    failed |= nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_IDLE ||
        nxvm_hardware_chips_hdc_irq_pending(hdc);

    if (!nxvm_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_write(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, 0x20u) ||
        nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_PENDING_COMMAND ||
        !nxvm_hardware_test_chips_hdc_fixture_write(hdc,
            NXVM_HARDWARE_CHIPS_HDC_REGISTER_CONTROL,
            NXVM_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_SRST) ||
        nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_IDLE ||
        nxvm_hardware_test_chips_hdc_observe(hdc).status != NXVM_HARDWARE_CHIPS_HDC_STATUS_BSY ||
        !nxvm_hardware_test_chips_hdc_fixture_write(hdc,
            NXVM_HARDWARE_CHIPS_HDC_REGISTER_CONTROL, 0u) ||
        nxvm_hardware_test_chips_hdc_observe(hdc).phase != NXVM_HARDWARE_CHIPS_HDC_PHASE_IDLE ||
        nxvm_hardware_test_chips_hdc_observe(hdc).status != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY |
            NXVM_HARDWARE_CHIPS_HDC_STATUS_DSC) || nxvm_hardware_chips_hdc_irq_pending(hdc)) {
        failed |= 0x2000;
    }

    media.present = LIB_FALSE;
    if (!nxvm_hardware_test_chips_hdc_fixture_program_chs(hdc) ||
        !nxvm_hardware_test_chips_hdc_fixture_command(hdc, 0x20u) ||
        !nxvm_hardware_test_chips_hdc_fixture_read(hdc, NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, &status) ||
        status != (NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY | NXVM_HARDWARE_CHIPS_HDC_STATUS_ERR)) {
        failed |= 0x100;
    }
    nxvm_hardware_chips_hdc_destroy(hdc);
    for (lib_u32 write = 0u; write < 2u; ++write) {
        failed |= nxvm_hardware_test_chips_hdc_fixture_pio_interrupts(NXVM_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO, (lib_bool)write);
        failed |= nxvm_hardware_test_chips_hdc_fixture_pio_interrupts(NXVM_HARDWARE_CHIPS_HDC_PROTOCOL_IBM_WD1003_ST506, (lib_bool)write);
    }
    failed |= nxvm_hardware_test_chips_hdc_fixture_dma();
    failed |= nxvm_hardware_test_chips_hdc_fixture_ext();
    failed |= nxvm_hardware_test_chips_hdc_fixture_identify_capability(LIB_FALSE);
    failed |= nxvm_hardware_test_chips_hdc_fixture_identify_capability(LIB_TRUE);
    if (failed) lib_c_fprintf(lib_c_stderr,
        "HDC ATA command cases failed: bits=%x status=%02x error=%02x word=%04x\n",
        failed, status, error, word);
    return failed != 0;
}
