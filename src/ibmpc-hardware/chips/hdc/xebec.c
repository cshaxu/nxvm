#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/chips/hdc/hdc.h"

#define IBMPC_HARDWARE_CHIPS_HDC_XEBEC_MASK_DMA_ENABLE 0x01u
static void ibmpc_hardware_chips_hdc_xebec_reset(ibmpc_hardware_chips_hdc_device *hdc)
{
    if (hdc == LIB_NULL) return;
    if (hdc->connect.drq != LIB_NULL)
        hdc->connect.drq(hdc->connect.context, LIB_FALSE);
    lib_memory_set(&hdc->xebec, 0, sizeof(hdc->xebec));
    hdc->xebec.ecc_limit = 11u;
    hdc->xebec.phase = IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_IDLE;
    ibmpc_hardware_chips_hdc_clear_irq(hdc);
}

static void ibmpc_hardware_chips_hdc_xebec_response(ibmpc_hardware_chips_hdc_device *hdc,
    lib_u8 status, const lib_u8 *sense)
{
    lib_u8 drive;

    if (hdc == LIB_NULL) return;
    drive = (hdc->xebec.dcb[1] >> 5u) & 1u;
    hdc->xebec.response[0] = (lib_u8)((drive << 5u) | status);
    hdc->xebec.response_count = 1u;
    hdc->xebec.response_index = 0u;
    if ((status & 0x02u) != 0u && sense != LIB_NULL) {
        lib_memory_copy(hdc->xebec.last_sense, sense, sizeof(hdc->xebec.last_sense));
    }
    hdc->xebec.phase = IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_RESPONSE;
    ibmpc_hardware_chips_hdc_raise_irq(hdc);
}

static void ibmpc_hardware_chips_hdc_xebec_request_dma(ibmpc_hardware_chips_hdc_device *hdc)
{
    if (hdc != LIB_NULL && hdc->connect.drq != LIB_NULL)
        hdc->connect.drq(hdc->connect.context, LIB_TRUE);
}

static void ibmpc_hardware_chips_hdc_xebec_release_dma(ibmpc_hardware_chips_hdc_device *hdc)
{
    if (hdc != LIB_NULL && hdc->connect.drq != LIB_NULL)
        hdc->connect.drq(hdc->connect.context, LIB_FALSE);
}

static void ibmpc_hardware_chips_hdc_xebec_sync_dma_request(ibmpc_hardware_chips_hdc_device *hdc)
{
    if (hdc == LIB_NULL) return;
    if ((hdc->xebec.mask_pattern & IBMPC_HARDWARE_CHIPS_HDC_XEBEC_MASK_DMA_ENABLE) != 0u &&
        (hdc->xebec.phase == IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_DMA_READ ||
            hdc->xebec.phase == IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_DMA_WRITE)) {
        ibmpc_hardware_chips_hdc_xebec_request_dma(hdc);
    } else {
        ibmpc_hardware_chips_hdc_xebec_release_dma(hdc);
    }
}

static ibmpc_hardware_chips_hdc_geometry ibmpc_hardware_chips_hdc_xebec_address_geometry(const ibmpc_hardware_chips_hdc_device *hdc)
{
    ibmpc_hardware_chips_hdc_geometry geometry = hdc->config.xebec_geometry;
    if (hdc->xebec.cylinders != 0u) {
        geometry.cylinders = hdc->xebec.cylinders;
        geometry.heads = hdc->xebec.heads;
    }
    return geometry;
}

static lib_i32 ibmpc_hardware_chips_hdc_xebec_sector(const ibmpc_hardware_chips_hdc_device *hdc,
    lib_u64 *out_sector)
{
    ibmpc_hardware_chips_hdc_geometry geometry;
    lib_u16 cylinder;
    lib_u8 head;
    lib_u8 sector;

    if (hdc == LIB_NULL || out_sector == LIB_NULL) return 0;
    geometry = ibmpc_hardware_chips_hdc_xebec_address_geometry(hdc);
    cylinder = (lib_u16)hdc->xebec.dcb[3] |
        ((lib_u16)(hdc->xebec.dcb[2] & 0xc0u) << 2u);
    head = hdc->xebec.dcb[1] & 0x1fu;
    sector = hdc->xebec.dcb[2] & 0x3fu;
    if (geometry.cylinders > 1024u || geometry.heads > 32u ||
        geometry.sectors_per_track > 64u ||
        cylinder >= geometry.cylinders || head >= geometry.heads ||
        sector >= geometry.sectors_per_track ||
        cylinder >= hdc->config.xebec_geometry.cylinders ||
        head >= hdc->config.xebec_geometry.heads) return 0;
    /* Programmed limits do not resize the physical recording channel. */
    *out_sector = ((lib_u64)cylinder * hdc->config.xebec_geometry.heads + head) *
        geometry.sectors_per_track + sector;
    return 1;
}

