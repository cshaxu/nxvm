#include "lib/types/file_interface.h"
#include "pic_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "board_board_fixture_interface.h"

static void ibmpc_hardware_test_board_base_profile_reset(void *context,
    ibmpc_hardware_board_base_reset_phase phase)
{
    (void)context;
    (void)phase;
}

static void ibmpc_hardware_test_board_base_profile_no_action(void *context)
{
    (void)context;
}

static lib_bool ibmpc_hardware_test_board_base_profile_no_refresh(void *context, lib_u8 *address)
{
    (void)context;
    (void)address;
    return LIB_FALSE;
}

static lib_i32 ibmpc_hardware_test_board_base_drive_refresh_edge(ibmpc_hardware_board_base_state *board)
{
    lib_i32 failed;
    ibmpc_hardware_chips_pit825x_set_gate(board->shared_pit, 1u, LIB_TRUE);
    failed = ibmpc_hardware_chips_pit825x_write_register(board->shared_pit, 3u, 0x74u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_pit825x_write_register(board->shared_pit, 1u, 32u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_pit825x_write_register(board->shared_pit, 1u, 0u) != LIB_STATUS_OK;
    ibmpc_hardware_chips_pit825x_advance(board->shared_pit, 33u);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_refresh_profile_handoff(void)
{
    const ibmpc_hardware_board_at_planar_parity_config parity = {
        .port = 0x0061u,
        .refresh_status_source = IBMPC_HARDWARE_BOARD_AT_PLANAR_PARITY_REFRESH_STATUS_PIT_COUNTER_1
    };
    const ibmpc_hardware_board_base_dma_wiring wiring = {
        .fdc_channel = 2u,
        .controller_count = IBMPC_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT,
        .cascade_channel = IBMPC_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL
    };
    ibmpc_hardware_board_base_config config = {0};
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    ibmpc_hardware_board_base_dma_request_binding request = {0};
    x86_core_base_machine_attachment_deadline_observation deadline = {0};
    lib_i32 owner = 0;
    ibmpc_hardware_board_base_profile_binding binding = {
        .context = &owner, .reset = ibmpc_hardware_test_board_base_profile_reset,
        .refresh_nmi = ibmpc_hardware_test_board_base_profile_no_action,
        .refresh_request = ibmpc_hardware_test_board_base_profile_no_refresh,
        .refresh_complete = ibmpc_hardware_test_board_base_profile_no_action
    };
    lib_i32 failed = 0;

    if (ibmpc_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_configure_planar_parity(board, &parity) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_configure_dma(board, &wiring, &request) != LIB_STATUS_OK) {
        failed = 1;
        goto done;
    }
    failed = ibmpc_hardware_test_board_base_drive_refresh_edge(board);
    failed = failed || !board->refresh_hold_pending ||
        ibmpc_hardware_board_base_bind_profile(board, &binding) != LIB_STATUS_INVALID_ARGUMENT ||
        !board->refresh_hold_pending;
    binding.finalize = ibmpc_hardware_test_board_base_profile_no_action;
    failed = failed || ibmpc_hardware_board_base_bind_profile(board, &binding) != LIB_STATUS_OK ||
        board->refresh_hold_pending;
    ibmpc_hardware_board_base_deadline_observe(board, 0u, &deadline);
    failed = failed || deadline.source_ticks == 1u;
    ibmpc_hardware_chips_pit825x_advance(board->shared_pit, 33u);
    failed = failed || board->refresh_hold_pending;

done:
    x86_core_base_machine_destroy(machine);
    if (failed) lib_c_printf("PROFILE-REFRESH-HANDOFF:FAIL\n");
    return failed;
}

static void ibmpc_hardware_test_board_base_dma_rtc_initialize_pic(x86_core_base_machine_context *machine)
{
    ibmpc_hardware_test_board_base_pic_port_write(machine, 0x0020u, 0x11u);
    ibmpc_hardware_test_board_base_pic_port_write(machine, 0x0021u, 0x08u);
    ibmpc_hardware_test_board_base_pic_port_write(machine, 0x0021u, 0x04u);
    ibmpc_hardware_test_board_base_pic_port_write(machine, 0x0021u, 0x01u);
    ibmpc_hardware_test_board_base_pic_port_write(machine, 0x00a0u, 0x11u);
    ibmpc_hardware_test_board_base_pic_port_write(machine, 0x00a1u, 0x70u);
    ibmpc_hardware_test_board_base_pic_port_write(machine, 0x00a1u, 0x02u);
    ibmpc_hardware_test_board_base_pic_port_write(machine, 0x00a1u, 0x01u);
}

static void ibmpc_hardware_test_board_base_dma_rtc_cmos_write(x86_core_base_machine_context *machine,
    lib_u8 index, lib_u8 value)
{
    ibmpc_hardware_test_board_base_pic_port_write(machine, 0x0070u, index);
    ibmpc_hardware_test_board_base_pic_port_write(machine, 0x0071u, value);
}

static lib_u8 ibmpc_hardware_test_board_base_dma_rtc_cmos_read(x86_core_base_machine_context *machine,
    lib_u8 index)
{
    ibmpc_hardware_test_board_base_pic_port_write(machine, 0x0070u, index);
    return (lib_u8)ibmpc_hardware_test_board_base_pic_port_read(machine, 0x0071u);
}

static lib_i32 ibmpc_hardware_test_board_base_disconnected_refresh(void)
{
    const ibmpc_hardware_board_at_planar_parity_config port_b = {.port = 0x61u};
    const ibmpc_hardware_board_base_dma_wiring wiring = {
        .fdc_channel = IBMPC_HARDWARE_BOARD_BASE_DMA_FDC_CHANNEL_UNBOUND,
        .controller_count = IBMPC_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT,
        .cascade_channel = IBMPC_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL,
        .refresh_disconnected = LIB_TRUE
    };
    ibmpc_hardware_board_base_dma_request_binding request = {0};
    ibmpc_hardware_board_base_config config = {0};
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_i32 failed = ibmpc_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_configure_planar_parity(board, &port_b) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_configure_dma(board, &wiring, &request) != LIB_STATUS_OK ||
        ibmpc_hardware_test_board_base_drive_refresh_edge(board) || board->refresh_hold_pending ||
        ibmpc_hardware_test_board_base_machine_fixture_register_reset_mapping(machine, 0xfffffff0u,
            0x000ffff0u, 16u) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK;

    for (lib_u32 pass = 0u; pass < 2u && !failed; ++pass) {
        lib_u32 value, seen = 0u;
        if (x86_core_base_machine_reset(machine) != LIB_STATUS_OK) {
            failed = 1;
            break;
        }
        for (lib_u32 tick = 0u; tick < 40u; ++tick) {
            ibmpc_hardware_chips_pit825x_advance(board->shared_pit, 1u);
            if (x86_core_base_machine_bus_read(machine, 0x61u, &value) != LIB_STATUS_OK) {
                failed = 1;
                break;
            }
            seen |= 1u << ((value >> 4u) & 1u);
        }
        failed |= seen != 3u || board->refresh_hold_pending ||
            ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma);
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_at_refresh_leaves_dma0_available(void)
{
    const ibmpc_hardware_board_at_planar_parity_config port_b = {
        .port = 0x0061u,
        .refresh_status_source = IBMPC_HARDWARE_BOARD_AT_PLANAR_PARITY_REFRESH_STATUS_PIT_COUNTER_1
    };
    const ibmpc_hardware_board_base_dma_wiring wiring = {
        .fdc_channel = 2u,
        .controller_count = IBMPC_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT,
        .cascade_channel = IBMPC_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL
    };
    const ibmpc_hardware_board_base_dma_channel_provider provider = {0};
    ibmpc_hardware_board_base_dma_request_binding fdc_request = {0};
    ibmpc_hardware_board_base_dma_request_binding spare_request = {0};
    ibmpc_hardware_board_base_config configuration = {0};
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_machine_time_observation time = {0};
    x86_core_base_cpu_state state = {0};
    lib_u8 address = 0xa5u;
    const lib_u8 nop = 0x90u;
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP),
        .values = {[X86_CORE_BASE_CPU_DEBUG_EIP] = 0x0200u}
    };
    lib_i32 failed;
    lib_i32 stage = 1;

    configuration.transaction_contract.refresh_cycle_source_ticks = 8u;
    failed = ibmpc_hardware_board_base_create(&configuration, &machine, &board) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_configure_planar_parity(board, &port_b) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_configure_dma(board, &wiring, &fdc_request) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_dma_bind_channel(board->shared_dma, 0u, &provider,
            &spare_request, &spare_request) != LIB_STATUS_OK ||
        (stage = 2, ibmpc_hardware_test_board_base_machine_fixture_register_reset_mapping(machine, 0xfffffff0u,
            0x000ffff0u, 16u)) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        !ibmpc_hardware_board_base_refresh_request(board, &address) || address != 0u ||
        x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){0u, 8u}, &result) != LIB_STATUS_OK ||
        result.executed != 0u || result.ticks != 8u ||
        x86_core_base_machine_debug_patch_registers(machine, &entry) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x0200u, &nop, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0x0043u, 0x74u) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0x0041u, 32u) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0x0041u, 0u) != LIB_STATUS_OK;
    /* Drive the actual refresh input edge; the run boundaries below must
     * consume its eight-tick HOLD without retiring CPU instructions. */
    stage = 3;
    if (!failed) ibmpc_hardware_chips_pit825x_advance(board->shared_pit, 32u);
    failed = failed || ibmpc_hardware_chips_pit825x_get_output(board->shared_pit, 1u) ||
        ibmpc_hardware_board_base_refresh_request(board, &address);
    stage = 4;
    if (!failed) ibmpc_hardware_chips_pit825x_advance(board->shared_pit, 1u);
    failed = failed || !ibmpc_hardware_board_base_refresh_request(board, &address) || address != 1u ||
        ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma) ||
        x86_core_base_machine_bus_write(machine, 0x0043u, 0x70u) != LIB_STATUS_OK ||
        !ibmpc_hardware_board_base_refresh_request(board, &address) ||
        (stage = 5, x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){0u, 7u}, &result)) !=
            LIB_STATUS_OK || result.executed != 0u || result.ticks != 7u ||
        !ibmpc_hardware_board_base_refresh_request(board, &address) ||
        x86_core_base_machine_get_cpu_state(machine, &state) != LIB_STATUS_OK || state.eip != 0x0200u ||
        (stage = 6, x86_core_base_machine_capture_time_observation(machine, &time)) != LIB_STATUS_OK ||
        !time.next_deadline_valid || time.next_deadline_tick != time.elapsed_ticks + 1u ||
        (stage = 7, x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u, 0u}, &result)) !=
            LIB_STATUS_OK || result.executed != 1u || result.ticks != 4u ||
        ibmpc_hardware_board_base_refresh_request(board, &address) || board->refresh_row != 2u ||
        (stage = 8, x86_core_base_machine_reset(machine)) != LIB_STATUS_OK || board->refresh_row != 0u ||
        !ibmpc_hardware_board_base_refresh_request(board, &address) || address != 0u ||
        (stage = 9, x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){0u, 7u}, &result)) !=
            LIB_STATUS_OK || result.executed != 0u || result.ticks != 7u ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        (stage = 10, x86_core_base_machine_run(machine,
            (x86_core_base_machine_run_budget){0u, 1u}, &result)) != LIB_STATUS_OK ||
        result.executed != 0u || result.ticks != 1u ||
        board->refresh_row != 0u || !ibmpc_hardware_board_base_refresh_request(board, &address) ||
        x86_core_base_machine_capture_time_observation(machine, &time) != LIB_STATUS_OK ||
        !time.next_deadline_valid || time.next_deadline_tick != time.elapsed_ticks + 7u ||
        x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){0u, 7u}, &result) != LIB_STATUS_OK ||
        result.executed != 0u || result.ticks != 7u ||
        board->refresh_row != 1u || ibmpc_hardware_board_base_refresh_request(board, &address);
    /* A PIT edge inside the same eight-tick hold must still win. */
    if (!failed) {
        lib_u8 advanced = LIB_FALSE;
        stage = 11;
        board->timing_declarations_copied = LIB_TRUE;
        failed = x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_bus_write(machine, 0x43u, 0x34u) != LIB_STATUS_OK ||
            x86_core_base_machine_bus_write(machine, 0x40u, 5u) != LIB_STATUS_OK ||
            x86_core_base_machine_bus_write(machine, 0x40u, 0u) != LIB_STATUS_OK ||
            x86_core_base_machine_advance_to_next_deadline(machine, &advanced) != LIB_STATUS_OK ||
            !advanced || !ibmpc_hardware_chips_pit825x_get_output(board->shared_pit, 0u) ||
            x86_core_base_machine_capture_time_observation(machine, &time) != LIB_STATUS_OK ||
            time.elapsed_ticks != 1u || !time.next_deadline_valid || time.next_deadline_tick != 5u ||
            x86_core_base_machine_advance_to_next_deadline(machine, &advanced) != LIB_STATUS_OK ||
            !advanced || ibmpc_hardware_chips_pit825x_get_output(board->shared_pit, 0u) ||
            !ibmpc_hardware_board_base_refresh_request(board, &address) || address != 0u;
    }
    if (failed) lib_c_printf("AT-REFRESH:LATCH-DURATION:FAIL:%d ticks=%u executed=%u row=%u pending=%u deadline=%u/%u\n",
        stage, (lib_u32)result.ticks, (lib_u32)result.executed,
        board != LIB_NULL ? board->refresh_row : 0u,
        board != LIB_NULL ? board->refresh_hold_pending : 0u,
        (lib_u32)time.next_deadline_tick, time.next_deadline_valid);
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_dma_refresh_follows_pit_channel_1(void)
{
    const lib_u8 program[] = {0xdbu, 0xe3u, 0xdbu, 0xe3u,
        0xdbu, 0xe3u, 0xdbu, 0xe3u};
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP),
        .values = {[X86_CORE_BASE_CPU_DEBUG_EIP] = 0x0200u}
    };
    ibmpc_hardware_board_base_config configuration = {0};
    x86_core_base_machine_run_result result;
    ibmpc_hardware_board_base_dma_wiring wiring = { .fdc_channel = 2u,
        .controller_count = IBMPC_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT,
        .cascade_channel = IBMPC_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL };
    ibmpc_hardware_board_base_dma_request_binding fdc_request = {0};
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_board_base_create(&configuration, &machine, &board) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_configure_dma(board, &wiring, &fdc_request) != LIB_STATUS_OK ||
        ibmpc_hardware_test_board_base_machine_fixture_register_reset_mapping(machine, 0x00fffff0u,
            0x000ffff0u, 16u) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_patch_registers(machine, &entry) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x0200u, program,
            sizeof(program)) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0x0043u, 0x74u) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0x0041u, 2u) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0x0041u, 0u) != LIB_STATUS_OK ||
        x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){2u, 0u}, &result) !=
            LIB_STATUS_OK || result.executed != 2u || result.ticks != 2u ||
        ibmpc_hardware_chips_pit825x_get_output(board->shared_pit, 1u) ||
        (ibmpc_hardware_test_board_base_pic_port_read(machine, 8u) & 0x10u) == 0u ||
        x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u, 0u}, &result) !=
            LIB_STATUS_OK || result.executed != 1u || result.ticks != 1u ||
        !ibmpc_hardware_chips_pit825x_get_output(board->shared_pit, 1u) ||
        (ibmpc_hardware_test_board_base_pic_port_read(machine, 8u) & 0x10u) != 0u;
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_dma_wiring_matches_constructed_controllers(void)
{
    lib_i32 failed = 0;
    for (lib_u8 count = 1u; count <= 2u; ++count) {
        const ibmpc_hardware_board_base_config configuration = {.dma_controller_count = count};
        ibmpc_hardware_board_base_dma_wiring wiring = {
            .fdc_channel = IBMPC_HARDWARE_BOARD_BASE_DMA_FDC_CHANNEL_UNBOUND,
            .controller_count = count == 1u ? 2u : 1u,
            .cascade_channel = count == 1u ? IBMPC_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL : 0u
        };
        ibmpc_hardware_board_base_dma_request_binding request = {77u, 7u};
        x86_core_base_machine_context *machine = LIB_NULL;
        ibmpc_hardware_board_base_state *board = LIB_NULL;
        if (ibmpc_hardware_board_base_create(&configuration, &machine, &board) != LIB_STATUS_OK) {
            failed = 1;
        } else {
            failed |= ibmpc_hardware_board_base_configure_dma(board, &wiring, &request) !=
                LIB_STATUS_INVALID_ARGUMENT || board->dma_configured ||
                request.core_token != 77u || request.channel != 7u ||
                board->dma_wiring.controller_count != count;
            wiring.controller_count = count;
            wiring.cascade_channel = count == 2u ? IBMPC_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL : 0u;
            failed |= ibmpc_hardware_board_base_configure_dma(board, &wiring, &request) !=
                LIB_STATUS_OK || !board->dma_configured || request.core_token != 0u;
        }
        x86_core_base_machine_destroy(machine);
    }
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_rtc_clock_deadline_route(lib_u32 source_rate,
    lib_bool probe_before_deadline)
{
    const ibmpc_hardware_board_base_config configuration = {
        .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, source_rate},
        .clock_plan.rtc = {32768u, source_rate, 0u}
    };
    const ibmpc_hardware_board_base_rtc_cmos_config rtc = {
        .index_port = 0x70u, .data_port = 0x71u, .irq = 8u,
        .nmi_mask_bit = 0x80u, .ticks_per_second = 32768u,
        .timing = {8u, 65u, IBMPC_HARDWARE_BOARD_BASE_RTC_TIMING_L3_SOURCE}
    };
    const ibmpc_hardware_board_base_plan_topology topology = {
        .rtc_cmos_present = LIB_TRUE, .rtc_cmos = rtc
    };
    ibmpc_hardware_board_base_plan *plan = LIB_NULL;
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    x86_core_base_machine_time_observation time = {0};
    lib_u8 advanced = LIB_FALSE;
    lib_i32 failed = ibmpc_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;

    failed |= !failed && ibmpc_hardware_board_base_plan_set_topology(plan, &topology) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    if (failed) goto done;
    ibmpc_hardware_test_board_base_dma_rtc_initialize_pic(machine);
    ibmpc_hardware_test_board_base_dma_rtc_cmos_write(machine, IBMPC_HARDWARE_CHIPS_RTC146818_REG_A, 0x20u);
    ibmpc_hardware_test_board_base_dma_rtc_cmos_write(machine, IBMPC_HARDWARE_CHIPS_RTC146818_SECOND_ALARM, 1u);
    ibmpc_hardware_test_board_base_dma_rtc_cmos_write(machine, IBMPC_HARDWARE_CHIPS_RTC146818_MINUTE_ALARM, 0xc0u);
    ibmpc_hardware_test_board_base_dma_rtc_cmos_write(machine, IBMPC_HARDWARE_CHIPS_RTC146818_HOUR_ALARM, 0xc0u);
    ibmpc_hardware_test_board_base_dma_rtc_cmos_write(machine, IBMPC_HARDWARE_BOARD_BASE_RTC_EQUIPMENT, 0x5au);
    ibmpc_hardware_test_board_base_dma_rtc_cmos_write(machine, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B,
        IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_24H | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_AIE);
    failed |= x86_core_base_machine_capture_time_observation(machine, &time) != LIB_STATUS_OK;
    failed |= !time.next_deadline_valid || time.next_deadline_tick != source_rate;
    if (probe_before_deadline) {
        /* The Board owns clock conversion and the pre-expiry edge. The
         * companion pass leaves all advancement to the public scheduler. */
        ibmpc_hardware_board_base_after_internal_advance(board, source_rate - 1u, source_rate - 1u);
        failed |= ibmpc_hardware_test_board_base_dma_rtc_cmos_read(machine, IBMPC_HARDWARE_CHIPS_RTC146818_SECOND) != 0u ||
            ibmpc_hardware_board_base_pic_irq_source_is_asserted(board->rtc_irq_source);
        failed |= x86_core_base_machine_capture_time_observation(machine, &time) != LIB_STATUS_OK;
        failed |= !time.next_deadline_valid || time.next_deadline_tick != time.elapsed_ticks + 1u;
    }
    failed |= x86_core_base_machine_advance_to_next_deadline(machine, &advanced) != LIB_STATUS_OK ||
        !advanced || x86_core_base_machine_capture_time_observation(machine, &time) != LIB_STATUS_OK ||
        time.elapsed_ticks != (probe_before_deadline ? 1u : source_rate);
    ibmpc_hardware_board_base_pic_refresh(board->shared_pic_master, board->shared_pic_slave);
    failed |= ibmpc_hardware_test_board_base_dma_rtc_cmos_read(machine, IBMPC_HARDWARE_CHIPS_RTC146818_SECOND) != 1u ||
        !ibmpc_hardware_board_base_pic_irq_source_is_asserted(board->rtc_irq_source) ||
        ibmpc_hardware_board_base_pic_get_interrupt(board->shared_pic_master, board->shared_pic_slave) != 0x70u;
    failed |= ibmpc_hardware_test_board_base_dma_rtc_cmos_read(machine, IBMPC_HARDWARE_CHIPS_RTC146818_REG_C) !=
        (IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_AF | IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_UF | IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_IRQF) ||
        ibmpc_hardware_board_base_pic_irq_source_is_asserted(board->rtc_irq_source);
    failed |= x86_core_base_machine_bus_write(machine, 0xa0u, 0x20u) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_bus_write(machine, 0x20u, 0x20u) != LIB_STATUS_OK;
    ibmpc_hardware_board_base_pic_refresh(board->shared_pic_master, board->shared_pic_slave);
    failed |= ibmpc_hardware_board_base_pic_scan_interrupt(board->shared_pic_master, board->shared_pic_slave);
    failed |= x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_test_board_base_dma_rtc_cmos_read(machine, IBMPC_HARDWARE_BOARD_BASE_RTC_EQUIPMENT) != 0x5au ||
        ibmpc_hardware_test_board_base_dma_rtc_cmos_read(machine, IBMPC_HARDWARE_CHIPS_RTC146818_SECOND) != 1u ||
        ibmpc_hardware_test_board_base_dma_rtc_cmos_read(machine, IBMPC_HARDWARE_CHIPS_RTC146818_REG_C) != 0u;
    ibmpc_hardware_test_board_base_dma_rtc_initialize_pic(machine);
    ibmpc_hardware_test_board_base_dma_rtc_cmos_write(machine, IBMPC_HARDWARE_CHIPS_RTC146818_REG_A, 0x26u);
    ibmpc_hardware_test_board_base_dma_rtc_cmos_write(machine, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B,
        IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_24H | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_PIE);
    failed |= x86_core_base_machine_capture_time_observation(machine, &time) != LIB_STATUS_OK;
    {
        const lib_u32 period = (source_rate + 1023u) / 1024u;
        failed |= !time.next_deadline_valid ||
            time.next_deadline_tick != time.elapsed_ticks + period;
        if (probe_before_deadline) {
            ibmpc_hardware_board_base_after_internal_advance(board, period - 1u, period - 1u);
            failed |= ibmpc_hardware_board_base_pic_irq_source_is_asserted(board->rtc_irq_source);
            failed |= x86_core_base_machine_capture_time_observation(machine, &time) != LIB_STATUS_OK ||
                !time.next_deadline_valid || time.next_deadline_tick != time.elapsed_ticks + 1u;
        }
        failed |= x86_core_base_machine_advance_to_next_deadline(machine, &advanced) != LIB_STATUS_OK ||
            !advanced || x86_core_base_machine_capture_time_observation(machine, &time) != LIB_STATUS_OK ||
            time.elapsed_ticks != (probe_before_deadline ? 1u : period);
        ibmpc_hardware_board_base_pic_refresh(board->shared_pic_master, board->shared_pic_slave);
        failed |= !ibmpc_hardware_board_base_pic_irq_source_is_asserted(board->rtc_irq_source) ||
            ibmpc_hardware_board_base_pic_get_interrupt(board->shared_pic_master, board->shared_pic_slave) != 0x70u;
        failed |= ibmpc_hardware_test_board_base_dma_rtc_cmos_read(machine, IBMPC_HARDWARE_CHIPS_RTC146818_REG_C) !=
            (IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_PF | IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_IRQF) ||
            ibmpc_hardware_board_base_pic_irq_source_is_asserted(board->rtc_irq_source);
    }
done:
    x86_core_base_machine_destroy(machine);
    ibmpc_hardware_board_base_plan_destroy(plan);
    if (failed) lib_c_printf("RTC-CLOCK-DEADLINE:FAIL\n");
    return failed;
}

