#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "composition/plan_core_fixture.h"

static const ibmpc_hardware_board_base_timing_seam ibmpc_hardware_test_board_base_plan_expected_seams[
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_COUNT] = {
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_CPU_PROGRAM,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_CPU_PROGRAM,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_CPU_PROGRAM,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_RETIREMENT,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_CPU_PROGRAM,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_CLOCK,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_LIFECYCLE,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_TRANSACTION,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_TRANSACTION,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_TRANSACTION,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_MEMORY,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_MEMORY,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_CONFIGURATION,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_DEVICE,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_DEVICE,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_DEVICE,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_DEVICE,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_DEVICE,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_DEVICE,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_DEVICE,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_DEVICE,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_DEVICE,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_OBSERVATION,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_OBSERVATION,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_OBSERVATION,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_OBSERVATION,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_OBSERVATION,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_OBSERVATION,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_OBSERVATION,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_OBSERVATION
};

static lib_i32 ibmpc_hardware_test_board_base_plan_capability_is_non_guest_time(
    ibmpc_hardware_board_base_timing_capability capability)
{
    return capability == IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_DISPLAY_PRESENT ||
        capability == IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_INPUT_HOST ||
        capability == IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_TRACE_DEBUG ||
        capability == IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_PLATFORM_MAILBOX ||
        capability == IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_PLATFORM_RESOURCE ||
        capability == IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_PLATFORM_WAIT ||
        capability == IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_SESSION_COMMAND ||
        capability == IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_PRODUCT_DEBUG;
}