static lib_u8 ibmpc_hardware_chips_hdc_xebec_prepare_sector(const ibmpc_hardware_chips_hdc_device *hdc,
    lib_bool write_to_media, lib_u64 *out_sector)
{
    ibmpc_hardware_chips_hdc_medium info;
    ibmpc_hardware_chips_hdc_record_result result;
    const ibmpc_hardware_chips_hdc_geometry *expected = &hdc->config.xebec_geometry;

    lib_memory_set(&info, 0, sizeof(info));
    result = hdc->connect.query == LIB_NULL ? IBMPC_HARDWARE_CHIPS_HDC_RECORD_ABSENT :
        hdc->connect.query(hdc->connect.context, (hdc->xebec.dcb[1] >> 5u) & 1u, &info);
    if (result != IBMPC_HARDWARE_CHIPS_HDC_RECORD_OK || !info.present) return 0x04u;
    if (!info.geometry_known ||
        info.geometry.logical_sector_count != expected->logical_sector_count ||
        info.geometry.bytes_per_sector != sizeof(hdc->data.record.data) ||
        info.geometry.cylinders != expected->cylinders ||
        info.geometry.heads != expected->heads ||
        info.geometry.sectors_per_track != expected->sectors_per_track ||
        !ibmpc_hardware_chips_hdc_xebec_sector(hdc, out_sector) ||
        *out_sector >= info.geometry.logical_sector_count) return 0x21u;
    return write_to_media && info.read_only ? 0x03u : 0u;
}

static lib_u8 ibmpc_hardware_chips_hdc_xebec_transfer_sector(ibmpc_hardware_chips_hdc_device *hdc,
    lib_bool write_to_media)
{
    lib_u64 sector;
    lib_u8 error = ibmpc_hardware_chips_hdc_xebec_prepare_sector(hdc, write_to_media, &sector);
    ibmpc_hardware_chips_hdc_record_result result;
    ibmpc_hardware_chips_hdc_record record = {0};

    if (error != 0u) return error;
    if (write_to_media) {
        record = hdc->data.record;
        if (hdc->xebec.dcb[0] != 0xe6u)
            ibmpc_hardware_chips_hdc_ecc_encode(&record, ibmpc_hardware_chips_hdc_ecc_polynomial(hdc));
        result = hdc->connect.write == LIB_NULL ? IBMPC_HARDWARE_CHIPS_HDC_RECORD_FAILURE :
            hdc->connect.write(hdc->connect.context,
                (hdc->xebec.dcb[1] >> 5u) & 1u, sector, &record);
    } else {
        result = hdc->connect.read == LIB_NULL ? IBMPC_HARDWARE_CHIPS_HDC_RECORD_FAILURE :
            hdc->connect.read(hdc->connect.context,
                (hdc->xebec.dcb[1] >> 5u) & 1u, sector, &record);
        if (result == IBMPC_HARDWARE_CHIPS_HDC_RECORD_OK) {
            lib_u8 burst;
            hdc->data.error = 0u;
            if (hdc->xebec.dcb[0] == 0xe5u) {
                if (!record.ecc_present)
                    ibmpc_hardware_chips_hdc_ecc_encode(&record, ibmpc_hardware_chips_hdc_ecc_polynomial(hdc));
            } else if (!ibmpc_hardware_chips_hdc_ecc_check(&record, ibmpc_hardware_chips_hdc_ecc_polynomial(hdc),
                    hdc->xebec.ecc_limit, &burst)) {
                return 0x11u;
            } else if (burst != 0u) {
                hdc->xebec.corrected_burst = burst;
                hdc->data.error = 0x18u;
            }
            hdc->data.record = record;
        }
    }
    if (result == IBMPC_HARDWARE_CHIPS_HDC_RECORD_OK)
        return !write_to_media ? hdc->data.error : 0u;
    if (result == IBMPC_HARDWARE_CHIPS_HDC_RECORD_ABSENT) return 0x04u;
    if (result == IBMPC_HARDWARE_CHIPS_HDC_RECORD_RANGE) return 0x21u;
    if (result == IBMPC_HARDWARE_CHIPS_HDC_RECORD_BAD_TRACK) return 0x19u;
    /* Provider failures are logical data/write errors, not physical ECC proof. */
    return write_to_media ? 0x03u : 0x11u;
}

