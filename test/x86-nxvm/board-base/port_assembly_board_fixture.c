#include "lib/types/types_interface.h"
#include "port_assembly_board_fixture.h"
#include "board_binding_fixture_interface.h"
#include "x86-nxvm/board-base/machine_board_state.h"
#include "x86-nxvm/chips/fdc8272/fdc8272_interface.h"
#include "x86-nxvm/chips/hdc/hdc_interface.h"

static lib_bool reject_ports;
static lib_bool port_rejection_reached;
static lib_size submitted_ports;

void test_port_assembly_reject_ports(lib_bool reject)
{
    reject_ports = reject;
    port_rejection_reached = LIB_FALSE;
    submitted_ports = 0u;
    test_board_reject_ports(reject);
}

lib_bool test_port_assembly_ports_rejected(lib_size count)
{
    return (port_rejection_reached && submitted_ports == count) ||
        test_board_ports_rejected(count);
}

lib_size test_port_assembly_submitted_port_count(void)
{
    return submitted_ports + test_board_submitted_port_count();
}

static lib_status port_assembly_install_ports(x86_core_machine *machine,
    const x86_core_machine_port_route *routes, lib_size count)
{
    submitted_ports = count;
    if (reject_ports) {
        port_rejection_reached = LIB_TRUE;
        return LIB_STATUS_NO_MEMORY;
    }
    return x86_core_machine_install_port_routes(machine, routes, count);
}

/* Reject the owned adapter's public publication call, not private Core nodes. */
#define x86_core_machine_install_port_routes port_assembly_install_ports
#include "x86-nxvm/board-base/pit_bus.c"
#include "x86-nxvm/board-base/pic_bus.c"
#undef x86_core_machine_install_port_routes

static lib_bool fail_fdc_create;
static lib_status port_assembly_create_fdc(x86_fdc_model model, const x86_fdc_connection *connection,
    const x86_fdc_timing *timing, x86_fdc **out_fdc)
{
    if (fail_fdc_create) {
        *out_fdc = LIB_NULL;
        return LIB_STATUS_NO_MEMORY;
    }
    return x86_fdc_create(model, connection, timing, out_fdc);
}

/* Inject a failed dependency at the adapter's existing create boundary. */
#define x86_fdc_create port_assembly_create_fdc
#define x86_core_machine_install_port_routes port_assembly_install_ports
#include "x86-nxvm/board-base/fdc.c"
#undef x86_core_machine_install_port_routes
#undef x86_fdc_create

static lib_bool fail_hdc_create;
static lib_status port_assembly_create_hdc(const x86_hdc_config *config,
    const x86_hdc_connection *connection, x86_hdc **out_hdc)
{
    if (fail_hdc_create) {
        *out_hdc = LIB_NULL;
        return LIB_STATUS_NO_MEMORY;
    }
    return x86_hdc_create(config, connection, out_hdc);
}

#define x86_hdc_create port_assembly_create_hdc
#define x86_core_machine_install_port_routes port_assembly_install_ports
#include "x86-nxvm/board-base/hdc.c"
#undef x86_core_machine_install_port_routes
#undef x86_hdc_create

