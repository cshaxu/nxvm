#include "lib/types/memory_interface.h"
#include "port_assembly_board_fixture.h"
#include "board_binding_fixture_interface.h"
#include "nxvm-hardware/board-base/machine_board_state.h"
#include "nxvm-hardware/chips/fdc8272/fdc8272_interface.h"
#include "nxvm-hardware/chips/hdc/hdc_interface.h"

static lib_bool nxvm_hardware_test_board_base_port_rejection_pending;
static lib_bool nxvm_hardware_test_board_base_port_rejection_reached;
static lib_size nxvm_hardware_test_board_base_submitted_ports;

void nxvm_hardware_test_board_base_port_assembly_reject_ports(lib_bool reject)
{
    nxvm_hardware_test_board_base_port_rejection_pending = reject;
    nxvm_hardware_test_board_base_port_rejection_reached = LIB_FALSE;
    nxvm_hardware_test_board_base_submitted_ports = 0u;
    nxvm_hardware_test_board_base_reject_ports(reject);
}

lib_bool nxvm_hardware_test_board_base_port_assembly_ports_rejected(lib_size count)
{
    return (nxvm_hardware_test_board_base_port_rejection_reached && nxvm_hardware_test_board_base_submitted_ports == count) ||
        nxvm_hardware_test_board_base_ports_rejected(count);
}

lib_size nxvm_hardware_test_board_base_port_assembly_submitted_port_count(void)
{
    return nxvm_hardware_test_board_base_submitted_ports + nxvm_hardware_test_board_base_submitted_port_count();
}

static lib_status nxvm_hardware_test_board_base_port_assembly_install_ports(x86_core_base_machine_context *machine,
    const x86_core_base_machine_port_route *routes, lib_size count)
{
    nxvm_hardware_test_board_base_submitted_ports = count;
    if (nxvm_hardware_test_board_base_port_rejection_pending) {
        nxvm_hardware_test_board_base_port_rejection_reached = LIB_TRUE;
        return LIB_STATUS_NO_MEMORY;
    }
    return x86_core_base_machine_install_port_routes(machine, routes, count);
}

/* Reject the owned adapter's public publication call, not private Core nodes. */
#define x86_core_base_machine_install_port_routes nxvm_hardware_test_board_base_port_assembly_install_ports
#include "nxvm-hardware/board-base/pit_bus.c"
#include "nxvm-hardware/board-base/pic_bus.c"
#undef x86_core_base_machine_install_port_routes

static lib_bool nxvm_hardware_test_board_base_fail_fdc_create;
static lib_status nxvm_hardware_test_board_base_port_assembly_create_fdc(nxvm_hardware_chips_fdc8272_model model, const nxvm_hardware_chips_fdc8272_connection *connection,
    const nxvm_hardware_chips_fdc8272_timing *timing, nxvm_hardware_chips_fdc8272_device **out_fdc)
{
    if (nxvm_hardware_test_board_base_fail_fdc_create) {
        *out_fdc = LIB_NULL;
        return LIB_STATUS_NO_MEMORY;
    }
    return nxvm_hardware_chips_fdc8272_create(model, connection, timing, out_fdc);
}

/* Inject a failed dependency at the adapter's existing create boundary. */
#define nxvm_hardware_chips_fdc8272_create nxvm_hardware_test_board_base_port_assembly_create_fdc
#define x86_core_base_machine_install_port_routes nxvm_hardware_test_board_base_port_assembly_install_ports
#include "nxvm-hardware/board-base/fdc.c"
#undef x86_core_base_machine_install_port_routes
#undef nxvm_hardware_chips_fdc8272_create

static lib_bool nxvm_hardware_test_board_base_fail_hdc_create;
static lib_status nxvm_hardware_test_board_base_port_assembly_create_hdc(const nxvm_hardware_chips_hdc_config *config,
    const nxvm_hardware_chips_hdc_connection *connection, nxvm_hardware_chips_hdc_device **out_hdc)
{
    if (nxvm_hardware_test_board_base_fail_hdc_create) {
        *out_hdc = LIB_NULL;
        return LIB_STATUS_NO_MEMORY;
    }
    return nxvm_hardware_chips_hdc_create(config, connection, out_hdc);
}