static lib_u8 ibmpc_hardware_chips_hdc_xebec_format_track(ibmpc_hardware_chips_hdc_device *hdc)
{
    const ibmpc_hardware_chips_hdc_geometry geometry = ibmpc_hardware_chips_hdc_xebec_address_geometry(hdc);
    const lib_u8 interleave = hdc->xebec.dcb[4];
    ibmpc_hardware_chips_hdc_track track = {0};
    lib_bool occupied[256] = {0};
    lib_u64 sector;
    lib_u32 position = 0u;
    lib_u8 error;
    ibmpc_hardware_chips_hdc_record_result result;

    if (interleave == 0u || interleave > 16u ||
        geometry.cylinders == 0u || geometry.cylinders > 1024u ||
        geometry.heads == 0u || geometry.heads > 32u ||
        geometry.sectors_per_track == 0u || geometry.sectors_per_track > 64u)
        return 0x20u;
    /* Format addresses a whole track; the DCB's sector bits are reserved. */
    hdc->xebec.dcb[2] &= 0xc0u;
    error = ibmpc_hardware_chips_hdc_xebec_prepare_sector(hdc, LIB_TRUE, &sector);
    if (error != 0u) return error;
    track.first_sector = sector;
    track.sector_count = geometry.sectors_per_track;
    /* L2 flat-image fill; ID order and bad flags are installed-lease facts. */
    track.fill_payload = hdc->xebec.dcb[0] != 0x07u;
    for (lib_u32 id = 0u; id < track.sector_count; ++id) {
        while (occupied[position]) position = (position + 1u) % track.sector_count;
        occupied[position] = LIB_TRUE;
        track.ids[position] = (lib_u8)id;
        track.bad[position] = hdc->xebec.dcb[0] == 0x07u;
        position = (position + interleave) % track.sector_count;
    }
    result = hdc->connect.format_track == LIB_NULL ? IBMPC_HARDWARE_CHIPS_HDC_RECORD_FAILURE :
        hdc->connect.format_track(hdc->connect.context,
            (hdc->xebec.dcb[1] >> 5u) & 1u, &track);
    if (result == IBMPC_HARDWARE_CHIPS_HDC_RECORD_OK) return 0u;
    if (result == IBMPC_HARDWARE_CHIPS_HDC_RECORD_ABSENT) return 0x04u;
    if (result == IBMPC_HARDWARE_CHIPS_HDC_RECORD_RANGE) return 0x21u;
    return 0x03u;
}

static lib_u8 ibmpc_hardware_chips_hdc_xebec_format_drive(ibmpc_hardware_chips_hdc_device *hdc)
{
    const ibmpc_hardware_chips_hdc_geometry geometry = ibmpc_hardware_chips_hdc_xebec_address_geometry(hdc);
    const lib_u16 first_cylinder = (lib_u16)hdc->xebec.dcb[3] |
        ((lib_u16)(hdc->xebec.dcb[2] & 0xc0u) << 2u);
    const lib_u8 first_head = hdc->xebec.dcb[1] & 0x1fu;
    const lib_u8 unit = hdc->xebec.dcb[1] & 0x20u;
    lib_u8 error;

    /* Validate the requested starting track before any mutation. */
    error = ibmpc_hardware_chips_hdc_xebec_format_track(hdc);
    if (error != 0u) return error;
    for (lib_u16 cylinder = first_cylinder; cylinder < geometry.cylinders; ++cylinder) {
        for (lib_u8 head = cylinder == first_cylinder ? first_head + 1u : 0u;
            head < geometry.heads; ++head) {
            hdc->xebec.dcb[1] = unit | head;
            hdc->xebec.dcb[2] = (lib_u8)((cylinder >> 2u) & 0xc0u);
            hdc->xebec.dcb[3] = (lib_u8)cylinder;
            error = ibmpc_hardware_chips_hdc_xebec_format_track(hdc);
            if (error != 0u) return error;
        }
    }
    return 0u;
}