static lib_i32 ibmpc_hardware_test_board_base_plan_handle_publication(void)
{
    const ibmpc_hardware_board_base_config configuration = {
        .memory_bytes = (2u * 1024u * 1024u)
    };
    ibmpc_hardware_board_base_plan *plan = LIB_NULL;
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_i32 failed = 0;

    if (ibmpc_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK)
        return 1;
    if (ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) != LIB_STATUS_OK) {
        ibmpc_hardware_board_base_plan_destroy(plan);
        return 1;
    }
    failed |= board == LIB_NULL || board->core != machine;
    x86_core_base_machine_destroy(machine);

    machine = (x86_core_base_machine_context *)(lib_uptr)1u;
    board = (ibmpc_hardware_board_base_state *)(lib_uptr)1u;
    failed |= ibmpc_hardware_board_base_create_from_plan(LIB_NULL, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL || board != LIB_NULL;
    board = (ibmpc_hardware_board_base_state *)(lib_uptr)1u;
    failed |= ibmpc_hardware_board_base_create_from_plan(plan, LIB_NULL, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || board != LIB_NULL;
    machine = (x86_core_base_machine_context *)(lib_uptr)1u;
    failed |= ibmpc_hardware_board_base_create_from_plan(plan, &machine, LIB_NULL) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL;
    /* Valid plan, but topology application fails after attachment creation. */
    plan->topology.absent_memory_count = 1u;
    plan->topology.absent_memory[0].physical_start = 0x00100000u;
    machine = (x86_core_base_machine_context *)(lib_uptr)1u;
    board = (ibmpc_hardware_board_base_state *)(lib_uptr)1u;
    failed |= ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL || board != LIB_NULL;
    ibmpc_hardware_board_base_plan_destroy(plan);

    failed |= ibmpc_hardware_test_board_base_composition_plan_board_device_failures(&configuration);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_plan_default_and_copy(void)
{
    ibmpc_hardware_board_base_config configuration = { .memory_bytes =
        (2u * 1024u * 1024u) };
    ibmpc_hardware_board_base_plan *plan = LIB_NULL;
    ibmpc_hardware_board_base_timing_declaration temporary;
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    ibmpc_hardware_board_base_timing_declaration declaration;
    ibmpc_hardware_board_base_timing_disposition disposition;
    lib_size index;
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    failed |= !failed && plan->declaration_count != IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_COUNT;
    for (index = 0u; index < IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_COUNT; ++index) {
        const ibmpc_hardware_board_base_timing_declaration *candidate = &plan->declarations[index];
        const ibmpc_hardware_board_base_timing_disposition expected =
            ibmpc_hardware_test_board_base_plan_capability_is_non_guest_time((ibmpc_hardware_board_base_timing_capability)index) ?
            IBMPC_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_NON_GUEST_TIME :
            IBMPC_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L2_FALLBACK;

        failed |= candidate->capability != (ibmpc_hardware_board_base_timing_capability)index ||
            candidate->seam != ibmpc_hardware_test_board_base_plan_expected_seams[index] ||
            candidate->disposition != expected;
    }
    temporary = plan->declarations[IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_EXEC];
    plan->declarations[IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_EXEC] =
        plan->declarations[IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_EXCEPT];
    plan->declarations[IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_EXCEPT] = temporary;
    failed |= ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) != LIB_STATUS_OK ||
        machine == LIB_NULL;
    plan->declarations[IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_EXEC].disposition =
        IBMPC_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L3_REQUIRED;
    failed |= !failed && ibmpc_hardware_board_base_get_timing_disposition(board,
        IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_EXEC, &disposition) != LIB_STATUS_OK;
    failed |= !failed && disposition != IBMPC_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L2_FALLBACK;
    failed |= !failed && ibmpc_hardware_board_base_get_timing_declaration(board,
        IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_TIME_LIFECYCLE, &declaration) !=
        LIB_STATUS_OK;
    failed |= !failed && declaration.seam != IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_LIFECYCLE;
    x86_core_base_machine_destroy(machine);
    ibmpc_hardware_board_base_plan_destroy(plan);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_plan_rejects_incomplete_or_unavailable(void)
{
    ibmpc_hardware_board_base_plan *plan = LIB_NULL;
    x86_core_base_machine_context *machine = (x86_core_base_machine_context *)(lib_uptr)1u;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_size index;
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_board_base_plan_create(LIB_NULL, &plan) != LIB_STATUS_OK;
    --plan->declaration_count;
    failed |= ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL;
    ibmpc_hardware_board_base_plan_destroy(plan);
    failed |= ibmpc_hardware_board_base_plan_create(LIB_NULL, &plan) != LIB_STATUS_OK;
    plan->declarations[1].capability = plan->declarations[0].capability;
    failed |= ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL;
    ibmpc_hardware_board_base_plan_destroy(plan);
    failed |= ibmpc_hardware_board_base_plan_create(LIB_NULL, &plan) != LIB_STATUS_OK;
    plan->declarations[IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_EXEC].disposition =
        IBMPC_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L3_REQUIRED;
    failed |= ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL;
    ibmpc_hardware_board_base_plan_destroy(plan);
    failed |= ibmpc_hardware_board_base_plan_create(LIB_NULL, &plan) != LIB_STATUS_OK;
    plan->declarations[IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_DISPLAY_PRESENT].disposition =
        IBMPC_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L2_FALLBACK;
    failed |= ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL;
    ibmpc_hardware_board_base_plan_destroy(plan);
    failed |= ibmpc_hardware_board_base_plan_create(LIB_NULL, &plan) != LIB_STATUS_OK;
    plan->declarations[IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_PIC].seam =
        IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_TRANSACTION;
    failed |= ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL;
    for (index = 0u; index < IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_COUNT; ++index) {
        const ibmpc_hardware_board_base_timing_capability capability =
            (ibmpc_hardware_board_base_timing_capability)index;

        ibmpc_hardware_board_base_plan_destroy(plan);
        failed |= ibmpc_hardware_board_base_plan_create(LIB_NULL, &plan) != LIB_STATUS_OK;
        machine = (x86_core_base_machine_context *)(lib_uptr)1u;
        plan->declarations[index].disposition =
            ibmpc_hardware_test_board_base_plan_capability_is_non_guest_time(capability) ?
            IBMPC_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L2_FALLBACK :
            IBMPC_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L3_REQUIRED;
        failed |= ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) !=
            LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL;
    }
    ibmpc_hardware_board_base_plan_destroy(plan);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_plan_rejects_topology_before_publication(void)
{
    ibmpc_hardware_board_base_config configuration = { .memory_bytes =
        (2u * 1024u * 1024u) };
    ibmpc_hardware_board_base_plan *plan = LIB_NULL;
    x86_core_base_machine_context *machine = (x86_core_base_machine_context *)(lib_uptr)1u;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    plan->topology.fdc_present = LIB_TRUE;
    failed |= ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL;
    ibmpc_hardware_board_base_plan_destroy(plan);
    failed |= ibmpc_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    plan->topology.absent_memory_count = 1u;
    plan->topology.absent_memory[0].physical_start = 0x00100000u;
    failed |= ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL;
    ibmpc_hardware_board_base_plan_destroy(plan);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_plan_rejects_invalid_transaction_contract_before_publication(void)
{
    ibmpc_hardware_board_base_config configuration = { .memory_bytes =
        (2u * 1024u * 1024u) };
    ibmpc_hardware_board_base_plan *plan = LIB_NULL;
    x86_core_base_machine_context *machine = (x86_core_base_machine_context *)(lib_uptr)1u;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_i32 failed = 0;

    configuration.transaction_contract.external_cycle_timing.page_bytes = 3u;
    failed |= ibmpc_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_plan_validate(plan) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL;
    ibmpc_hardware_board_base_plan_destroy(plan);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_plan_controller_timing_rules_are_copied_and_validated(void)
{
    ibmpc_hardware_board_base_config configuration = { .memory_bytes =
        (2u * 1024u * 1024u) };
    const ibmpc_hardware_board_base_controller_timing_rules source_rules = {
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK,
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK,
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_DMA_SERVICE_PHASES,
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK,
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK
    };
    ibmpc_hardware_board_base_plan *plan = LIB_NULL;
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    ibmpc_hardware_board_base_timing_disposition disposition;
    lib_i32 failed = 0;

    configuration.clock_plan.dma = (x86_core_base_machine_clock_ratio) {3u, 8u, 0u};
    configuration.clock_plan.pit = (x86_core_base_machine_clock_ratio) {1193182u, 8000000u, 0u};
    failed |= ibmpc_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_plan_set_controller_timing_rules(plan,
        &source_rules) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_get_timing_disposition(board,
        IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_PIC, &disposition) != LIB_STATUS_OK;
    failed |= !failed && disposition != IBMPC_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L2_FALLBACK;
    failed |= !failed && ibmpc_hardware_board_base_get_timing_disposition(board,
        IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_DMA, &disposition) != LIB_STATUS_OK;
    failed |= !failed && disposition != IBMPC_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L3_REQUIRED;
    failed |= !failed && ibmpc_hardware_board_base_get_timing_disposition(board,
        IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_PIT, &disposition) != LIB_STATUS_OK;
    failed |= !failed && disposition != IBMPC_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L3_REQUIRED;
    failed |= !failed && board->controller_timing.pit_clock !=
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK;
    x86_core_base_machine_destroy(machine);
    ibmpc_hardware_board_base_plan_destroy(plan);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_plan_rejects_invalid_controller_timing_rules(void)
{
    ibmpc_hardware_board_base_config configuration = { .memory_bytes =
        (2u * 1024u * 1024u) };
    ibmpc_hardware_board_base_controller_timing_rules rules = {
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK,
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK,
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_DMA_SERVICE_PHASES,
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK,
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK
    };
    ibmpc_hardware_board_base_plan *plan = LIB_NULL;
    x86_core_base_machine_context *machine = (x86_core_base_machine_context *)(lib_uptr)1u;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_plan_set_controller_timing_rules(plan,
        &rules) != LIB_STATUS_OK;
    failed |= !failed && (ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL);
    ibmpc_hardware_board_base_plan_destroy(plan);
    configuration.clock_plan.dma = (x86_core_base_machine_clock_ratio) {3u, 8u, 0u};
    configuration.clock_plan.pit = (x86_core_base_machine_clock_ratio) {1u, 4u, 0u};
    failed |= ibmpc_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    rules.pic_visibility = IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK;
    failed |= !failed && ibmpc_hardware_board_base_plan_set_controller_timing_rules(plan,
        &rules) != LIB_STATUS_OK;
    machine = (x86_core_base_machine_context *)(lib_uptr)1u;
    failed |= !failed && (ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL);
    ibmpc_hardware_board_base_plan_destroy(plan);
    rules.pic_visibility = IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK;
    rules.dma_clock = IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK;
    failed |= ibmpc_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_plan_set_controller_timing_rules(plan,
        &rules) != LIB_STATUS_OK;
    machine = (x86_core_base_machine_context *)(lib_uptr)1u;
    failed |= !failed && (ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL);
    ibmpc_hardware_board_base_plan_destroy(plan);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_plan_selects_single_controller_xt_board(void)
{
    ibmpc_hardware_board_base_config configuration = {
        .memory_bytes = 256u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8088,
        .pic_topology = IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_SINGLE,
        .dma_controller_count = 1u
    };
    ibmpc_hardware_board_base_plan_topology topology = {0};
    ibmpc_hardware_board_base_plan *plan = LIB_NULL;
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_i32 failed = 0;

    topology.dma_present = LIB_TRUE;
    topology.dma = (ibmpc_hardware_board_base_dma_wiring) {
        .fdc_channel = IBMPC_HARDWARE_BOARD_BASE_DMA_FDC_CHANNEL_UNBOUND, .controller_count = 1u,
        .cascade_channel = 0u};
    failed |= ibmpc_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_plan_set_topology(plan, &topology) !=
        LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_test_board_base_composition_plan_core_xt_routes(machine, LIB_FALSE);
    failed |= !failed && ibmpc_hardware_board_base_get_fdc_dma_request_binding(board,
        &(ibmpc_hardware_board_base_dma_request_binding) {0}) != LIB_STATUS_INVALID_STATE;
    failed |= !failed && x86_core_base_machine_freeze_execution_providers(machine) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_test_board_base_composition_plan_core_xt_routes(machine, LIB_TRUE);
    x86_core_base_machine_destroy(machine);
    ibmpc_hardware_board_base_plan_destroy(plan);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_plan_l2_pit_deadline_remains_schedulable(void)
{
    ibmpc_hardware_board_base_config configuration = {
        .memory_bytes = (2u * 1024u * 1024u),
        .clock_plan.pit = {1u, 1u, 0u}
    };
    ibmpc_hardware_board_base_plan *plan = LIB_NULL;
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_test_board_base_composition_plan_core_pit_deadline(machine, board);
    x86_core_base_machine_destroy(machine);
    ibmpc_hardware_board_base_plan_destroy(plan);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_plan_source_dma_deadline_is_schedulable(void)
{
    static const ibmpc_hardware_board_base_dma_channel_provider provider = {0};
    const ibmpc_hardware_board_base_controller_timing_rules rules = {
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK,
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK,
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_DMA_SERVICE_PHASES,
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK,
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK
    };
    ibmpc_hardware_board_base_config configuration = {
        .memory_bytes = (2u * 1024u * 1024u),
        .clock_plan.dma = {3u, 8u, 0u}
    };
    ibmpc_hardware_board_base_plan *plan = LIB_NULL;
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    ibmpc_hardware_board_base_dma_request_binding binding = {0};
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_plan_set_controller_timing_rules(plan,
        &rules) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_dma_bind_channel(board->shared_dma, 2u, &provider,
        LIB_NULL, &binding) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_test_board_base_composition_plan_core_dma_deadline(machine,
        board->shared_dma, &binding);
    x86_core_base_machine_destroy(machine);
    ibmpc_hardware_board_base_plan_destroy(plan);
    return failed;
}

lib_i32 main(void)
{
    if (ibmpc_hardware_test_board_base_plan_handle_publication() || ibmpc_hardware_test_board_base_plan_default_and_copy() ||
        ibmpc_hardware_test_board_base_plan_rejects_incomplete_or_unavailable() ||
        ibmpc_hardware_test_board_base_plan_rejects_topology_before_publication() ||
        ibmpc_hardware_test_board_base_plan_rejects_invalid_transaction_contract_before_publication() ||
        ibmpc_hardware_test_board_base_plan_controller_timing_rules_are_copied_and_validated() ||
        ibmpc_hardware_test_board_base_plan_rejects_invalid_controller_timing_rules() ||
        ibmpc_hardware_test_board_base_plan_selects_single_controller_xt_board() ||
        ibmpc_hardware_test_board_base_plan_l2_pit_deadline_remains_schedulable() ||
        ibmpc_hardware_test_board_base_plan_source_dma_deadline_is_schedulable()) {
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
