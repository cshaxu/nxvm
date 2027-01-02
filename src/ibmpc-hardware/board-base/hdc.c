#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/chips/hdc/hdc_words_interface.h"
#include "ibmpc-hardware/board-base/hdc_words_interface.h"
#include "ibmpc-hardware/board-base/hdc.h"

static lib_status ibmpc_hardware_board_base_hdc_connect(ibmpc_hardware_board_base_hdc *hdc,
    const ibmpc_hardware_board_base_media_registry *media_registry,
    ibmpc_hardware_board_base_media_id media_id, ibmpc_hardware_board_base_media_id slave_media_id,
    ibmpc_hardware_board_base_pic_bus *pic_master, ibmpc_hardware_board_base_pic_bus *pic_slave,
    const ibmpc_hardware_board_base_hdc_config *config);
static lib_status ibmpc_hardware_board_base_hdc_initialize(ibmpc_hardware_board_base_hdc *hdc);

lib_status ibmpc_hardware_board_base_hdc_create(ibmpc_hardware_board_base_hdc **out_hdc)
{
    if (out_hdc == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_hdc = lib_allocate_zero(1u, sizeof(**out_hdc));
    return *out_hdc == LIB_NULL ? LIB_STATUS_NO_MEMORY : LIB_STATUS_OK;
}

void ibmpc_hardware_board_base_hdc_destroy(ibmpc_hardware_board_base_hdc *hdc)
{
    ibmpc_hardware_board_base_hdc_clear_configuration(hdc);
    lib_release(hdc);
}

lib_status ibmpc_hardware_board_base_hdc_configure(ibmpc_hardware_board_base_hdc *hdc,
    const ibmpc_hardware_board_base_media_registry *media_registry,
    ibmpc_hardware_board_base_media_id media_id, ibmpc_hardware_board_base_media_id slave_media_id,
    ibmpc_hardware_board_base_pic_bus *pic_master, ibmpc_hardware_board_base_pic_bus *pic_slave,
    const ibmpc_hardware_board_base_hdc_config *config)
{
    lib_status status;
    if (hdc == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (hdc->chip != LIB_NULL) return LIB_STATUS_INVALID_STATE;
    status = ibmpc_hardware_board_base_hdc_connect(hdc, media_registry, media_id,
        slave_media_id, pic_master, pic_slave, config);
    if (status == LIB_STATUS_OK) status = ibmpc_hardware_board_base_hdc_initialize(hdc);
    if (status != LIB_STATUS_OK) ibmpc_hardware_board_base_hdc_clear_configuration(hdc);
    return status;
}

static ibmpc_hardware_chips_hdc_geometry ibmpc_hardware_board_base_hdc_geometry(ibmpc_hardware_board_base_media_geometry geometry)
{
    return (ibmpc_hardware_chips_hdc_geometry){geometry.logical_sector_count, geometry.bytes_per_sector,
        geometry.cylinders, geometry.heads, geometry.sectors_per_track};
}

static ibmpc_hardware_chips_hdc_record_result ibmpc_hardware_board_base_hdc_result(lib_status status, ibmpc_hardware_board_base_media_result result)
{
    if (status != LIB_STATUS_OK) return IBMPC_HARDWARE_CHIPS_HDC_RECORD_FAILURE;
    switch (result) {
    case IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK: return IBMPC_HARDWARE_CHIPS_HDC_RECORD_OK;
    case IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT: return IBMPC_HARDWARE_CHIPS_HDC_RECORD_ABSENT;
    case IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE: return IBMPC_HARDWARE_CHIPS_HDC_RECORD_RANGE;
    case IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY: return IBMPC_HARDWARE_CHIPS_HDC_RECORD_PROTECTED;
    case IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_BAD_TRACK: return IBMPC_HARDWARE_CHIPS_HDC_RECORD_BAD_TRACK;
    default: return IBMPC_HARDWARE_CHIPS_HDC_RECORD_FAILURE;
    }
}

static ibmpc_hardware_board_base_media_id ibmpc_hardware_board_base_hdc_media(const ibmpc_hardware_board_base_hdc *hdc, lib_u8 unit)
{
    return unit == 0u ? hdc->connect.media_id : hdc->connect.slave_media_id;
}

static ibmpc_hardware_chips_hdc_record_result ibmpc_hardware_board_base_hdc_query(void *context, lib_u8 unit, ibmpc_hardware_chips_hdc_medium *out)
{
    ibmpc_hardware_board_base_hdc *hdc = context;
    ibmpc_hardware_board_base_media_info info = {0};
    ibmpc_hardware_board_base_media_result result = IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    lib_status status = ibmpc_hardware_board_base_media_query(hdc->connect.media_registry,
        ibmpc_hardware_board_base_hdc_media(hdc, unit), &info, &result);
    *out = (ibmpc_hardware_chips_hdc_medium){.geometry = ibmpc_hardware_board_base_hdc_geometry(info.geometry),
        .present = info.present,
        .read_only = (info.capabilities & IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_READ_ONLY) != 0u,
        .non_rotating = (info.capabilities & IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_NON_ROTATING) != 0u,
        .geometry_known = (info.capabilities & IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_GEOMETRY_KNOWN) != 0u};
    return ibmpc_hardware_board_base_hdc_result(status, result);
}

static lib_u32 ibmpc_hardware_board_base_hdc_transfer(void *context, lib_u8 unit, lib_u64 sector,
    lib_u32 count, lib_u8 *data, lib_bool read)
{
    const ibmpc_hardware_board_base_hdc *hdc = context;
    return ibmpc_hardware_board_base_media_transfer_records(hdc->connect.media_registry,
        ibmpc_hardware_board_base_hdc_media(hdc, unit), sector, count, data, read);
}

static ibmpc_hardware_chips_hdc_record_result ibmpc_hardware_board_base_hdc_read(void *context, lib_u8 unit,
    lib_u64 sector, ibmpc_hardware_chips_hdc_record *out_record)
{
    ibmpc_hardware_board_base_hdc *hdc = context;
    ibmpc_hardware_board_base_media_result result = IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    ibmpc_hardware_board_base_media_record record = {0};
    lib_status status = ibmpc_hardware_board_base_media_read_record(hdc->connect.media_registry,
        ibmpc_hardware_board_base_hdc_media(hdc, unit), sector, &record, &result);
    if (status == LIB_STATUS_OK && result == IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) {
        lib_memory_copy(out_record->data, record.data, sizeof(record.data));
        lib_memory_copy(out_record->ecc, record.ecc, sizeof(record.ecc));
        out_record->ecc_present = record.ecc_present;
    }
    return ibmpc_hardware_board_base_hdc_result(status, result);
}

static ibmpc_hardware_chips_hdc_record_result ibmpc_hardware_board_base_hdc_write(void *context, lib_u8 unit,
    lib_u64 sector, const ibmpc_hardware_chips_hdc_record *source)
{
    ibmpc_hardware_board_base_hdc *hdc = context;
    ibmpc_hardware_board_base_media_result result = IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    ibmpc_hardware_board_base_media_record record = {.ecc_present = source->ecc_present};
    lib_status status;
    lib_memory_copy(record.data, source->data, sizeof(record.data));
    lib_memory_copy(record.ecc, source->ecc, sizeof(record.ecc));
    status = ibmpc_hardware_board_base_media_write_record(hdc->connect.media_registry,
        ibmpc_hardware_board_base_hdc_media(hdc, unit), sector, &record, &result);
    return ibmpc_hardware_board_base_hdc_result(status, result);
}

static ibmpc_hardware_chips_hdc_record_result ibmpc_hardware_board_base_hdc_format_track(void *context, lib_u8 unit,
    const ibmpc_hardware_chips_hdc_track *source)
{
    ibmpc_hardware_board_base_hdc *hdc = context;
    ibmpc_hardware_board_base_media_track track = {.first_sector = source->first_sector,
        .sector_count = source->sector_count, .fill = source->fill,
        .fill_payload = source->fill_payload};
    ibmpc_hardware_board_base_media_result result = IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    lib_status status;

    lib_memory_copy(track.ids, source->ids, sizeof(track.ids));
    lib_memory_copy(track.bad, source->bad, sizeof(track.bad));
    status = ibmpc_hardware_board_base_media_format_track(hdc->connect.media_registry,
        ibmpc_hardware_board_base_hdc_media(hdc, unit), &track, &result);
    return ibmpc_hardware_board_base_hdc_result(status, result);
}

static void ibmpc_hardware_board_base_hdc_irq(void *context, lib_bool asserted)
{
    ibmpc_hardware_board_base_hdc *hdc = context;
    if (asserted) ibmpc_hardware_board_base_pic_irq_source_assert(hdc->connect.irq_source);
    else ibmpc_hardware_board_base_pic_irq_source_deassert(hdc->connect.irq_source);
}

static void ibmpc_hardware_board_base_hdc_drq(void *context, lib_bool asserted)
{
    ibmpc_hardware_board_base_hdc *hdc = context;
    if (asserted) {
        if (hdc->connect.dma_request_assert != LIB_NULL)
            hdc->connect.dma_request_assert(hdc->connect.dma_request_owner, &hdc->connect.dma_request);
    } else if (hdc->connect.dma_request_deassert != LIB_NULL) {
        hdc->connect.dma_request_deassert(hdc->connect.dma_request_owner, &hdc->connect.dma_request);
    }
}

static lib_status ibmpc_hardware_board_base_hdc_register(const ibmpc_hardware_board_base_hdc *hdc, lib_u16 port,
    ibmpc_hardware_chips_hdc_register *out)
{
    const ibmpc_hardware_board_base_hdc_config *config = &hdc->connect.config;
    if (config->protocol == IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_XEBEC_XT) {
        if (port == config->bus.xebec.data_port) *out = IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DATA;
        else if (port == config->bus.xebec.hardware_status_reset_port) *out = IBMPC_HARDWARE_CHIPS_HDC_REGISTER_XEBEC_RESET;
        else if (port == config->bus.xebec.jumpers_select_port) *out = IBMPC_HARDWARE_CHIPS_HDC_REGISTER_XEBEC_SELECT;
        else if (port == config->bus.xebec.dma_irq_mask_port) *out = IBMPC_HARDWARE_CHIPS_HDC_REGISTER_XEBEC_MASK;
        else return LIB_STATUS_UNSUPPORTED;
    } else {
        const ibmpc_hardware_board_base_hdc_task_file_config *bus = &config->bus.task_file;
        const lib_u16 ports[] = {bus->data_port, bus->error_features_port,
            bus->sector_count_port, bus->sector_number_port, bus->cylinder_low_port,
            bus->cylinder_high_port, bus->drive_head_port, bus->status_command_port,
            bus->alternate_status_device_control_port};
        const ibmpc_hardware_chips_hdc_register registers[] = {IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DATA,
            IBMPC_HARDWARE_CHIPS_HDC_REGISTER_ERROR_FEATURES, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT,
            IBMPC_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_NUMBER, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_LOW,
            IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_HIGH, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_DRIVE_HEAD,
            IBMPC_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND, IBMPC_HARDWARE_CHIPS_HDC_REGISTER_CONTROL};
        for (lib_size i = 0u; i < sizeof(ports) / sizeof(ports[0]); ++i) {
            if (port == ports[i]) {
                *out = registers[i];
                return LIB_STATUS_OK;
            }
        }
        return LIB_STATUS_UNSUPPORTED;
    }
    return LIB_STATUS_OK;
}

lib_bool ibmpc_hardware_board_base_hdc_read_words(void *context, lib_u8 *destination, lib_u32 count)
{
    ibmpc_hardware_board_base_hdc *hdc = context;
    return ibmpc_hardware_chips_hdc_read_words(hdc->chip, destination, count);
}

static lib_status ibmpc_hardware_board_base_hdc_port_read(void *context, lib_u16 port, lib_u64 tick,
    lib_u32 *out)
{
    (void)tick;
    ibmpc_hardware_board_base_hdc *hdc = context;
    ibmpc_hardware_chips_hdc_register reg;
    lib_status status;
    if (hdc == LIB_NULL || out == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out = 0u;
    status = ibmpc_hardware_board_base_hdc_register(hdc, port, &reg);
    if (status != LIB_STATUS_OK) return status;
    if (hdc->chip == LIB_NULL) return LIB_STATUS_INVALID_STATE;
    return ibmpc_hardware_chips_hdc_read(hdc->chip, reg, out);
}

static lib_status ibmpc_hardware_board_base_hdc_port_write(void *context, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    (void)access_bytes;
    ibmpc_hardware_board_base_hdc *hdc = context;
    ibmpc_hardware_chips_hdc_register reg;
    lib_status status;
    if (hdc == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = ibmpc_hardware_board_base_hdc_register(hdc, port, &reg);
    if (status != LIB_STATUS_OK) return status;
    if (hdc->chip == LIB_NULL) return LIB_STATUS_INVALID_STATE;
    return ibmpc_hardware_chips_hdc_write(hdc->chip, reg, value);
}

static lib_status ibmpc_hardware_board_base_hdc_connect(ibmpc_hardware_board_base_hdc *hdc,
    const ibmpc_hardware_board_base_media_registry *media_registry,
    ibmpc_hardware_board_base_media_id media_id, ibmpc_hardware_board_base_media_id slave_media_id,
    ibmpc_hardware_board_base_pic_bus *pic_master, ibmpc_hardware_board_base_pic_bus *pic_slave, const ibmpc_hardware_board_base_hdc_config *config)
{
    lib_status status;
    if (hdc == LIB_NULL || config == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = ibmpc_hardware_board_base_pic_irq_source_bind(&hdc->connect.irq_source,
        pic_master, pic_slave, config->irq);
    if (status != LIB_STATUS_OK) return status;
    hdc->connect.media_registry = media_registry;
    hdc->connect.media_id = media_id;
    hdc->connect.slave_media_id = slave_media_id;
    hdc->connect.config = *config;
    return LIB_STATUS_OK;
}

void ibmpc_hardware_board_base_hdc_bind_dma_request(ibmpc_hardware_board_base_hdc *hdc,
    const ibmpc_hardware_board_base_dma_request_binding *binding,
    void (*request_assert)(void *owner,
        const ibmpc_hardware_board_base_dma_request_binding *binding),
    void (*request_deassert)(void *owner,
        const ibmpc_hardware_board_base_dma_request_binding *binding), void *owner)
{
    if (hdc == LIB_NULL || binding == LIB_NULL || request_assert == LIB_NULL ||
        request_deassert == LIB_NULL || owner == LIB_NULL) return;
    hdc->connect.dma_request = *binding;
    hdc->connect.dma_request_assert = request_assert;
    hdc->connect.dma_request_deassert = request_deassert;
    hdc->connect.dma_request_owner = owner;
}


static lib_status ibmpc_hardware_board_base_hdc_initialize(ibmpc_hardware_board_base_hdc *hdc)
{
    ibmpc_hardware_chips_hdc_config config = {0};
    ibmpc_hardware_chips_hdc_connection connection;
    const ibmpc_hardware_board_base_hdc_config *board;
    lib_u32 rate;

    if (hdc == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (hdc->chip != LIB_NULL) return LIB_STATUS_INVALID_STATE;
    board = &hdc->connect.config;
    switch (board->protocol) {
    case IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO: config.protocol = IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO; break;
    case IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_IBM_WD1003_ST506: config.protocol = IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_IBM_WD1003_ST506; break;
    case IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_XEBEC_XT: config.protocol = IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_XEBEC_XT; break;
    default: return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (board->model != LIB_NULL) config.extension = board->model->extension;
    config.command_ticks = board->service.command_ticks;
    config.next_sector_ticks = board->service.next_sector_ticks;
    config.immediate_polled_read = board->service.immediate_polled_read;
    if (board->protocol == IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_XEBEC_XT) {
        config.xebec_geometry = ibmpc_hardware_board_base_hdc_geometry(board->bus.xebec.expected_media_geometry);
    } else {
        config.lba48_supported = board->bus.task_file.lba48_supported;
        config.ata_dma = board->bus.task_file.ata_dma;
        config.lba28_supported = board->bus.task_file.lba28_supported;
        config.ata_power_on_cylinder_low = board->bus.task_file.ata_power_on_cylinder_low;
        config.ata_power_on_cylinder_high = board->bus.task_file.ata_power_on_cylinder_high;
        rate = board->bus.task_file.clock_ticks_per_second;
        for (lib_u32 i = 0u; i < 16u; ++i) {
            lib_u32 tenths_microsecond = i == 0u ? 350u : 5000u * i;
            config.step_ticks[i] = (lib_u32)(((lib_u64)rate * tenths_microsecond +
                9999999u) / 10000000u);
        }
    }
    connection = (ibmpc_hardware_chips_hdc_connection){.query = ibmpc_hardware_board_base_hdc_query, .read = ibmpc_hardware_board_base_hdc_read, .write = ibmpc_hardware_board_base_hdc_write,
        .irq = ibmpc_hardware_board_base_hdc_irq, .drq = ibmpc_hardware_board_base_hdc_drq, .context = hdc, .format_track = ibmpc_hardware_board_base_hdc_format_track,
        .transfer = ibmpc_hardware_board_base_hdc_transfer};
    return ibmpc_hardware_chips_hdc_create(&config, &connection, &hdc->chip);
}

void ibmpc_hardware_board_base_hdc_reset(ibmpc_hardware_board_base_hdc *hdc)
{
    if (hdc == LIB_NULL) return;
    ibmpc_hardware_chips_hdc_reset(hdc->chip);
}

void ibmpc_hardware_board_base_hdc_advance_at(ibmpc_hardware_board_base_hdc *hdc, lib_u64 now)
{
    if (hdc == LIB_NULL) return;
    ibmpc_hardware_chips_hdc_advance_at(hdc->chip, now);
}

lib_status ibmpc_hardware_board_base_hdc_next_due_tick(const ibmpc_hardware_board_base_hdc *hdc, lib_u64 *out)
{
    if (hdc == LIB_NULL || out == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (hdc->chip == LIB_NULL) return LIB_STATUS_INVALID_STATE;
    return ibmpc_hardware_chips_hdc_next_due_tick(hdc->chip, out);
}

void ibmpc_hardware_board_base_hdc_clear_configuration(ibmpc_hardware_board_base_hdc *hdc)
{
    if (hdc == LIB_NULL) return;
    ibmpc_hardware_chips_hdc_device *chip = hdc->chip;
    hdc->chip = LIB_NULL;
    ibmpc_hardware_chips_hdc_destroy(chip);
    lib_memory_set(&hdc->connect, 0, sizeof(hdc->connect));
}

const x86_core_base_machine_port_provider *ibmpc_hardware_board_base_hdc_port_provider(void)
{
    static const x86_core_base_machine_port_provider provider = {ibmpc_hardware_board_base_hdc_port_read, ibmpc_hardware_board_base_hdc_port_write};
    return &provider;
}

lib_u8 ibmpc_hardware_board_base_hdc_irq_pending(const ibmpc_hardware_board_base_hdc *hdc)
{
    return hdc != LIB_NULL && ibmpc_hardware_chips_hdc_irq_pending(hdc->chip);
}
