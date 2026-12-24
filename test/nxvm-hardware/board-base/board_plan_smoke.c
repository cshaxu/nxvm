#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "nxvm-hardware/board-base/machine_board_interface.h"
#include "nxvm-hardware/board-base/machine_board_state.h"
#include "composition/plan_core_fixture.h"

static const nxvm_hardware_board_base_timing_seam nxvm_hardware_test_board_base_plan_expected_seams[
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_COUNT] = {
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_CPU_PROGRAM,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_CPU_PROGRAM,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_CPU_PROGRAM,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_RETIREMENT,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_CPU_PROGRAM,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_CLOCK,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_LIFECYCLE,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_TRANSACTION,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_TRANSACTION,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_TRANSACTION,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_MEMORY,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_MEMORY,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_CONFIGURATION,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_DEVICE,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_DEVICE,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_DEVICE,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_DEVICE,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_DEVICE,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_DEVICE,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_DEVICE,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_DEVICE,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_DEVICE,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_OBSERVATION,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_OBSERVATION,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_OBSERVATION,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_OBSERVATION,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_OBSERVATION,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_OBSERVATION,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_OBSERVATION,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_OBSERVATION
};

static lib_i32 nxvm_hardware_test_board_base_plan_capability_is_non_guest_time(
    nxvm_hardware_board_base_timing_capability capability)
{
    return capability == NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_DISPLAY_PRESENT ||
        capability == NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_INPUT_HOST ||
        capability == NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_TRACE_DEBUG ||
        capability == NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_PLATFORM_MAILBOX ||
        capability == NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_PLATFORM_RESOURCE ||
        capability == NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_PLATFORM_WAIT ||
        capability == NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_SESSION_COMMAND ||
        capability == NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_PRODUCT_DEBUG;
}

