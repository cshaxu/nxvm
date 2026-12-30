/* Copyright 2012-2026 Neko. */
/* PC adapter: register decode, drive mechanics/media and chip wiring. */
#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/board-base/fdc.h"

lib_status ibmpc_hardware_board_base_fdc_create(ibmpc_hardware_board_base_fdc **out_fdc)
{
    if (out_fdc == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_fdc = lib_allocate_zero(1u, sizeof(**out_fdc));
    return *out_fdc == LIB_NULL ? LIB_STATUS_NO_MEMORY : LIB_STATUS_OK;
}

void ibmpc_hardware_board_base_fdc_destroy(ibmpc_hardware_board_base_fdc *fdc)
{
    ibmpc_hardware_board_base_fdc_finalize(fdc);
    lib_release(fdc);
}

lib_status ibmpc_hardware_board_base_fdc_configure(ibmpc_hardware_board_base_fdc *fdc,
    const ibmpc_hardware_board_base_media_registry *media_registry,
    const ibmpc_hardware_board_base_fdc_drive_bindings *drives,
    const ibmpc_hardware_board_base_dma_request_binding *dma_request,
    ibmpc_hardware_board_base_fdc_dma_request_operation request_assert,
    ibmpc_hardware_board_base_fdc_dma_request_operation request_deassert,
    void *request_owner, ibmpc_hardware_board_base_pic_bus *pic_master,
    ibmpc_hardware_board_base_pic_bus *pic_slave, x86_core_base_machine_context *machine,
    const ibmpc_hardware_board_base_fdc_config *config,
    const ibmpc_hardware_board_base_fdc_terminal_observation_provider *observation_provider)
{
    lib_status status;
    if (fdc == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (fdc->chip != LIB_NULL) return LIB_STATUS_INVALID_STATE;
    status = ibmpc_hardware_board_base_fdc_connect(fdc, media_registry, drives, dma_request,
        request_assert, request_deassert, request_owner, pic_master, pic_slave,
        machine, config, observation_provider);
    if (status == LIB_STATUS_OK) status = ibmpc_hardware_board_base_fdc_initialize(fdc);
    if (status != LIB_STATUS_OK) ibmpc_hardware_board_base_fdc_finalize(fdc);
    return status;
}

static ibmpc_hardware_board_base_media_id ibmpc_hardware_board_base_fdc_drive_media_id(
    const ibmpc_hardware_board_base_fdc *fdc, lib_u8 drive)
{
    return fdc == LIB_NULL || drive >= IBMPC_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT ?
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID :
        fdc->connect.drives.media_id[drive];
}

static lib_i32 ibmpc_hardware_board_base_fdc_drive_media_query(const ibmpc_hardware_board_base_fdc *fdc,
    lib_u8 drive, ibmpc_hardware_board_base_media_info *out_info,
    ibmpc_hardware_board_base_media_result *out_result)
{
    ibmpc_hardware_board_base_media_id media_id = ibmpc_hardware_board_base_fdc_drive_media_id(fdc, drive);

    return fdc != LIB_NULL && fdc->connect.media_registry != LIB_NULL &&
        media_id != IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID &&
        ibmpc_hardware_board_base_media_query(fdc->connect.media_registry, media_id, out_info,
            out_result) == LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_board_base_fdc_drive_media_ready(const ibmpc_hardware_board_base_fdc *fdc,
    lib_u8 drive)
{
    ibmpc_hardware_board_base_media_info info;
    ibmpc_hardware_board_base_media_result result;

    return ibmpc_hardware_board_base_fdc_drive_media_query(fdc, drive, &info, &result) &&
        result == IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK && info.present;
}

static void ibmpc_hardware_board_base_fdc_update_dir(ibmpc_hardware_board_base_fdc *fdc)
{
    lib_u8 drive;

    if (fdc == LIB_NULL) return;
    drive = fdc->data.dor & IBMPC_HARDWARE_BOARD_BASE_VFDC_DOR_DS;
    /* Disk Change is a signal from an installed mechanical unit.  An empty
     * fitted drive asserts it; an unpopulated select line cannot. */
    if ((fdc->data.dor & IBMPC_HARDWARE_BOARD_BASE_VFDC_DOR_ME(drive)) != 0u &&
        (fdc->connect.drives.installed_mask & (1u << drive)) != 0u &&
        (fdc->data.media_changed[drive] ||
         !ibmpc_hardware_board_base_fdc_drive_media_ready(fdc, drive))) {
        fdc->data.dir |= IBMPC_HARDWARE_BOARD_BASE_VFDC_DIR_DC;
    } else {
        fdc->data.dir &= (lib_u8)~IBMPC_HARDWARE_BOARD_BASE_VFDC_DIR_DC;
    }
}

static void ibmpc_hardware_board_base_fdc_observe_drive(ibmpc_hardware_board_base_fdc *fdc,
    lib_u8 drive)
{
    ibmpc_hardware_board_base_media_info info;
    ibmpc_hardware_board_base_media_result result;

    if (!ibmpc_hardware_board_base_fdc_drive_media_query(fdc, drive, &info, &result)) return;
    fdc->data.observed_media_generation[drive] = info.generation;
    fdc->data.media_changed[drive] = LIB_FALSE;
    ibmpc_hardware_board_base_fdc_update_dir(fdc);
}

static void ibmpc_hardware_board_base_fdc_observe_all_drives(ibmpc_hardware_board_base_fdc *fdc)
{
    lib_u8 drive;

    for (drive = 0u; drive < IBMPC_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT; ++drive) {
        ibmpc_hardware_board_base_fdc_observe_drive(fdc, drive);
    }
}


static ibmpc_hardware_chips_fdc8272_pins ibmpc_hardware_board_base_fdc_sample(void *context, lib_u8 unit)
{
    const ibmpc_hardware_board_base_fdc *fdc = context;
    const lib_u8 drive = fdc->data.dor & IBMPC_HARDWARE_BOARD_BASE_VFDC_DOR_DS;
    ibmpc_hardware_board_base_media_info info = {0};
    ibmpc_hardware_board_base_media_result result = IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    lib_bool media_ok = ibmpc_hardware_board_base_fdc_drive_media_query(fdc, unit, &info, &result) &&
        result == IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
    return (ibmpc_hardware_chips_fdc8272_pins) {
        .ready = (fdc->connect.config.ready_mask & (1u << unit)) != 0u,
        .track_zero = (fdc->connect.drives.installed_mask & (1u << drive)) != 0u &&
            ((fdc->drive_cylinder[drive] == 0u) !=
            ((fdc->connect.drives.track_zero_active_low_mask & (1u << drive)) != 0u)),
        .write_protected = media_ok &&
            (info.capabilities & IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_READ_ONLY) != 0u,
        .two_sided = (fdc->connect.drives.double_sided_mask & (1u << unit)) != 0u,
        .data_available = unit == drive && (fdc->data.dor & IBMPC_HARDWARE_BOARD_BASE_VFDC_DOR_NRS) != 0u &&
            (fdc->data.dor & IBMPC_HARDWARE_BOARD_BASE_VFDC_DOR_ME(drive)) != 0u &&
            (fdc->connect.drives.installed_mask & (1u << drive)) != 0u &&
            media_ok && info.present
    };
}

static void ibmpc_hardware_board_base_fdc_step(void *context, lib_u8 unit, lib_bool outward)
{
    ibmpc_hardware_board_base_fdc *fdc = context;
    const lib_u8 drive = fdc->data.dor & IBMPC_HARDWARE_BOARD_BASE_VFDC_DOR_DS;
    const lib_u16 count = fdc->connect.drives.cylinder_count[drive];
    (void)unit;
    if ((fdc->connect.drives.installed_mask & (1u << drive)) == 0u) return;
    if (outward) {
        if (fdc->drive_cylinder[drive] != 0u) --fdc->drive_cylinder[drive];
    } else if (fdc->drive_cylinder[drive] < (count == 0u ? 255u : count - 1u)) {
        ++fdc->drive_cylinder[drive];
    }
    ibmpc_hardware_board_base_fdc_observe_drive(fdc, drive);
}

static lib_u32 ibmpc_hardware_board_base_fdc_recording_rate(const ibmpc_hardware_board_base_fdc *fdc)
{
    static const lib_u32 rates[] = {500000u, 300000u, 250000u};
    const lib_u8 rate = fdc->connect.config.control_port == 0u ?
        IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_250 : fdc->data.ccr;
    return rate < sizeof(rates) / sizeof(rates[0]) ? rates[rate] : 0u;
}

static lib_bool ibmpc_hardware_board_base_fdc_track(void *context, lib_u8 unit, lib_bool mfm,
    ibmpc_hardware_chips_fdc8272_track *out_track)
{
    const ibmpc_hardware_board_base_fdc *fdc = context;
    const lib_u8 drive = fdc->data.dor & IBMPC_HARDWARE_BOARD_BASE_VFDC_DOR_DS;
    const lib_u32 rate = ibmpc_hardware_board_base_fdc_recording_rate(fdc);
    ibmpc_hardware_board_base_media_info info = {0};
    ibmpc_hardware_board_base_media_result result = IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    *out_track = (ibmpc_hardware_chips_fdc8272_track) {.cylinder = fdc->drive_cylinder[drive]};
    if (!ibmpc_hardware_board_base_fdc_drive_media_query(fdc, unit, &info, &result) ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        info.geometry.cylinders > 65535u || info.geometry.heads > 65535u ||
        info.geometry.sectors_per_track > 65535u || info.geometry.bytes_per_sector > 65535u)
        return LIB_FALSE;
    out_track->cylinders = (lib_u16)info.geometry.cylinders;
    out_track->heads = (lib_u16)info.geometry.heads;
    out_track->sectors = (lib_u16)info.geometry.sectors_per_track;
    out_track->bytes_per_sector = (lib_u16)info.geometry.bytes_per_sector;
    if (rate == 0u) return LIB_TRUE;
    if (fdc->connect.drives.channel.sample != LIB_NULL)
        out_track->id_readable = fdc->connect.drives.channel.sample(fdc->connect.drives.channel.context,
            drive, &info.geometry, fdc->drive_cylinder[drive], rate, mfm,
            &out_track->cylinder);
    else out_track->id_readable = out_track->cylinder < info.geometry.cylinders;
    return LIB_TRUE;
}

static ibmpc_hardware_chips_fdc8272_record_result ibmpc_hardware_board_base_fdc_record_result(lib_status status,
    ibmpc_hardware_board_base_media_result result)
{
    if (status != LIB_STATUS_OK) return IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_FAILURE;
    switch (result) {
    case IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK: return IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_OK;
    case IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY: return IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_PROTECTED;
    case IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT:
    case IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_CHANGED:
    case IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE: return IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_ABSENT;
    default: return IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_FAILURE;
    }
}

static lib_bool ibmpc_hardware_board_base_fdc_record_offset(const ibmpc_hardware_board_base_fdc *fdc,
    lib_u8 unit, const ibmpc_hardware_chips_fdc8272_record *record, ibmpc_hardware_board_base_media_info *info,
    lib_u64 *out_offset)
{
    ibmpc_hardware_board_base_media_result result = IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    if (!ibmpc_hardware_board_base_fdc_drive_media_query(fdc, unit, info, &result) ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK || record->head >= info->geometry.heads ||
        record->cylinder >= info->geometry.cylinders || record->sector == 0u ||
        record->sector > info->geometry.sectors_per_track ||
        info->geometry.bytes_per_sector != 512u || record->offset >= 512u) return LIB_FALSE;
    *out_offset = (((lib_u64)record->cylinder * info->geometry.heads +
        record->head) * info->geometry.sectors_per_track + record->sector - 1u) *
        512u + record->offset;
    return LIB_TRUE;
}

static ibmpc_hardware_chips_fdc8272_record_result ibmpc_hardware_board_base_fdc_record_read(void *context, lib_u8 unit,
    const ibmpc_hardware_chips_fdc8272_record *record, lib_u8 *out_byte)
{
    ibmpc_hardware_board_base_fdc *fdc = context;
    ibmpc_hardware_board_base_media_info info;
    ibmpc_hardware_board_base_media_result result = IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    lib_u64 offset;
    lib_status status;
    if (!ibmpc_hardware_board_base_fdc_record_offset(fdc, unit, record, &info, &offset))
        return IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_ABSENT;
    status = ibmpc_hardware_board_base_media_read_bytes(fdc->connect.media_registry,
        ibmpc_hardware_board_base_fdc_drive_media_id(fdc, unit), offset, out_byte, 1u, &result);
    return ibmpc_hardware_board_base_fdc_record_result(status, result);
}

static ibmpc_hardware_chips_fdc8272_record_result ibmpc_hardware_board_base_fdc_record_write(void *context, lib_u8 unit,
    const ibmpc_hardware_chips_fdc8272_record *record, lib_u8 byte)
{
    ibmpc_hardware_board_base_fdc *fdc = context;
    ibmpc_hardware_board_base_media_info info;
    ibmpc_hardware_board_base_media_result result = IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    lib_u64 offset;
    lib_status status;
    if (!ibmpc_hardware_board_base_fdc_record_offset(fdc, unit, record, &info, &offset))
        return IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_ABSENT;
    status = ibmpc_hardware_board_base_media_write_bytes(fdc->connect.media_registry,
        ibmpc_hardware_board_base_fdc_drive_media_id(fdc, unit), offset, &byte, 1u, &result);
    return ibmpc_hardware_board_base_fdc_record_result(status, result);
}

static ibmpc_hardware_chips_fdc8272_record_result ibmpc_hardware_board_base_fdc_mark_read(void *context, lib_u8 unit,
    const ibmpc_hardware_chips_fdc8272_record *record, lib_bool *out_deleted)
{
    ibmpc_hardware_board_base_fdc *fdc = context;
    ibmpc_hardware_board_base_media_info info;
    ibmpc_hardware_board_base_media_result result = IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    ibmpc_hardware_board_base_media_address_mark mark = IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DATA;
    lib_u64 offset;
    lib_status status = LIB_STATUS_OK;
    *out_deleted = LIB_FALSE;
    if (!ibmpc_hardware_board_base_fdc_record_offset(fdc, unit, record, &info, &offset))
        return IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_ABSENT;
    if ((info.capabilities & IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_ADDRESS_MARKS) == 0u)
        return IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_OK;
    status = ibmpc_hardware_board_base_media_get_address_mark(fdc->connect.media_registry,
        ibmpc_hardware_board_base_fdc_drive_media_id(fdc, unit), offset / 512u, &mark, &result);
    *out_deleted = mark == IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA;
    return ibmpc_hardware_board_base_fdc_record_result(status, result);
}

static ibmpc_hardware_chips_fdc8272_record_result ibmpc_hardware_board_base_fdc_mark_write(void *context, lib_u8 unit,
    const ibmpc_hardware_chips_fdc8272_record *record, lib_bool deleted)
{
    ibmpc_hardware_board_base_fdc *fdc = context;
    ibmpc_hardware_board_base_media_info info;
    ibmpc_hardware_board_base_media_result result = IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    lib_u64 offset;
    lib_status status;
    if (!ibmpc_hardware_board_base_fdc_record_offset(fdc, unit, record, &info, &offset))
        return IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_ABSENT;
    status = ibmpc_hardware_board_base_media_set_address_mark(fdc->connect.media_registry,
        ibmpc_hardware_board_base_fdc_drive_media_id(fdc, unit), offset / 512u,
        deleted ? IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA :
            IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DATA, &result);
    return ibmpc_hardware_board_base_fdc_record_result(status, result);
}

static ibmpc_hardware_chips_fdc8272_record_result ibmpc_hardware_board_base_fdc_record_format(void *context, lib_u8 unit,
    const ibmpc_hardware_chips_fdc8272_record *record, lib_u8 fill)
{
    ibmpc_hardware_board_base_fdc *fdc = context;
    ibmpc_hardware_board_base_media_info info;
    ibmpc_hardware_board_base_media_result result = IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    lib_u64 offset;
    lib_status status;
    if (!ibmpc_hardware_board_base_fdc_record_offset(fdc, unit, record, &info, &offset))
        return IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_ABSENT;
    status = ibmpc_hardware_board_base_media_format_sectors(fdc->connect.media_registry,
        ibmpc_hardware_board_base_fdc_drive_media_id(fdc, unit), offset / 512u, 1u, fill, &result);
    return ibmpc_hardware_board_base_fdc_record_result(status, result);
}

static void ibmpc_hardware_board_base_fdc_irq(void *context, lib_bool asserted)
{
    ibmpc_hardware_board_base_fdc *fdc = context;
    asserted = asserted && (fdc->data.dor & IBMPC_HARDWARE_BOARD_BASE_VFDC_DOR_ENRQ) != 0u;
    if (asserted) ibmpc_hardware_board_base_pic_irq_source_assert(fdc->connect.irq_source);
    else ibmpc_hardware_board_base_pic_irq_source_deassert(fdc->connect.irq_source);
}

static void ibmpc_hardware_board_base_fdc_drq(void *context, lib_bool asserted)
{
    ibmpc_hardware_board_base_fdc *fdc = context;
    asserted = asserted && (fdc->data.dor & IBMPC_HARDWARE_BOARD_BASE_VFDC_DOR_ENRQ) != 0u;
    ibmpc_hardware_board_base_fdc_dma_request_operation operation = asserted ?
        fdc->connect.dma_request_assert : fdc->connect.dma_request_deassert;
    if (operation != LIB_NULL) operation(fdc->connect.dma_request_owner, &fdc->connect.dma_request);
}

static void ibmpc_hardware_board_base_fdc_terminal(void *context, const ibmpc_hardware_chips_fdc8272_terminal *result)
{
    ibmpc_hardware_board_base_fdc *fdc = context;
    ibmpc_hardware_board_base_fdc_terminal_observation observation = {
        .sequence = ++fdc->connect.observation_sequence, .command = result->command,
        .drive = result->drive, .successful = result->successful
    };
    lib_memory_copy(observation.result, result->result, sizeof(observation.result));
    if (fdc->connect.observation_provider.callback != LIB_NULL)
        fdc->connect.observation_provider.callback(fdc->connect.observation_provider.context,
            &observation);
}

static lib_u64 ibmpc_hardware_board_base_fdc_duration(const ibmpc_hardware_board_base_fdc *fdc, lib_u64 microseconds)
{
    lib_u64 frequency = fdc->connect.config.clock_ticks_per_second;
    lib_u64 scaled;
    if (frequency == 0u || microseconds > LIB_UINT64_MAX / frequency) return 0u;
    scaled = frequency * microseconds;
    return scaled / 1000000u + (scaled % 1000000u != 0u);
}

static lib_u64 ibmpc_hardware_board_base_fdc_rate_duration(const ibmpc_hardware_board_base_fdc *fdc,
    lib_u64 microseconds)
{
    const lib_u64 frequency = fdc->connect.config.clock_ticks_per_second;
    const lib_u64 denominator = 2u * (lib_u64)ibmpc_hardware_board_base_fdc_recording_rate(fdc);
    lib_u64 scaled;

    /* Datasheet durations refer to 500 kbit/s. Convert the selected rate
     * directly to the guest axis, with one rounding operation. */
    if (denominator == 0u || frequency == 0u ||
        microseconds > LIB_UINT64_MAX / frequency) return 0u;
    scaled = frequency * microseconds;
    return scaled / denominator + (scaled % denominator != 0u);
}

static ibmpc_hardware_chips_fdc8272_timing ibmpc_hardware_board_base_fdc_timing(const ibmpc_hardware_board_base_fdc *fdc)
{
    return (ibmpc_hardware_chips_fdc8272_timing) {
        .reset_ticks = ibmpc_hardware_board_base_fdc_duration(fdc, 1024u),
        .step_numerator = fdc->connect.config.clock_ticks_per_second,
        .step_denominator = 1000u,
        .fm_byte_ticks = ibmpc_hardware_board_base_fdc_rate_duration(fdc, 32u),
        .mfm_byte_ticks = ibmpc_hardware_board_base_fdc_rate_duration(fdc, 16u),
        .fm_read_service_ticks = ibmpc_hardware_board_base_fdc_rate_duration(fdc, 27u),
        .mfm_read_service_ticks = ibmpc_hardware_board_base_fdc_rate_duration(fdc, 13u),
        .fm_write_service_ticks = ibmpc_hardware_board_base_fdc_rate_duration(fdc, 31u),
        .mfm_write_service_ticks = ibmpc_hardware_board_base_fdc_rate_duration(fdc, 15u)
    };
}

static void ibmpc_hardware_board_base_fdc_dma_read(void *owner, ibmpc_hardware_board_base_latch *latch)
{
    ibmpc_hardware_board_base_fdc *fdc = owner;
    ibmpc_hardware_chips_fdc8272_dma_read(fdc->chip, &latch->data.byte);
}

static void ibmpc_hardware_board_base_fdc_dma_write(void *owner, ibmpc_hardware_board_base_latch *latch)
{
    ibmpc_hardware_board_base_fdc *fdc = owner;
    ibmpc_hardware_chips_fdc8272_dma_write(fdc->chip, latch->data.byte);
}

static void ibmpc_hardware_board_base_fdc_dma_terminal(void *owner, ibmpc_hardware_board_base_latch *latch)
{
    ibmpc_hardware_board_base_fdc *fdc = owner;
    (void)latch;
    ibmpc_hardware_chips_fdc8272_terminal_count(fdc->chip);
}

const ibmpc_hardware_board_base_dma_channel_provider *ibmpc_hardware_board_base_fdc_dma_provider(void)
{
    static const ibmpc_hardware_board_base_dma_channel_provider provider = {
        ibmpc_hardware_board_base_fdc_dma_read, ibmpc_hardware_board_base_fdc_dma_write, ibmpc_hardware_board_base_fdc_dma_terminal
    };
    return &provider;
}

static lib_status ibmpc_hardware_board_base_fdc_port_read(void *owner, lib_u16 id, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)tick;
    ibmpc_hardware_board_base_fdc *fdc = owner;
    lib_u8 value;

    if (fdc == LIB_NULL || out_value == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    value = (lib_u8)*out_value;
    if (id == fdc->connect.config.dor_port) {
        value = fdc->data.dor;
    } else if (id == fdc->connect.config.status_port) {
        value = ibmpc_hardware_chips_fdc8272_read_status(fdc->chip);
    } else if (id == fdc->connect.config.data_port) {
        ibmpc_hardware_chips_fdc8272_read_data(fdc->chip, &value);
    } else if (id == fdc->connect.config.direction_port) {
        /* Media change is sampled only when the guest observes DIR. */
        ibmpc_hardware_board_base_fdc_refresh(fdc);
        value = fdc->data.dir;
    } else if (id == fdc->connect.config.diagnostic_port) {
        value = fdc->connect.config.diagnostic_read_value;
    } else {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    *out_value = (*out_value & ~0xffu) | value;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_board_base_fdc_port_write(void *owner, lib_u16 id,
    lib_u8 access_bytes, lib_u32 value)
{
    ibmpc_hardware_board_base_fdc *fdc = owner;

    (void)access_bytes;
    if (fdc == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (id == fdc->connect.config.dor_port) {
        fdc->data.dor = (lib_u8)value;
        ibmpc_hardware_chips_fdc8272_set_reset(fdc->chip, (fdc->data.dor & IBMPC_HARDWARE_BOARD_BASE_VFDC_DOR_NRS) != 0u);
        ibmpc_hardware_board_base_fdc_update_dir(fdc);
        ibmpc_hardware_chips_fdc8272_refresh(fdc->chip);
    } else if (id == fdc->connect.config.data_port) {
        ibmpc_hardware_chips_fdc8272_write_data(fdc->chip, (lib_u8)value);
    } else if (id == fdc->connect.config.control_port) {
        ibmpc_hardware_chips_fdc8272_timing timing;
        fdc->data.ccr = (lib_u8)value & IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_MASK;
        timing = ibmpc_hardware_board_base_fdc_timing(fdc);
        (void)ibmpc_hardware_chips_fdc8272_set_timing(fdc->chip, &timing);
    } else {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_board_base_fdc_connect(ibmpc_hardware_board_base_fdc *fdc,
    const ibmpc_hardware_board_base_media_registry *media_registry,
    const ibmpc_hardware_board_base_fdc_drive_bindings *drives,
    const ibmpc_hardware_board_base_dma_request_binding *dma_request,
    ibmpc_hardware_board_base_fdc_dma_request_operation dma_request_assert,
    ibmpc_hardware_board_base_fdc_dma_request_operation dma_request_deassert,
    void *dma_request_owner, ibmpc_hardware_board_base_pic_bus *pic_master, ibmpc_hardware_board_base_pic_bus *pic_slave,
    x86_core_base_machine_context *machine, const ibmpc_hardware_board_base_fdc_config *config,
    const ibmpc_hardware_board_base_fdc_terminal_observation_provider *observation_provider)
{
    lib_status status;
    if (fdc == LIB_NULL || drives == LIB_NULL || dma_request == LIB_NULL ||
        dma_request_assert == LIB_NULL || dma_request_deassert == LIB_NULL ||
        dma_request_owner == LIB_NULL || config == LIB_NULL ||
        (config->initial_ccr_configured && config->initial_ccr > IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_MASK))
        return LIB_STATUS_INVALID_ARGUMENT;
    status = ibmpc_hardware_board_base_pic_irq_source_bind(&fdc->connect.irq_source,
        pic_master, pic_slave, config->irq);
    if (status != LIB_STATUS_OK) return status;
    fdc->connect.media_registry = media_registry;
    fdc->connect.drives = *drives;
    fdc->connect.dma_request = *dma_request;
    fdc->connect.dma_request_assert = dma_request_assert;
    fdc->connect.dma_request_deassert = dma_request_deassert;
    fdc->connect.dma_request_owner = dma_request_owner;
    fdc->connect.machine = machine;
    fdc->connect.config = *config;
    if (observation_provider != LIB_NULL) {
        fdc->connect.observation_provider = *observation_provider;
    }
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_board_base_fdc_initialize(ibmpc_hardware_board_base_fdc *fdc)
{
    lib_status status;
    ibmpc_hardware_chips_fdc8272_connection connection;
    ibmpc_hardware_chips_fdc8272_timing timing;
    x86_core_base_machine_port_route routes[7];
    lib_size route_count = 0u;
    if (fdc == LIB_NULL || fdc->connect.machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (fdc->chip != LIB_NULL) return LIB_STATUS_INVALID_STATE;
    lib_memory_set(fdc->drive_cylinder, 0u, sizeof(fdc->drive_cylinder));
    lib_memory_set(&fdc->data, 0u, sizeof(fdc->data));
    fdc->data.ccr = fdc->connect.config.initial_ccr_configured ?
        fdc->connect.config.initial_ccr : IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_250;
    ibmpc_hardware_board_base_fdc_observe_all_drives(fdc);
    fdc->data.initial_media_baseline_pending = LIB_TRUE;
    ibmpc_hardware_board_base_fdc_update_dir(fdc);
    timing = ibmpc_hardware_board_base_fdc_timing(fdc);
    connection = (ibmpc_hardware_chips_fdc8272_connection) {
        .sample = ibmpc_hardware_board_base_fdc_sample, .step = ibmpc_hardware_board_base_fdc_step,
        .track = ibmpc_hardware_board_base_fdc_track, .read = ibmpc_hardware_board_base_fdc_record_read,
        .write = ibmpc_hardware_board_base_fdc_record_write, .read_mark = ibmpc_hardware_board_base_fdc_mark_read,
        .write_mark = ibmpc_hardware_board_base_fdc_mark_write, .format = ibmpc_hardware_board_base_fdc_record_format,
        .irq = ibmpc_hardware_board_base_fdc_irq, .drq = ibmpc_hardware_board_base_fdc_drq,
        .terminal = ibmpc_hardware_board_base_fdc_terminal, .context = fdc
    };
    status = ibmpc_hardware_chips_fdc8272_create(fdc->connect.config.model, &connection, &timing, &fdc->chip);
    if (status != LIB_STATUS_OK) return status;
    routes[route_count++] = (x86_core_base_machine_port_route) {
        .address = fdc->connect.config.status_port,
        .read = ibmpc_hardware_board_base_fdc_port_read, .owner = fdc
    };
    routes[route_count++] = (x86_core_base_machine_port_route) {
        .address = fdc->connect.config.data_port,
        .read = ibmpc_hardware_board_base_fdc_port_read, .owner = fdc
    };
    if (fdc->connect.config.direction_port != 0u) {
        routes[route_count++] = (x86_core_base_machine_port_route) {
            .address = fdc->connect.config.direction_port,
            .read = ibmpc_hardware_board_base_fdc_port_read, .owner = fdc
        };
    }
    if (fdc->connect.config.diagnostic_port != 0u) {
        routes[route_count++] = (x86_core_base_machine_port_route) {
            .address = fdc->connect.config.diagnostic_port,
            .read = ibmpc_hardware_board_base_fdc_port_read, .owner = fdc
        };
    }
    routes[route_count++] = (x86_core_base_machine_port_route) {
        .address = fdc->connect.config.dor_port,
        .read = fdc->connect.config.dor_readable ? ibmpc_hardware_board_base_fdc_port_read : LIB_NULL,
        .write = ibmpc_hardware_board_base_fdc_port_write, .owner = fdc
    };
    routes[route_count++] = (x86_core_base_machine_port_route) {
        .address = fdc->connect.config.data_port,
        .write = ibmpc_hardware_board_base_fdc_port_write, .owner = fdc
    };
    if (fdc->connect.config.control_port != 0u) {
        routes[route_count++] = (x86_core_base_machine_port_route) {
            .address = fdc->connect.config.control_port,
            .write = ibmpc_hardware_board_base_fdc_port_write, .owner = fdc
        };
    }
    status = x86_core_base_machine_install_port_routes(fdc->connect.machine, routes, route_count);
    if (status != LIB_STATUS_OK) {
        ibmpc_hardware_chips_fdc8272_destroy(fdc->chip);
        fdc->chip = LIB_NULL;
    }
    return status;
}
void ibmpc_hardware_board_base_fdc_reset(ibmpc_hardware_board_base_fdc *fdc)
{
    if (fdc == LIB_NULL) return;
    ibmpc_hardware_chips_fdc8272_reset(fdc->chip);
    fdc->data.dor = 0u;
    fdc->data.dir = 0u;
    lib_memory_set(fdc->data.media_changed, 0u, sizeof(fdc->data.media_changed));
    if (fdc->data.initial_media_baseline_pending) {
        ibmpc_hardware_board_base_fdc_observe_all_drives(fdc);
        fdc->data.initial_media_baseline_pending = LIB_FALSE;
    }
}

void ibmpc_hardware_board_base_fdc_advance_at(ibmpc_hardware_board_base_fdc *fdc, lib_u64 elapsed_ticks)
{
    if (fdc != LIB_NULL) ibmpc_hardware_chips_fdc8272_advance_at(fdc->chip, elapsed_ticks);
}

lib_status ibmpc_hardware_board_base_fdc_next_due_tick(const ibmpc_hardware_board_base_fdc *fdc, lib_u64 *out_due_tick)
{
    return fdc == LIB_NULL ? LIB_STATUS_INVALID_ARGUMENT :
        ibmpc_hardware_chips_fdc8272_next_due_tick(fdc->chip, out_due_tick);
}

void ibmpc_hardware_board_base_fdc_refresh(ibmpc_hardware_board_base_fdc *fdc)
{
    if (fdc == LIB_NULL) return;
    for (lib_u8 drive = 0u; drive < IBMPC_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT; ++drive) {
        ibmpc_hardware_board_base_media_info info;
        ibmpc_hardware_board_base_media_result result;
        if (ibmpc_hardware_board_base_fdc_drive_media_query(fdc, drive, &info, &result) &&
            fdc->data.observed_media_generation[drive] != info.generation)
            fdc->data.media_changed[drive] = LIB_TRUE;
    }
    ibmpc_hardware_chips_fdc8272_poll_ready(fdc->chip);
    ibmpc_hardware_board_base_fdc_update_dir(fdc);
}

void ibmpc_hardware_board_base_fdc_finalize(ibmpc_hardware_board_base_fdc *fdc)
{
    if (fdc == LIB_NULL) return;
    ibmpc_hardware_chips_fdc8272_destroy(fdc->chip);
    fdc->chip = LIB_NULL;
    lib_memory_set(&fdc->data, 0u, sizeof(fdc->data));
    lib_memory_set(&fdc->connect, 0u, sizeof(fdc->connect));
    lib_memory_set(fdc->drive_cylinder, 0u, sizeof(fdc->drive_cylinder));
}