static void ibmpc_hardware_chips_hdc_xebec_fail(ibmpc_hardware_chips_hdc_device *hdc, lib_u8 error, lib_bool addressed)
{
    lib_u8 sense[4] = {error, hdc->xebec.dcb[1] & 0x3fu,
        hdc->xebec.dcb[2], hdc->xebec.dcb[3]};

    if (addressed) sense[0] |= 0x80u;
    ibmpc_hardware_chips_hdc_xebec_release_dma(hdc);
    ibmpc_hardware_chips_hdc_xebec_response(hdc, 0x02u, sense);
}

static lib_i32 ibmpc_hardware_chips_hdc_xebec_next_sector(ibmpc_hardware_chips_hdc_device *hdc)
{
    ibmpc_hardware_chips_hdc_geometry geometry;
    lib_u16 cylinder;
    lib_u8 head;
    lib_u8 sector;

    if (hdc == LIB_NULL) return 0;
    geometry = ibmpc_hardware_chips_hdc_xebec_address_geometry(hdc);
    cylinder = (lib_u16)hdc->xebec.dcb[3] |
        ((lib_u16)(hdc->xebec.dcb[2] & 0xc0u) << 2u);
    head = hdc->xebec.dcb[1] & 0x1fu;
    sector = (lib_u8)((hdc->xebec.dcb[2] & 0x3fu) + 1u);
    if (sector == geometry.sectors_per_track) {
        sector = 0u;
        if (++head == geometry.heads) {
            head = 0u;
            ++cylinder;
        }
    }
    hdc->xebec.dcb[1] = (hdc->xebec.dcb[1] & 0xe0u) | head;
    hdc->xebec.dcb[2] = (hdc->xebec.dcb[2] & 0x3fu) |
        (lib_u8)((cylinder >> 2u) & 0xc0u);
    hdc->xebec.dcb[2] = (hdc->xebec.dcb[2] & 0xc0u) | sector;
    hdc->xebec.dcb[3] = (lib_u8)cylinder;
    return cylinder < geometry.cylinders;
}

static void ibmpc_hardware_chips_hdc_xebec_start_transfer(ibmpc_hardware_chips_hdc_device *hdc)
{
    const lib_bool read = hdc->xebec.dcb[0] == 0x08u || hdc->xebec.dcb[0] == 0xe5u;
    lib_u8 error;
    lib_u64 sector;

    if (hdc == LIB_NULL) return;
    hdc->xebec.byte_index = 0u;
    if (hdc->xebec.dcb[4] == 0u) {
        /* Zero count has no defined encoding in the selected original. */
        ibmpc_hardware_chips_hdc_xebec_fail(hdc, 0x20u, LIB_TRUE);
        return;
    }
    if (read) {
        error = ibmpc_hardware_chips_hdc_xebec_transfer_sector(hdc, LIB_FALSE);
    } else {
        error = ibmpc_hardware_chips_hdc_xebec_prepare_sector(hdc, LIB_TRUE, &sector);
    }
    if (error != 0u && error != 0x18u) {
        ibmpc_hardware_chips_hdc_xebec_fail(hdc, error, LIB_TRUE);
        return;
    }
    hdc->xebec.sectors_remaining = hdc->xebec.dcb[4];
    if (!read) hdc->data.record.ecc_present = LIB_FALSE;
    hdc->xebec.phase = read ?
        IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_DMA_READ : IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_DMA_WRITE;
    ibmpc_hardware_chips_hdc_xebec_sync_dma_request(hdc);
}

