#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/chips/hdc/hdc_words_interface.h"
#include "ibmpc-hardware/chips/hdc/hdc.h"


#define IBMPC_HARDWARE_CHIPS_HDC_COMMAND_READ_SECTORS 0x20u
#define IBMPC_HARDWARE_CHIPS_HDC_COMMAND_WRITE_SECTORS 0x30u
#define IBMPC_HARDWARE_CHIPS_HDC_COMMAND_VERIFY_SECTORS 0x40u
#define IBMPC_HARDWARE_CHIPS_HDC_COMMAND_INITIALIZE_DRIVE_PARAMETERS 0x91u
#define IBMPC_HARDWARE_CHIPS_HDC_COMMAND_WRITE_DMA 0xcau
#define IBMPC_HARDWARE_CHIPS_HDC_COMMAND_IDENTIFY_DEVICE 0xecu
static void ibmpc_hardware_chips_hdc_reset_controller(ibmpc_hardware_chips_hdc_device *hdc);

/* Reviewed L2 record encoding, not a claim about physical disk wire order. */
lib_u32 ibmpc_hardware_chips_hdc_ecc_polynomial(const ibmpc_hardware_chips_hdc_device *hdc)
{
    return hdc->config.protocol == IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_IBM_WD1003_ST506 ?
        0x140a0445u : 0x00a00805u;
}

static lib_u32 ibmpc_hardware_chips_hdc_ecc_remainder(const ibmpc_hardware_chips_hdc_record *record,
    lib_u32 polynomial, lib_bool include_ecc)
{
    lib_u32 remainder = 0u;
    for (lib_size byte = 0u; byte < sizeof(record->data) + sizeof(record->ecc); ++byte) {
        const lib_u8 value = byte < sizeof(record->data) ? record->data[byte] :
            include_ecc ? record->ecc[byte - sizeof(record->data)] : 0u;
        for (lib_u32 bit = 0u; bit < 8u; ++bit) {
            const lib_bool carry = (remainder >> 31u) != 0u;
            remainder = (remainder << 1u) | ((value >> (7u - bit)) & 1u);
            if (carry) remainder ^= polynomial;
        }
    }
    return remainder;
}

void ibmpc_hardware_chips_hdc_ecc_encode(ibmpc_hardware_chips_hdc_record *record, lib_u32 polynomial)
{
    const lib_u32 remainder = ibmpc_hardware_chips_hdc_ecc_remainder(record, polynomial, LIB_FALSE);
    for (lib_u32 byte = 0u; byte < sizeof(record->ecc); ++byte)
        record->ecc[byte] = (lib_u8)(remainder >> (24u - byte * 8u));
    record->ecc_present = LIB_TRUE;
}

lib_bool ibmpc_hardware_chips_hdc_ecc_check(ibmpc_hardware_chips_hdc_record *record, lib_u32 polynomial,
    lib_u8 limit, lib_u8 *out_burst)
{
    const lib_u32 bits = (lib_u32)(sizeof(record->data) + sizeof(record->ecc)) * 8u;
    lib_u32 syndrome, candidate_mask = 0u, candidate_position = 0u;
    lib_u8 candidate_span = 0u;
    ibmpc_hardware_chips_hdc_record candidate;

    *out_burst = 0u;
    if (!record->ecc_present) {
        /* Raw payloads denote healthy logical records, not stored disk ECC. */
        ibmpc_hardware_chips_hdc_ecc_encode(record, polynomial);
        return LIB_TRUE;
    }
    syndrome = ibmpc_hardware_chips_hdc_ecc_remainder(record, polynomial, LIB_TRUE);
    if (syndrome == 0u) return LIB_TRUE;
    if (limit == 0u) return LIB_FALSE;
    for (lib_u32 position = 0u; position < bits; ++position) {
        if ((syndrome & 1u) != 0u && syndrome < (1u << limit)) {
            lib_u8 span = 0u;
            for (lib_u32 value = syndrome; value != 0u; value >>= 1u) ++span;
            if (position + span <= bits) {
                if (candidate_mask != 0u) return LIB_FALSE;
                candidate_mask = syndrome;
                candidate_position = position;
                candidate_span = span;
            }
        }
        syndrome = (syndrome >> 1u) ^ ((syndrome & 1u) != 0u ?
            (0x80000000u | (polynomial >> 1u)) : 0u);
    }
    if (candidate_mask == 0u) return LIB_FALSE;
    candidate = *record;
    for (lib_u32 bit = 0u; bit < candidate_span; ++bit) {
        if ((candidate_mask & (1u << bit)) != 0u) {
            const lib_u32 position = candidate_position + bit;
            const lib_u32 byte = bits / 8u - 1u - position / 8u;
            lib_u8 *value = byte < sizeof(candidate.data) ? &candidate.data[byte] :
                &candidate.ecc[byte - sizeof(candidate.data)];
            *value ^= (lib_u8)(1u << (position & 7u));
        }
    }
    if (ibmpc_hardware_chips_hdc_ecc_remainder(&candidate, polynomial, LIB_TRUE) != 0u)
        return LIB_FALSE;
    *record = candidate;
    *out_burst = candidate_span;
    return LIB_TRUE;
}
static lib_i32 ibmpc_hardware_chips_hdc_is_ibm_wd1003(const ibmpc_hardware_chips_hdc_device *hdc)
{
    return hdc != LIB_NULL && hdc->config.protocol ==
        IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_IBM_WD1003_ST506;
}

static lib_i32 ibmpc_hardware_chips_hdc_is_xebec_xt(const ibmpc_hardware_chips_hdc_device *hdc)
{
    return hdc != LIB_NULL && hdc->config.protocol ==
        IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_XEBEC_XT;
}

static lib_i32 ibmpc_hardware_chips_hdc_is_ata_pio(const ibmpc_hardware_chips_hdc_device *hdc)
{
    return hdc != LIB_NULL && hdc->config.protocol ==
        IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO;
}

static lib_i32 ibmpc_hardware_chips_hdc_task_file_is_writable(const ibmpc_hardware_chips_hdc_device *hdc)
{
    return hdc != LIB_NULL && (hdc->data.status &
        (IBMPC_HARDWARE_CHIPS_HDC_STATUS_BSY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRQ)) == 0u;
}

static lib_i32 ibmpc_hardware_chips_hdc_selected_master(const ibmpc_hardware_chips_hdc_device *hdc)
{
    return hdc != LIB_NULL && (hdc->data.drive_head & 0x10u) == 0u;
}

static lib_u8 ibmpc_hardware_chips_hdc_current_head(const ibmpc_hardware_chips_hdc_device *hdc)
{
    if (hdc == LIB_NULL) return 0u;
    if (ibmpc_hardware_chips_hdc_is_ibm_wd1003(hdc)) {
        return hdc->data.drive_head &
            ((hdc->data.device_control & 0x08u) != 0u ? 0x0fu : 0x07u);
    }
    return hdc->data.drive_head & 0x0fu;
}

static void ibmpc_hardware_chips_hdc_set_current_head(ibmpc_hardware_chips_hdc_device *hdc,
    lib_u8 head)
{
    if (hdc == LIB_NULL) return;
    hdc->data.drive_head = (lib_u8)((hdc->data.drive_head & 0xf0u) | head);
}

static lib_i32 ibmpc_hardware_chips_hdc_lba_mode(const ibmpc_hardware_chips_hdc_device *hdc)
{
    return hdc != LIB_NULL &&
        !ibmpc_hardware_chips_hdc_is_ibm_wd1003(hdc) &&
        hdc->config.lba28_supported &&
        (hdc->data.drive_head & 0x40u) != 0u;
}

static lib_i32 ibmpc_hardware_chips_hdc_command_is_read(const ibmpc_hardware_chips_hdc_device *hdc,
    lib_u8 command)
{
    if (ibmpc_hardware_chips_hdc_is_ibm_wd1003(hdc)) {
        return (command & 0xfcu) == IBMPC_HARDWARE_CHIPS_HDC_COMMAND_READ_SECTORS;
    }
    return (command & 0xfeu) == IBMPC_HARDWARE_CHIPS_HDC_COMMAND_READ_SECTORS;
}

static lib_i32 ibmpc_hardware_chips_hdc_command_is_write(const ibmpc_hardware_chips_hdc_device *hdc,
    lib_u8 command)
{
    if (ibmpc_hardware_chips_hdc_is_ibm_wd1003(hdc)) {
        return (command & 0xfcu) == IBMPC_HARDWARE_CHIPS_HDC_COMMAND_WRITE_SECTORS;
    }
    return (command & 0xfeu) == IBMPC_HARDWARE_CHIPS_HDC_COMMAND_WRITE_SECTORS;
}

