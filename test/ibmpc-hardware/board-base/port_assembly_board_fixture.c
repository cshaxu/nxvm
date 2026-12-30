#include "lib/types/memory_interface.h"
#include "port_assembly_board_fixture.h"
#include "board_binding_fixture_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "ibmpc-hardware/chips/fdc8272/fdc8272_interface.h"
#include "ibmpc-hardware/chips/hdc/hdc_interface.h"

static lib_bool ibmpc_hardware_test_board_base_port_rejection_pending;
static lib_bool ibmpc_hardware_test_board_base_port_rejection_reached;
static lib_size ibmpc_hardware_test_board_base_submitted_ports;

void ibmpc_hardware_test_board_base_port_assembly_reject_ports(lib_bool reject)
{
    ibmpc_hardware_test_board_base_port_rejection_pending = reject;
    ibmpc_hardware_test_board_base_port_rejection_reached = LIB_FALSE;
    ibmpc_hardware_test_board_base_submitted_ports = 0u;
    ibmpc_hardware_test_board_base_reject_ports(reject);
}

lib_bool ibmpc_hardware_test_board_base_port_assembly_ports_rejected(lib_size count)
{
    return (ibmpc_hardware_test_board_base_port_rejection_reached && ibmpc_hardware_test_board_base_submitted_ports == count) ||
        ibmpc_hardware_test_board_base_ports_rejected(count);
}

lib_size ibmpc_hardware_test_board_base_port_assembly_submitted_port_count(void)
{
    return ibmpc_hardware_test_board_base_submitted_ports + ibmpc_hardware_test_board_base_submitted_port_count();
}

static lib_status ibmpc_hardware_test_board_base_port_assembly_install_ports(x86_core_base_machine_context *machine,
    const x86_core_base_machine_port_route *routes, lib_size count)
{
    ibmpc_hardware_test_board_base_submitted_ports = count;
    if (ibmpc_hardware_test_board_base_port_rejection_pending) {
        ibmpc_hardware_test_board_base_port_rejection_reached = LIB_TRUE;
        return LIB_STATUS_NO_MEMORY;
    }
    return x86_core_base_machine_install_port_routes(machine, routes, count);
}

/* Reject the owned adapter's public publication call, not private Core nodes. */
#define x86_core_base_machine_install_port_routes ibmpc_hardware_test_board_base_port_assembly_install_ports
#include "ibmpc-hardware/board-base/pit_bus.c"
#include "ibmpc-hardware/board-base/pic_bus.c"
#undef x86_core_base_machine_install_port_routes

static lib_bool ibmpc_hardware_test_board_base_fail_fdc_create;
static lib_status ibmpc_hardware_test_board_base_port_assembly_create_fdc(ibmpc_hardware_chips_fdc8272_model model, const ibmpc_hardware_chips_fdc8272_connection *connection,
    const ibmpc_hardware_chips_fdc8272_timing *timing, ibmpc_hardware_chips_fdc8272_device **out_fdc)
{
    if (ibmpc_hardware_test_board_base_fail_fdc_create) {
        *out_fdc = LIB_NULL;
        return LIB_STATUS_NO_MEMORY;
    }
    return ibmpc_hardware_chips_fdc8272_create(model, connection, timing, out_fdc);
}

/* Inject a failed dependency at the adapter's existing create boundary. */
#define ibmpc_hardware_chips_fdc8272_create ibmpc_hardware_test_board_base_port_assembly_create_fdc
#define x86_core_base_machine_install_port_routes ibmpc_hardware_test_board_base_port_assembly_install_ports
#include "ibmpc-hardware/board-base/fdc.c"
#undef x86_core_base_machine_install_port_routes
#undef ibmpc_hardware_chips_fdc8272_create

static lib_bool ibmpc_hardware_test_board_base_fail_hdc_create;
static lib_status ibmpc_hardware_test_board_base_port_assembly_create_hdc(const ibmpc_hardware_chips_hdc_config *config,
    const ibmpc_hardware_chips_hdc_connection *connection, ibmpc_hardware_chips_hdc_device **out_hdc)
{
    if (ibmpc_hardware_test_board_base_fail_hdc_create) {
        *out_hdc = LIB_NULL;
        return LIB_STATUS_NO_MEMORY;
    }
    return ibmpc_hardware_chips_hdc_create(config, connection, out_hdc);
}

#define ibmpc_hardware_chips_hdc_create ibmpc_hardware_test_board_base_port_assembly_create_hdc
#define x86_core_base_machine_install_port_routes ibmpc_hardware_test_board_base_port_assembly_install_ports
#include "ibmpc-hardware/board-base/hdc.c"
#undef x86_core_base_machine_install_port_routes
#undef ibmpc_hardware_chips_hdc_create