static void ibmpc_hardware_chips_hdc_xebec_drive_command(ibmpc_hardware_chips_hdc_device *hdc,
    lib_u8 command)
{
    lib_u8 sense[4] = {0u, 0u, 0u, 0u};
    ibmpc_hardware_chips_hdc_medium info;
    ibmpc_hardware_chips_hdc_record_result result;
    lib_u64 sector;
    const lib_u8 unit = (hdc->xebec.dcb[1] >> 5u) & 1u;
    const lib_bool addressed = command == 0x0bu || command == 0x05u || command == 0xe3u;

    if (command == 0xe3u) {
        hdc->xebec.dcb[1] = unit << 5u;
        hdc->xebec.dcb[2] = 0u;
        hdc->xebec.dcb[3] = 0u;
    }

    lib_memory_set(&info, 0, sizeof(info));
    result = hdc->connect.query == LIB_NULL ? IBMPC_HARDWARE_CHIPS_HDC_RECORD_ABSENT :
        hdc->connect.query(hdc->connect.context, unit, &info);
    if (result != IBMPC_HARDWARE_CHIPS_HDC_RECORD_OK || !info.present) {
        sense[0] = 0x04u;
    } else if (addressed &&
        ((command == 0x0bu &&
            (hdc->xebec.dcb[2] & 0x3fu) != 0u) ||
        !ibmpc_hardware_chips_hdc_xebec_sector(hdc, &sector) ||
        sector >= info.geometry.logical_sector_count)) {
        sense[0] = 0x21u;
    } else if (command == 0xe3u) {
        /* Logical Drive Diagnostic reads sector zero of every track;
         * no physical STEP/ECC circuit or diagnostic duration is modeled. */
        const ibmpc_hardware_chips_hdc_geometry geometry = ibmpc_hardware_chips_hdc_xebec_address_geometry(hdc);
        for (lib_u16 cylinder = 0u; cylinder < geometry.cylinders; ++cylinder) {
            hdc->xebec.dcb[2] = (lib_u8)((cylinder >> 2u) & 0xc0u);
            hdc->xebec.dcb[3] = (lib_u8)cylinder;
            for (lib_u8 head = 0u; head < geometry.heads; ++head) {
                hdc->xebec.dcb[1] = (unit << 5u) | head;
                sense[0] = ibmpc_hardware_chips_hdc_xebec_transfer_sector(hdc, LIB_FALSE);
                if (sense[0] != 0u) break;
            }
            if (sense[0] != 0u) break;
        }
    } else if (command == 0x05u) {
        if (hdc->xebec.dcb[4] == 0u) {
            sense[0] = 0x20u;
        } else {
            for (lib_u16 count = 0u; count < hdc->xebec.dcb[4]; ++count) {
                sense[0] = ibmpc_hardware_chips_hdc_xebec_transfer_sector(hdc, LIB_FALSE);
                if (sense[0] != 0u) break;
                if (count + 1u < hdc->xebec.dcb[4] &&
                    !ibmpc_hardware_chips_hdc_xebec_next_sector(hdc)) {
                    sense[0] = 0x21u;
                    break;
                }
            }
        }
    }
    if (sense[0] != 0u) {
        if (addressed) sense[0] |= 0x80u;
        sense[1] = hdc->xebec.dcb[1] & 0x3fu;
        sense[2] = hdc->xebec.dcb[2];
        sense[3] = hdc->xebec.dcb[3];
    }
    ibmpc_hardware_chips_hdc_xebec_response(hdc, sense[0] != 0u ? 0x02u : 0u, sense);
}