static lib_bool ibmpc_hardware_chips_hdc_command_is_long(const ibmpc_hardware_chips_hdc_device *hdc, lib_u8 command)
{
    return ibmpc_hardware_chips_hdc_is_ibm_wd1003(hdc) &&
        ((command & 0xfeu) == 0x22u || (command & 0xfeu) == 0x32u);
}

lib_u16 ibmpc_hardware_chips_hdc_transfer_size(const ibmpc_hardware_chips_hdc_device *hdc)
{
    const lib_bool long_transfer = ibmpc_hardware_chips_hdc_is_xebec_xt(hdc) ?
        (hdc->xebec.dcb[0] == 0xe5u || hdc->xebec.dcb[0] == 0xe6u) :
        ibmpc_hardware_chips_hdc_command_is_long(hdc, hdc->data.last_command);
    return (lib_u16)(sizeof(hdc->data.record.data) +
        (long_transfer ? sizeof(hdc->data.record.ecc) : 0u));
}

void ibmpc_hardware_chips_hdc_sync_irq(ibmpc_hardware_chips_hdc_device *hdc)
{
    if (hdc != LIB_NULL && hdc->connect.irq != LIB_NULL)
        hdc->connect.irq(hdc->connect.context, ibmpc_hardware_chips_hdc_irq_pending(hdc));
}

void ibmpc_hardware_chips_hdc_clear_irq(ibmpc_hardware_chips_hdc_device *hdc)
{
    if (hdc == LIB_NULL) return;
    hdc->data.irq_pending = LIB_FALSE;
    ibmpc_hardware_chips_hdc_sync_irq(hdc);
}

void ibmpc_hardware_chips_hdc_raise_irq(ibmpc_hardware_chips_hdc_device *hdc)
{
    if (hdc == LIB_NULL) return;
    hdc->data.irq_pending = LIB_TRUE;
    ibmpc_hardware_chips_hdc_sync_irq(hdc);
}

static lib_u64 ibmpc_hardware_chips_hdc_lba(const ibmpc_hardware_chips_hdc_device *hdc)
{
    return (lib_u32)hdc->data.sector_number |
        ((lib_u32)hdc->data.cylinder_low << 8u) |
        ((lib_u32)hdc->data.cylinder_high << 16u) |
        (hdc->data.extended ?
            ((lib_u64)hdc->data.lba_24 << 24u) |
            ((lib_u64)hdc->data.lba_32 << 32u) |
            ((lib_u64)hdc->data.lba_40 << 40u) :
            (lib_u64)(hdc->data.drive_head & 0x0fu) << 24u);
}

static lib_u8 ibmpc_hardware_chips_hdc_selected_unit(const ibmpc_hardware_chips_hdc_device *hdc)
{
    return (hdc->data.drive_head >> 4u) & 1u;
}

static lib_i32 ibmpc_hardware_chips_hdc_media_info(const ibmpc_hardware_chips_hdc_device *hdc,
    ibmpc_hardware_chips_hdc_medium *out_info, ibmpc_hardware_chips_hdc_record_result *out_result)
{
    if (hdc == LIB_NULL || hdc->connect.query == LIB_NULL) return 0;
    lib_memory_set(out_info, 0, sizeof(*out_info));
    *out_result = hdc->connect.query(hdc->connect.context,
        ibmpc_hardware_chips_hdc_selected_unit(hdc), out_info);
    return *out_result == IBMPC_HARDWARE_CHIPS_HDC_RECORD_OK;
}

static lib_u64 ibmpc_hardware_chips_hdc_sector_capacity(
    const ibmpc_hardware_chips_hdc_medium *info)
{
    return info == LIB_NULL || info->geometry.bytes_per_sector == 0u ? 0u :
        (lib_u64)info->geometry.logical_sector_count;
}

static ibmpc_hardware_chips_hdc_geometry ibmpc_hardware_chips_hdc_address_geometry(const ibmpc_hardware_chips_hdc_device *hdc,
    const ibmpc_hardware_chips_hdc_medium *info, lib_u8 unit)
{
    ibmpc_hardware_chips_hdc_geometry geometry = info->geometry;
    if (hdc->data.drive_heads[unit] != 0u) {
        geometry.heads = hdc->data.drive_heads[unit];
        geometry.sectors_per_track = hdc->data.drive_sectors_per_track[unit];
        if (hdc->config.protocol == IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO &&
            geometry.sectors_per_track != 0u) {
            const lib_u64 cylinders = info->geometry.logical_sector_count /
                ((lib_u64)geometry.heads * geometry.sectors_per_track);
            geometry.cylinders = (lib_u32)(cylinders > 65535u ? 65535u : cylinders);
        }
    }
    return geometry;
}

void ibmpc_hardware_chips_hdc_complete(ibmpc_hardware_chips_hdc_device *hdc, lib_bool interrupt)
{
    if (hdc == LIB_NULL) return;
    hdc->data.phase = IBMPC_HARDWARE_CHIPS_HDC_PHASE_IDLE;
    hdc->data.next_service_tick = 0u;
    hdc->data.data_index = 0u;
    hdc->data.status = IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC |
        (hdc->data.status & IBMPC_HARDWARE_CHIPS_HDC_ECC_CORRECTED);
    if (interrupt) ibmpc_hardware_chips_hdc_raise_irq(hdc);
}

void ibmpc_hardware_chips_hdc_fail(ibmpc_hardware_chips_hdc_device *hdc, lib_u8 error)
{
    if (hdc == LIB_NULL) return;
    hdc->data.error = error;
    hdc->data.phase = IBMPC_HARDWARE_CHIPS_HDC_PHASE_IDLE;
    hdc->data.next_service_tick = 0u;
    hdc->data.data_index = 0u;
    hdc->data.status = IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_ERR;
    ibmpc_hardware_chips_hdc_raise_irq(hdc);
}

static lib_i32 ibmpc_hardware_chips_hdc_resolve_sector(ibmpc_hardware_chips_hdc_device *hdc,
    lib_u8 write_to_media, lib_u64 *out_sector, ibmpc_hardware_chips_hdc_geometry *out_geometry)
{
    ibmpc_hardware_chips_hdc_medium info;
    ibmpc_hardware_chips_hdc_record_result media_result;
    lib_u16 cylinder;
    lib_u8 head;
    lib_u8 sector;
    lib_u64 lba;
    ibmpc_hardware_chips_hdc_geometry geometry;

    if (hdc == LIB_NULL || out_sector == LIB_NULL ||
        !ibmpc_hardware_chips_hdc_media_info(hdc, &info, &media_result) || !info.present ||
        (write_to_media && info.read_only)) {
        ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT);
        return 0;
    }
    if (ibmpc_hardware_chips_hdc_lba_mode(hdc)) {
        if (hdc->data.drive_heads[ibmpc_hardware_chips_hdc_selected_unit(hdc)] != 0u &&
            hdc->data.drive_sectors_per_track[ibmpc_hardware_chips_hdc_selected_unit(hdc)] == 0u) {
            ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND);
            return 0;
        }
        lba = ibmpc_hardware_chips_hdc_lba(hdc);
        if ((!ibmpc_hardware_chips_hdc_selected_master(hdc) && !ibmpc_hardware_chips_hdc_is_ata_pio(hdc)) ||
            (lib_u64)lba >= ibmpc_hardware_chips_hdc_sector_capacity(&info) ||
            info.geometry.bytes_per_sector != sizeof(hdc->data.record.data)) {
            ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND);
            return 0;
        }
        if (out_geometry) *out_geometry = info.geometry;
        *out_sector = lba;
        return 1;
    }
    cylinder = (lib_u16)hdc->data.cylinder_low |
        ((lib_u16)hdc->data.cylinder_high << 8u);
    head = ibmpc_hardware_chips_hdc_current_head(hdc);
    sector = hdc->data.sector_number;
    geometry = ibmpc_hardware_chips_hdc_address_geometry(hdc, &info, ibmpc_hardware_chips_hdc_selected_unit(hdc));
    if ((!ibmpc_hardware_chips_hdc_is_ata_pio(hdc) && !ibmpc_hardware_chips_hdc_is_ibm_wd1003(hdc) &&
            !ibmpc_hardware_chips_hdc_selected_master(hdc)) ||
        sector == 0u || cylinder >= geometry.cylinders ||
        head >= geometry.heads || sector > geometry.sectors_per_track ||
        info.geometry.bytes_per_sector != sizeof(hdc->data.record.data)) {
        ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND);
        return 0;
    }
    if (out_geometry) *out_geometry = geometry;
    *out_sector = ((lib_u64)cylinder * geometry.heads + head) *
        geometry.sectors_per_track + (sector - 1u);
    if (*out_sector >= ibmpc_hardware_chips_hdc_sector_capacity(&info)) {
        ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND);
        return 0;
    }
    return 1;
}

