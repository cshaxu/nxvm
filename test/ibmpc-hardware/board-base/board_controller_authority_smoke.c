#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "pic_fixture.h"
#include "hdc_fixture.h"
#include "fdc_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "ibmpc-hardware/board-base/media_interface.h"

static lib_i32 ibmpc_hardware_test_board_base_verify_partial_board_cleanup(void)
{
    const x86_core_base_machine_executor_config executor = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
        .ticks_per_instruction = 1u
    };
    const ibmpc_hardware_board_base_config invalid_board = {
        .clock_plan.pit = {1u, 0u}
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;

    if (x86_core_base_machine_neutral_create(&executor, &machine) !=
            LIB_STATUS_OK) return 1;
    /* Board construction failure owns and destroys the unpublished Core. */
    return ibmpc_hardware_board_base_attach_machine(machine, &invalid_board, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || board != LIB_NULL;
}

static void ibmpc_hardware_test_board_base_controller_fdc_command(ibmpc_hardware_board_base_fdc *fdc, x86_core_base_machine_context *port,
    const lib_u8 *bytes, lib_size count)
{
    lib_size index;

    for (index = 0u; index < count; ++index) {
        ibmpc_hardware_test_board_base_fdc_port_write(port, 0x03f5u, bytes[index]);
    }
    ibmpc_hardware_test_board_base_fdc_advance(fdc);
}

static lib_i32 ibmpc_hardware_test_board_base_controller_fdc_result(ibmpc_hardware_board_base_fdc *fdc, x86_core_base_machine_context *port,
    lib_u8 *result, lib_size count)
{
    lib_size index;

    ibmpc_hardware_test_board_base_fdc_advance(fdc);
    for (index = 0u; index < count; ++index) {
        result[index] = (lib_u8)ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f5u);
    }
    return (ibmpc_hardware_test_board_base_fdc_port_read(port, 0x03f4u) &
        (IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_CB | IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_DIO)) == 0u;
}

static lib_i32 ibmpc_hardware_test_board_base_controller_hdc_program_chs(x86_core_base_machine_context *machine,
    const ibmpc_hardware_board_base_hdc_config *config)
{
    return x86_core_base_machine_bus_write(machine, config->bus.task_file.sector_count_port, 1u) ==
            LIB_STATUS_OK &&
        x86_core_base_machine_bus_write(machine, config->bus.task_file.sector_number_port, 1u) ==
            LIB_STATUS_OK &&
        x86_core_base_machine_bus_write(machine, config->bus.task_file.cylinder_low_port, 0u) ==
            LIB_STATUS_OK &&
        x86_core_base_machine_bus_write(machine, config->bus.task_file.cylinder_high_port, 0u) ==
            LIB_STATUS_OK &&
        x86_core_base_machine_bus_write(machine, config->bus.task_file.drive_head_port, 0u) ==
            LIB_STATUS_OK;
}