#define nxvm_hardware_chips_hdc_create nxvm_hardware_test_board_base_port_assembly_create_hdc
#define x86_core_base_machine_install_port_routes nxvm_hardware_test_board_base_port_assembly_install_ports
#include "nxvm-hardware/board-base/hdc.c"
#undef x86_core_base_machine_install_port_routes
#undef nxvm_hardware_chips_hdc_create

nxvm_hardware_test_board_base_port_assembly_board_observation nxvm_hardware_test_board_base_port_assembly_board_capture(
    const nxvm_hardware_board_base_state *board)
{
    const nxvm_hardware_board_base_fdc fdc_zero = {0};
    const nxvm_hardware_board_base_fdc_topology fdc_topology_zero = {0};
    const nxvm_hardware_board_base_hdc hdc_zero = {0};
    const nxvm_hardware_board_base_hdc_topology hdc_topology_zero = {0};
    const nxvm_hardware_board_base_rtc_cmos_config rtc_zero = {0};
    const nxvm_hardware_test_board_base_port_assembly_board_observation observed = {
        .fdc_configured = board->fdc_configured != 0u,
        .fdc_zero = lib_memory_compare(board->fdc, &fdc_zero,
            sizeof(fdc_zero)) == 0,
        .fdc_topology_zero = lib_memory_compare(&board->fdc_topology,
            &fdc_topology_zero, sizeof(fdc_topology_zero)) == 0,
        .rtc_configured = board->rtc_cmos_configured != 0u,
        .rtc_present = board->shared_rtc != LIB_NULL,
        .rtc_config_zero = lib_memory_compare(&board->rtc_cmos_config,
            &rtc_zero, sizeof(rtc_zero)) == 0,
        .hdc_configured = board->hdc_configured != 0u,
        .hdc_zero = lib_memory_compare(board->hdc, &hdc_zero,
            sizeof(hdc_zero)) == 0,
        .hdc_topology_zero = lib_memory_compare(&board->hdc_topology,
            &hdc_topology_zero, sizeof(hdc_topology_zero)) == 0,
        .hdc_dma_unbound = board->hdc_dma_request.core_token == 0u,
        .parity_bound = board->planar_parity != LIB_NULL,
        .profile_bound = board->profile_binding.context != LIB_NULL
    };
    return observed;
}

lib_status nxvm_hardware_test_board_base_port_assembly_fdc_setup(nxvm_hardware_board_base_state *board,
    nxvm_hardware_board_base_dma_bus **out_dma, nxvm_hardware_board_base_dma_request_binding *out_request)
{
    const nxvm_hardware_board_base_dma_wiring wiring = {.fdc_channel = 2u,
        .controller_count = NXVM_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT,
        .cascade_channel = NXVM_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL};
    const lib_status status = nxvm_hardware_board_base_configure_dma(board, &wiring, out_request);
    *out_dma = board->shared_dma;
    return status;
}

lib_status nxvm_hardware_test_board_base_port_assembly_fdc_try(nxvm_hardware_board_base_state *board,
    const nxvm_hardware_board_base_media_registry *media,
    const nxvm_hardware_board_base_dma_request_binding *request, lib_bool fail_chip)
{
    const nxvm_hardware_board_base_fdc_topology topology = {
        .media_registry = media,
        .drives = {{1u, NXVM_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID, NXVM_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID,
            NXVM_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID}},
        .dma_request = *request,
        .config = {.dor_port = 0x03f2u, .status_port = 0x03f4u,
            .data_port = 0x03f5u, .direction_port = 0x03f7u,
            .control_port = 0x03f7u, .diagnostic_port = 0x03f0u,
            .irq = 6u, .dma_channel = 2u}
    };
    nxvm_hardware_test_board_base_fail_fdc_create = fail_chip;
    const lib_status status = nxvm_hardware_board_base_configure_fdc(board, &topology);
    nxvm_hardware_test_board_base_fail_fdc_create = LIB_FALSE;
    return status;
}