lib_i32 ibmpc_hardware_chips_hdc_load_sector(ibmpc_hardware_chips_hdc_device *hdc)
{
    ibmpc_hardware_chips_hdc_record_result media_result;
    ibmpc_hardware_chips_hdc_record record = {0};
    lib_u64 sector;

    if (!ibmpc_hardware_chips_hdc_resolve_sector(hdc, LIB_FALSE, &sector, LIB_NULL)) return 0;
    media_result = hdc->connect.read == LIB_NULL ? IBMPC_HARDWARE_CHIPS_HDC_RECORD_FAILURE :
        hdc->connect.read(hdc->connect.context, ibmpc_hardware_chips_hdc_selected_unit(hdc),
            sector, &record);
    if (media_result != IBMPC_HARDWARE_CHIPS_HDC_RECORD_OK) {
        ibmpc_hardware_chips_hdc_fail(hdc, media_result == IBMPC_HARDWARE_CHIPS_HDC_RECORD_BAD_TRACK ? 0x80u :
            media_result == IBMPC_HARDWARE_CHIPS_HDC_RECORD_RANGE ?
            IBMPC_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND : IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT);
        return 0;
    }
    if (hdc->config.protocol != IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO) {
        const lib_u32 polynomial = ibmpc_hardware_chips_hdc_ecc_polynomial(hdc);
        lib_u8 burst;
        if (ibmpc_hardware_chips_hdc_command_is_long(hdc, hdc->data.last_command)) {
            if (!record.ecc_present) ibmpc_hardware_chips_hdc_ecc_encode(&record, polynomial);
        } else if (!ibmpc_hardware_chips_hdc_ecc_check(&record, polynomial,
                (hdc->data.drive_head & 0x80u) == 0u ? 0u :
                ibmpc_hardware_chips_hdc_is_ibm_wd1003(hdc) ? 5u : 11u, &burst)) {
            ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ECC_UNCORRECTABLE);
            return 0;
        } else if (burst != 0u) {
            hdc->data.status |= IBMPC_HARDWARE_CHIPS_HDC_ECC_CORRECTED;
        }
    }
    hdc->data.record = record;
    return 1;
}

lib_i32 ibmpc_hardware_chips_hdc_store_sector(ibmpc_hardware_chips_hdc_device *hdc)
{
    ibmpc_hardware_chips_hdc_record_result media_result;
    ibmpc_hardware_chips_hdc_record record = hdc->data.record;
    lib_u64 sector;

    if (!ibmpc_hardware_chips_hdc_resolve_sector(hdc, LIB_TRUE, &sector, LIB_NULL)) return 0;
    if (!ibmpc_hardware_chips_hdc_command_is_long(hdc, hdc->data.last_command)) {
        if (hdc->config.protocol == IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO) record.ecc_present = LIB_FALSE;
        else ibmpc_hardware_chips_hdc_ecc_encode(&record, ibmpc_hardware_chips_hdc_ecc_polynomial(hdc));
    }
    media_result = hdc->connect.write == LIB_NULL ? IBMPC_HARDWARE_CHIPS_HDC_RECORD_FAILURE :
        hdc->connect.write(hdc->connect.context, ibmpc_hardware_chips_hdc_selected_unit(hdc),
            sector, &record);
    if (media_result != IBMPC_HARDWARE_CHIPS_HDC_RECORD_OK) {
        ibmpc_hardware_chips_hdc_fail(hdc, media_result == IBMPC_HARDWARE_CHIPS_HDC_RECORD_BAD_TRACK ? 0x80u :
            media_result == IBMPC_HARDWARE_CHIPS_HDC_RECORD_RANGE ?
            IBMPC_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND : IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT);
        return 0;
    }
    return 1;
}

static void ibmpc_hardware_chips_hdc_identify(ibmpc_hardware_chips_hdc_device *hdc)
{
    ibmpc_hardware_chips_hdc_medium info;
    ibmpc_hardware_chips_hdc_record_result media_result;
    lib_u16 word;

    if (hdc == LIB_NULL || !ibmpc_hardware_chips_hdc_media_info(hdc, &info, &media_result) ||
        (!ibmpc_hardware_chips_hdc_selected_master(hdc) && !ibmpc_hardware_chips_hdc_is_ata_pio(hdc)) ||
        !info.present || info.geometry.bytes_per_sector != sizeof(hdc->data.record.data)) {
        ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT);
        return;
    }
    lib_memory_set(&hdc->data.record, 0, sizeof(hdc->data.record));
    /* ATA word 217: 1 for non-rotating media, 0 if unspecified. */
    if (info.non_rotating) hdc->data.record.data[217u * 2u] = 1u;
    word = 0x0040u;
    lib_memory_copy(&hdc->data.record.data[0], &word, sizeof(word));
    word = info.geometry.cylinders;
    lib_memory_copy(&hdc->data.record.data[2], &word, sizeof(word));
    word = info.geometry.heads;
    lib_memory_copy(&hdc->data.record.data[6], &word, sizeof(word));
    word = info.geometry.sectors_per_track;
    lib_memory_copy(&hdc->data.record.data[12], &word, sizeof(word));
    {
        const ibmpc_hardware_chips_hdc_geometry current = ibmpc_hardware_chips_hdc_address_geometry(hdc, &info,
            ibmpc_hardware_chips_hdc_selected_unit(hdc));
        const lib_u64 capacity = (lib_u64)current.cylinders * current.heads *
            current.sectors_per_track;
        word = current.sectors_per_track != 0u ? 1u : 0u;
        lib_memory_copy(&hdc->data.record.data[106], &word, sizeof(word));
        word = (lib_u16)current.cylinders;
        lib_memory_copy(&hdc->data.record.data[108], &word, sizeof(word));
        word = (lib_u16)current.heads;
        lib_memory_copy(&hdc->data.record.data[110], &word, sizeof(word));
        word = (lib_u16)current.sectors_per_track;
        lib_memory_copy(&hdc->data.record.data[112], &word, sizeof(word));
        word = (lib_u16)capacity;
        lib_memory_copy(&hdc->data.record.data[114], &word, sizeof(word));
        word = (lib_u16)(capacity >> 16u);
        lib_memory_copy(&hdc->data.record.data[116], &word, sizeof(word));
    }
    word = hdc->config.lba28_supported ? 0x0200u : 0u;
    if (hdc->config.ata_dma) {
        word |= 0x0100u;
        hdc->data.record.data[126] = 0x07u;
        hdc->data.record.data[127] = hdc->data.multiword_dma;
    }
    lib_memory_copy(&hdc->data.record.data[98], &word, sizeof(word));
    lib_u64 sectors = ibmpc_hardware_chips_hdc_sector_capacity(&info);
    if (hdc->config.lba48_supported) {
        /* Words 83/86: LBA48 and both FLUSH commands. Words 83/87 valid. */
        word = 0x7400u;
        lib_memory_copy(&hdc->data.record.data[166], &word, sizeof(word));
        word = 0x3400u;
        lib_memory_copy(&hdc->data.record.data[172], &word, sizeof(word));
        hdc->data.record.data[175] = 0x40u;
        lib_memory_copy(&hdc->data.record.data[200], &sectors, sizeof(sectors));
        if (sectors > 0x0fffffffu) sectors = 0x0fffffffu;
    }
    word = (lib_u16)sectors;
    lib_memory_copy(&hdc->data.record.data[120], &word, sizeof(word));
    word = (lib_u16)(sectors >> 16u);
    lib_memory_copy(&hdc->data.record.data[122], &word, sizeof(word));
    hdc->data.phase = IBMPC_HARDWARE_CHIPS_HDC_PHASE_DATA_READ;
    hdc->data.sectors_remaining = 0u;
    hdc->data.data_index = 0u;
    hdc->data.error = 0u;
    hdc->data.status = IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC |
        IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRQ;
    ibmpc_hardware_chips_hdc_raise_irq(hdc);
}