lib_i32 main(void)
{
    static const lib_u8 specify_non_dma[] = {0x03u, 0xdfu, 0x03u};
    static const lib_u8 read_absent[] = {
        0xe6u, 0x00u, 0x00u, 0x00u, 0x01u, 0x02u, 0x01u, 0x1bu, 0xffu
    };
    static const lib_u8 write_absent[] = {
        0xc5u, 0x00u, 0x00u, 0x00u, 0x01u, 0x02u, 0x01u, 0x1bu, 0xffu
    };
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
        .ticks_per_instruction = 1u
    };
    const ibmpc_hardware_board_base_dma_wiring dma_wiring = { .fdc_channel = 2u,
        .controller_count = IBMPC_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT,
        .cascade_channel = IBMPC_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL };
    const ibmpc_hardware_board_base_fdc_config fdc_config = {
        .dor_port = 0x03f2u, .status_port = 0x03f4u, .data_port = 0x03f5u,
        .direction_port = 0x03f7u, .control_port = 0x03f7u,
        .irq = 6u, .dma_channel = 2u
    };
    const ibmpc_hardware_board_base_hdc_config hdc_config = {
        .protocol = IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO,
        .irq = 14u, .bus.task_file = {
            .data_port = 0x01f0u, .error_features_port = 0x01f1u,
            .sector_count_port = 0x01f2u, .sector_number_port = 0x01f3u,
            .cylinder_low_port = 0x01f4u, .cylinder_high_port = 0x01f5u,
            .drive_head_port = 0x01f6u, .status_command_port = 0x01f7u,
            .alternate_status_device_control_port = 0x03f6u,
            .lba28_supported = LIB_TRUE}
    };
    ibmpc_hardware_board_base_media_registry *media = LIB_NULL;
    ibmpc_hardware_board_base_dma_request_binding dma_request = {0};
    ibmpc_hardware_board_base_fdc_topology fdc_topology = {
        .media_registry = LIB_NULL,
        .drives = {{1u, IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID,
            IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID, IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID}},
        .config = {
            .dor_port = 0x03f2u, .status_port = 0x03f4u, .data_port = 0x03f5u,
            .direction_port = 0x03f7u, .control_port = 0x03f7u,
            .irq = 6u, .dma_channel = 2u
        }
    };
    ibmpc_hardware_board_base_hdc_topology hdc_topology = {
        .media_registry = LIB_NULL,
        .media_id = 2u,
        .config = {
            .protocol = IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO, .irq = 14u,
            .bus.task_file = {
                .data_port = 0x01f0u, .error_features_port = 0x01f1u,
                .sector_count_port = 0x01f2u, .sector_number_port = 0x01f3u,
                .cylinder_low_port = 0x01f4u, .cylinder_high_port = 0x01f5u,
                .drive_head_port = 0x01f6u, .status_command_port = 0x01f7u,
                .alternate_status_device_control_port = 0x03f6u,
                .lba28_supported = LIB_TRUE}
        }
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    x86_core_base_machine_context *port;
    lib_u8 result[7] = {0};
    lib_u32 status = 0u;
    lib_u32 error = 0u;
    lib_status fdc_before_dma = LIB_STATUS_OK;
    lib_status dma_status = LIB_STATUS_OK;
    lib_status fdc_status = LIB_STATUS_OK;
    lib_status hdc_status = LIB_STATUS_OK;
    lib_i32 failed = ibmpc_hardware_test_board_base_verify_partial_board_cleanup();

    if (ibmpc_hardware_board_base_media_registry_create(&media) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK) failed |= 0x01;
    if (!failed) {
        fdc_topology.media_registry = media;
        hdc_topology.media_registry = media;
        fdc_topology.dma_request = dma_request;
        fdc_before_dma = ibmpc_hardware_board_base_configure_fdc(board, &fdc_topology);
        dma_status = ibmpc_hardware_board_base_configure_dma(board, &dma_wiring, &dma_request);
        if (fdc_before_dma != LIB_STATUS_INVALID_STATE ||
            dma_status != LIB_STATUS_OK) {
            failed |= 0x02;
        }
        fdc_topology.dma_request = dma_request;
        fdc_status = ibmpc_hardware_board_base_configure_fdc(board, &fdc_topology);
        hdc_status = ibmpc_hardware_board_base_configure_hdc(board, &hdc_topology);
        if (fdc_status != LIB_STATUS_OK ||
            ibmpc_hardware_board_base_configure_fdc(board, &fdc_topology) !=
                LIB_STATUS_INVALID_STATE ||
            hdc_status != LIB_STATUS_OK ||
            ibmpc_hardware_board_base_configure_hdc(board, &hdc_topology) !=
                LIB_STATUS_INVALID_STATE ||
            ibmpc_hardware_board_base_media_registry_freeze(media) != LIB_STATUS_OK ||
            x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_reset(machine) != LIB_STATUS_OK) {
            failed |= 0x04;
        } else {
            port = machine;
            failed |= board->fdc->connect.dma_request.core_token !=
                    dma_request.core_token ||
                board->fdc->connect.dma_request_owner != board ||
                board->fdc->connect.machine != machine ||
                !ibmpc_hardware_test_board_base_pic_source_route(board->shared_pic_master, board->shared_pic_slave,
                    board->fdc->connect.irq_source, fdc_config.irq) ||
                !ibmpc_hardware_test_board_base_pic_source_route(board->shared_pic_master, board->shared_pic_slave,
                    board->hdc->connect.irq_source, hdc_config.irq) ||
                board->hdc->connect.media_id != hdc_topology.media_id;

            ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.dor_port, 0x1cu);
            ibmpc_hardware_test_board_base_controller_fdc_command(board->fdc, port, specify_non_dma,
                sizeof(specify_non_dma));
            ibmpc_hardware_test_board_base_controller_fdc_command(board->fdc, port, read_absent,
                sizeof(read_absent));
            failed |= !ibmpc_hardware_test_board_base_controller_fdc_result(board->fdc, port, result,
                sizeof(result)) || result[0] != 0x48u || result[1] != 0u;

            ibmpc_hardware_test_board_base_controller_fdc_command(board->fdc, port, write_absent,
                sizeof(write_absent));
            ibmpc_hardware_test_board_base_fdc_port_write(port, fdc_config.data_port, 0x5au);
            failed |= !ibmpc_hardware_test_board_base_controller_fdc_result(board->fdc, port, result,
                sizeof(result)) || result[0] != 0x48u || result[1] != 0u;

            if (!ibmpc_hardware_test_board_base_controller_hdc_program_chs(machine, &hdc_config) ||
                x86_core_base_machine_bus_write(machine, hdc_config.bus.task_file.status_command_port,
                    0x20u) != LIB_STATUS_OK ||
                x86_core_base_machine_bus_read(machine, hdc_config.bus.task_file.status_command_port,
                    &status) != LIB_STATUS_OK ||
                status != IBMPC_HARDWARE_CHIPS_HDC_STATUS_BSY) {
                failed |= 0x08;
            } else {
                ibmpc_hardware_test_board_base_hdc_service(board->hdc);
                if (x86_core_base_machine_bus_read(machine, hdc_config.bus.task_file.status_command_port,
                        &status) != LIB_STATUS_OK ||
                x86_core_base_machine_bus_read(machine, hdc_config.bus.task_file.error_features_port,
                    &error) != LIB_STATUS_OK ||
                status != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY | IBMPC_HARDWARE_CHIPS_HDC_STATUS_ERR) ||
                error != IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT) {
                    failed |= 0x08;
                }
            }
            if (x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
                ibmpc_hardware_test_board_base_fdc_port_read(port, fdc_config.status_port) != IBMPC_HARDWARE_TEST_BOARD_BASE_FDC_MSR_RQM ||
                ibmpc_hardware_test_board_base_hdc_observe(board->hdc).status != (IBMPC_HARDWARE_CHIPS_HDC_STATUS_DRDY |
                    IBMPC_HARDWARE_CHIPS_HDC_STATUS_DSC)) {
                failed |= 0x10;
            }
        }
    }
    x86_core_base_machine_destroy(machine);
    ibmpc_hardware_board_base_media_registry_destroy(media);
    if (failed) {
        lib_c_fprintf(lib_c_stderr,
            "CONTROLLER-AUTHORITY:FAIL bits=%x status=%02x error=%02x fdc0=%d dma=%d fdc=%d hdc=%d\n",
            failed, status, error, fdc_before_dma, dma_status, fdc_status, hdc_status);
        return 1;
    }
    lib_c_printf("%s\n", "CONTROLLER-AUTHORITY:OK");
    return 0;
}