ibmpc_hardware_test_board_base_port_assembly_board_observation ibmpc_hardware_test_board_base_port_assembly_board_capture(
    const ibmpc_hardware_board_base_state *board)
{
    const ibmpc_hardware_board_base_fdc fdc_zero = {0};
    const ibmpc_hardware_board_base_fdc_topology fdc_topology_zero = {0};
    const ibmpc_hardware_board_base_hdc hdc_zero = {0};
    const ibmpc_hardware_board_base_hdc_topology hdc_topology_zero = {0};
    const ibmpc_hardware_board_base_rtc_cmos_config rtc_zero = {0};
    const ibmpc_hardware_test_board_base_port_assembly_board_observation observed = {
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

lib_status ibmpc_hardware_test_board_base_port_assembly_fdc_setup(ibmpc_hardware_board_base_state *board,
    ibmpc_hardware_board_base_dma_bus **out_dma, ibmpc_hardware_board_base_dma_request_binding *out_request)
{
    const ibmpc_hardware_board_base_dma_wiring wiring = {.fdc_channel = 2u,
        .controller_count = IBMPC_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT,
        .cascade_channel = IBMPC_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL};
    const lib_status status = ibmpc_hardware_board_base_configure_dma(board, &wiring, out_request);
    *out_dma = board->shared_dma;
    return status;
}

lib_status ibmpc_hardware_test_board_base_port_assembly_fdc_try(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_media_registry *media,
    const ibmpc_hardware_board_base_dma_request_binding *request, lib_bool fail_chip)
{
    const ibmpc_hardware_board_base_fdc_topology topology = {
        .media_registry = media,
        .drives = {{1u, IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID, IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID,
            IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID}},
        .dma_request = *request,
        .config = {.dor_port = 0x03f2u, .status_port = 0x03f4u,
            .data_port = 0x03f5u, .direction_port = 0x03f7u,
            .control_port = 0x03f7u, .diagnostic_port = 0x03f0u,
            .irq = 6u, .dma_channel = 2u}
    };
    ibmpc_hardware_test_board_base_fail_fdc_create = fail_chip;
    const lib_status status = ibmpc_hardware_board_base_configure_fdc(board, &topology);
    ibmpc_hardware_test_board_base_fail_fdc_create = LIB_FALSE;
    return status;
}

lib_status ibmpc_hardware_test_board_base_port_assembly_hdc_setup(ibmpc_hardware_board_base_state *board,
    ibmpc_hardware_board_base_hdc_protocol protocol,
    ibmpc_hardware_board_base_dma_bus **out_dma)
{
    const lib_bool xebec = protocol == IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_XEBEC_XT;
    *out_dma = LIB_NULL;
    if (xebec) {
        const ibmpc_hardware_board_base_dma_wiring wiring = {.fdc_channel = 2u,
            .controller_count = IBMPC_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT,
            .cascade_channel = IBMPC_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL};
        ibmpc_hardware_board_base_dma_request_binding request = {0};
        const lib_status status = ibmpc_hardware_board_base_configure_dma(board, &wiring,
            &request);
        *out_dma = board->shared_dma;
        if (status != LIB_STATUS_OK) return status;
    }
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_test_board_base_port_assembly_hdc_try(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_media_registry *media, ibmpc_hardware_board_base_hdc_protocol protocol,
    lib_bool fail_chip)
{
    ibmpc_hardware_board_base_hdc_topology topology = {
        .media_registry = media, .media_id = 1u,
        .config = {.protocol = protocol,
            .model = protocol == IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_XEBEC_XT ? &ibmpc_hardware_board_base_xebec :
                protocol == IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_IBM_WD1003_ST506 ? &ibmpc_hardware_board_base_wd1003 : LIB_NULL, .irq = 14u,
            .bus.task_file = {
                .data_port = 0x01f0u, .error_features_port = 0x01f1u,
                .sector_count_port = 0x01f2u, .sector_number_port = 0x01f3u,
                .cylinder_low_port = 0x01f4u, .cylinder_high_port = 0x01f5u,
                .drive_head_port = 0x01f6u, .status_command_port = 0x01f7u,
                .alternate_status_device_control_port = 0x03f6u,
                .lba28_supported = protocol == IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO,
                .clock_ticks_per_second = 8000000u}}
    };
    if (protocol == IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_XEBEC_XT) {
        topology.config.irq = 5u;
        topology.config.bus.xebec = (ibmpc_hardware_board_base_hdc_xebec_config){
            .data_port = 0x0320u, .hardware_status_reset_port = 0x0321u,
            .jumpers_select_port = 0x0322u, .dma_irq_mask_port = 0x0323u,
            .dma_channel = 3u, .drive_type = IBMPC_HARDWARE_BOARD_BASE_XEBEC_DRIVE_TYPE_2,
            .expected_media_geometry = {IBMPC_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_LOGICAL_SECTOR_COUNT,
                IBMPC_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_BYTES_PER_SECTOR, IBMPC_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_CYLINDERS,
                IBMPC_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_HEADS, IBMPC_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_SECTORS_PER_TRACK}};
    }
    ibmpc_hardware_test_board_base_fail_hdc_create = fail_chip;
    const lib_status status = ibmpc_hardware_board_base_configure_hdc(board, &topology);
    ibmpc_hardware_test_board_base_fail_hdc_create = LIB_FALSE;
    return status;
}

lib_i32 ibmpc_hardware_test_board_base_port_assembly_refresh_count(ibmpc_hardware_board_base_state *board)
{
    ibmpc_hardware_chips_pit825x_device *pit = board->shared_pit;
    lib_u8 low = 0u, high = 0u;

    /* The reload becomes observable on the next input-clock cycle. */
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    return ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x40u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_pit825x_read_counter(pit, 1u, &low) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_pit825x_read_counter(pit, 1u, &high) != LIB_STATUS_OK ||
        low != 18u || high != 0u;
}
