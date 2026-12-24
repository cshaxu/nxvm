#include "lib/types/memory_interface.h"
#include "nxvm-hardware/board-base/machine_board_interface.h"

#include "nxvm-hardware/board-base/machine_board_state.h"

_Static_assert(NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_PRODUCT_DEBUG + 1u ==
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_COUNT,
    "timing capability count must match the frozen T433 universe");

static lib_i32 nxvm_hardware_board_base_timing_capability_is_valid(
    nxvm_hardware_board_base_timing_capability capability)
{
    return capability >= NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_EXEC &&
        capability <= NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_PRODUCT_DEBUG;
}

lib_status nxvm_hardware_board_base_get_timing_disposition(const nxvm_hardware_board_base_state *board,
    nxvm_hardware_board_base_timing_capability capability,
    nxvm_hardware_board_base_timing_disposition *out_disposition)
{
    if (board == LIB_NULL || out_disposition == LIB_NULL ||
        !board->timing_declarations_copied ||
        !nxvm_hardware_board_base_timing_capability_is_valid(capability)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    *out_disposition = board->timing_declarations[capability].disposition;
    return LIB_STATUS_OK;
}

lib_status nxvm_hardware_board_base_validate_timing_declarations(
    const nxvm_hardware_board_base_timing_declaration *declarations, lib_size count)
{
    lib_bool seen[NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_COUNT] = {LIB_FALSE};
    lib_size index;

    if (declarations == LIB_NULL || count != NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_COUNT)
        return LIB_STATUS_INVALID_ARGUMENT;
    for (index = 0u; index < count; ++index) {
        const nxvm_hardware_board_base_timing_declaration *declaration = &declarations[index];

        if (!nxvm_hardware_board_base_timing_capability_is_valid(declaration->capability) ||
            declaration->disposition < NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L2_FALLBACK ||
            declaration->disposition > NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L3_REQUIRED ||
            declaration->seam < NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_CPU_PROGRAM ||
            declaration->seam > NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_OBSERVATION ||
            seen[declaration->capability]) return LIB_STATUS_INVALID_ARGUMENT;
        seen[declaration->capability] = LIB_TRUE;
    }
    return LIB_STATUS_OK;
}

lib_status nxvm_hardware_board_base_install_timing_declarations(nxvm_hardware_board_base_state *board,
    const nxvm_hardware_board_base_timing_declaration *declarations, lib_size count)
{
    lib_size index;

    if (board == LIB_NULL || !x86_core_base_machine_configuration_is_open(board->core) ||
        board->timing_declarations_copied) return LIB_STATUS_INVALID_STATE;
    if (nxvm_hardware_board_base_validate_timing_declarations(declarations, count) !=
            LIB_STATUS_OK) return LIB_STATUS_INVALID_ARGUMENT;
    for (index = 0u; index < count; ++index)
        board->timing_declarations[declarations[index].capability] = declarations[index];
    board->timing_declarations_copied = LIB_TRUE;
    return LIB_STATUS_OK;
}

lib_status nxvm_hardware_board_base_get_timing_declaration(const nxvm_hardware_board_base_state *board,
    nxvm_hardware_board_base_timing_capability capability,
    nxvm_hardware_board_base_timing_declaration *out_declaration)
{
    if (board == LIB_NULL || out_declaration == LIB_NULL ||
        !board->timing_declarations_copied ||
        !nxvm_hardware_board_base_timing_capability_is_valid(capability)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    *out_declaration = board->timing_declarations[capability];
    return LIB_STATUS_OK;
}

static lib_i32 nxvm_hardware_board_base_controller_timing_rule_is_valid(
    nxvm_hardware_board_base_controller_timing_rule rule)
{
    return rule == NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK ||
        rule == NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK ||
        rule == NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_DMA_SERVICE_PHASES;
}

static lib_i32 nxvm_hardware_board_base_clock_ratio_is_explicit(
    const x86_core_base_machine_clock_ratio *ratio)
{
    return ratio != LIB_NULL && ratio->numerator != 0u &&
        ratio->denominator != 0u;
}

static nxvm_hardware_board_base_timing_disposition nxvm_hardware_board_base_controller_timing_disposition(
    const nxvm_hardware_board_base_plan *plan,
    nxvm_hardware_board_base_timing_capability capability)
{
    if (capability == NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_PIT &&
        plan->controller_timing.pit_clock ==
            NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK) {
        return NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L3_REQUIRED;
    }
    if (capability == NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_DMA &&
        plan->controller_timing.dma_clock ==
            NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK &&
        plan->controller_timing.dma_service ==
            NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_DMA_SERVICE_PHASES) {
        return NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L3_REQUIRED;
    }
    if (capability == NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_RTC_CMOS &&
        plan->controller_timing.rtc_clock ==
            NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK) {
        return NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L3_REQUIRED;
    }
    return NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L2_FALLBACK;
}

static lib_i32 nxvm_hardware_board_base_controller_timing_rules_are_valid(
    const nxvm_hardware_board_base_plan *plan)
{
    const nxvm_hardware_board_base_controller_timing_rules *rules =
        &plan->controller_timing;

    if (!nxvm_hardware_board_base_controller_timing_rule_is_valid(rules->pic_visibility) ||
        !nxvm_hardware_board_base_controller_timing_rule_is_valid(rules->dma_clock) ||
        !nxvm_hardware_board_base_controller_timing_rule_is_valid(rules->dma_service) ||
        !nxvm_hardware_board_base_controller_timing_rule_is_valid(rules->pit_clock) ||
        !nxvm_hardware_board_base_controller_timing_rule_is_valid(rules->rtc_clock) ||
        rules->pic_visibility != NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK ||
        (rules->dma_clock != NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK &&
         rules->dma_clock !=
            NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK) ||
        (rules->dma_service != NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK &&
         rules->dma_service !=
            NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_DMA_SERVICE_PHASES) ||
        (rules->pit_clock != NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK &&
         rules->pit_clock !=
            NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK) ||
        (rules->rtc_clock != NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK &&
         rules->rtc_clock !=
            NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK)) {
        return 0;
    }
    if (rules->pit_clock ==
            NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK &&
        !nxvm_hardware_board_base_clock_ratio_is_explicit(&plan->configuration.clock_plan.pit)) {
        return 0;
    }
    if (rules->dma_clock ==
            NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK &&
        !nxvm_hardware_board_base_clock_ratio_is_explicit(&plan->configuration.clock_plan.dma)) {
        return 0;
    }
    if (rules->rtc_clock ==
            NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK &&
        (!nxvm_hardware_board_base_clock_ratio_is_explicit(&plan->configuration.clock_plan.rtc) ||
         !plan->topology.rtc_cmos_present ||
         plan->topology.rtc_cmos.timing.provenance !=
            NXVM_HARDWARE_BOARD_BASE_RTC_TIMING_L3_SOURCE)) return 0;
    return rules->dma_service !=
            NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_DMA_SERVICE_PHASES ||
        rules->dma_clock ==
            NXVM_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK;
}

static lib_i32 nxvm_hardware_board_base_timing_capability_is_non_guest_time(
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

static nxvm_hardware_board_base_timing_seam nxvm_hardware_board_base_timing_capability_seam(
    nxvm_hardware_board_base_timing_capability capability)
{
    if (capability == NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_RETIRE) {
        return NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_RETIREMENT;
    }
    if (capability <= NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_FPU) {
        return NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_CPU_PROGRAM;
    }
    if (capability == NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_TIME_CLOCK) {
        return NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_CLOCK;
    }
    if (capability == NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_TIME_LIFECYCLE) {
        return NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_LIFECYCLE;
    }
    if (capability <= NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_TXN_ARBITRATION) {
        return NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_TRANSACTION;
    }
    if (capability <= NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_MEM_ROM_FIRMWARE) {
        return NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_MEMORY;
    }
    if (capability == NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_MACHINE_CONFIG) {
        return NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_CONFIGURATION;
    }
    if (capability <= NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_DISPLAY_VADP) {
        return NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_DEVICE;
    }
    return NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_OBSERVATION;
}

lib_status nxvm_hardware_board_base_plan_validate(const nxvm_hardware_board_base_plan *plan)
{
    lib_size index;

    if (plan == LIB_NULL || nxvm_hardware_board_base_validate_timing_declarations(
            plan->declarations, plan->declaration_count) != LIB_STATUS_OK ||
        (plan->configuration.keyboard_topology != NXVM_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_8042 &&
        plan->configuration.keyboard_topology != NXVM_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI &&
        plan->configuration.keyboard_topology != NXVM_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_NONE &&
        plan->configuration.keyboard_topology != NXVM_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_8042_NEUTRAL) ||
        (plan->configuration.keyboard_topology == NXVM_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI &&
        (plan->configuration.keyboard_binding == LIB_NULL ||
         !plan->configuration.keyboard_binding->valid(plan->configuration.keyboard_settings))) ||
        !nxvm_hardware_board_base_controller_timing_rules_are_valid(plan)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (plan->topology.absent_memory_count > NXVM_HARDWARE_BOARD_BASE_ABSENT_MEMORY_WINDOW_COUNT ||
        plan->topology.memory_alias_count > NXVM_HARDWARE_BOARD_BASE_MEMORY_ALIAS_COUNT ||
        (plan->topology.planar_parity_present != LIB_FALSE &&
         plan->topology.planar_parity_present != LIB_TRUE) ||
        (plan->topology.display_present != LIB_FALSE &&
         plan->topology.display_present != LIB_TRUE) ||
        (plan->topology.dma_present != LIB_FALSE &&
         plan->topology.dma_present != LIB_TRUE) ||
        (plan->topology.rtc_cmos_present != LIB_FALSE &&
         plan->topology.rtc_cmos_present != LIB_TRUE) ||
        (plan->topology.fdc_present != LIB_FALSE &&
         plan->topology.fdc_present != LIB_TRUE) ||
        (plan->topology.hdc_present != LIB_FALSE &&
         plan->topology.hdc_present != LIB_TRUE) ||
        (plan->topology.fdc_present && (!plan->topology.dma_present ||
         plan->topology.dma.fdc_channel == NXVM_HARDWARE_BOARD_BASE_DMA_FDC_CHANNEL_UNBOUND)) ||
        (plan->topology.dma_present && plan->topology.dma.controller_count !=
            (plan->configuration.dma_controller_count == 0u ?
                NXVM_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT :
                plan->configuration.dma_controller_count)) ||
        ((plan->topology.fdc_present || plan->topology.hdc_present) &&
         plan->media_registry == LIB_NULL)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    for (index = 0u; index < plan->declaration_count; ++index) {
        const nxvm_hardware_board_base_timing_declaration *declaration =
            &plan->declarations[index];

        if (declaration->seam != nxvm_hardware_board_base_timing_capability_seam(
                declaration->capability)) {
            return LIB_STATUS_INVALID_ARGUMENT;
        }
        if (nxvm_hardware_board_base_timing_capability_is_non_guest_time(
                declaration->capability)) {
            if (declaration->disposition !=
                NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_NON_GUEST_TIME) {
                return LIB_STATUS_INVALID_ARGUMENT;
            }
        } else if (declaration->disposition !=
            nxvm_hardware_board_base_controller_timing_disposition(plan,
                declaration->capability)) {
            return LIB_STATUS_INVALID_ARGUMENT;
        }
    }
    return LIB_STATUS_OK;
}

lib_status nxvm_hardware_board_base_plan_apply_topology(x86_core_base_machine_context *machine,
    nxvm_hardware_board_base_state *board,
    const nxvm_hardware_board_base_plan *plan)
{
    nxvm_hardware_board_base_fdc_topology fdc;
    nxvm_hardware_board_base_hdc_topology hdc;
    nxvm_hardware_board_base_display_config display;
    const nxvm_hardware_board_base_plan_topology *topology;
    lib_status status;
    lib_size index;

    if (machine == LIB_NULL || board == LIB_NULL || plan == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    topology = &plan->topology;
    status = x86_core_base_machine_install_memory_aliases(machine, topology->memory_alias,
        topology->memory_alias_count, LIB_TRUE);
    if (status != LIB_STATUS_OK) return status;
    for (index = 0u; index < topology->absent_memory_count; ++index) {
        status = nxvm_hardware_board_base_configure_absent_memory(board,
            &topology->absent_memory[index]);
        if (status != LIB_STATUS_OK) return status;
    }
    if (topology->planar_parity_present && (status = nxvm_hardware_board_base_configure_planar_parity(
            board, &topology->planar_parity)) != LIB_STATUS_OK) return status;
    if (board->requires_smm_window && plan->profile_factory == LIB_NULL)
        return LIB_STATUS_UNSUPPORTED;
    if (plan->profile_factory != LIB_NULL && (status = nxvm_hardware_board_base_construct_profile(
            board, plan->profile_factory, plan->profile_factory_context)) != LIB_STATUS_OK)
        return status;
    if (topology->display_present) {
        display = topology->display;
        if ((status = nxvm_hardware_board_base_configure_display(board, &display)) !=
                LIB_STATUS_OK) return status;
        nxvm_hardware_board_base_display_provider_slot_freeze(plan->display_provider);
    }
    if (topology->dma_present && (status = nxvm_hardware_board_base_configure_dma(board,
            &topology->dma, &board->fdc_dma_request)) != LIB_STATUS_OK) return status;
    if (topology->rtc_cmos_present && (status = nxvm_hardware_board_base_configure_rtc_cmos(
            board, &topology->rtc_cmos)) != LIB_STATUS_OK) return status;
    if (topology->fdc_present) {
        fdc.media_registry = plan->media_registry;
        fdc.drives = topology->fdc_drives;
        fdc.config = topology->fdc;
        fdc.observation_provider = plan->fdc_observation_provider;
        fdc.dma_request = board->fdc_dma_request;
        if ((status = nxvm_hardware_board_base_configure_fdc(board, &fdc)) != LIB_STATUS_OK) {
            return status;
        }
    }
    if (topology->hdc_present) {
        hdc.media_registry = plan->media_registry;
        hdc.media_id = topology->hdc_media_id;
        hdc.slave_media_id = topology->hdc_slave_media_id;
        hdc.config = topology->hdc;
        if ((status = nxvm_hardware_board_base_configure_hdc(board, &hdc)) != LIB_STATUS_OK) {
            return status;
        }
    }
    return LIB_STATUS_OK;
}

lib_status nxvm_hardware_board_base_create_from_plan(const nxvm_hardware_board_base_plan *plan,
    x86_core_base_machine_context **out_machine, nxvm_hardware_board_base_state **out_board)
{
    x86_core_base_machine_context *machine;
    nxvm_hardware_board_base_state *board;
    lib_status status;

    if (out_machine != LIB_NULL) *out_machine = LIB_NULL;
    if (out_board != LIB_NULL) *out_board = LIB_NULL;
    if (out_machine == LIB_NULL || out_board == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (nxvm_hardware_board_base_plan_validate(plan) != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    status = nxvm_hardware_board_base_create(&plan->configuration, &machine, &board);
    if (status != LIB_STATUS_OK) return status;
    status = nxvm_hardware_board_base_plan_apply_topology(machine, board, plan);
    if (status == LIB_STATUS_OK)
        status = nxvm_hardware_board_base_install_timing_declarations(board,
            plan->declarations, plan->declaration_count);
    if (status != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(machine);
        return status;
    }
    board->controller_timing = plan->controller_timing;
    *out_machine = machine;
    *out_board = board;
    return LIB_STATUS_OK;
}

lib_status nxvm_hardware_board_base_plan_create(const nxvm_hardware_board_base_config *configuration,
    nxvm_hardware_board_base_plan **out_plan)
{
    lib_size index;
    nxvm_hardware_board_base_plan *plan;

    if (out_plan == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_plan = LIB_NULL;
    plan = (nxvm_hardware_board_base_plan *)lib_allocate_zero(1u, sizeof(*plan));
    if (plan == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    if (configuration != LIB_NULL) plan->configuration = *configuration;
    plan->declaration_count = NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_COUNT;
    for (index = 0u; index < plan->declaration_count; ++index) {
        nxvm_hardware_board_base_timing_capability capability =
            (nxvm_hardware_board_base_timing_capability)index;

        plan->declarations[index].capability = capability;
        plan->declarations[index].seam =
            nxvm_hardware_board_base_timing_capability_seam(capability);
        plan->declarations[index].disposition =
            nxvm_hardware_board_base_timing_capability_is_non_guest_time(capability) ?
            NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_NON_GUEST_TIME :
            NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L2_FALLBACK;
    }
    *out_plan = plan;
    return LIB_STATUS_OK;
}

void nxvm_hardware_board_base_plan_destroy(nxvm_hardware_board_base_plan *plan)
{
    lib_release(plan);
}

lib_status nxvm_hardware_board_base_plan_set_topology(nxvm_hardware_board_base_plan *plan,
    const nxvm_hardware_board_base_plan_topology *topology)
{
    if (plan == LIB_NULL || topology == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    plan->topology = *topology;
    return LIB_STATUS_OK;
}

lib_status nxvm_hardware_board_base_plan_set_controller_timing_rules(nxvm_hardware_board_base_plan *plan,
    const nxvm_hardware_board_base_controller_timing_rules *rules)
{
    if (plan == LIB_NULL || rules == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    plan->controller_timing = *rules;
    plan->declarations[NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_PIC].disposition =
        nxvm_hardware_board_base_controller_timing_disposition(plan,
            NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_PIC);
    plan->declarations[NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_DMA].disposition =
        nxvm_hardware_board_base_controller_timing_disposition(plan,
            NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_DMA);
    plan->declarations[NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_PIT].disposition =
        nxvm_hardware_board_base_controller_timing_disposition(plan,
            NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_PIT);
    plan->declarations[NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_RTC_CMOS].disposition =
        nxvm_hardware_board_base_controller_timing_disposition(plan,
            NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_RTC_CMOS);
    return LIB_STATUS_OK;
}

lib_status nxvm_hardware_board_base_plan_bind_media_registry(nxvm_hardware_board_base_plan *plan,
    const nxvm_hardware_board_base_media_registry *registry)
{
    if (plan == LIB_NULL || registry == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    plan->media_registry = registry;
    return LIB_STATUS_OK;
}

lib_status nxvm_hardware_board_base_plan_bind_display_provider(nxvm_hardware_board_base_plan *plan,
    nxvm_hardware_board_base_display_provider_slot *provider)
{
    if (plan == LIB_NULL || provider == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    plan->display_provider = provider;
    return LIB_STATUS_OK;
}

lib_status nxvm_hardware_board_base_plan_bind_fdc_terminal_observation(nxvm_hardware_board_base_plan *plan,
    nxvm_hardware_board_base_fdc_terminal_observation_provider provider)
{
    if (plan == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    plan->fdc_observation_provider = provider;
    return LIB_STATUS_OK;
}

lib_status nxvm_hardware_board_base_plan_configure_fdc(nxvm_hardware_board_base_plan *plan,
    const nxvm_hardware_board_base_fdc_drive_bindings *drives,
    const nxvm_hardware_board_base_fdc_config *config)
{
    if (plan == LIB_NULL || drives == LIB_NULL || config == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    plan->topology.fdc_present = LIB_TRUE;
    plan->topology.fdc_drives = *drives;
    plan->topology.fdc = *config;
    return LIB_STATUS_OK;
}

lib_status nxvm_hardware_board_base_plan_configure_hdc(nxvm_hardware_board_base_plan *plan,
    nxvm_hardware_board_base_media_id media_id, nxvm_hardware_board_base_media_id slave_media_id,
    const nxvm_hardware_board_base_hdc_config *config)
{
    if (plan == LIB_NULL || config == LIB_NULL ||
        media_id == NXVM_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID || slave_media_id == media_id) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    plan->topology.hdc_present = LIB_TRUE;
    plan->topology.hdc_media_id = media_id;
    plan->topology.hdc_slave_media_id = slave_media_id;
    plan->topology.hdc = *config;
    return LIB_STATUS_OK;
}

lib_status nxvm_hardware_board_base_plan_bind_profile_factory(nxvm_hardware_board_base_plan *plan,
    nxvm_hardware_board_base_profile_factory factory, void *context)
{
    if (plan == LIB_NULL || factory == LIB_NULL || plan->profile_factory != LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    plan->profile_factory = factory;
    plan->profile_factory_context = context;
    return LIB_STATUS_OK;
}

lib_i32 nxvm_hardware_board_base_clock_plan_is_valid(
    const nxvm_hardware_board_base_clock_plan *plan)
{
    return plan != LIB_NULL &&
        x86_core_base_machine_clock_ratio_is_valid(&plan->dma) &&
        x86_core_base_machine_clock_ratio_is_valid(&plan->pit) &&
        x86_core_base_machine_clock_ratio_is_valid(&plan->auxiliary_pit) &&
        x86_core_base_machine_clock_ratio_is_valid(&plan->rtc) &&
        x86_core_base_machine_clock_ratio_is_valid(&plan->vadp) &&
        x86_core_base_machine_clock_ratio_is_valid(&plan->kbc) &&
        x86_core_base_machine_clock_ratio_is_valid(&plan->provider);
}