lib_status nxvm_hardware_test_board_base_port_assembly_hdc_setup(nxvm_hardware_board_base_state *board,
    nxvm_hardware_board_base_hdc_protocol protocol,
    nxvm_hardware_board_base_dma_bus **out_dma)
{
    const lib_bool xebec = protocol == NXVM_HARDWARE_BOARD_BASE_HDC_PROTOCOL_XEBEC_XT;
    *out_dma = LIB_NULL;
    if (xebec) {
        const nxvm_hardware_board_base_dma_wiring wiring = {.fdc_channel = 2u,
            .controller_count = NXVM_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT,
            .cascade_channel = NXVM_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL};
        nxvm_hardware_board_base_dma_request_binding request = {0};
        const lib_status status = nxvm_hardware_board_base_configure_dma(board, &wiring,
            &request);
        *out_dma = board->shared_dma;
        if (status != LIB_STATUS_OK) return status;
    }
    return LIB_STATUS_OK;
}

lib_status nxvm_hardware_test_board_base_port_assembly_hdc_try(nxvm_hardware_board_base_state *board,
    const nxvm_hardware_board_base_media_registry *media, nxvm_hardware_board_base_hdc_protocol protocol,
    lib_bool fail_chip)
{
    nxvm_hardware_board_base_hdc_topology topology = {
        .media_registry = media, .media_id = 1u,
        .config = {.protocol = protocol,
            .model = protocol == NXVM_HARDWARE_BOARD_BASE_HDC_PROTOCOL_XEBEC_XT ? &nxvm_hardware_board_base_xebec :
                protocol == NXVM_HARDWARE_BOARD_BASE_HDC_PROTOCOL_IBM_WD1003_ST506 ? &nxvm_hardware_board_base_wd1003 : LIB_NULL, .irq = 14u,
            .bus.task_file = {
                .data_port = 0x01f0u, .error_features_port = 0x01f1u,
                .sector_count_port = 0x01f2u, .sector_number_port = 0x01f3u,
                .cylinder_low_port = 0x01f4u, .cylinder_high_port = 0x01f5u,
                .drive_head_port = 0x01f6u, .status_command_port = 0x01f7u,
                .alternate_status_device_control_port = 0x03f6u,
                .lba28_supported = protocol == NXVM_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO,
                .clock_ticks_per_second = 8000000u}}
    };
    if (protocol == NXVM_HARDWARE_BOARD_BASE_HDC_PROTOCOL_XEBEC_XT) {
        topology.config.irq = 5u;
        topology.config.bus.xebec = (nxvm_hardware_board_base_hdc_xebec_config){
            .data_port = 0x0320u, .hardware_status_reset_port = 0x0321u,
            .jumpers_select_port = 0x0322u, .dma_irq_mask_port = 0x0323u,
            .dma_channel = 3u, .drive_type = NXVM_HARDWARE_BOARD_BASE_XEBEC_DRIVE_TYPE_2,
            .expected_media_geometry = {NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_LOGICAL_SECTOR_COUNT,
                NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_BYTES_PER_SECTOR, NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_CYLINDERS,
                NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_HEADS, NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_SECTORS_PER_TRACK}};
    }
    nxvm_hardware_test_board_base_fail_hdc_create = fail_chip;
    const lib_status status = nxvm_hardware_board_base_configure_hdc(board, &topology);
    nxvm_hardware_test_board_base_fail_hdc_create = LIB_FALSE;
    return status;
}

lib_i32 nxvm_hardware_test_board_base_port_assembly_refresh_count(nxvm_hardware_board_base_state *board)
{
    nxvm_hardware_chips_pit825x_device *pit = board->shared_pit;
    lib_u8 low = 0u, high = 0u;

    /* The reload becomes observable on the next input-clock cycle. */
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    return nxvm_hardware_chips_pit825x_write_register(pit, 3u, 0x40u) != LIB_STATUS_OK ||
        nxvm_hardware_chips_pit825x_read_counter(pit, 1u, &low) != LIB_STATUS_OK ||
        nxvm_hardware_chips_pit825x_read_counter(pit, 1u, &high) != LIB_STATUS_OK ||
        low != 18u || high != 0u;
}
