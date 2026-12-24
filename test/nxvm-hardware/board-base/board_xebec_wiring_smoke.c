#include "lib/types/file_interface.h"
#include "pic_fixture.h"
#include "hdc_fixture.h"
#include "nxvm-hardware/board-base/machine_board_interface.h"
#include "dma_fixture.h"
#include "lib/types/memory_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "nxvm-hardware/board-base/machine_board_state.h"
#include "nxvm-hardware/board-base/media_interface.h"

typedef struct nxvm_hardware_test_board_base_xebec_media {
    lib_u8 bytes[NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_SECTORS_PER_TRACK *
        NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_BYTES_PER_SECTOR];
    lib_u32 reads;
    lib_u8 ecc[NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_SECTORS_PER_TRACK][4];
    lib_bool ecc_present[NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_SECTORS_PER_TRACK];
    lib_bool bad_track;
    nxvm_hardware_board_base_media_track formatted;
} nxvm_hardware_test_board_base_xebec_media;

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_xebec_media_query(void *opaque,
    nxvm_hardware_board_base_media_info *out_info)
{
    (void)opaque;
    if (out_info == LIB_NULL) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    *out_info = (nxvm_hardware_board_base_media_info) {
        .present = LIB_TRUE,
        .capabilities = NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_GEOMETRY_KNOWN |
            NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_FORMATTABLE,
        .geometry = {
            NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_LOGICAL_SECTOR_COUNT,
            NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_BYTES_PER_SECTOR,
            NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_CYLINDERS,
            NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_HEADS,
            NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_SECTORS_PER_TRACK}
    };
    return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_xebec_media_read(void *opaque,
    lib_u64 offset, void *buffer, lib_u32 count)
{
    nxvm_hardware_test_board_base_xebec_media *media = opaque;

    if (media == LIB_NULL || buffer == LIB_NULL || offset >
        sizeof(media->bytes) - NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_BYTES_PER_SECTOR ||
        count != NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_BYTES_PER_SECTOR) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    lib_memory_copy(buffer, media->bytes + offset, count);
    ++media->reads;
    return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_xebec_media_write(void *opaque,
    lib_u64 offset, const void *buffer, lib_u32 count)
{
    nxvm_hardware_test_board_base_xebec_media *media = opaque;

    if (media == LIB_NULL || buffer == LIB_NULL || offset >
        sizeof(media->bytes) - NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_BYTES_PER_SECTOR ||
        count != NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_BYTES_PER_SECTOR) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    lib_memory_copy(media->bytes + offset, buffer, count);
    media->ecc_present[offset / 512u] = LIB_FALSE;
    return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_xebec_media_read_record(void *opaque,
    lib_u64 sector, nxvm_hardware_board_base_media_record *out_record)
{
    nxvm_hardware_test_board_base_xebec_media *media = opaque;
    if (sector >= NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_SECTORS_PER_TRACK)
        return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    if (media->bad_track) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_BAD_TRACK;
    out_record->ecc_present = media->ecc_present[sector];
    lib_memory_copy(out_record->ecc, media->ecc[sector], sizeof(out_record->ecc));
    return nxvm_hardware_test_board_base_xebec_media_read(opaque, sector * 512u, out_record->data, 512u);
}

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_xebec_media_write_record(void *opaque,
    lib_u64 sector, const nxvm_hardware_board_base_media_record *record)
{
    nxvm_hardware_test_board_base_xebec_media *media = opaque;
    nxvm_hardware_board_base_media_result result;
    if (sector >= NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_SECTORS_PER_TRACK)
        return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    result = nxvm_hardware_test_board_base_xebec_media_write(opaque, sector * 512u, record->data, 512u);
    if (result == NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) {
        lib_memory_copy(media->ecc[sector], record->ecc, sizeof(record->ecc));
        media->ecc_present[sector] = record->ecc_present;
    }
    return result;
}

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_xebec_media_format_track(void *opaque,
    const nxvm_hardware_board_base_media_track *track)
{
    nxvm_hardware_test_board_base_xebec_media *media = opaque;
    if (track->first_sector != 0u ||
        track->sector_count != NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_SECTORS_PER_TRACK)
        return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    if (track->fill_payload) lib_memory_set(media->bytes, track->fill, sizeof(media->bytes));
    lib_memory_set(media->ecc_present, 0, sizeof(media->ecc_present));
    media->bad_track = track->bad[0];
    media->formatted = *track;
    return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static const nxvm_hardware_board_base_media_provider nxvm_hardware_test_board_base_xebec_media_provider = {
    .query = nxvm_hardware_test_board_base_xebec_media_query,
    .read_bytes = nxvm_hardware_test_board_base_xebec_media_read,
    .write_bytes = nxvm_hardware_test_board_base_xebec_media_write,
    .read_record = nxvm_hardware_test_board_base_xebec_media_read_record,
    .write_record = nxvm_hardware_test_board_base_xebec_media_write_record,
    .format_track = nxvm_hardware_test_board_base_xebec_media_format_track,
};

static lib_bool nxvm_hardware_test_board_base_xebec_routes_match(x86_core_base_machine_context *machine)
{
    const struct {
        lib_u16 port;
        lib_bool write;
        lib_bool present;
    } routes[] = {
        {0x320u, LIB_FALSE, LIB_TRUE}, {0x320u, LIB_TRUE, LIB_TRUE},
        {0x321u, LIB_FALSE, LIB_TRUE}, {0x321u, LIB_TRUE, LIB_TRUE},
        {0x322u, LIB_FALSE, LIB_TRUE}, {0x322u, LIB_TRUE, LIB_TRUE},
        {0x323u, LIB_FALSE, LIB_FALSE}, {0x323u, LIB_TRUE, LIB_TRUE},
        {0x1f0u, LIB_FALSE, LIB_FALSE}, {0x1f7u, LIB_TRUE, LIB_FALSE}
    };
    const x86_core_base_machine_port_provider *provider = nxvm_hardware_board_base_hdc_port_provider();

    /* A conflicting registration proves the route exists even when the
     * device rejects that read. Successful probes are removed before freeze. */
    for (lib_size index = 0u; index < sizeof(routes) / sizeof(routes[0]); ++index) {
        const x86_core_base_machine_port_route route = {
            .address = routes[index].port,
            .read = routes[index].write ? LIB_NULL : provider->read,
            .write = routes[index].write ? provider->write : LIB_NULL,
            .owner = (void *)routes
        };
        lib_status status = x86_core_base_machine_install_port_routes(machine, &route, 1u);
        if (status == LIB_STATUS_OK &&
            x86_core_base_machine_remove_port_routes(machine, routes) != LIB_STATUS_OK) return LIB_FALSE;
        if (status != (routes[index].present ? LIB_STATUS_INVALID_STATE : LIB_STATUS_OK))
            return LIB_FALSE;
    }
    return LIB_TRUE;
}

static void nxvm_hardware_test_board_base_xebec_configure_dma3(x86_core_base_machine_context *port, lib_u16 address,
    lib_u16 count, lib_u8 mode)
{
    nxvm_hardware_test_board_base_hdc_port_write(port, 0x000cu, 0u);
    nxvm_hardware_test_board_base_hdc_port_write(port, 0x0006u, address & 0xffu);
    nxvm_hardware_test_board_base_hdc_port_write(port, 0x0006u, address >> 8u);
    nxvm_hardware_test_board_base_hdc_port_write(port, 0x0007u, count & 0xffu);
    nxvm_hardware_test_board_base_hdc_port_write(port, 0x0007u, count >> 8u);
    nxvm_hardware_test_board_base_hdc_port_write(port, 0x0082u, 0u);
    nxvm_hardware_test_board_base_hdc_port_write(port, 0x000bu, mode);
    nxvm_hardware_test_board_base_hdc_port_write(port, 0x000au, 0x03u);
}

lib_i32 main(void)
{
    const nxvm_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8088,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
        .dma_controller_count = 1u,
        .ticks_per_instruction = 1u
    };
    const nxvm_hardware_board_base_dma_wiring dma = {
        .fdc_channel = NXVM_HARDWARE_BOARD_BASE_DMA_FDC_CHANNEL_UNBOUND,
        .controller_count = 1u,
        .cascade_channel = 0u
    };
    const nxvm_hardware_board_base_hdc_topology hdc = {
        .media_registry = LIB_NULL,
        .media_id = 1u,
        .slave_media_id = NXVM_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID,
        .config = {
            .protocol = NXVM_HARDWARE_BOARD_BASE_HDC_PROTOCOL_XEBEC_XT, .model = &nxvm_hardware_board_base_xebec,
            .irq = 5u,
            .service = {250u, 0u},
            .bus.xebec = {
                .data_port = 0x0320u,
                .hardware_status_reset_port = 0x0321u,
                .jumpers_select_port = 0x0322u,
                .dma_irq_mask_port = 0x0323u,
                .dma_channel = 3u,
                .drive_type = NXVM_HARDWARE_BOARD_BASE_XEBEC_DRIVE_TYPE_2,
                .expected_media_geometry = {
                    NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_LOGICAL_SECTOR_COUNT,
                    NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_BYTES_PER_SECTOR,
                    NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_CYLINDERS,
                    NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_HEADS,
                    NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_SECTORS_PER_TRACK}
            }
        }
    };
    nxvm_hardware_board_base_media_registry *registry = LIB_NULL;
    nxvm_hardware_test_board_base_xebec_media media = {0};
    nxvm_hardware_board_base_dma_request_binding fdc_binding = {0};
    x86_core_base_machine_context *machine = LIB_NULL;
    nxvm_hardware_board_base_state *board = LIB_NULL;
    nxvm_hardware_board_base_hdc_topology topology = hdc;
    const lib_u8 dcb[] = {0x00u, 0x20u, 0x01u, 0x23u, 0u, 0u};
    const lib_u8 initialize_dcb[] = {0x0cu, 0u, 0u, 0u, 0u, 0u};
    const lib_u8 response[] = {0x22u};
    const lib_u8 sense_dcb[] = {0x03u, 0x20u, 0u, 0u, 0u, 0u};
    const lib_u8 sense[] = {0x04u, 0u, 0u, 0u, 0x20u};
    const lib_u8 invalid_dcb[] = {0x02u, 0u, 0u, 0u, 0u, 0u};
    const lib_u8 read_dcb[] = {0x08u, 0u, 0u, 0u, 2u, 0u};
    const lib_u8 write_dcb[] = {0x0au, 0u, 0u, 0u, 1u, 0u};
    const lib_u8 controller_diagnostics[] = {0xe0u, 0xe4u};
    const nxvm_hardware_board_base_dma_channel_provider *dma_provider;
    lib_u8 dma_bytes[2u * NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_BYTES_PER_SECTOR];
    lib_u64 due_tick = 0u;
    lib_size index;
    lib_i32 failed = 0;

    if (nxvm_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK ||
        nxvm_hardware_board_base_media_registry_create(&registry) != LIB_STATUS_OK) failed |= 0x01;
    if (!failed) {
        for (index = 0u; index < sizeof(media.bytes); ++index)
            media.bytes[index] = (lib_u8)(index < 512u ? index : 0xa5u);
        if (nxvm_hardware_board_base_media_registry_bind(registry, 1u, &media,
                &nxvm_hardware_test_board_base_xebec_media_provider) != LIB_STATUS_OK ||
            nxvm_hardware_board_base_media_registry_freeze(registry) != LIB_STATUS_OK) failed |= 0x02;
        if (failed) goto cleanup;
        topology.media_registry = registry;
        if (nxvm_hardware_board_base_configure_dma(board, &dma, &fdc_binding) != LIB_STATUS_OK ||
            nxvm_hardware_board_base_configure_hdc(board, &topology) != LIB_STATUS_OK) {
            failed |= 0x04;
        } else if (!nxvm_hardware_test_board_base_xebec_routes_match(machine) ||
            x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_reset(machine) != LIB_STATUS_OK) {
            failed |= 0x08;
        } else if (
            board->hdc->connect.config.protocol != NXVM_HARDWARE_BOARD_BASE_HDC_PROTOCOL_XEBEC_XT ||
            !nxvm_hardware_test_board_base_pic_source_route(board->shared_pic_master, board->shared_pic_slave,
                board->hdc->connect.irq_source, 5u)) {
            failed |= 0x10;
        } else if (
            board->hdc_dma_request.core_token == 0u ||
            board->hdc_dma_request.channel != 3u) {
            failed |= 0x20;
        } else {
            nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0320u, dcb[0]);
            if (nxvm_hardware_test_board_base_hdc_observe(board->hdc).xebec_dcb_count != 0u) failed |= 0x40;
            if (failed) goto cleanup;
            nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0322u, 0u);
            for (index = 0u; index < sizeof(dcb); ++index)
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0320u, dcb[index]);
            if (nxvm_hardware_test_board_base_hdc_observe(board->hdc).xebec_phase != NXVM_HARDWARE_CHIPS_HDC_XEBEC_PHASE_PENDING_COMMAND ||
                nxvm_hardware_board_base_hdc_next_due_tick(board->hdc, &due_tick) != LIB_STATUS_OK ||
                due_tick != nxvm_hardware_test_board_base_hdc_observe(board->hdc).elapsed_ticks + 250u ||
                nxvm_hardware_board_base_hdc_irq_pending(board->hdc)) failed |= 0x80;
            if (failed) goto cleanup;
            nxvm_hardware_test_board_base_hdc_service(board->hdc);
            for (index = 0u; index < sizeof(response); ++index) {
                if (nxvm_hardware_test_board_base_hdc_port_read(machine, 0x0320u) != response[index]) {
                    failed |= 0x80;
                    break;
                }
            }
            if (!failed) {
                dma_provider = nxvm_hardware_board_base_xebec.dma;
                nxvm_hardware_test_board_base_xebec_configure_dma3(machine, 0x2200u, 1023u, 0x87u);
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0323u, 0x03u);
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0322u, 0u);
                for (index = 0u; index < sizeof(read_dcb); ++index)
                    nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0320u, read_dcb[index]);
                nxvm_hardware_test_board_base_hdc_service(board->hdc);
                if (dma_provider == LIB_NULL || dma_provider->read_device == LIB_NULL ||
                    nxvm_hardware_test_board_base_hdc_observe(board->hdc).xebec_phase != NXVM_HARDWARE_CHIPS_HDC_XEBEC_PHASE_DMA_READ ||
                    (nxvm_hardware_test_board_base_hdc_port_read(machine, 8u) & 0x80u) == 0u)
                    failed |= 0x100;
                if (failed) goto cleanup;
                nxvm_hardware_test_board_base_dma_transfers(board->shared_dma,
                    machine, machine, sizeof(dma_bytes), 1u);
                if (!failed && (x86_core_base_machine_memory_read(machine,
                    0x2200u, dma_bytes, sizeof(dma_bytes)) !=
                    LIB_STATUS_OK || dma_bytes[0] != 0u || dma_bytes[511] != 0xffu ||
                    dma_bytes[512] != 0xa5u || dma_bytes[1023] != 0xa5u))
                    failed |= 0x200;
                if (!failed && (nxvm_hardware_test_board_base_hdc_observe(board->hdc).xebec_phase != NXVM_HARDWARE_CHIPS_HDC_XEBEC_PHASE_RESPONSE ||
                    (nxvm_hardware_test_board_base_hdc_port_read(machine, 8u) & 0x80u) != 0u ||
                    nxvm_hardware_test_board_base_hdc_port_read(machine, 0x0320u) != 0u)) failed |= 0x400;
            }
            if (!failed) {
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0322u, 0u);
                for (index = 0u; index < sizeof(read_dcb); ++index)
                    nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0320u, read_dcb[index]);
                nxvm_hardware_test_board_base_hdc_service(board->hdc);
                dma_provider->terminal_count(board->hdc, &(nxvm_hardware_board_base_latch){0});
                if (nxvm_hardware_test_board_base_hdc_observe(board->hdc).xebec_phase != NXVM_HARDWARE_CHIPS_HDC_XEBEC_PHASE_RESPONSE ||
                    (nxvm_hardware_test_board_base_hdc_port_read(machine, 8u) & 0x80u) != 0u ||
                    nxvm_hardware_test_board_base_hdc_port_read(machine, 0x0320u) != 0x02u) failed |= 0x800;
            }
            if (!failed) {
                dma_provider = nxvm_hardware_board_base_xebec.dma;
                for (index = 0u; index < sizeof(dma_bytes); ++index)
                    dma_bytes[index] = (lib_u8)(0xffu - index);
                if (x86_core_base_machine_memory_write(machine,
                        0x2400u, dma_bytes,
                        sizeof(dma_bytes)) != LIB_STATUS_OK) failed |= 0x1000;
                if (failed) goto cleanup;
                nxvm_hardware_test_board_base_xebec_configure_dma3(machine, 0x2400u, 511u, 0x8bu);
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0322u, 0u);
                for (index = 0u; index < sizeof(write_dcb); ++index)
                    nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0320u, write_dcb[index]);
                nxvm_hardware_test_board_base_hdc_service(board->hdc);
                if (dma_provider == LIB_NULL || dma_provider->write_device == LIB_NULL ||
                    nxvm_hardware_test_board_base_hdc_observe(board->hdc).xebec_phase != NXVM_HARDWARE_CHIPS_HDC_XEBEC_PHASE_DMA_WRITE ||
                    (nxvm_hardware_test_board_base_hdc_port_read(machine, 8u) & 0x80u) == 0u)
                    failed |= 0x2000;
                if (failed) goto cleanup;
                nxvm_hardware_test_board_base_dma_transfers(board->shared_dma,
                    machine, machine, sizeof(dma_bytes), 1u);
                if (!failed && (nxvm_hardware_test_board_base_hdc_observe(board->hdc).xebec_phase != NXVM_HARDWARE_CHIPS_HDC_XEBEC_PHASE_RESPONSE ||
                    nxvm_hardware_test_board_base_hdc_port_read(machine, 0x0320u) != 0u ||
                    (nxvm_hardware_test_board_base_hdc_port_read(machine, 8u) & 0x80u) != 0u ||
                    media.bytes[0] != 0xffu || media.bytes[511] != 0u)) failed |= 0x4000;
            }
            if (!failed) {
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0322u, 0u);
                for (index = 0u; index < sizeof(sense_dcb); ++index)
                    nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0320u, sense_dcb[index]);
                nxvm_hardware_test_board_base_hdc_service(board->hdc);
                for (index = 0u; index < sizeof(sense); ++index) {
                    if (nxvm_hardware_test_board_base_hdc_port_read(machine, 0x0320u) != sense[index]) {
                        failed |= 0x8000;
                        break;
                    }
                }
            }
            if (!failed) {
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0322u, 0u);
                for (index = 0u; index < sizeof(invalid_dcb); ++index)
                    nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0320u, invalid_dcb[index]);
                nxvm_hardware_test_board_base_hdc_service(board->hdc);
                if (nxvm_hardware_test_board_base_hdc_port_read(machine, 0x0320u) != 0x02u)
                    failed |= 0x10000;
            }
            if (!failed) {
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0323u, 0x02u);
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0322u, 0u);
                for (index = 0u; index < sizeof(dcb); ++index)
                    nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0320u, dcb[index]);
                nxvm_hardware_test_board_base_hdc_service(board->hdc);
                if (!nxvm_hardware_board_base_hdc_irq_pending(board->hdc) ||
                    nxvm_hardware_test_board_base_hdc_port_read(machine, 0x0320u) != response[0] ||
                    nxvm_hardware_board_base_hdc_irq_pending(board->hdc)) failed |= 0x20000;
            }
            if (!failed) {
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0323u, 0u);
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0322u, 0u);
                for (index = 0u; index < sizeof(read_dcb); ++index)
                    nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0320u, read_dcb[index]);
                nxvm_hardware_test_board_base_hdc_service(board->hdc);
                if (nxvm_hardware_test_board_base_hdc_observe(board->hdc).xebec_phase != NXVM_HARDWARE_CHIPS_HDC_XEBEC_PHASE_DMA_READ ||
                    (nxvm_hardware_test_board_base_hdc_port_read(machine, 8u) & 0x80u) != 0u) {
                    failed |= 0x20000;
                }
                if (failed) goto cleanup;
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0323u, 0x01u);
                if ((nxvm_hardware_test_board_base_hdc_port_read(machine, 8u) & 0x80u) == 0u) {
                    failed |= 0x20000;
                }
                if (failed) goto cleanup;
                dma_provider->terminal_count(board->hdc, &(nxvm_hardware_board_base_latch){0});
                (void)nxvm_hardware_test_board_base_hdc_port_read(machine, 0x0320u);
            }
            if (!failed) {
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0323u, 0x5au);
                if (nxvm_hardware_test_board_base_hdc_observe(board->hdc).xebec_mask != 0x5au) failed |= 0x20000;
            }
            if (!failed) {
                lib_u8 buffer_dcb[] = {0x0fu, 0u, 255u, 255u, 0u, 255u};
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0323u, 0x02u);
                for (lib_u32 pass = 0u; pass < 2u; ++pass) {
                    buffer_dcb[0] = pass == 0u ? 0x0fu : 0x0eu;
                    nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0322u, 0u);
                    for (index = 0u; index < sizeof(buffer_dcb); ++index)
                        nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0320u, buffer_dcb[index]);
                    nxvm_hardware_test_board_base_hdc_service(board->hdc);
                    if ((nxvm_hardware_test_board_base_hdc_port_read(machine, 8u) & 0x80u) != 0u ||
                        nxvm_hardware_board_base_hdc_irq_pending(board->hdc)) failed |= 0x200000;
                    for (index = 0u; index < 512u; ++index) {
                        if (pass == 0u)
                            nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0320u, (lib_u8)(index ^ 0x5au));
                        else if (nxvm_hardware_test_board_base_hdc_port_read(machine, 0x0320u) !=
                            (lib_u8)(index ^ 0x5au)) failed |= 0x200000;
                    }
                    if (!nxvm_hardware_board_base_hdc_irq_pending(board->hdc) ||
                        nxvm_hardware_test_board_base_hdc_port_read(machine, 0x0320u) != 0u ||
                        nxvm_hardware_board_base_hdc_irq_pending(board->hdc) ||
                        (nxvm_hardware_test_board_base_hdc_port_read(machine, 8u) & 0x80u) != 0u ||
                        media.bytes[0] != 0xffu || media.bytes[511] != 0u)
                        failed |= 0x200000;
                }
            }
            for (lib_size diagnostic = 0u;
                !failed && diagnostic < sizeof(controller_diagnostics); ++diagnostic) {
                const lib_u32 reads = media.reads;
                const lib_u8 controller_dcb[] = {controller_diagnostics[diagnostic],
                    0u, 255u, 255u, 255u, 255u};
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0323u, 1u);
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0322u, 0u);
                for (index = 0u; index < sizeof(controller_dcb); ++index)
                    nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0320u, controller_dcb[index]);
                nxvm_hardware_test_board_base_hdc_service(board->hdc);
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0323u, 1u);
                if (nxvm_hardware_board_base_hdc_irq_pending(board->hdc) ||
                    nxvm_hardware_board_base_pic_irq_source_is_asserted(board->hdc->connect.irq_source) ||
                    media.reads != reads) failed |= 0x800000;
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0323u, 3u);
                if (!nxvm_hardware_board_base_hdc_irq_pending(board->hdc) ||
                    !nxvm_hardware_board_base_pic_irq_source_is_asserted(board->hdc->connect.irq_source) ||
                    media.reads != reads) failed |= 0x800000;
                if (media.reads != reads ||
                    !nxvm_hardware_board_base_hdc_irq_pending(board->hdc) ||
                    (nxvm_hardware_test_board_base_hdc_port_read(machine, 8u) & 0x80u) != 0u ||
                    nxvm_hardware_test_board_base_hdc_port_read(machine, 0x0320u) != 0u ||
                    nxvm_hardware_board_base_hdc_irq_pending(board->hdc) ||
                    media.bytes[0] != 0xffu || media.bytes[511] != 0u)
                    failed |= 0x800000;
            }
            if (!failed) {
                const lib_u32 reads = media.reads;
                const lib_u8 diagnostic_dcb[] = {0xe3u, 0x1fu, 63u, 255u, 0u, 255u};
                const lib_u8 diagnostic_sense[] = {0xa1u, 1u, 0u, 0u, 0u};
                const lib_u8 request_sense[] = {3u, 0u, 0u, 0u, 0u, 0u};
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0322u, 0u);
                for (index = 0u; index < sizeof(diagnostic_dcb); ++index)
                    nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0320u, diagnostic_dcb[index]);
                nxvm_hardware_test_board_base_hdc_service(board->hdc);
                /* This range-injecting provider has only track zero's data. */
                if (media.reads != reads + 1u ||
                    !nxvm_hardware_board_base_hdc_irq_pending(board->hdc) ||
                    (nxvm_hardware_test_board_base_hdc_port_read(machine, 8u) & 0x80u) != 0u ||
                    nxvm_hardware_test_board_base_hdc_port_read(machine, 0x0320u) != 2u ||
                    nxvm_hardware_board_base_hdc_irq_pending(board->hdc) ||
                    media.bytes[0] != 0xffu || media.bytes[511] != 0u)
                    failed |= 0x400000;
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0322u, 0u);
                for (index = 0u; index < sizeof(request_sense); ++index)
                    nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0320u, request_sense[index]);
                nxvm_hardware_test_board_base_hdc_service(board->hdc);
                for (index = 0u; index < sizeof(diagnostic_sense); ++index)
                    if (nxvm_hardware_test_board_base_hdc_port_read(machine, 0x0320u) != diagnostic_sense[index])
                        failed |= 0x400000;
            }
            if (!failed) {
                const lib_u8 parameters[] = {0u, 1u, 1u, 0u, 128u, 0u, 64u, 11u};
                const lib_u8 diagnostic[] = {0xe3u, 0u, 0u, 0u, 0u, 0u};
                const lib_u32 reads = media.reads;
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0322u, 0u);
                for (index = 0u; index < sizeof(initialize_dcb); ++index)
                    nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0320u, initialize_dcb[index]);
                if (nxvm_hardware_test_board_base_hdc_observe(board->hdc).xebec_phase != NXVM_HARDWARE_CHIPS_HDC_XEBEC_PHASE_INITIALIZE) failed |= 0x40000;
                if (failed) goto cleanup;
                for (index = 0u; index < sizeof(parameters); ++index)
                    nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0320u, parameters[index]);
                nxvm_hardware_test_board_base_hdc_service(board->hdc);
                if (!nxvm_hardware_board_base_hdc_irq_pending(board->hdc) ||
                    nxvm_hardware_test_board_base_hdc_port_read(machine, 0x0320u) != 0u ||
                    nxvm_hardware_board_base_hdc_irq_pending(board->hdc) ||
                    (nxvm_hardware_test_board_base_hdc_port_read(machine, 8u) & 0x80u) != 0u || media.reads != reads)
                    failed |= 0x80000;
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0322u, 0u);
                for (index = 0u; index < sizeof(diagnostic); ++index)
                    nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0320u, diagnostic[index]);
                nxvm_hardware_test_board_base_hdc_service(board->hdc);
                if (media.reads != reads + 1u ||
                    !nxvm_hardware_board_base_hdc_irq_pending(board->hdc) ||
                    nxvm_hardware_test_board_base_hdc_port_read(machine, 0x0320u) != 0u ||
                    nxvm_hardware_board_base_hdc_irq_pending(board->hdc) ||
                    media.bytes[0] != 0xffu || media.bytes[511] != 0u)
                    failed |= 0x80000;
            }
            if (!failed) {
                const lib_u8 diagnostic[] = {0xe3u, 0u, 0u, 0u, 0u, 0u};
                const lib_u32 reads = media.reads;
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0321u, 0u);
                if (nxvm_hardware_test_board_base_hdc_observe(board->hdc).xebec_dcb_count != 0u ||
                    nxvm_hardware_test_board_base_hdc_observe(board->hdc).xebec_mask != 0u ||
                    nxvm_hardware_test_board_base_hdc_observe(board->hdc).xebec_phase != NXVM_HARDWARE_CHIPS_HDC_XEBEC_PHASE_IDLE) failed |= 0x100000;
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0323u, 2u);
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0322u, 0u);
                for (index = 0u; index < sizeof(diagnostic); ++index)
                    nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0320u, diagnostic[index]);
                nxvm_hardware_test_board_base_hdc_service(board->hdc);
                if (media.reads != reads + 1u ||
                    nxvm_hardware_test_board_base_hdc_port_read(machine, 0x0320u) != 2u)
                    failed |= 0x100000;
            }
            if (!failed) {
                const lib_u8 bad_track[] = {0x07u, 0u, 0u, 0u, 3u, 0u};
                const lib_u8 read[] = {0x08u, 0u, 0u, 0u, 1u, 0u};
                const lib_u8 request[] = {0x03u, 0u, 0u, 0u, 0u, 0u};
                const lib_u8 expected[] = {0x99u, 0u, 0u, 0u, 0u};
                const lib_u32 reads = media.reads;

                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0323u, 3u);
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0322u, 0u);
                for (index = 0u; index < sizeof(bad_track); ++index)
                    nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0320u, bad_track[index]);
                nxvm_hardware_test_board_base_hdc_service(board->hdc);
                if (!media.bad_track || media.formatted.ids[3] != 1u ||
                    !nxvm_hardware_board_base_hdc_irq_pending(board->hdc) ||
                    nxvm_hardware_test_board_base_hdc_port_read(machine, 0x0320u) != 0u) failed |= 0x1000000;
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0321u, 0u);
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0323u, 3u);
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0322u, 0u);
                for (index = 0u; index < sizeof(read); ++index)
                    nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0320u, read[index]);
                nxvm_hardware_test_board_base_hdc_service(board->hdc);
                if (!nxvm_hardware_board_base_hdc_irq_pending(board->hdc) ||
                    !nxvm_hardware_board_base_pic_irq_source_is_asserted(board->hdc->connect.irq_source) ||
                    (nxvm_hardware_test_board_base_hdc_port_read(machine, 8u) & 0x80u) != 0u ||
                    nxvm_hardware_test_board_base_hdc_port_read(machine, 0x0320u) != 2u || media.reads != reads)
                    failed |= 0x1000000;
                nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0322u, 0u);
                for (index = 0u; index < sizeof(request); ++index)
                    nxvm_hardware_test_board_base_hdc_port_write(machine, 0x0320u, request[index]);
                nxvm_hardware_test_board_base_hdc_service(board->hdc);
                for (index = 0u; index < sizeof(expected); ++index)
                    if (nxvm_hardware_test_board_base_hdc_port_read(machine, 0x0320u) != expected[index])
                        failed |= 0x1000000;
            }
        }
    }
cleanup:
    x86_core_base_machine_destroy(machine);
    nxvm_hardware_board_base_media_registry_destroy(registry);
    if (failed) {
        lib_c_fprintf(lib_c_stderr, "XEBEC-STACK:FAIL bits=%x\n", failed);
        return 1;
    }
    lib_c_printf("%s\n", "XEBEC-STACK:OK");
    lib_c_printf("%s\n", "XEBEC-NO-ATA-ALIAS:OK");
    lib_c_printf("%s\n", "XEBEC-DMA-MEDIA:OK");
    lib_c_printf("%s\n", "XEBEC-DMA-RAM:OK");
    return 0;
}