static void ibmpc_hardware_chips_hdc_set_chs(ibmpc_hardware_chips_hdc_device *hdc, lib_u16 cylinder, lib_u8 head, lib_u8 sector)
{
    hdc->data.sector_number = sector;
    hdc->data.cylinder_low = (lib_u8)cylinder;
    hdc->data.cylinder_high = (lib_u8)(cylinder >> 8u);
    ibmpc_hardware_chips_hdc_set_current_head(hdc, head);
}

static lib_i32 ibmpc_hardware_chips_hdc_advance_chs(ibmpc_hardware_chips_hdc_device *hdc)
{
    ibmpc_hardware_chips_hdc_medium info;
    ibmpc_hardware_chips_hdc_record_result media_result;
    lib_u16 cylinder;
    lib_u8 head;
    lib_u8 sector;
    ibmpc_hardware_chips_hdc_geometry geometry;

    if (hdc == LIB_NULL || !ibmpc_hardware_chips_hdc_media_info(hdc, &info, &media_result) ||
        !info.present) {
        ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT);
        return 0;
    }
    cylinder = (lib_u16)hdc->data.cylinder_low |
        ((lib_u16)hdc->data.cylinder_high << 8u);
    head = ibmpc_hardware_chips_hdc_current_head(hdc);
    geometry = ibmpc_hardware_chips_hdc_address_geometry(hdc, &info, ibmpc_hardware_chips_hdc_selected_unit(hdc));
    sector = (lib_u8)(hdc->data.sector_number + 1u);
    if (sector == 0u || sector > geometry.sectors_per_track) {
        sector = 1u;
        ++head;
        if (head >= geometry.heads) {
            head = 0u;
            ++cylinder;
        }
    }
    if (cylinder >= geometry.cylinders) {
        ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND);
        return 0;
    }
    ibmpc_hardware_chips_hdc_set_chs(hdc, cylinder, head, sector);
    return 1;
}

static void ibmpc_hardware_chips_hdc_set_lba(ibmpc_hardware_chips_hdc_device *hdc, lib_u64 lba)
{
    hdc->data.sector_number = (lib_u8)lba;
    hdc->data.cylinder_low = (lib_u8)(lba >> 8u);
    hdc->data.cylinder_high = (lib_u8)(lba >> 16u);
    if (hdc->data.extended) {
        hdc->data.lba_24 = (lib_u8)(lba >> 24u);
        hdc->data.lba_32 = (lib_u8)(lba >> 32u);
        hdc->data.lba_40 = (lib_u8)(lba >> 40u);
    } else {
        hdc->data.drive_head = (hdc->data.drive_head & 0xf0u) | (lib_u8)(lba >> 24u);
    }
}

static lib_i32 ibmpc_hardware_chips_hdc_advance_lba(ibmpc_hardware_chips_hdc_device *hdc)
{
    ibmpc_hardware_chips_hdc_medium info;
    ibmpc_hardware_chips_hdc_record_result media_result;
    lib_u64 lba;

    if (hdc == LIB_NULL || !ibmpc_hardware_chips_hdc_media_info(hdc, &info, &media_result) ||
        !info.present) {
        ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT);
        return 0;
    }
    lba = ibmpc_hardware_chips_hdc_lba(hdc) + 1u;
    if (lba >= ibmpc_hardware_chips_hdc_sector_capacity(&info) ||
        (!hdc->data.extended && lba >= 0x10000000u)) {
        ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND);
        return 0;
    }
    ibmpc_hardware_chips_hdc_set_lba(hdc, lba);
    return 1;
}

lib_status ibmpc_hardware_chips_hdc_dma_prefix(ibmpc_hardware_chips_hdc_device *hdc, lib_u8 **data, lib_bool read)
{
    const lib_u32 count = hdc->data.sectors_remaining;
    if (!hdc->connect.transfer || count < 2u)
        return LIB_STATUS_OK;

    lib_u64 first;
    ibmpc_hardware_chips_hdc_geometry geometry;
    if (!ibmpc_hardware_chips_hdc_resolve_sector(hdc, !read, &first, &geometry)) return LIB_STATUS_IO_ERROR;
    /* Let ordinary sector advancement report the exact failing address. */
    const lib_bool lba = ibmpc_hardware_chips_hdc_lba_mode(hdc);
    lib_u64 limit = (lib_u64)1u << (hdc->data.extended ? 48u : 28u);
    if (!lba) {
        if (geometry.heads > 16u || geometry.sectors_per_track > 255u || geometry.cylinders > 65536u)
            return LIB_STATUS_OK;
        limit = (lib_u64)geometry.cylinders * geometry.heads * geometry.sectors_per_track;
    }
    if (count > geometry.logical_sector_count - first || count > limit - first) return LIB_STATUS_OK;
    const lib_u32 done = hdc->connect.transfer(hdc->connect.context, ibmpc_hardware_chips_hdc_selected_unit(hdc),
        first, count, *data, read);
    if (!done) return LIB_STATUS_OK;

    const lib_size size = sizeof(hdc->data.record.data);
    *data += done * size;
    if (read) hdc->data.record = (ibmpc_hardware_chips_hdc_record){0};
    lib_memory_copy(hdc->data.record.data, *data - size, size);
    ibmpc_hardware_chips_hdc_complete_data_sectors(hdc, done);
    const lib_u64 last = first + done - (done == count);
    if (lba) ibmpc_hardware_chips_hdc_set_lba(hdc, last);
    else {
        const lib_u64 track = last / geometry.sectors_per_track;
        ibmpc_hardware_chips_hdc_set_chs(hdc, (lib_u16)(track / geometry.heads),
            (lib_u8)(track % geometry.heads), (lib_u8)(last % geometry.sectors_per_track + 1u));
    }
    return LIB_STATUS_OK;
}

lib_i32 ibmpc_hardware_chips_hdc_advance_sector(ibmpc_hardware_chips_hdc_device *hdc)
{
    return ibmpc_hardware_chips_hdc_lba_mode(hdc) ? ibmpc_hardware_chips_hdc_advance_lba(hdc) :
        ibmpc_hardware_chips_hdc_advance_chs(hdc);
}

void ibmpc_hardware_chips_hdc_complete_data_sectors(ibmpc_hardware_chips_hdc_device *hdc, lib_u32 count)
{
    if (hdc == LIB_NULL || hdc->data.sectors_remaining == 0u) return;
    hdc->data.sectors_remaining -= count;
    hdc->data.sector_count -= (lib_u8)count;
    if (hdc->data.extended) hdc->data.high_count = (lib_u8)(hdc->data.sectors_remaining >> 8u);
}

static void ibmpc_hardware_chips_hdc_next_read_sector(ibmpc_hardware_chips_hdc_device *hdc)
{
    if (hdc == LIB_NULL) return;
    if (hdc->data.error == IBMPC_HARDWARE_CHIPS_HDC_ECC_UNCORRECTABLE) {
        ibmpc_hardware_chips_hdc_complete(hdc, LIB_FALSE);
        hdc->data.status |= IBMPC_HARDWARE_CHIPS_HDC_STATUS_ERR;
        return;
    }
    ibmpc_hardware_chips_hdc_complete_data_sectors(hdc, 1u);
    if (hdc->data.sectors_remaining == 0u) {
        /* The read-buffer IRQ already notified this final host block. */
        ibmpc_hardware_chips_hdc_complete(hdc, LIB_FALSE);
        return;
    }
    if (!ibmpc_hardware_chips_hdc_advance_sector(hdc) || !ibmpc_hardware_chips_hdc_load_sector(hdc)) {
        return;
    }
    hdc->data.data_index = 0u;
    hdc->data.phase = IBMPC_HARDWARE_CHIPS_HDC_PHASE_DATA_READ;
    hdc->data.status = IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC |
        IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRQ | (hdc->data.status &
            (IBMPC_HARDWARE_CHIPS_HDC_ECC_CORRECTED | IBMPC_HARDWARE_CHIPS_HDC_STATUS_ERR));
    ibmpc_hardware_chips_hdc_raise_irq(hdc);
}