test_port_assembly_board_observation test_port_assembly_board_capture(
    const x86_nxvm_board_state *board)
{
    const x86_nxvm_board_fdc fdc_zero = {0};
    const x86_nxvm_board_fdc_topology fdc_topology_zero = {0};
    const x86_nxvm_board_hdc hdc_zero = {0};
    const x86_nxvm_board_hdc_topology hdc_topology_zero = {0};
    const x86_nxvm_board_rtc_cmos_config rtc_zero = {0};
    const test_port_assembly_board_observation observed = {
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

lib_status test_port_assembly_fdc_setup(x86_nxvm_board_state *board,
    x86_nxvm_board_dma_bus **out_dma, x86_nxvm_board_dma_request_binding *out_request)
{
    const x86_nxvm_board_dma_wiring wiring = {.fdc_channel = 2u,
        .controller_count = X86_NXVM_BOARD_DMA_CONTROLLER_COUNT,
        .cascade_channel = X86_NXVM_BOARD_DMA_CASCADE_CHANNEL};
    const lib_status status = x86_nxvm_board_configure_dma(board, &wiring, out_request);
    *out_dma = board->shared_dma;
    return status;
}

lib_status test_port_assembly_fdc_try(x86_nxvm_board_state *board,
    const x86_nxvm_board_media_registry *media,
    const x86_nxvm_board_dma_request_binding *request, lib_bool fail_chip)
{
    const x86_nxvm_board_fdc_topology topology = {
        .media_registry = media,
        .drives = {{1u, X86_NXVM_BOARD_MEDIA_ID_INVALID, X86_NXVM_BOARD_MEDIA_ID_INVALID,
            X86_NXVM_BOARD_MEDIA_ID_INVALID}},
        .dma_request = *request,
        .config = {.dor_port = 0x03f2u, .status_port = 0x03f4u,
            .data_port = 0x03f5u, .direction_port = 0x03f7u,
            .control_port = 0x03f7u, .diagnostic_port = 0x03f0u,
            .irq = 6u, .dma_channel = 2u}
    };
    fail_fdc_create = fail_chip;
    const lib_status status = x86_nxvm_board_configure_fdc(board, &topology);
    fail_fdc_create = LIB_FALSE;
    return status;
}

lib_status test_port_assembly_hdc_setup(x86_nxvm_board_state *board,
    const x86_nxvm_board_media_registry *media, x86_nxvm_board_hdc_protocol protocol,
    x86_nxvm_board_dma_bus **out_dma)
{
    const lib_bool xebec = protocol == X86_NXVM_BOARD_HDC_PROTOCOL_XEBEC_XT;
    const lib_bool compaq = protocol == X86_NXVM_BOARD_HDC_PROTOCOL_COMPAQ_WD_40MB;
    *out_dma = LIB_NULL;
    if (xebec || compaq) {
        const x86_nxvm_board_dma_wiring wiring = {.fdc_channel = 2u,
            .controller_count = X86_NXVM_BOARD_DMA_CONTROLLER_COUNT,
            .cascade_channel = X86_NXVM_BOARD_DMA_CASCADE_CHANNEL};
        x86_nxvm_board_fdc_topology fdc = {.media_registry = media,
            .drives = {{1u, 0u, 0u, 0u}},
            .config = {.dor_port = 0x03f2u, .status_port = 0x03f4u,
                .data_port = 0x03f5u, .direction_port = 0x03f7u,
                .control_port = 0x03f7u, .irq = 6u, .dma_channel = 2u}};
        const lib_status status = x86_nxvm_board_configure_dma(board, &wiring,
            &fdc.dma_request);
        *out_dma = board->shared_dma;
        if (status != LIB_STATUS_OK) return status;
        if (compaq) return x86_nxvm_board_configure_fdc(board, &fdc);
    }
    return LIB_STATUS_OK;
}

lib_status test_port_assembly_hdc_try(x86_nxvm_board_state *board,
    const x86_nxvm_board_media_registry *media, x86_nxvm_board_hdc_protocol protocol,
    lib_bool fail_chip)
{
    x86_nxvm_board_hdc_topology topology = {
        .media_registry = media, .media_id = 1u,
        .config = {.protocol = protocol, .irq = 14u,
            .bus.task_file = {
                .data_port = 0x01f0u, .error_features_port = 0x01f1u,
                .sector_count_port = 0x01f2u, .sector_number_port = 0x01f3u,
                .cylinder_low_port = 0x01f4u, .cylinder_high_port = 0x01f5u,
                .drive_head_port = 0x01f6u, .status_command_port = 0x01f7u,
                .alternate_status_device_control_port = 0x03f6u,
                .lba28_supported = protocol == X86_NXVM_BOARD_HDC_PROTOCOL_ATA_PIO,
                .clock_ticks_per_second = 8000000u}}
    };
    if (protocol == X86_NXVM_BOARD_HDC_PROTOCOL_COMPAQ_WD_40MB)
        topology.config.bus.task_file.drive_address_port = 0x03f7u;
    if (protocol == X86_NXVM_BOARD_HDC_PROTOCOL_XEBEC_XT) {
        topology.config.irq = 5u;
        topology.config.bus.xebec = (x86_nxvm_board_hdc_xebec_config){
            .data_port = 0x0320u, .hardware_status_reset_port = 0x0321u,
            .jumpers_select_port = 0x0322u, .dma_irq_mask_port = 0x0323u,
            .dma_channel = 3u, .drive_type = X86_NXVM_BOARD_XEBEC_DRIVE_TYPE_2,
            .expected_media_geometry = {X86_NXVM_BOARD_XEBEC_TYPE_2_LOGICAL_SECTOR_COUNT,
                X86_NXVM_BOARD_XEBEC_TYPE_2_BYTES_PER_SECTOR, X86_NXVM_BOARD_XEBEC_TYPE_2_CYLINDERS,
                X86_NXVM_BOARD_XEBEC_TYPE_2_HEADS, X86_NXVM_BOARD_XEBEC_TYPE_2_SECTORS_PER_TRACK}};
    }
    fail_hdc_create = fail_chip;
    const lib_status status = x86_nxvm_board_configure_hdc(board, &topology);
    fail_hdc_create = LIB_FALSE;
    return status;
}

lib_status test_port_assembly_hdc_address_read(x86_nxvm_board_state *board,
    lib_u32 *out_value)
{
    return x86_nxvm_board_hdc_port_provider()->read(board->hdc, 0x03f7u, 0u, out_value);
}

lib_status test_port_assembly_fdc_address_read(x86_nxvm_board_state *board,
    lib_u32 *out_value)
{
    return x86_nxvm_board_fdc_port_read(board->fdc, 0x03f7u, 0u, out_value);
}

lib_i32 test_port_assembly_refresh_count(x86_nxvm_board_state *board)
{
    x86_pit *pit = board->shared_pit;
    lib_u8 low = 0u, high = 0u;

    /* The reload becomes observable on the next input-clock cycle. */
    x86_pit_advance(pit, 1u);
    return x86_pit_write_register(pit, 3u, 0x40u) != LIB_STATUS_OK ||
        x86_pit_read_counter(pit, 1u, &low) != LIB_STATUS_OK ||
        x86_pit_read_counter(pit, 1u, &high) != LIB_STATUS_OK ||
        low != 18u || high != 0u;
}