static void ibmpc_hardware_chips_hdc_xebec_complete_dcb(ibmpc_hardware_chips_hdc_device *hdc)
{
    lib_u8 sense[4] = {0u, 0u, 0u, 0u};
    const lib_u8 command = hdc->xebec.dcb[0];

    hdc->data.error = 0u;
    if (command == 0x0du) {
        hdc->xebec.response[0] = hdc->xebec.corrected_burst;
        hdc->xebec.response[1] = hdc->xebec.dcb[1] & 0x20u;
        hdc->xebec.response_count = 2u;
        hdc->xebec.response_index = 0u;
        hdc->xebec.phase = IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_RESPONSE;
        return;
    }
    if (command == 0x03u) {
        lib_memory_copy(hdc->xebec.response, hdc->xebec.last_sense,
            sizeof(hdc->xebec.last_sense));
        hdc->xebec.response[4] = hdc->xebec.dcb[1] & 0x20u;
        hdc->xebec.response_count = sizeof(hdc->xebec.response);
        hdc->xebec.response_index = 0u;
        hdc->xebec.phase = IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_RESPONSE;
        return;
    }
    if (command == 0x0cu) {
        const lib_u16 cylinders = ((lib_u16)hdc->xebec.initialize[0] << 8u) |
            hdc->xebec.initialize[1];
        const lib_u8 heads = hdc->xebec.initialize[2];
        /* DCB selection is ignored: one characteristics set serves both drives.
         * Zero/out-of-domain counts are rejected by the flat-record model. */
        hdc->xebec.dcb[1] = 0u;
        if (cylinders == 0u || cylinders > 1024u || heads == 0u || heads > 32u ||
            hdc->xebec.initialize[7] > 11u) {
            sense[0] = 0x20u;
        } else {
            hdc->xebec.cylinders = cylinders;
            hdc->xebec.heads = heads;
            hdc->xebec.ecc_limit = hdc->xebec.initialize[7];
        }
        ibmpc_hardware_chips_hdc_xebec_response(hdc, sense[0] != 0u ? 0x02u : 0u, sense);
        return;
    }
    if (command == 0xe0u || command == 0xe4u) {
        /* E4 uses the L2 healthy-controller model also used by PCjs/86Box.
         * Only buffer RAM is exercised here; program-ROM checksum and physical
         * ECC circuit faults are not modeled. Neither command accesses a drive.
         * These patterns and the configured duration are not firmware proof. */
        static const lib_u8 patterns[] = {0u, 0xffu, 0x55u, 0xaau};
        hdc->data.record.ecc_present = LIB_FALSE;
        for (lib_size pattern = 0u; pattern < sizeof(patterns); ++pattern) {
            lib_memory_set(hdc->data.record.data, patterns[pattern], sizeof(hdc->data.record.data));
            for (lib_size byte = 0u; byte < sizeof(hdc->data.record.data); ++byte) {
                if (hdc->data.record.data[byte] != patterns[pattern]) {
                    sense[0] = 0x30u;
                    break;
                }
            }
            if (sense[0] != 0u) break;
        }
        ibmpc_hardware_chips_hdc_xebec_response(hdc, sense[0] != 0u ? 0x02u : 0u, sense);
        return;
    }
    if (command == 0x04u || command == 0x06u ||
        command == 0x07u) {
        const lib_u8 error = command == 0x04u ?
            ibmpc_hardware_chips_hdc_xebec_format_drive(hdc) : ibmpc_hardware_chips_hdc_xebec_format_track(hdc);
        if (error != 0u) ibmpc_hardware_chips_hdc_xebec_fail(hdc, error, LIB_TRUE);
        else ibmpc_hardware_chips_hdc_xebec_response(hdc, 0u, sense);
        return;
    }
    if (command == 0x08u || command == 0x0au ||
        command == 0xe5u || command == 0xe6u) {
        ibmpc_hardware_chips_hdc_xebec_start_transfer(hdc);
        return;
    }
    if (command == 0x0eu || command == 0x0fu) {
        if (command == 0x0fu) hdc->data.record.ecc_present = LIB_FALSE;
        hdc->xebec.byte_index = 0u;
        hdc->xebec.sectors_remaining = 1u;
        hdc->xebec.phase = command == 0x0eu ?
            IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_DMA_READ : IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_DMA_WRITE;
        ibmpc_hardware_chips_hdc_xebec_sync_dma_request(hdc);
        return;
    }
    if (command == 0x00u || command == 0x01u || command == 0x0bu ||
        command == 0x05u || command == 0xe3u) {
        ibmpc_hardware_chips_hdc_xebec_drive_command(hdc, command);
        return;
    }
    sense[0] = 0x20u;
    ibmpc_hardware_chips_hdc_xebec_response(hdc, 0x02u, sense);
}

static void ibmpc_hardware_chips_hdc_xebec_schedule_dcb_completion(ibmpc_hardware_chips_hdc_device *hdc)
{
    if (hdc == LIB_NULL) return;
    hdc->xebec.phase = IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_PENDING_COMMAND;
    ibmpc_hardware_chips_hdc_schedule_service(hdc, hdc->config.command_ticks);
}