static void ibmpc_hardware_chips_hdc_next_write_sector(ibmpc_hardware_chips_hdc_device *hdc)
{
    if (hdc == LIB_NULL) return;
    if (!ibmpc_hardware_chips_hdc_store_sector(hdc)) return;
    ibmpc_hardware_chips_hdc_complete_data_sectors(hdc, 1u);
    if (hdc->data.sectors_remaining == 0u) {
        ibmpc_hardware_chips_hdc_complete(hdc, LIB_TRUE);
        return;
    }
    if (!ibmpc_hardware_chips_hdc_advance_sector(hdc)) return;
    hdc->data.data_index = 0u;
    lib_memory_set(&hdc->data.record, 0, sizeof(hdc->data.record));
    hdc->data.phase = IBMPC_HARDWARE_CHIPS_HDC_PHASE_DATA_WRITE;
    hdc->data.status = IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC |
        IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRQ;
    ibmpc_hardware_chips_hdc_raise_irq(hdc);
}

void ibmpc_hardware_chips_hdc_schedule_service(ibmpc_hardware_chips_hdc_device *hdc,
    lib_u32 service_ticks)
{
    if (hdc == LIB_NULL) return;
    hdc->data.next_service_tick = service_ticks > LIB_UINT64_MAX - hdc->data.elapsed_ticks ?
        LIB_UINT64_MAX : hdc->data.elapsed_ticks + service_ticks;
}

static void ibmpc_hardware_chips_hdc_capture_command(ibmpc_hardware_chips_hdc_device *hdc,
    lib_u8 command)
{
    if (hdc == LIB_NULL || hdc->data.reset_asserted ||
        !ibmpc_hardware_chips_hdc_task_file_is_writable(hdc)) return;
    hdc->data.pending_command = command;
    hdc->data.pending_features = hdc->data.features;
    hdc->data.pending_sector_count = hdc->data.sector_count;
    hdc->data.pending_sector_number = hdc->data.sector_number;
    hdc->data.pending_cylinder_low = hdc->data.cylinder_low;
    hdc->data.pending_cylinder_high = hdc->data.cylinder_high;
    hdc->data.pending_drive_head = hdc->data.drive_head;
    hdc->data.error = 0u;
    ibmpc_hardware_chips_hdc_clear_irq(hdc);
    hdc->data.phase = IBMPC_HARDWARE_CHIPS_HDC_PHASE_PENDING_COMMAND;
    hdc->data.status = IBMPC_HARDWARE_CHIPS_HDC_STATUS_BSY;
    ibmpc_hardware_chips_hdc_schedule_service(hdc, hdc->config.command_ticks);
}

static lib_u32 ibmpc_hardware_chips_hdc_count(const ibmpc_hardware_chips_hdc_device *hdc)
{
    lib_u32 count = hdc->data.sector_count;
    if (!hdc->data.extended) return count ? count : 256u;
    count |= (lib_u32)hdc->data.high_count << 8u;
    return count ? count : 65536u;
}

static void ibmpc_hardware_chips_hdc_begin_read(ibmpc_hardware_chips_hdc_device *hdc)
{
    if (!ibmpc_hardware_chips_hdc_load_sector(hdc)) return;
    hdc->data.phase = IBMPC_HARDWARE_CHIPS_HDC_PHASE_DATA_READ;
    hdc->data.sectors_remaining = ibmpc_hardware_chips_hdc_count(hdc);
    hdc->data.data_index = 0u;
    hdc->data.status = IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC |
        IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRQ | (hdc->data.status &
            (IBMPC_HARDWARE_CHIPS_HDC_ECC_CORRECTED | IBMPC_HARDWARE_CHIPS_HDC_STATUS_ERR));
    ibmpc_hardware_chips_hdc_raise_irq(hdc);
}

static void ibmpc_hardware_chips_hdc_begin_write(ibmpc_hardware_chips_hdc_device *hdc)
{
    lib_u64 sector;

    if (!ibmpc_hardware_chips_hdc_resolve_sector(hdc, LIB_TRUE, &sector, LIB_NULL)) return;
    hdc->data.phase = IBMPC_HARDWARE_CHIPS_HDC_PHASE_DATA_WRITE;
    hdc->data.sectors_remaining = ibmpc_hardware_chips_hdc_count(hdc);
    hdc->data.data_index = 0u;
    hdc->data.record.ecc_present = LIB_FALSE;
    hdc->data.status = IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC |
        IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRQ;
    /* The first write buffer is exposed through DRQ, not completion IRQ. */
}

static void ibmpc_hardware_chips_hdc_verify_sectors(ibmpc_hardware_chips_hdc_device *hdc)
{
    hdc->data.sectors_remaining = ibmpc_hardware_chips_hdc_count(hdc);
    while (hdc->data.sectors_remaining != 0u) {
        if (!ibmpc_hardware_chips_hdc_load_sector(hdc)) return;
        ibmpc_hardware_chips_hdc_complete_data_sectors(hdc, 1u);
        if (hdc->data.sectors_remaining != 0u && !ibmpc_hardware_chips_hdc_advance_sector(hdc)) return;
    }
    ibmpc_hardware_chips_hdc_complete(hdc, LIB_TRUE);
}

void ibmpc_hardware_chips_hdc_begin_format(ibmpc_hardware_chips_hdc_device *hdc)
{
    ibmpc_hardware_chips_hdc_medium info;
    ibmpc_hardware_chips_hdc_record_result result;

    if (!ibmpc_hardware_chips_hdc_media_info(hdc, &info, &result) || !info.present || info.read_only) {
        ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT);
        return;
    }
    hdc->data.phase = IBMPC_HARDWARE_CHIPS_HDC_PHASE_DATA_WRITE;
    hdc->data.sectors_remaining = 0u;
    hdc->data.data_index = 0u;
    hdc->data.record.ecc_present = LIB_FALSE;
    hdc->data.status = IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC | IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRQ;
}

static void ibmpc_hardware_chips_hdc_format_track(ibmpc_hardware_chips_hdc_device *hdc)
{
    const lib_u8 unit = (hdc->data.pending_drive_head >> 4u) & 1u;
    const lib_u8 head = hdc->data.pending_drive_head &
        ((hdc->data.device_control & 0x08u) != 0u ? 0x0fu : 0x07u);
    const lib_u16 cylinder = (lib_u16)hdc->data.pending_cylinder_low |
        ((lib_u16)hdc->data.pending_cylinder_high << 8u);
    ibmpc_hardware_chips_hdc_medium info = {0};
    ibmpc_hardware_chips_hdc_geometry geometry;
    ibmpc_hardware_chips_hdc_record_result result;
    ibmpc_hardware_chips_hdc_track track = {.sector_count = hdc->data.pending_sector_count,
        .fill_payload = LIB_TRUE};
    lib_bool seen[256] = {0};

    result = hdc->connect.query == LIB_NULL ? IBMPC_HARDWARE_CHIPS_HDC_RECORD_ABSENT :
        hdc->connect.query(hdc->connect.context, unit, &info);
    if (result != IBMPC_HARDWARE_CHIPS_HDC_RECORD_OK || !info.present || info.read_only) {
        ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT);
        return;
    }
    geometry = ibmpc_hardware_chips_hdc_address_geometry(hdc, &info, unit);
    if (!info.geometry_known || info.geometry.bytes_per_sector != 512u ||
        track.sector_count == 0u || track.sector_count != geometry.sectors_per_track ||
        cylinder >= geometry.cylinders || head >= geometry.heads) {
        ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND);
        return;
    }
    track.first_sector = ((lib_u64)cylinder * geometry.heads + head) * geometry.sectors_per_track;
    if (track.first_sector >= info.geometry.logical_sector_count ||
        track.sector_count > info.geometry.logical_sector_count - track.first_sector) {
        ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND);
        return;
    }
    for (lib_u32 index = 0u; index < track.sector_count; ++index) {
        const lib_u8 flag = hdc->data.record.data[index * 2u];
        const lib_u8 id = hdc->data.record.data[index * 2u + 1u];
        if ((flag != 0u && flag != 0x80u) || id == 0u ||
            id > track.sector_count || seen[id - 1u]) {
            ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT);
            return;
        }
        seen[id - 1u] = LIB_TRUE;
        track.ids[index] = id - 1u;
        track.bad[index] = flag == 0x80u;
    }
    result = hdc->connect.format_track == LIB_NULL ? IBMPC_HARDWARE_CHIPS_HDC_RECORD_FAILURE :
        hdc->connect.format_track(hdc->connect.context, unit, &track);
    if (result != IBMPC_HARDWARE_CHIPS_HDC_RECORD_OK) {
        ibmpc_hardware_chips_hdc_fail(hdc, result == IBMPC_HARDWARE_CHIPS_HDC_RECORD_RANGE ?
            IBMPC_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND : IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT);
        return;
    }
    ibmpc_hardware_chips_hdc_complete(hdc, LIB_TRUE);
}