int main(void)
{
    const lib_u32 rtc_source_rates[] = {1000000u, 8000000u, 16000000u};
    ibmpc_hardware_board_base_config machine_config = {0};
    ibmpc_hardware_board_base_dma_wiring dma_wiring = { .fdc_channel = 2u,
        .controller_count = IBMPC_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT,
        .cascade_channel = IBMPC_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL };
    ibmpc_hardware_board_base_dma_wiring invalid_wiring = dma_wiring;
    ibmpc_hardware_board_base_rtc_cmos_config rtc_config = {0};
    ibmpc_hardware_board_base_dma_request_binding fdc_request = {0};
    x86_core_base_machine_run_budget budget = {3u, 0u};
    const ibmpc_hardware_board_base_dma_channel_provider duplicate_provider = {0};
    ibmpc_hardware_board_base_dma_request_binding duplicate_request = {0};
    x86_core_base_machine_run_result result;
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    const lib_u8 program[] = { 0x90u, 0xf4u };
    lib_u8 interrupt_vector = 0u;
    lib_i32 nmi_masked = 0;
    lib_i32 interrupt_pending = 0;
    lib_i32 failed = 0;
    lib_i32 stage = 1;

    failed |= ibmpc_hardware_test_board_base_at_refresh_leaves_dma0_available();
    failed |= ibmpc_hardware_test_board_base_refresh_profile_handoff();
    failed |= ibmpc_hardware_test_board_base_disconnected_refresh();
    failed |= ibmpc_hardware_test_board_base_dma_refresh_follows_pit_channel_1();
    failed |= ibmpc_hardware_test_board_base_dma_wiring_matches_constructed_controllers();
    for (lib_size index = 0u; index < sizeof(rtc_source_rates) / sizeof(rtc_source_rates[0]); ++index) {
        failed |= ibmpc_hardware_test_board_base_rtc_clock_deadline_route(rtc_source_rates[index], LIB_FALSE);
        failed |= ibmpc_hardware_test_board_base_rtc_clock_deadline_route(rtc_source_rates[index], LIB_TRUE);
    }
    failed |= ibmpc_hardware_board_base_configure_dma(LIB_NULL, &dma_wiring, &fdc_request) !=
        LIB_STATUS_INVALID_STATE ||
        ibmpc_hardware_board_base_get_fdc_dma_request_binding(LIB_NULL, &fdc_request) !=
            LIB_STATUS_INVALID_STATE ||
        ibmpc_hardware_board_base_configure_rtc_cmos(LIB_NULL, &rtc_config) !=
            LIB_STATUS_INVALID_STATE ||
        ibmpc_hardware_board_base_configure_fdc(LIB_NULL, LIB_NULL) != LIB_STATUS_INVALID_STATE ||
        ibmpc_hardware_board_base_configure_hdc(LIB_NULL, LIB_NULL) != LIB_STATUS_INVALID_STATE;
    machine_config.ticks_per_instruction = 1u;
    machine_config.cpu_profile = X86_CORE_BASE_CPU_PROFILE_80286;
    rtc_config.index_port = 0x0070u;
    rtc_config.data_port = 0x0071u;
    rtc_config.irq = 8u;
    rtc_config.nmi_mask_bit = 0x80u;
    rtc_config.ticks_per_second = 1u;
    rtc_config.defaults[0].index = IBMPC_HARDWARE_BOARD_BASE_RTC_EQUIPMENT;
    rtc_config.defaults[0].value = 0x5au;
    rtc_config.default_count = 1u;

    invalid_wiring.controller_count = 1u;
    if (ibmpc_hardware_board_base_create(&machine_config, &machine, &board) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_configure_dma(board, &invalid_wiring, &fdc_request) !=
            LIB_STATUS_INVALID_ARGUMENT ||
        (invalid_wiring = dma_wiring, invalid_wiring.fdc_channel = 0u,
            ibmpc_hardware_board_base_configure_dma(board, &invalid_wiring, &fdc_request)) !=
            LIB_STATUS_INVALID_ARGUMENT ||
        ibmpc_hardware_board_base_configure_dma(board, &dma_wiring, &fdc_request) !=
            LIB_STATUS_OK ||
        ibmpc_hardware_board_base_configure_rtc_cmos(board, &rtc_config) != LIB_STATUS_OK ||
        fdc_request.core_token == 0u || fdc_request.channel != 2u ||
        ibmpc_hardware_board_base_configure_dma(board, &dma_wiring, &fdc_request) !=
            LIB_STATUS_INVALID_STATE ||
        ibmpc_hardware_test_board_base_machine_fixture_register_reset_mapping(machine, 0x00fffff0u,
            0x000ffff0u, 16u) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_dma_bind_channel(board->shared_dma, 2u,
            &duplicate_provider, &duplicate_request, &duplicate_request) !=
            LIB_STATUS_INVALID_STATE ||
        ibmpc_hardware_board_base_dma_bind_channel(board->shared_dma, 0u,
            &duplicate_provider, &duplicate_request, &duplicate_request) !=
            LIB_STATUS_INVALID_STATE ||
        board->refresh_dma_request.core_token == 0u ||
        board->refresh_dma_request.channel != 0u ||
        ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma) ||
        ibmpc_hardware_test_board_base_dma_rtc_cmos_read(machine, IBMPC_HARDWARE_BOARD_BASE_RTC_EQUIPMENT) !=
            0x5au) {
        failed = 1;
        goto done;
    }

    stage = 2;
    ibmpc_hardware_test_board_base_pic_port_write(machine, 0x0070u, 0x80u);
    if (x86_core_base_machine_get_nmi_mask(machine, &nmi_masked) != LIB_STATUS_OK ||
        !nmi_masked) {
        failed = 1;
        goto done;
    }
    ibmpc_hardware_test_board_base_pic_port_write(machine, 0x0070u, 0u);
    if (x86_core_base_machine_get_nmi_mask(machine, &nmi_masked) != LIB_STATUS_OK ||
        nmi_masked) {
        failed = 1;
        goto done;
    }

    stage = 3;
    ibmpc_hardware_test_board_base_dma_rtc_initialize_pic(machine);
    ibmpc_hardware_test_board_base_dma_rtc_cmos_write(machine, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B,
        IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_24H | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_UIE);
    if (x86_core_base_machine_memory_write(machine, 0x00fffff0u, program, sizeof(program)) !=
            LIB_STATUS_OK || x86_core_base_machine_run(machine, budget, &result) !=
            LIB_STATUS_OK || result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
        result.executed != 2u) {
        failed = 1;
        stage = 3;
    } else if (ibmpc_hardware_test_board_base_dma_rtc_cmos_read(machine,
            IBMPC_HARDWARE_CHIPS_RTC146818_SECOND) != 0x05u) {
        failed = 1;
        stage = 4;
    } else if (!(interrupt_pending = ibmpc_hardware_board_base_pic_scan_interrupt(
            board->shared_pic_master, board->shared_pic_slave)) ||
        (interrupt_vector = ibmpc_hardware_board_base_pic_get_interrupt(
            board->shared_pic_master, board->shared_pic_slave)) != 0x70u) {
        failed = 1;
        stage = 5;
    } else if (x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        ibmpc_hardware_test_board_base_dma_rtc_cmos_read(machine, IBMPC_HARDWARE_BOARD_BASE_RTC_EQUIPMENT) !=
        0x5au || ibmpc_hardware_test_board_base_dma_rtc_cmos_read(machine,
            IBMPC_HARDWARE_CHIPS_RTC146818_SECOND) != 0x05u) {
        failed = 1;
        stage = 6;
    }

done:
    if (failed && machine != LIB_NULL) {
        lib_c_printf("DMA-RTC-AUTHORITY:DETAIL:%d IRQ=%u asserted=%u pending=%d vector=%02x IRR=%02x/%02x\n",
            stage,
            board->rtc_cmos_config.irq,
            ibmpc_hardware_board_base_pic_irq_source_is_asserted(board->rtc_irq_source),
            interrupt_pending, interrupt_vector,
            ibmpc_hardware_test_board_base_pic_read(board->shared_pic_master, 0x0au), ibmpc_hardware_test_board_base_pic_read(board->shared_pic_slave, 0x0au));
    }
    x86_core_base_machine_destroy(machine);
    if (failed) lib_c_printf("DMA-RTC-AUTHORITY:FAIL:%d\n", stage);
    if (!failed) lib_c_printf("DMA-RTC-AUTHORITY:OK\n");
    if (!failed) lib_c_printf("%s\n", "BOARD-CONTROLLER-HANDLES:OK");
    return failed;
}