static lib_i32 nxvm_hardware_test_board_base_plan_handle_publication(void)
{
    const nxvm_hardware_board_base_config configuration = {
        .memory_bytes = (2u * 1024u * 1024u)
    };
    nxvm_hardware_board_base_plan *plan = LIB_NULL;
    x86_core_base_machine_context *machine = LIB_NULL;
    nxvm_hardware_board_base_state *board = LIB_NULL;
    lib_i32 failed = 0;

    if (nxvm_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK)
        return 1;
    if (nxvm_hardware_board_base_create_from_plan(plan, &machine, &board) != LIB_STATUS_OK) {
        nxvm_hardware_board_base_plan_destroy(plan);
        return 1;
    }
    failed |= board == LIB_NULL || board->core != machine;
    x86_core_base_machine_destroy(machine);

    machine = (x86_core_base_machine_context *)(lib_uptr)1u;
    board = (nxvm_hardware_board_base_state *)(lib_uptr)1u;
    failed |= nxvm_hardware_board_base_create_from_plan(LIB_NULL, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL || board != LIB_NULL;
    board = (nxvm_hardware_board_base_state *)(lib_uptr)1u;
    failed |= nxvm_hardware_board_base_create_from_plan(plan, LIB_NULL, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || board != LIB_NULL;
    machine = (x86_core_base_machine_context *)(lib_uptr)1u;
    failed |= nxvm_hardware_board_base_create_from_plan(plan, &machine, LIB_NULL) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL;
    /* Valid plan, but topology application fails after attachment creation. */
    plan->topology.absent_memory_count = 1u;
    plan->topology.absent_memory[0].physical_start = 0x00100000u;
    machine = (x86_core_base_machine_context *)(lib_uptr)1u;
    board = (nxvm_hardware_board_base_state *)(lib_uptr)1u;
    failed |= nxvm_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL || board != LIB_NULL;
    nxvm_hardware_board_base_plan_destroy(plan);

    failed |= nxvm_hardware_test_board_base_composition_plan_board_device_failures(&configuration);
    return failed;
}

static lib_i32 nxvm_hardware_test_board_base_plan_default_and_copy(void)
{
    nxvm_hardware_board_base_config configuration = { .memory_bytes =
        (2u * 1024u * 1024u) };
    nxvm_hardware_board_base_plan *plan = LIB_NULL;
    nxvm_hardware_board_base_timing_declaration temporary;
    x86_core_base_machine_context *machine = LIB_NULL;
    nxvm_hardware_board_base_state *board = LIB_NULL;
    nxvm_hardware_board_base_timing_declaration declaration;
    nxvm_hardware_board_base_timing_disposition disposition;
    lib_size index;
    lib_i32 failed = 0;

    failed |= nxvm_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    failed |= !failed && plan->declaration_count != NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_COUNT;
    for (index = 0u; index < NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_COUNT; ++index) {
        const nxvm_hardware_board_base_timing_declaration *candidate = &plan->declarations[index];
        const nxvm_hardware_board_base_timing_disposition expected =
            nxvm_hardware_test_board_base_plan_capability_is_non_guest_time((nxvm_hardware_board_base_timing_capability)index) ?
            NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_NON_GUEST_TIME :
            NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L2_FALLBACK;

        failed |= candidate->capability != (nxvm_hardware_board_base_timing_capability)index ||
            candidate->seam != nxvm_hardware_test_board_base_plan_expected_seams[index] ||
            candidate->disposition != expected;
    }
    temporary = plan->declarations[NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_EXEC];
    plan->declarations[NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_EXEC] =
        plan->declarations[NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_EXCEPT];
    plan->declarations[NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_EXCEPT] = temporary;
    failed |= nxvm_hardware_board_base_create_from_plan(plan, &machine, &board) != LIB_STATUS_OK ||
        machine == LIB_NULL;
    plan->declarations[NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_EXEC].disposition =
        NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L3_REQUIRED;
    failed |= !failed && nxvm_hardware_board_base_get_timing_disposition(board,
        NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_EXEC, &disposition) != LIB_STATUS_OK;
    failed |= !failed && disposition != NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L2_FALLBACK;
    failed |= !failed && nxvm_hardware_board_base_get_timing_declaration(board,
        NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_TIME_LIFECYCLE, &declaration) !=
        LIB_STATUS_OK;
    failed |= !failed && declaration.seam != NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_LIFECYCLE;
    x86_core_base_machine_destroy(machine);
    nxvm_hardware_board_base_plan_destroy(plan);
    return failed;
}

static lib_i32 nxvm_hardware_test_board_base_plan_rejects_incomplete_or_unavailable(void)
{
    nxvm_hardware_board_base_plan *plan = LIB_NULL;
    x86_core_base_machine_context *machine = (x86_core_base_machine_context *)(lib_uptr)1u;
    nxvm_hardware_board_base_state *board = LIB_NULL;
    lib_size index;
    lib_i32 failed = 0;

    failed |= nxvm_hardware_board_base_plan_create(LIB_NULL, &plan) != LIB_STATUS_OK;
    --plan->declaration_count;
    failed |= nxvm_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL;
    nxvm_hardware_board_base_plan_destroy(plan);
    failed |= nxvm_hardware_board_base_plan_create(LIB_NULL, &plan) != LIB_STATUS_OK;
    plan->declarations[1].capability = plan->declarations[0].capability;
    failed |= nxvm_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL;
    nxvm_hardware_board_base_plan_destroy(plan);
    failed |= nxvm_hardware_board_base_plan_create(LIB_NULL, &plan) != LIB_STATUS_OK;
    plan->declarations[NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_EXEC].disposition =
        NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L3_REQUIRED;
    failed |= nxvm_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL;
    nxvm_hardware_board_base_plan_destroy(plan);
    failed |= nxvm_hardware_board_base_plan_create(LIB_NULL, &plan) != LIB_STATUS_OK;
    plan->declarations[NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_DISPLAY_PRESENT].disposition =
        NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L2_FALLBACK;
    failed |= nxvm_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL;
    nxvm_hardware_board_base_plan_destroy(plan);
    failed |= nxvm_hardware_board_base_plan_create(LIB_NULL, &plan) != LIB_STATUS_OK;
    plan->declarations[NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_PIC].seam =
        NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_TRANSACTION;
    failed |= nxvm_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL;
    for (index = 0u; index < NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_COUNT; ++index) {
        const nxvm_hardware_board_base_timing_capability capability =
            (nxvm_hardware_board_base_timing_capability)index;

        nxvm_hardware_board_base_plan_destroy(plan);
        failed |= nxvm_hardware_board_base_plan_create(LIB_NULL, &plan) != LIB_STATUS_OK;
        machine = (x86_core_base_machine_context *)(lib_uptr)1u;
        plan->declarations[index].disposition =
            nxvm_hardware_test_board_base_plan_capability_is_non_guest_time(capability) ?
            NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L2_FALLBACK :
            NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L3_REQUIRED;
        failed |= nxvm_hardware_board_base_create_from_plan(plan, &machine, &board) !=
            LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL;
    }
    nxvm_hardware_board_base_plan_destroy(plan);
    return failed;
}

static lib_i32 nxvm_hardware_test_board_base_plan_rejects_topology_before_publication(void)
{
    nxvm_hardware_board_base_config configuration = { .memory_bytes =
        (2u * 1024u * 1024u) };
    nxvm_hardware_board_base_plan *plan = LIB_NULL;
    x86_core_base_machine_context *machine = (x86_core_base_machine_context *)(lib_uptr)1u;
    nxvm_hardware_board_base_state *board = LIB_NULL;
    lib_i32 failed = 0;

    failed |= nxvm_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    plan->topology.fdc_present = LIB_TRUE;
    failed |= nxvm_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL;
    nxvm_hardware_board_base_plan_destroy(plan);
    failed |= nxvm_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    plan->topology.absent_memory_count = 1u;
    plan->topology.absent_memory[0].physical_start = 0x00100000u;
    failed |= nxvm_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL;
    nxvm_hardware_board_base_plan_destroy(plan);
    return failed;
}

static lib_i32 nxvm_hardware_test_board_base_plan_rejects_invalid_transaction_contract_before_publication(void)
{
    nxvm_hardware_board_base_config configuration = { .memory_bytes =
        (2u * 1024u * 1024u) };
    nxvm_hardware_board_base_plan *plan = LIB_NULL;
    x86_core_base_machine_context *machine = (x86_core_base_machine_context *)(lib_uptr)1u;
    nxvm_hardware_board_base_state *board = LIB_NULL;
    lib_i32 failed = 0;

    configuration.transaction_contract.external_cycle_timing.page_bytes = 3u;
    failed |= nxvm_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    failed |= !failed && nxvm_hardware_board_base_plan_validate(plan) != LIB_STATUS_OK;
    failed |= nxvm_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL;
    nxvm_hardware_board_base_plan_destroy(plan);
    return failed;
}

static lib_i32 nxvm_hardware_test_board_base_plan_controller_timing_rules_are_copied_and_validated(void)
{
    nxvm_hardware_board_base_config configuration = { .memory_bytes =
        (2u * 1024u * 1024u) };
    const nxvm_hardware_board_base_controller_timing_rules source_rules = {
        NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK,
        NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK,
        NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_DMA_SERVICE_PHASES,
        NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK,
        NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK
    };
    nxvm_hardware_board_base_plan *plan = LIB_NULL;
    x86_core_base_machine_context *machine = LIB_NULL;
    nxvm_hardware_board_base_state *board = LIB_NULL;
    nxvm_hardware_board_base_timing_disposition disposition;
    lib_i32 failed = 0;

    configuration.clock_plan.dma = (x86_core_base_machine_clock_ratio) {3u, 8u, 0u};
    configuration.clock_plan.pit = (x86_core_base_machine_clock_ratio) {1193182u, 8000000u, 0u};
    failed |= nxvm_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    failed |= !failed && nxvm_hardware_board_base_plan_set_controller_timing_rules(plan,
        &source_rules) != LIB_STATUS_OK;
    failed |= !failed && nxvm_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_OK;
    failed |= !failed && nxvm_hardware_board_base_get_timing_disposition(board,
        NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_PIC, &disposition) != LIB_STATUS_OK;
    failed |= !failed && disposition != NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L2_FALLBACK;
    failed |= !failed && nxvm_hardware_board_base_get_timing_disposition(board,
        NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_DMA, &disposition) != LIB_STATUS_OK;
    failed |= !failed && disposition != NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L3_REQUIRED;
    failed |= !failed && nxvm_hardware_board_base_get_timing_disposition(board,
        NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_PIT, &disposition) != LIB_STATUS_OK;
    failed |= !failed && disposition != NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L3_REQUIRED;
    failed |= !failed && board->controller_timing.pit_clock !=
        NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK;
    x86_core_base_machine_destroy(machine);
    nxvm_hardware_board_base_plan_destroy(plan);
    return failed;
}

static lib_i32 nxvm_hardware_test_board_base_plan_rejects_invalid_controller_timing_rules(void)
{
    nxvm_hardware_board_base_config configuration = { .memory_bytes =
        (2u * 1024u * 1024u) };
    nxvm_hardware_board_base_controller_timing_rules rules = {
        NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK,
        NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK,
        NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_DMA_SERVICE_PHASES,
        NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK,
        NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK
    };
    nxvm_hardware_board_base_plan *plan = LIB_NULL;
    x86_core_base_machine_context *machine = (x86_core_base_machine_context *)(lib_uptr)1u;
    nxvm_hardware_board_base_state *board = LIB_NULL;
    lib_i32 failed = 0;

    failed |= nxvm_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    failed |= !failed && nxvm_hardware_board_base_plan_set_controller_timing_rules(plan,
        &rules) != LIB_STATUS_OK;
    failed |= !failed && (nxvm_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL);
    nxvm_hardware_board_base_plan_destroy(plan);
    configuration.clock_plan.dma = (x86_core_base_machine_clock_ratio) {3u, 8u, 0u};
    configuration.clock_plan.pit = (x86_core_base_machine_clock_ratio) {1u, 4u, 0u};
    failed |= nxvm_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    rules.pic_visibility = NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK;
    failed |= !failed && nxvm_hardware_board_base_plan_set_controller_timing_rules(plan,
        &rules) != LIB_STATUS_OK;
    machine = (x86_core_base_machine_context *)(lib_uptr)1u;
    failed |= !failed && (nxvm_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL);
    nxvm_hardware_board_base_plan_destroy(plan);
    rules.pic_visibility = NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK;
    rules.dma_clock = NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK;
    failed |= nxvm_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    failed |= !failed && nxvm_hardware_board_base_plan_set_controller_timing_rules(plan,
        &rules) != LIB_STATUS_OK;
    machine = (x86_core_base_machine_context *)(lib_uptr)1u;
    failed |= !failed && (nxvm_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL);
    nxvm_hardware_board_base_plan_destroy(plan);
    return failed;
}

static lib_i32 nxvm_hardware_test_board_base_plan_selects_single_controller_xt_board(void)
{
    nxvm_hardware_board_base_config configuration = {
        .memory_bytes = 256u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8088,
        .pic_topology = NXVM_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_SINGLE,
        .dma_controller_count = 1u
    };
    nxvm_hardware_board_base_plan_topology topology = {0};
    nxvm_hardware_board_base_plan *plan = LIB_NULL;
    x86_core_base_machine_context *machine = LIB_NULL;
    nxvm_hardware_board_base_state *board = LIB_NULL;
    lib_i32 failed = 0;

    topology.dma_present = LIB_TRUE;
    topology.dma = (nxvm_hardware_board_base_dma_wiring) {
        .fdc_channel = NXVM_HARDWARE_BOARD_BASE_DMA_FDC_CHANNEL_UNBOUND, .controller_count = 1u,
        .cascade_channel = 0u};
    failed |= nxvm_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    failed |= !failed && nxvm_hardware_board_base_plan_set_topology(plan, &topology) !=
        LIB_STATUS_OK;
    failed |= !failed && nxvm_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_OK;
    failed |= !failed && nxvm_hardware_test_board_base_composition_plan_core_xt_routes(machine, LIB_FALSE);
    failed |= !failed && nxvm_hardware_board_base_get_fdc_dma_request_binding(board,
        &(nxvm_hardware_board_base_dma_request_binding) {0}) != LIB_STATUS_INVALID_STATE;
    failed |= !failed && x86_core_base_machine_freeze_execution_providers(machine) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= !failed && nxvm_hardware_test_board_base_composition_plan_core_xt_routes(machine, LIB_TRUE);
    x86_core_base_machine_destroy(machine);
    nxvm_hardware_board_base_plan_destroy(plan);
    return failed;
}

static lib_i32 nxvm_hardware_test_board_base_plan_l2_pit_deadline_remains_schedulable(void)
{
    nxvm_hardware_board_base_config configuration = {
        .memory_bytes = (2u * 1024u * 1024u),
        .clock_plan.pit = {1u, 1u, 0u}
    };
    nxvm_hardware_board_base_plan *plan = LIB_NULL;
    x86_core_base_machine_context *machine = LIB_NULL;
    nxvm_hardware_board_base_state *board = LIB_NULL;
    lib_i32 failed = 0;

    failed |= nxvm_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    failed |= !failed && nxvm_hardware_board_base_create_from_plan(plan, &machine, &board) != LIB_STATUS_OK;
    failed |= !failed && nxvm_hardware_test_board_base_composition_plan_core_pit_deadline(machine, board);
    x86_core_base_machine_destroy(machine);
    nxvm_hardware_board_base_plan_destroy(plan);
    return failed;
}

static lib_i32 nxvm_hardware_test_board_base_plan_source_dma_deadline_is_schedulable(void)
{
    static const nxvm_hardware_board_base_dma_channel_provider provider = {0};
    const nxvm_hardware_board_base_controller_timing_rules rules = {
        NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK,
        NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK,
        NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_DMA_SERVICE_PHASES,
        NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK,
        NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK
    };
    nxvm_hardware_board_base_config configuration = {
        .memory_bytes = (2u * 1024u * 1024u),
        .clock_plan.dma = {3u, 8u, 0u}
    };
    nxvm_hardware_board_base_plan *plan = LIB_NULL;
    x86_core_base_machine_context *machine = LIB_NULL;
    nxvm_hardware_board_base_state *board = LIB_NULL;
    nxvm_hardware_board_base_dma_request_binding binding = {0};
    lib_i32 failed = 0;

    failed |= nxvm_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    failed |= !failed && nxvm_hardware_board_base_plan_set_controller_timing_rules(plan,
        &rules) != LIB_STATUS_OK;
    failed |= !failed && nxvm_hardware_board_base_create_from_plan(plan, &machine, &board) != LIB_STATUS_OK;
    failed |= !failed && nxvm_hardware_board_base_dma_bind_channel(board->shared_dma, 2u, &provider,
        LIB_NULL, &binding) != LIB_STATUS_OK;
    failed |= !failed && nxvm_hardware_test_board_base_composition_plan_core_dma_deadline(machine,
        board->shared_dma, &binding);
    x86_core_base_machine_destroy(machine);
    nxvm_hardware_board_base_plan_destroy(plan);
    return failed;
}

lib_i32 main(void)
{
    if (nxvm_hardware_test_board_base_plan_handle_publication() || nxvm_hardware_test_board_base_plan_default_and_copy() ||
        nxvm_hardware_test_board_base_plan_rejects_incomplete_or_unavailable() ||
        nxvm_hardware_test_board_base_plan_rejects_topology_before_publication() ||
        nxvm_hardware_test_board_base_plan_rejects_invalid_transaction_contract_before_publication() ||
        nxvm_hardware_test_board_base_plan_controller_timing_rules_are_copied_and_validated() ||
        nxvm_hardware_test_board_base_plan_rejects_invalid_controller_timing_rules() ||
        nxvm_hardware_test_board_base_plan_selects_single_controller_xt_board() ||
        nxvm_hardware_test_board_base_plan_l2_pit_deadline_remains_schedulable() ||
        nxvm_hardware_test_board_base_plan_source_dma_deadline_is_schedulable()) {
        return 1;
    }
    lib_c_printf("%s\n", "PLAN-DECLARATIONS:OK");
    lib_c_printf("%s\n", "PLAN-VALIDATION:OK");
    lib_c_printf("%s\n", "PLAN-COPY:OK");
    lib_c_printf("%s\n", "ROLLBACK-EQUIVALENCE:OK");
    lib_c_printf("%s\n", "ALL-DECLARATIONS:OK");
    lib_c_printf("%s\n", "TRANSACTION-CONTRACT:OK");
    lib_c_printf("%s\n", "CONTROLLER-RULE-PLAN:OK");
    lib_c_printf("%s\n", "CONTROLLER-RULE-REJECTION:OK");
    lib_c_printf("%s\n", "PIC-L2-BOUNDARY:OK");
    lib_c_printf("%s\n", "CONTROLLER-LEDGER-CLOSURE:OK");
    lib_c_printf("%s\n", "XT-B2-PLAN:OK");
    lib_c_printf("%s\n", "XT-NO-AT-TOPOLOGY:OK");
    lib_c_printf("%s\n", "L2-PIT-DEADLINE:OK");
    lib_c_printf("%s\n", "BOARD-HANDLE-PUBLICATION:OK");
    return 0;
}