static void ibmpc_hardware_chips_hdc_transfer_mode(ibmpc_hardware_chips_hdc_device *hdc)
{
    const lib_u8 mode = hdc->data.sector_count;
    if (hdc->data.features != 3u || !(mode <= 1u ||
            (mode >= 8u && mode <= 12u) || (mode >= 0x20u && mode <= 0x22u))) {
        ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT);
        return;
    }
    hdc->data.multiword_dma = mode >= 0x20u ? (lib_u8)(1u << (mode - 0x20u)) : 0u;
    ibmpc_hardware_chips_hdc_complete(hdc, LIB_TRUE);
}

/* EXT consumes the previous and current bytes of each task register.
 * Reject invalid spans before the first write, including a 48-bit carry. */
static void ibmpc_hardware_chips_hdc_extended_command(ibmpc_hardware_chips_hdc_device *hdc, lib_u8 command)
{
    ibmpc_hardware_chips_hdc_medium info;
    ibmpc_hardware_chips_hdc_record_result result;
    if (!ibmpc_hardware_chips_hdc_media_info(hdc, &info, &result) || !info.present) {
        ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT);
        return;
    }
    if (command == 0xe7u || command == 0xeau) {
        /* Synchronous write-through. No cached sector awaits dispatch. */
        ibmpc_hardware_chips_hdc_complete(hdc, LIB_TRUE);
        return;
    }
    const lib_u64 start = ibmpc_hardware_chips_hdc_lba(hdc);
    const lib_u64 capacity = ibmpc_hardware_chips_hdc_sector_capacity(&info);
    const lib_u32 count = ibmpc_hardware_chips_hdc_count(hdc);
    if (!ibmpc_hardware_chips_hdc_lba_mode(hdc) || start >= capacity ||
        count > capacity - start || count > ((lib_u64)1u << 48u) - start) {
        ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND);
        return;
    }
    switch (command) {
    case 0x24u: ibmpc_hardware_chips_hdc_begin_read(hdc); break;
    case 0x34u: ibmpc_hardware_chips_hdc_begin_write(hdc); break;
    case 0x42u: ibmpc_hardware_chips_hdc_verify_sectors(hdc); break;
    default:
        if (!hdc->config.ata_dma) {
            ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT);
            return;
        }
        hdc->data.sectors_remaining = count;
        hdc->data.phase = IBMPC_HARDWARE_CHIPS_HDC_PHASE_ATA_DMA;
    }
}

static void ibmpc_hardware_chips_hdc_execute_command(ibmpc_hardware_chips_hdc_device *hdc, lib_u8 command)
{
    if (hdc == LIB_NULL) return;
    hdc->data.last_command = command;
    ++hdc->data.command_count;
    hdc->data.extended = hdc->config.lba48_supported &&
        (command == 0x24u || command == 0x25u || command == 0x34u ||
            command == 0x35u || command == 0x42u);
    if (hdc->data.extended || (hdc->config.lba48_supported &&
            (command == 0xe7u || command == 0xeau))) {
        ibmpc_hardware_chips_hdc_extended_command(hdc, command);
        return;
    }
    if (ibmpc_hardware_chips_hdc_is_ata_pio(hdc) && command == IBMPC_HARDWARE_CHIPS_HDC_COMMAND_EXECUTE_DIAGNOSTICS) {
        ibmpc_hardware_chips_hdc_medium info;
        ibmpc_hardware_chips_hdc_record_result result;
        if (!ibmpc_hardware_chips_hdc_media_info(hdc, &info, &result) || !info.present) {
            ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT);
            return;
        }
        hdc->data.error = IBMPC_HARDWARE_CHIPS_HDC_ERROR_DIAGNOSTIC_OK;
        ibmpc_hardware_chips_hdc_complete(hdc, LIB_TRUE);
        return;
    }
    if ((!ibmpc_hardware_chips_hdc_is_ata_pio(hdc) && !ibmpc_hardware_chips_hdc_is_ibm_wd1003(hdc) &&
            !ibmpc_hardware_chips_hdc_selected_master(hdc)) ||
        (!ibmpc_hardware_chips_hdc_is_ibm_wd1003(hdc) &&
            (hdc->data.drive_head & 0x40u) != 0u &&
            !hdc->config.lba28_supported)) {
        ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT);
        return;
    }
    if (hdc->config.ata_dma) {
        if (command == 0xefu) {
            ibmpc_hardware_chips_hdc_transfer_mode(hdc);
            return;
        }
        if (command == IBMPC_HARDWARE_CHIPS_HDC_COMMAND_READ_DMA || command == IBMPC_HARDWARE_CHIPS_HDC_COMMAND_WRITE_DMA) {
            hdc->data.sectors_remaining = ibmpc_hardware_chips_hdc_count(hdc);
            hdc->data.phase = IBMPC_HARDWARE_CHIPS_HDC_PHASE_ATA_DMA;
            return;
        }
    }
    if (ibmpc_hardware_chips_hdc_command_is_read(hdc, command)) {
        ibmpc_hardware_chips_hdc_begin_read(hdc);
        return;
    }
    if (ibmpc_hardware_chips_hdc_command_is_write(hdc, command)) {
        ibmpc_hardware_chips_hdc_begin_write(hdc);
        return;
    }
    if ((command & 0xfeu) == IBMPC_HARDWARE_CHIPS_HDC_COMMAND_VERIFY_SECTORS) {
        ibmpc_hardware_chips_hdc_verify_sectors(hdc);
        return;
    }
    if (command == IBMPC_HARDWARE_CHIPS_HDC_COMMAND_INITIALIZE_DRIVE_PARAMETERS) {
        const lib_u8 unit = ibmpc_hardware_chips_hdc_selected_unit(hdc);
        const lib_u8 heads = (hdc->data.drive_head & 0x0fu) + 1u;
        const lib_bool ata = hdc->config.protocol == IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO;
        ibmpc_hardware_chips_hdc_medium info;
        ibmpc_hardware_chips_hdc_record_result result;
        if (hdc->data.sector_count == 0u || (ata &&
            (!ibmpc_hardware_chips_hdc_media_info(hdc, &info, &result) || !info.present ||
                info.geometry.logical_sector_count <
                    (lib_u32)heads * hdc->data.sector_count))) {
            if (ata) {
                hdc->data.drive_heads[unit] = heads;
                hdc->data.drive_sectors_per_track[unit] = 0u;
            }
            ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT);
            return;
        }
        hdc->data.drive_heads[unit] = heads;
        hdc->data.drive_sectors_per_track[unit] = hdc->data.sector_count;
        ibmpc_hardware_chips_hdc_complete(hdc, LIB_TRUE);
        return;
    }
    if (ibmpc_hardware_chips_hdc_is_ata_pio(hdc) &&
        (command & IBMPC_HARDWARE_CHIPS_HDC_COMMAND_RECALIBRATE_MASK) == IBMPC_HARDWARE_CHIPS_HDC_COMMAND_RECALIBRATE_VALUE) {
        ibmpc_hardware_chips_hdc_medium info;
        ibmpc_hardware_chips_hdc_record_result result;
        if (!ibmpc_hardware_chips_hdc_media_info(hdc, &info, &result) || !info.present) {
            ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT);
            return;
        }
        hdc->data.cylinder_low = 0u;
        hdc->data.cylinder_high = 0u;
        hdc->data.sector_number = (hdc->data.drive_head & 0x40u) != 0u ? 0u : 1u;
        hdc->data.drive_head &= 0xf0u;
        ibmpc_hardware_chips_hdc_complete(hdc, LIB_TRUE);
        return;
    }
    if (ibmpc_hardware_chips_hdc_is_ibm_wd1003(hdc)) {
        hdc->config.extension->command(hdc, command);
        return;
        return;
    }
    if (command == IBMPC_HARDWARE_CHIPS_HDC_COMMAND_IDENTIFY_DEVICE) {
        ibmpc_hardware_chips_hdc_identify(hdc);
    } else {
        ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT);
    }
}