static lib_status ibmpc_hardware_chips_hdc_xebec_port_read(ibmpc_hardware_chips_hdc_device *hdc,
    ibmpc_hardware_chips_hdc_register reg, lib_u32 *out_value)
{
    if (hdc == LIB_NULL || out_value == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DATA) {
        if (hdc->xebec.phase == IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_DMA_READ) {
            lib_u8 byte = 0u;
            ibmpc_hardware_chips_hdc_dma_read(hdc, &byte);
            *out_value = byte;
            return LIB_STATUS_OK;
        }
        if (hdc->xebec.phase != IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_RESPONSE ||
            hdc->xebec.response_index >= hdc->xebec.response_count) return LIB_STATUS_OK;
        *out_value = hdc->xebec.response[hdc->xebec.response_index++];
        ibmpc_hardware_chips_hdc_clear_irq(hdc);
        if (hdc->xebec.dcb[0] == 0x03u && hdc->xebec.response_index == 4u)
            ibmpc_hardware_chips_hdc_raise_irq(hdc);
        if (hdc->xebec.response_index == hdc->xebec.response_count) {
            if (hdc->xebec.dcb[0] == 0x03u)
                lib_memory_set(hdc->xebec.last_sense, 0, sizeof(hdc->xebec.last_sense));
            hdc->xebec.phase = IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_IDLE;
            hdc->xebec.dcb_count = 0u;
        }
        return LIB_STATUS_OK;
    }
    return LIB_STATUS_UNSUPPORTED;
}

static lib_status ibmpc_hardware_chips_hdc_xebec_port_write(ibmpc_hardware_chips_hdc_device *hdc,
    ibmpc_hardware_chips_hdc_register reg, lib_u32 value)
{
    if (hdc == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_XEBEC_RESET) {
        ibmpc_hardware_chips_hdc_xebec_reset(hdc);
        return LIB_STATUS_OK;
    }
    if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_XEBEC_MASK) {
        hdc->xebec.mask_pattern = (lib_u8)value;
        ibmpc_hardware_chips_hdc_sync_irq(hdc);
        ibmpc_hardware_chips_hdc_xebec_sync_dma_request(hdc);
        return LIB_STATUS_OK;
    }
    if (reg == IBMPC_HARDWARE_CHIPS_HDC_REGISTER_XEBEC_SELECT) {
        hdc->xebec.dcb_count = 0u;
        hdc->xebec.initialize_count = 0u;
        hdc->xebec.phase = IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_DCB;
        return LIB_STATUS_OK;
    }
    if (reg != IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DATA ||
        hdc->xebec.phase == IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_IDLE ||
        hdc->xebec.phase == IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_RESPONSE) return LIB_STATUS_OK;
    if (hdc->xebec.phase == IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_DMA_WRITE) {
        ibmpc_hardware_chips_hdc_dma_write(hdc, (lib_u8)value);
        return LIB_STATUS_OK;
    }
    if (hdc->xebec.phase == IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_DCB) {
        hdc->xebec.dcb[hdc->xebec.dcb_count++] = (lib_u8)value;
        if (hdc->xebec.dcb_count == sizeof(hdc->xebec.dcb)) {
            if (hdc->xebec.dcb[0] == 0x0cu) hdc->xebec.phase = IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_INITIALIZE;
            else ibmpc_hardware_chips_hdc_xebec_schedule_dcb_completion(hdc);
        }
    } else if (hdc->xebec.phase == IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_INITIALIZE) {
        hdc->xebec.initialize[hdc->xebec.initialize_count++] = (lib_u8)value;
        if (hdc->xebec.initialize_count == sizeof(hdc->xebec.initialize))
            ibmpc_hardware_chips_hdc_xebec_schedule_dcb_completion(hdc);
    }
    return LIB_STATUS_OK;
}