static void ibmpc_hardware_chips_hdc_finish_read(ibmpc_hardware_chips_hdc_device *hdc)
{
    if (hdc->data.data_index == ibmpc_hardware_chips_hdc_transfer_size(hdc)) {
        hdc->data.phase = IBMPC_HARDWARE_CHIPS_HDC_PHASE_PENDING_READ_SECTOR;
        hdc->data.status = IBMPC_HARDWARE_CHIPS_HDC_STATUS_BSY;
        const lib_bool polled = hdc->config.immediate_polled_read &&
            (hdc->data.device_control & IBMPC_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_NIEN) &&
            ibmpc_hardware_chips_hdc_is_ata_pio(hdc) && ibmpc_hardware_chips_hdc_command_is_read(hdc, hdc->data.last_command);
        ibmpc_hardware_chips_hdc_schedule_service(hdc, polled ? 0u : hdc->config.next_sector_ticks);
    }
}

lib_bool ibmpc_hardware_chips_hdc_read_words(ibmpc_hardware_chips_hdc_device *hdc, lib_u8 *destination, lib_u32 count)
{
    if (!ibmpc_hardware_chips_hdc_is_ata_pio(hdc) || hdc->data.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_DATA_READ ||
        !ibmpc_hardware_chips_hdc_command_is_read(hdc, hdc->data.last_command) ||
        ibmpc_hardware_chips_hdc_transfer_size(hdc) != sizeof(hdc->data.record.data) ||
        hdc->data.data_index || count != sizeof(hdc->data.record.data) / 2u)
        return LIB_FALSE;
    lib_memory_copy(destination, hdc->data.record.data, sizeof(hdc->data.record.data));
    hdc->data.data_index = sizeof(hdc->data.record.data);
    ibmpc_hardware_chips_hdc_finish_read(hdc);
    return LIB_TRUE;
}

lib_status ibmpc_hardware_chips_hdc_read(ibmpc_hardware_chips_hdc_device *hdc, ibmpc_hardware_chips_hdc_register reg,
    lib_u32 *out_value)
{
    lib_u16 word;

    if (hdc == LIB_NULL || out_value == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_value = 0u;
    if (ibmpc_hardware_chips_hdc_is_xebec_xt(hdc)) return hdc->config.extension->read(hdc, reg, out_value);
    if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DATA) {
        if (hdc->data.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_DATA_READ ||
            hdc->data.data_index >= ibmpc_hardware_chips_hdc_transfer_size(hdc)) {
            return LIB_STATUS_OK;
        }
        if (hdc->data.data_index < sizeof(hdc->data.record.data)) {
            lib_memory_copy(&word, &hdc->data.record.data[hdc->data.data_index], sizeof(word));
            hdc->data.data_index = (lib_u16)(hdc->data.data_index + sizeof(word));
        } else {
            word = hdc->data.record.ecc[hdc->data.data_index - sizeof(hdc->data.record.data)];
            ++hdc->data.data_index;
        }
        *out_value = word;
        ibmpc_hardware_chips_hdc_finish_read(hdc);
        return LIB_STATUS_OK;
    }
    const lib_bool hob = hdc->config.lba48_supported && (hdc->data.device_control & 0x80u);
    if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_ERROR_FEATURES) {
        *out_value = hob ? hdc->data.high_features : hdc->data.error;
    } else if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT) {
        *out_value = hob ? hdc->data.high_count : hdc->data.sector_count;
    } else if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_NUMBER) {
        *out_value = hob ? hdc->data.lba_24 : hdc->data.sector_number;
    } else if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_LOW) {
        *out_value = hob ? hdc->data.lba_32 : hdc->data.cylinder_low;
    } else if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_HIGH) {
        *out_value = hob ? hdc->data.lba_40 : hdc->data.cylinder_high;
    } else if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DRIVE_HEAD) {
        *out_value = hdc->data.drive_head;
    } else if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND) {
        *out_value = hdc->data.status;
        ibmpc_hardware_chips_hdc_clear_irq(hdc);
    } else if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL) {
        if (ibmpc_hardware_chips_hdc_is_ibm_wd1003(hdc)) return LIB_STATUS_UNSUPPORTED;
        *out_value = hdc->data.status;
    } else {
        return LIB_STATUS_UNSUPPORTED;
    }
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_chips_hdc_write(ibmpc_hardware_chips_hdc_device *hdc, ibmpc_hardware_chips_hdc_register reg,
    lib_u32 value)
{

    if (hdc == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (ibmpc_hardware_chips_hdc_is_xebec_xt(hdc)) return hdc->config.extension->write(hdc, reg, value);
    if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DATA) {
        lib_u16 word = (lib_u16)value;
        if (hdc->data.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_DATA_WRITE ||
            hdc->data.data_index >= ibmpc_hardware_chips_hdc_transfer_size(hdc)) {
            return LIB_STATUS_OK;
        }
        if (hdc->data.data_index < sizeof(hdc->data.record.data)) {
            lib_memory_copy(&hdc->data.record.data[hdc->data.data_index], &word, sizeof(word));
            hdc->data.data_index = (lib_u16)(hdc->data.data_index + sizeof(word));
        } else {
            hdc->data.record.ecc[hdc->data.data_index - sizeof(hdc->data.record.data)] = (lib_u8)value;
            ++hdc->data.data_index;
        }
        if (hdc->data.data_index == ibmpc_hardware_chips_hdc_transfer_size(hdc)) {
            hdc->data.record.ecc_present = ibmpc_hardware_chips_hdc_command_is_long(hdc, hdc->data.last_command);
            hdc->data.phase = IBMPC_HARDWARE_CHIPS_HDC_PHASE_PENDING_WRITE_SECTOR;
            hdc->data.status = IBMPC_HARDWARE_CHIPS_HDC_STATUS_BSY;
            ibmpc_hardware_chips_hdc_schedule_service(hdc,
                hdc->config.next_sector_ticks);
        }
        return LIB_STATUS_OK;
    }
    if (hdc->config.lba48_supported && reg != IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL)
        hdc->data.device_control &= 0x7fu;
    if (!ibmpc_hardware_chips_hdc_task_file_is_writable(hdc) &&
        (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_ERROR_FEATURES ||
            reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT ||
            reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_NUMBER ||
            reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_LOW ||
            reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_HIGH ||
            reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DRIVE_HEAD)) return LIB_STATUS_OK;
    if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_ERROR_FEATURES) {
        if (hdc->config.lba48_supported) hdc->data.high_features = hdc->data.features;
        hdc->data.features = (lib_u8)value;
    } else if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT) {
        if (hdc->config.lba48_supported) hdc->data.high_count = hdc->data.sector_count;
        hdc->data.sector_count = (lib_u8)value;
    } else if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_NUMBER) {
        if (hdc->config.lba48_supported) hdc->data.lba_24 = hdc->data.sector_number;
        hdc->data.sector_number = (lib_u8)value;
    } else if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_LOW) {
        if (hdc->config.lba48_supported) hdc->data.lba_32 = hdc->data.cylinder_low;
        hdc->data.cylinder_low = (lib_u8)value;
    } else if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_HIGH) {
        if (hdc->config.lba48_supported) hdc->data.lba_40 = hdc->data.cylinder_high;
        hdc->data.cylinder_high = (lib_u8)value;
    } else if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DRIVE_HEAD) {
        hdc->data.drive_head = (lib_u8)value;
    } else if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND) {
        ibmpc_hardware_chips_hdc_capture_command(hdc, (lib_u8)value);
    } else if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL) {
        lib_u8 device_control = (lib_u8)value;
        lib_u8 reset_asserted = (device_control &
            IBMPC_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_SRST) != 0u;

        hdc->data.device_control = device_control;
        ibmpc_hardware_chips_hdc_sync_irq(hdc);
        if (reset_asserted && !hdc->data.reset_asserted) {
            hdc->data.reset_asserted = LIB_TRUE;
            hdc->data.phase = IBMPC_HARDWARE_CHIPS_HDC_PHASE_IDLE;
            hdc->data.data_index = 0u;
            hdc->data.sectors_remaining = 0u;
            hdc->data.error = 0u;
            hdc->data.status = IBMPC_HARDWARE_CHIPS_HDC_STATUS_BSY;
            ibmpc_hardware_chips_hdc_clear_irq(hdc);
        } else if (!reset_asserted && hdc->data.reset_asserted) {
            ibmpc_hardware_chips_hdc_reset_controller(hdc);
            hdc->data.device_control = device_control;
        }
    } else {
        return LIB_STATUS_UNSUPPORTED;
    }
    return LIB_STATUS_OK;
}



lib_status ibmpc_hardware_chips_hdc_create(const ibmpc_hardware_chips_hdc_config *config,
    const ibmpc_hardware_chips_hdc_connection *connection, ibmpc_hardware_chips_hdc_device **out_hdc)
{
    ibmpc_hardware_chips_hdc_device *hdc;

    if (out_hdc == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_hdc = LIB_NULL;
    if (config == LIB_NULL || connection == LIB_NULL ||
        (config->lba48_supported && (!config->lba28_supported ||
            config->protocol != IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO)) ||
        (config->ata_dma && config->protocol != IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO) ||
        (config->protocol != IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO &&
            (config->extension == LIB_NULL || config->extension->protocol != config->protocol)))
        return LIB_STATUS_INVALID_ARGUMENT;
    hdc = lib_allocate_zero(1u, sizeof(*hdc));
    if (hdc == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    hdc->config = *config;
    hdc->connect = *connection;
    ibmpc_hardware_chips_hdc_reset(hdc);
    *out_hdc = hdc;
    return LIB_STATUS_OK;
}

static void ibmpc_hardware_chips_hdc_reset_controller(ibmpc_hardware_chips_hdc_device *hdc)
{
    lib_u64 now;

    if (hdc == LIB_NULL) return;
    now = hdc->data.elapsed_ticks;
    lib_memory_set(&hdc->data, 0, sizeof(hdc->data));
    hdc->data.elapsed_ticks = now;
    /* The DMA-equipped drive defaults to multiword mode 2 at power-on
     * and on SRST. PIO-only profiles retain zero in IDENTIFY word 63. */
    if (hdc->config.ata_dma) hdc->data.multiword_dma = 4u;
    if (ibmpc_hardware_chips_hdc_is_xebec_xt(hdc)) hdc->config.extension->reset(hdc);
    ibmpc_hardware_chips_hdc_clear_irq(hdc);
    hdc->data.error = IBMPC_HARDWARE_CHIPS_HDC_ERROR_DIAGNOSTIC_OK;
    hdc->data.sector_count = 1u;
    hdc->data.sector_number = 1u;
    hdc->data.status = IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC;
}

void ibmpc_hardware_chips_hdc_reset(ibmpc_hardware_chips_hdc_device *hdc)
{
    if (hdc == LIB_NULL) return;
    hdc->data.elapsed_ticks = 0u;
    ibmpc_hardware_chips_hdc_reset_controller(hdc);
    if (ibmpc_hardware_chips_hdc_is_ata_pio(hdc)) {
        hdc->data.cylinder_low = hdc->config.ata_power_on_cylinder_low;
        hdc->data.cylinder_high = hdc->config.ata_power_on_cylinder_high;
    }
}

/* Keep command processing off the idle advance stack. */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((noinline))
#endif
static void ibmpc_hardware_chips_hdc_service(ibmpc_hardware_chips_hdc_device *hdc)
{
    hdc->data.next_service_tick = 0u;
    if (ibmpc_hardware_chips_hdc_is_xebec_xt(hdc) &&
        hdc->xebec.phase == IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_PENDING_COMMAND) {
        hdc->config.extension->service(hdc);
    } else if (hdc->data.phase == IBMPC_HARDWARE_CHIPS_HDC_PHASE_PENDING_COMMAND) {
        hdc->data.features = hdc->data.pending_features;
        hdc->data.sector_count = hdc->data.pending_sector_count;
        hdc->data.sector_number = hdc->data.pending_sector_number;
        hdc->data.cylinder_low = hdc->data.pending_cylinder_low;
        hdc->data.cylinder_high = hdc->data.pending_cylinder_high;
        hdc->data.drive_head = hdc->data.pending_drive_head;
        ibmpc_hardware_chips_hdc_execute_command(hdc, hdc->data.pending_command);
    } else if (hdc->data.phase == IBMPC_HARDWARE_CHIPS_HDC_PHASE_PENDING_READ_SECTOR) {
        ibmpc_hardware_chips_hdc_next_read_sector(hdc);
    } else if (hdc->data.phase == IBMPC_HARDWARE_CHIPS_HDC_PHASE_PENDING_WRITE_SECTOR) {
        if (hdc->data.last_command == IBMPC_HARDWARE_CHIPS_HDC_COMMAND_FORMAT_TRACK)
            ibmpc_hardware_chips_hdc_format_track(hdc);
        else ibmpc_hardware_chips_hdc_next_write_sector(hdc);
    }
}

void ibmpc_hardware_chips_hdc_advance_at(ibmpc_hardware_chips_hdc_device *hdc, lib_u64 now)
{
    if (hdc == LIB_NULL || now < hdc->data.elapsed_ticks) return;
    hdc->data.elapsed_ticks = now;
    if (now < hdc->data.next_service_tick) return;
    /* A zero-delay command can be due at tick zero on either protocol. */
    if (hdc->data.next_service_tick == 0u &&
        hdc->data.phase == IBMPC_HARDWARE_CHIPS_HDC_PHASE_IDLE &&
        hdc->xebec.phase != IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_PENDING_COMMAND) return;
    ibmpc_hardware_chips_hdc_service(hdc);
}

lib_status ibmpc_hardware_chips_hdc_next_due_tick(const ibmpc_hardware_chips_hdc_device *hdc,
    lib_u64 *out_due_tick)
{
    if (hdc == LIB_NULL || out_due_tick == LIB_NULL) return LIB_STATUS_INVALID_STATE;
    if (ibmpc_hardware_chips_hdc_is_xebec_xt(hdc)) {
        if (hdc->xebec.phase != IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_PENDING_COMMAND)
            return LIB_STATUS_INVALID_STATE;
    } else if (hdc->data.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_PENDING_COMMAND &&
        hdc->data.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_PENDING_READ_SECTOR &&
        hdc->data.phase != IBMPC_HARDWARE_CHIPS_HDC_PHASE_PENDING_WRITE_SECTOR) {
        return LIB_STATUS_INVALID_STATE;
    }
    *out_due_tick = hdc->data.next_service_tick;
    return LIB_STATUS_OK;
}

void ibmpc_hardware_chips_hdc_destroy(ibmpc_hardware_chips_hdc_device *hdc)
{
    if (hdc == LIB_NULL) return;
    if (hdc->connect.irq != LIB_NULL) hdc->connect.irq(hdc->connect.context, LIB_FALSE);
    if (hdc->connect.drq != LIB_NULL) hdc->connect.drq(hdc->connect.context, LIB_FALSE);
    lib_release(hdc);
}

lib_bool ibmpc_hardware_chips_hdc_irq_pending(const ibmpc_hardware_chips_hdc_device *hdc)
{
    return hdc != LIB_NULL && hdc->data.irq_pending &&
        (!ibmpc_hardware_chips_hdc_is_xebec_xt(hdc) ||
            (hdc->xebec.mask_pattern & IBMPC_HARDWARE_CHIPS_HDC_XEBEC_MASK_IRQ_ENABLE) != 0u) &&
        (hdc->data.device_control & IBMPC_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_NIEN) == 0u;
}


lib_status ibmpc_hardware_chips_hdc_capture(const ibmpc_hardware_chips_hdc_device *hdc, ibmpc_hardware_chips_hdc_observation *out)
{
    if (hdc == LIB_NULL || out == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out = (ibmpc_hardware_chips_hdc_observation){
        .elapsed_ticks = hdc->data.elapsed_ticks,
        .next_service_tick = hdc->data.next_service_tick,
        .command_count = hdc->data.command_count,
        .step_rate_ticks = hdc->data.step_rate_ticks,
        .data_index = hdc->data.data_index,
        .sectors_remaining = hdc->data.sectors_remaining,
        .step_pulse_limit = hdc->data.step_pulse_limit,
        .phase = (lib_u8)hdc->data.phase, .status = hdc->data.status,
        .error = hdc->data.error, .last_command = hdc->data.last_command,
        .sector_count = hdc->data.sector_count, .sector_number = hdc->data.sector_number,
        .cylinder_low = hdc->data.cylinder_low, .cylinder_high = hdc->data.cylinder_high,
        .drive_head = hdc->data.drive_head, .fixed_disk_register = hdc->data.device_control & 0x08u,
        .step_rate_selector = hdc->data.step_rate_selector, .irq_pending = hdc->data.irq_pending,
        .xebec_phase = (lib_u8)hdc->xebec.phase, .xebec_dcb_count = hdc->xebec.dcb_count,
        .xebec_mask = hdc->xebec.mask_pattern
    };
    lib_memory_copy(out->xebec_initialize, hdc->xebec.initialize, sizeof(out->xebec_initialize));
    return LIB_STATUS_OK;
}