void ibmpc_hardware_chips_hdc_dma_read(ibmpc_hardware_chips_hdc_device *hdc, lib_u8 *io_byte)
{
    lib_u8 error;

    if (hdc == LIB_NULL || io_byte == LIB_NULL ||
        hdc->xebec.phase != IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_DMA_READ ||
        hdc->xebec.byte_index >= ibmpc_hardware_chips_hdc_transfer_size(hdc)) return;
    *io_byte = hdc->xebec.byte_index < sizeof(hdc->data.record.data) ?
        hdc->data.record.data[hdc->xebec.byte_index] :
        hdc->data.record.ecc[hdc->xebec.byte_index - sizeof(hdc->data.record.data)];
    ++hdc->xebec.byte_index;
    if (hdc->xebec.byte_index == ibmpc_hardware_chips_hdc_transfer_size(hdc)) {
        if (hdc->data.error == 0x18u) {
            ibmpc_hardware_chips_hdc_xebec_fail(hdc, 0x18u, LIB_TRUE);
        } else if (--hdc->xebec.sectors_remaining == 0u) {
            ibmpc_hardware_chips_hdc_xebec_release_dma(hdc);
            ibmpc_hardware_chips_hdc_xebec_response(hdc, 0u, LIB_NULL);
        } else {
            error = ibmpc_hardware_chips_hdc_xebec_next_sector(hdc) ?
                ibmpc_hardware_chips_hdc_xebec_transfer_sector(hdc, LIB_FALSE) : 0x21u;
            if (error != 0u && error != 0x18u) ibmpc_hardware_chips_hdc_xebec_fail(hdc, error, LIB_TRUE);
            else hdc->xebec.byte_index = 0u;
        }
    }
}

void ibmpc_hardware_chips_hdc_dma_write(ibmpc_hardware_chips_hdc_device *hdc, lib_u8 byte)
{
    lib_u8 error;
    lib_u64 sector;

    if (hdc == LIB_NULL ||
        hdc->xebec.phase != IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_DMA_WRITE ||
        hdc->xebec.byte_index >= ibmpc_hardware_chips_hdc_transfer_size(hdc)) return;
    if (hdc->xebec.byte_index < sizeof(hdc->data.record.data))
        hdc->data.record.data[hdc->xebec.byte_index] = byte;
    else hdc->data.record.ecc[hdc->xebec.byte_index - sizeof(hdc->data.record.data)] = byte;
    ++hdc->xebec.byte_index;
    if (hdc->xebec.byte_index != ibmpc_hardware_chips_hdc_transfer_size(hdc)) return;
    hdc->data.record.ecc_present = hdc->xebec.dcb[0] == 0xe6u;
    error = hdc->xebec.dcb[0] == 0x0fu ? 0u :
        ibmpc_hardware_chips_hdc_xebec_transfer_sector(hdc, LIB_TRUE);
    if (error != 0u || hdc->xebec.sectors_remaining == 0u) {
        ibmpc_hardware_chips_hdc_xebec_fail(hdc, error != 0u ? error : 0x20u,
            hdc->xebec.dcb[0] != 0x0fu);
        return;
    }
    if (--hdc->xebec.sectors_remaining == 0u) {
        ibmpc_hardware_chips_hdc_xebec_release_dma(hdc);
        ibmpc_hardware_chips_hdc_xebec_response(hdc, 0u, LIB_NULL);
        return;
    }
    error = ibmpc_hardware_chips_hdc_xebec_next_sector(hdc) ?
        ibmpc_hardware_chips_hdc_xebec_prepare_sector(hdc, LIB_TRUE, &sector) : 0x21u;
    if (error != 0u) {
        ibmpc_hardware_chips_hdc_xebec_fail(hdc, error, LIB_TRUE);
        return;
    }
    hdc->xebec.byte_index = 0u;
}

void ibmpc_hardware_chips_hdc_terminal_count(ibmpc_hardware_chips_hdc_device *hdc)
{
    lib_u8 sense[4] = {0x04u, 0u, 0u, 0u};

    if (hdc == LIB_NULL || (hdc->xebec.phase != IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_DMA_READ &&
        hdc->xebec.phase != IBMPC_HARDWARE_CHIPS_HDC_XEBEC_PHASE_DMA_WRITE)) return;
    sense[1] = hdc->xebec.dcb[1] & 0x20u;
    sense[2] = hdc->xebec.dcb[2];
    sense[3] = hdc->xebec.dcb[3];
    ibmpc_hardware_chips_hdc_xebec_release_dma(hdc);
    ibmpc_hardware_chips_hdc_xebec_response(hdc, 0x02u, sense);
}

const ibmpc_hardware_chips_hdc_extension ibmpc_hardware_chips_hdc_xebec = {
    .protocol = IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_XEBEC_XT,
    .reset = ibmpc_hardware_chips_hdc_xebec_reset, .service = ibmpc_hardware_chips_hdc_xebec_complete_dcb,
    .read = ibmpc_hardware_chips_hdc_xebec_port_read, .write = ibmpc_hardware_chips_hdc_xebec_port_write
};
