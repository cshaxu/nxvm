#include "ibmpc-hardware/board-base/hdc_words_interface.h"
#include "x86-core-base/machine/port_words_interface.h"
#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"

#include "ibmpc-hardware/board-base/machine_board_state.h"

#include "ibmpc-hardware/board-base/io_apic.h"

#define IBMPC_HARDWARE_BOARD_BASE_A20_BIT 0x02u
#define IBMPC_HARDWARE_BOARD_BASE_A20_ADDRESS_BIT 0x00100000u
#define IBMPC_HARDWARE_BOARD_BASE_SYSTEM_RESET_BIT 0x01u

static lib_bool ibmpc_hardware_board_base_keyboard_is_8042(
    ibmpc_hardware_board_base_keyboard_topology topology)
{
    return topology == IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_8042 ||
        topology == IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_8042_NEUTRAL;
}

static lib_status ibmpc_hardware_board_base_register_reset_rom_alias(void *owner);
static lib_status ibmpc_hardware_board_base_memory_admission(void *owner,
    lib_size memory_bytes);
static void ibmpc_hardware_board_base_system_management_active(void *owner, lib_bool active)
{
    ibmpc_hardware_board_base_state *board = owner;

    if (board->profile_binding.system_management_active != LIB_NULL)
        board->profile_binding.system_management_active(board->profile_binding.context, active);
}

static lib_status ibmpc_hardware_board_base_smm_window(void *owner, lib_u32 base,
    lib_u8 **data, lib_size *bytes)
{
    const ibmpc_hardware_board_base_state *board = owner;
    const ibmpc_hardware_board_base_profile_binding *profile = &board->profile_binding;

    if (profile->smm_window == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    return profile->smm_window(profile->context, base, data, bytes);
}

static lib_status ibmpc_hardware_board_base_read_smm_memory(void *owner, lib_u32 address,
    void *destination, lib_u8 bytes, lib_bool observe_only)
{
    const ibmpc_hardware_board_base_state *board = owner;
    const ibmpc_hardware_board_base_profile_binding *profile = &board->profile_binding;

    if (profile->read_smm_memory == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    return profile->read_smm_memory(profile->context, address, destination, bytes, observe_only);
}

static lib_status ibmpc_hardware_board_base_write_smm_memory(void *owner, lib_u32 address,
    const void *source, lib_u8 bytes)
{
    const ibmpc_hardware_board_base_state *board = owner;
    const ibmpc_hardware_board_base_profile_binding *profile = &board->profile_binding;

    if (profile->write_smm_memory == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    return profile->write_smm_memory(profile->context, address, source, bytes);
}

static lib_u32 ibmpc_hardware_board_base_reset_rom_alias(x86_core_base_cpu_profile profile);

lib_status ibmpc_hardware_board_base_bind_profile(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_profile_binding *binding)
{
    if (board == LIB_NULL || !x86_core_base_machine_configuration_is_open(board->core) ||
        board->profile_binding.context != LIB_NULL) return LIB_STATUS_INVALID_STATE;
    if (binding == LIB_NULL || binding->context == LIB_NULL ||
        binding->reset == LIB_NULL || binding->refresh_nmi == LIB_NULL ||
        binding->refresh_request == LIB_NULL || binding->refresh_complete == LIB_NULL ||
        binding->finalize == LIB_NULL ||
        (board->requires_smm_window && binding->smm_window == LIB_NULL) ||
        (binding->smm_window != LIB_NULL &&
         (binding->system_management_active == LIB_NULL || binding->read_smm_memory == LIB_NULL)) ||
        (binding->kbc_command_extension != LIB_NULL &&
         !ibmpc_hardware_board_base_keyboard_is_8042(board->keyboard_topology)) ||
        ((binding->read_smm_memory == LIB_NULL) != (binding->write_smm_memory == LIB_NULL)) ||
        (binding->owns_refresh_output != LIB_FALSE && binding->owns_refresh_output != LIB_TRUE) ||
        (binding->shutdown_resets != LIB_FALSE && binding->shutdown_resets != LIB_TRUE))
        return LIB_STATUS_INVALID_ARGUMENT;
    if (binding->kbc_command_extension != LIB_NULL) {
        lib_status status = ibmpc_hardware_board_at_kbc_bind_command_extension(board->shared_kbc,
            binding->kbc_command_extension, binding->context);
        if (status != LIB_STATUS_OK) return status;
    }
    board->profile_binding = *binding;
    board->refresh_hold_pending = LIB_FALSE;
    return LIB_STATUS_OK;
}

/* Range-selected XT durations retain their existing L2 macro-axis values.
 * Quotient/remainder conversion avoids overflow before the final ceiling. */
static void ibmpc_hardware_board_base_kbc_request_reset(void *owner)
{
    x86_core_base_machine_context *machine = owner;

    x86_core_base_machine_signal_processor_reset(machine);
}

static lib_status ibmpc_hardware_board_base_apply_a20(const ibmpc_hardware_board_base_state *board)
{
    return x86_core_base_machine_signal_address_clear_mask(board->core,
        board->keyboard_a20_enabled || (board->system_control & IBMPC_HARDWARE_BOARD_BASE_A20_BIT) != 0u ?
            0u : IBMPC_HARDWARE_BOARD_BASE_A20_ADDRESS_BIT);
}

static lib_status ibmpc_hardware_board_base_set_fast_a20(void *owner, lib_bool enabled)
{
    ibmpc_hardware_board_base_state *board = owner;

    board->system_control = (lib_u8)((board->system_control & ~IBMPC_HARDWARE_BOARD_BASE_A20_BIT) |
        (enabled ? IBMPC_HARDWARE_BOARD_BASE_A20_BIT : 0u));
    return ibmpc_hardware_board_base_apply_a20(board);
}

static void ibmpc_hardware_board_base_kbc_signal_a20(void *owner, lib_bool enabled)
{
    ibmpc_hardware_board_base_state *board = owner;

    board->keyboard_a20_enabled = enabled;
    /* Core backing is installed before this controller is connected. */
    (void)ibmpc_hardware_board_base_apply_a20(board);
}

static void ibmpc_hardware_board_base_kbc_irq_output(void *owner, lib_bool auxiliary,
    lib_bool asserted)
{
    ibmpc_hardware_board_base_state *board = owner;
    ibmpc_hardware_board_base_pic_irq_source *source = auxiliary ?
        board->keyboard_irq12_source : board->keyboard_irq1_source;
    if (asserted) ibmpc_hardware_board_base_pic_irq_source_assert(source);
    else ibmpc_hardware_board_base_pic_irq_source_deassert(source);
}

lib_i32 ibmpc_hardware_board_base_config_is_valid(
    const ibmpc_hardware_board_base_config *config)
{
    return ibmpc_hardware_board_base_clock_plan_is_valid(&config->clock_plan) &&
        (config->a20_wrap_policy == IBMPC_HARDWARE_BOARD_BASE_A20_WRAP_GLOBAL_MASK ||
         config->a20_wrap_policy == IBMPC_HARDWARE_BOARD_BASE_A20_WRAP_FIRST_TO_SECOND_MIB) &&
        (config->shared_pit_personality == IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254 ||
            config->shared_pit_personality == IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253) &&
        (config->auxiliary_pit_present == LIB_FALSE ||
         config->auxiliary_pit_present == LIB_TRUE) &&
        (config->pic_topology == IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED ||
         config->pic_topology == IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_SINGLE) &&
        config->dma_controller_count <= IBMPC_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT &&
        (config->dma_page_ports_plain_scratch == LIB_FALSE ||
         config->dma_page_ports_plain_scratch == LIB_TRUE) &&
        (config->keyboard_topology == IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_8042 ||
         config->keyboard_topology == IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI ||
         config->keyboard_topology == IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_NONE ||
         config->keyboard_topology == IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_8042_NEUTRAL) &&
        (config->keyboard_topology != IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI ||
         (config->keyboard_binding != LIB_NULL &&
          config->keyboard_binding->valid(config->keyboard_settings))) &&
        (config->display_topology == IBMPC_HARDWARE_BOARD_BASE_DISPLAY_TOPOLOGY_VADP ||
         config->display_topology == IBMPC_HARDWARE_BOARD_BASE_DISPLAY_TOPOLOGY_NONE) &&
        (config->system_facade == IBMPC_HARDWARE_BOARD_BASE_SYSTEM_FACADE_PC_AT ||
         config->system_facade == IBMPC_HARDWARE_BOARD_BASE_SYSTEM_FACADE_NONE) &&
        (config->system_control_port_present == LIB_FALSE ||
         config->system_control_port_present == LIB_TRUE) &&
        (!config->auxiliary_pit_present || config->auxiliary_pit_base_port <= 0xfffcu);
}

lib_status ibmpc_hardware_board_base_prepare_executor(
    const ibmpc_hardware_board_base_config *config, x86_core_base_machine_executor_config *out_executor)
{
    if (config == LIB_NULL || out_executor == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    const lib_bool host_service = config->retirement_time_contract ==
        X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE;
    const x86_core_base_machine_executor_config executor = {
        .service_reset = config->service_reset,
        .service_poll_ticks = config->service_poll_ticks,
        .required_capabilities = config->required_capabilities |
            (host_service ? X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE : 0u),
        .memory_bytes = config->memory_bytes == 0u ?
            IBMPC_HARDWARE_BOARD_BASE_DEFAULT_MEMORY_BYTES : config->memory_bytes,
        .cpu_profile = !host_service && config->cpu_profile == X86_CORE_BASE_CPU_PROFILE_DEFAULT ?
            X86_CORE_BASE_CPU_PROFILE_80386 : config->cpu_profile,
        .fpu_profile = config->fpu_profile,
        .cpu_80386_cr_mov_ignores_mod = config->cpu_80386_cr_mov_ignores_mod,
        .protected_data_reload_policy = config->protected_data_reload_policy,
        .address_decode = {
            .first = config->a20_wrap_policy ==
                IBMPC_HARDWARE_BOARD_BASE_A20_WRAP_FIRST_TO_SECOND_MIB ?
                    IBMPC_HARDWARE_BOARD_BASE_A20_ADDRESS_BIT : 0u,
            .last = config->a20_wrap_policy ==
                IBMPC_HARDWARE_BOARD_BASE_A20_WRAP_FIRST_TO_SECOND_MIB ?
                    2u * IBMPC_HARDWARE_BOARD_BASE_A20_ADDRESS_BIT - 1u : LIB_UINT32_MAX,
            .reset_clear_mask = IBMPC_HARDWARE_BOARD_BASE_A20_ADDRESS_BIT
        },
        .ticks_per_instruction = config->ticks_per_instruction,
        .instruction_timing = config->instruction_timing,
        .transaction_contract = config->transaction_contract,
        .provider_clock = config->clock_plan.provider,
        .time_axis = config->time_axis,
        .l1_compatibility_policy = config->l1_compatibility_policy,
        .retirement_time_contract = config->retirement_time_contract,
        .retirement_qualification = config->retirement_qualification
    };
    if (!x86_core_base_machine_neutral_config_is_valid(&executor) ||
        !ibmpc_hardware_board_base_config_is_valid(config))
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_executor = executor;
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_board_base_create(const ibmpc_hardware_board_base_config *config,
    x86_core_base_machine_context **out_machine, ibmpc_hardware_board_base_state **out_board)
{
    x86_core_base_machine_context *machine;
    ibmpc_hardware_board_base_state *board;
    x86_core_base_machine_executor_config executor;
    lib_status status;

    if (out_board != LIB_NULL) *out_board = LIB_NULL;
    if (out_machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_machine = LIB_NULL;
    status = ibmpc_hardware_board_base_prepare_executor(config, &executor);
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_base_machine_neutral_create(&executor, &machine);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_hardware_board_base_attach_machine(machine, config, &board);
    if (status != LIB_STATUS_OK) return status;
    *out_machine = machine;
    if (out_board != LIB_NULL) *out_board = board;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_board_base_install_platform(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_config *config)
{
    x86_core_base_machine_context *machine = board->core;
    lib_size installed_bytes;
    x86_core_base_cpu_profile cpu_profile = X86_CORE_BASE_CPU_PROFILE_DEFAULT;
    lib_u32 reset_alias;

    /* Firmware-less fixtures may supply reset bytes from ordinary board RAM.
     * Firmware-backed machines install the reset-only ROM overlay later. */
    if (x86_core_base_machine_get_memory_bytes(machine, &installed_bytes) != LIB_STATUS_OK ||
        (config->retirement_time_contract != X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE &&
         x86_core_base_machine_get_cpu_profile(machine, &cpu_profile) != LIB_STATUS_OK)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    reset_alias = 0u;
    if (board->system_facade == IBMPC_HARDWARE_BOARD_BASE_SYSTEM_FACADE_PC_AT) {
        if (config->retirement_time_contract != X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE)
            reset_alias = ibmpc_hardware_board_base_reset_rom_alias(cpu_profile);
        else
            reset_alias = config->service_reset == X86_CORE_BASE_MACHINE_SERVICE_RESET_24 ?
                0x00ff0000u : 0xffff0000u;
    }
    board->reset_rom_alias = reset_alias;
    if (installed_bytes >= 0x00100000u && reset_alias != 0u) {
        const x86_core_base_machine_memory_alias_config alias = {
            reset_alias,
            0x000f0000u, 0x00010000u
        };
        lib_status status = x86_core_base_machine_install_memory_aliases(machine,
            &alias, 1u, LIB_FALSE);
        if (status != LIB_STATUS_OK) return status;
    }
    if (board->system_facade == IBMPC_HARDWARE_BOARD_BASE_SYSTEM_FACADE_PC_AT ||
        config->system_control_port_present) {
        lib_status status = ibmpc_hardware_board_base_register_system_control_port(board);
        if (status != LIB_STATUS_OK) return status;
    }
    if (board->display_topology == IBMPC_HARDWARE_BOARD_BASE_DISPLAY_TOPOLOGY_VADP)
        return ibmpc_hardware_board_base_vadp_create(machine, &board->shared_vadp);
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_board_base_create_keyboard(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_config *config)
{
    if (ibmpc_hardware_board_base_keyboard_is_8042(config->keyboard_topology))
        return ibmpc_hardware_board_at_kbc_create(board->core, &board->shared_kbc);
    if (config->keyboard_topology != IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI)
        return LIB_STATUS_OK;
    return config->keyboard_binding->create(board, config);
}

static lib_status ibmpc_hardware_board_base_connect_controllers(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_config *config)
{
    x86_core_base_machine_context *machine = board->core;
    lib_status status = ibmpc_hardware_board_base_dma_initialize(&board->shared_dma,
        machine, board->dma_wiring.controller_count, config->dma_page_ports_plain_scratch);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_hardware_board_base_pic_initialize(&board->shared_pic_master,
        &board->shared_pic_slave, machine, config->pic_topology);
    if (status != LIB_STATUS_OK) return status;
    if (config->required_capabilities & X86_CORE_BASE_MACHINE_CAP_LOCAL_APIC) {
        status = ibmpc_hardware_board_base_io_apic_install(board->shared_pic_master, machine);
        if (status != LIB_STATUS_OK) return status;
    }
    ibmpc_hardware_board_base_pic_set_irq_timing(board->shared_pic_master,
        board->shared_pic_slave, &config->pic_irq_timing);
    status = ibmpc_hardware_board_base_pic_irq_source_bind(&board->shared_pit_irq0_source,
        board->shared_pic_master, board->shared_pic_slave, 0u);
    if (status == LIB_STATUS_OK)
        status = ibmpc_hardware_chips_pit825x_create(config->shared_pit_personality, &board->shared_pit);
    if (status == LIB_STATUS_OK) {
        status = ibmpc_hardware_board_base_pit_install_ports(machine,
            board->shared_pit, 0x0040u);
    }
    if (status == LIB_STATUS_OK && config->auxiliary_pit_present) {
        status = ibmpc_hardware_chips_pit825x_create(IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254,
            &board->auxiliary_pit);
        if (status == LIB_STATUS_OK) {
            status = ibmpc_hardware_board_base_pit_install_ports(machine,
                board->auxiliary_pit, config->auxiliary_pit_base_port);
        }
    }
    if (status != LIB_STATUS_OK) return status;
    ibmpc_hardware_chips_pit825x_bind_deadline_marker(board->shared_pit,
        &board->pit_projected_due[0]);
    ibmpc_hardware_chips_pit825x_bind_deadline_marker(board->auxiliary_pit,
        &board->pit_projected_due[1]);
    ibmpc_hardware_chips_pit825x_set_output(board->shared_pit, 0,
        ibmpc_hardware_board_base_pic_timer_output, board->shared_pit_irq0_source);
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_board_base_wire_keyboard(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_config *config)
{
    if (config->keyboard_topology == IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI) {
        return config->keyboard_binding->wire(board, config);
    } else if (ibmpc_hardware_board_base_keyboard_is_8042(config->keyboard_topology)) {
        lib_status status = ibmpc_hardware_board_base_pic_irq_source_bind(
            &board->keyboard_irq1_source, board->shared_pic_master,
            board->shared_pic_slave, 1u);
        if (status == LIB_STATUS_OK)
            status = ibmpc_hardware_board_base_pic_irq_source_bind(&board->keyboard_irq12_source,
                board->shared_pic_master, board->shared_pic_slave, 12u);
        if (status != LIB_STATUS_OK) return status;
        const lib_bool at = config->keyboard_topology == IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_8042;
        ibmpc_hardware_board_at_kbc_bind_core_services(board->shared_kbc,
            ibmpc_hardware_board_base_kbc_irq_output, board,
            at ? ibmpc_hardware_board_base_kbc_signal_a20 : LIB_NULL, at ? board : LIB_NULL,
            at ? ibmpc_hardware_board_base_kbc_request_reset : LIB_NULL, at ? board->core : LIB_NULL,
            !config->kbc_aux_absent);
        if (config->kbc_reset_output_port_configured) {
            ibmpc_hardware_board_at_kbc_set_reset_output_port(board->shared_kbc,
                config->kbc_reset_output_port);
        }
        ibmpc_hardware_board_at_kbc_set_output_read_retention(board->shared_kbc,
            config->kbc_retain_output_read);
        if (config->kbc_reset_command_byte_configured) {
            ibmpc_hardware_board_at_kbc_set_reset_command_byte(board->shared_kbc,
                config->kbc_reset_command_byte);
        }
        /* Zero disables core-generated repeat for an uncalibrated time axis. */
        ibmpc_hardware_board_at_kbc_set_typematic_timing(board->shared_kbc,
            config->kbc_typematic_initial_ticks,
            config->kbc_typematic_repeat_ticks);
        ibmpc_hardware_board_at_kbc_set_command_response_timing(board->shared_kbc,
            config->kbc_command_response_ticks);
        ibmpc_hardware_board_at_kbc_set_command_response_status_polls(board->shared_kbc,
            config->kbc_command_response_status_polls);
        ibmpc_hardware_board_at_kbc_set_serial_delivery_timing(board->shared_kbc,
            config->kbc_serial_delivery_ticks);
        ibmpc_hardware_board_at_kbc_set_output_pulse_timing(board->shared_kbc,
            config->kbc_output_pulse_ticks);
    }
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_board_base_attach_machine(x86_core_base_machine_context *machine,
    const ibmpc_hardware_board_base_config *config, ibmpc_hardware_board_base_state **out_board)
{
    ibmpc_hardware_board_base_state *board;
    lib_status status;

    *out_board = LIB_NULL;
    board = (ibmpc_hardware_board_base_state *)lib_allocate_zero(1u,
        sizeof(*board));
    if (board == LIB_NULL) {
        status = LIB_STATUS_NO_MEMORY;
        goto fail;
    }
    board->core = machine;
    board->requires_smm_window =
        (config->required_capabilities & X86_CORE_BASE_MACHINE_CAP_SXLV_EXTERNAL_SMI) != 0u;
    const x86_core_base_machine_attachment attachment = {
        .memory_admission = ibmpc_hardware_board_base_memory_admission,
        .deadline = ibmpc_hardware_board_base_deadline_observe,
        .refresh_request = ibmpc_hardware_board_base_refresh_request,
        .refresh_complete = ibmpc_hardware_board_base_refresh_complete,
        .cpu_hold_asserted = ibmpc_hardware_board_base_cpu_hold_asserted,
        .dma_ticks = ibmpc_hardware_board_base_dma_ticks,
        .dma_request = ibmpc_hardware_board_base_dma_request,
        .dma_advance = ibmpc_hardware_board_base_dma_advance,
        .interrupt_pending = ibmpc_hardware_board_base_pic_pending,
        .interrupt_acknowledge = ibmpc_hardware_board_base_pic_acknowledge,
        .shutdown_reset = ibmpc_hardware_board_base_shutdown_resets,
        .before_internal_advance = ibmpc_hardware_board_base_before_internal_advance,
        .after_internal_advance = ibmpc_hardware_board_base_after_internal_advance,
        .reset_devices = ibmpc_hardware_board_base_reset_devices,
        .reset_clocks = ibmpc_hardware_board_base_reset_clocks,
        .refresh_nmi = ibmpc_hardware_board_base_refresh_nmi,
        .finalize_devices = ibmpc_hardware_board_base_finalize_devices,
        .firmware = ibmpc_hardware_board_base_register_reset_rom_alias,
        .system_management_active = ibmpc_hardware_board_base_system_management_active,
        .context = board,
        .smm_window = ibmpc_hardware_board_base_smm_window,
        .read_smm_memory = ibmpc_hardware_board_base_read_smm_memory,
        .write_smm_memory = ibmpc_hardware_board_base_write_smm_memory
    };

    status = x86_core_base_machine_bind_attachment(machine, &attachment);
    if (status != LIB_STATUS_OK) {
        ibmpc_hardware_board_base_finalize_devices(board);
        goto fail;
    }
    /* After attachment the executor owns partial board teardown. */
    status = ibmpc_hardware_board_base_initialize_clocks(board, &config->clock_plan);
    if (status == LIB_STATUS_OK) status = ibmpc_hardware_board_base_fdc_create(&board->fdc);
    if (status == LIB_STATUS_OK) status = ibmpc_hardware_board_base_hdc_create(&board->hdc);
    if (status != LIB_STATUS_OK) goto fail;
    board->dma_clock_explicit =
        config->clock_plan.dma.numerator != 0u &&
        config->clock_plan.dma.denominator != 0u;

    board->dma_wiring.controller_count = config->dma_controller_count == 0u ?
        IBMPC_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT : config->dma_controller_count;
    board->keyboard_topology = config->keyboard_topology;
    board->keyboard_binding = config->keyboard_binding;
    board->display_topology = config->display_topology;
    board->system_facade = config->system_facade;
    board->kbc_input_port_configured = config->kbc_input_port_configured;
    board->kbc_input_port = config->kbc_input_port;
    board->kbc_reset_system_flag_configured =
        config->kbc_reset_system_flag_configured;
    board->kbc_reset_system_flag = config->kbc_reset_system_flag;

    status = ibmpc_hardware_board_base_install_platform(board, config);
    if (status == LIB_STATUS_OK) status = ibmpc_hardware_board_base_create_keyboard(board, config);
    if (status == LIB_STATUS_OK) status = ibmpc_hardware_board_base_connect_controllers(board, config);
    if (status == LIB_STATUS_OK) status = ibmpc_hardware_board_base_wire_keyboard(board, config);
    if (status != LIB_STATUS_OK) goto fail;
    ibmpc_hardware_chips_pit825x_set_output(board->shared_pit, 1, LIB_NULL, LIB_NULL);
    *out_board = board;
    return LIB_STATUS_OK;

fail:
    x86_core_base_machine_destroy(machine);
    return status;
}

lib_bool ibmpc_hardware_board_base_shutdown_resets(void *owner)
{
    const ibmpc_hardware_board_base_state *board = owner;
    return board != LIB_NULL && board->profile_binding.shutdown_resets;
}

lib_status ibmpc_hardware_board_base_keyboard_receive_native_byte(ibmpc_hardware_board_base_state *board,
    lib_u8 native_byte)
{
    return ibmpc_hardware_board_base_keyboard_receive_native_bytes(board, &native_byte, 1u);
}

lib_status ibmpc_hardware_board_base_keyboard_get_native_scan_set(const ibmpc_hardware_board_base_state *board,
    lib_u8 *out_scan_set)
{
    x86_core_base_machine_lifecycle lifecycle;

    if (board == LIB_NULL || out_scan_set == LIB_NULL ||
        x86_core_base_machine_get_lifecycle(board->core, &lifecycle) != LIB_STATUS_OK ||
        lifecycle == X86_CORE_BASE_MACHINE_INITIALIZED) {
        return LIB_STATUS_INVALID_STATE;
    }
    if (board->keyboard_topology == IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_NONE) {
        return LIB_STATUS_UNSUPPORTED;
    }
    *out_scan_set = board->keyboard_topology ==
        IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI ? IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_SCAN_SET_1 :
        ibmpc_hardware_board_at_kbc_get_native_scan_set(board->shared_kbc);
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_board_base_keyboard_receive_native_bytes(ibmpc_hardware_board_base_state *board,
    const lib_u8 *native_bytes, lib_size count)
{
    x86_core_base_machine_lifecycle lifecycle;

    if (board == LIB_NULL || !x86_core_base_machine_mutable_operation_is_allowed(board->core) ||
        x86_core_base_machine_get_lifecycle(board->core, &lifecycle) != LIB_STATUS_OK ||
        lifecycle == X86_CORE_BASE_MACHINE_INITIALIZED ||
        lifecycle == X86_CORE_BASE_MACHINE_FAULTED) {
        return LIB_STATUS_INVALID_STATE;
    }
    if (board->keyboard_topology == IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_NONE) {
        return LIB_STATUS_UNSUPPORTED;
    }
    if (board->keyboard_topology ==
            IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI) {
        return board->keyboard_binding->receive(board->xt_keyboard,
            native_bytes, count);
    }
    return ibmpc_hardware_board_at_kbc_submit_native_bytes(board->shared_kbc, native_bytes, count);
}

lib_status ibmpc_hardware_board_base_mouse_receive_relative(ibmpc_hardware_board_base_state *board,
    lib_i16 delta_x, lib_i16 delta_y, lib_u8 buttons)
{
    x86_core_base_machine_lifecycle lifecycle;

    if (board == LIB_NULL || !x86_core_base_machine_mutable_operation_is_allowed(board->core) ||
        x86_core_base_machine_get_lifecycle(board->core, &lifecycle) != LIB_STATUS_OK ||
        (lifecycle != X86_CORE_BASE_MACHINE_RUNNING &&
        lifecycle != X86_CORE_BASE_MACHINE_PAUSED &&
        lifecycle != X86_CORE_BASE_MACHINE_STOPPED)) {
        return LIB_STATUS_INVALID_STATE;
    }
    if (!ibmpc_hardware_board_base_keyboard_is_8042(board->keyboard_topology))
        return LIB_STATUS_UNSUPPORTED;
    return ibmpc_hardware_board_at_kbc_submit_aux_report(board->shared_kbc, delta_x, delta_y, buttons);
}

static lib_u32 ibmpc_hardware_board_base_reset_rom_alias(x86_core_base_cpu_profile profile)
{
    switch (profile) {
    case X86_CORE_BASE_CPU_PROFILE_80286:
        return 0x00ff0000u;
    case X86_CORE_BASE_CPU_PROFILE_80386:
    case X86_CORE_BASE_CPU_PROFILE_80486SX:
        return 0xffff0000u;
    case X86_CORE_BASE_CPU_PROFILE_8086:
    case X86_CORE_BASE_CPU_PROFILE_8088:
    case X86_CORE_BASE_CPU_PROFILE_80186:
    case X86_CORE_BASE_CPU_PROFILE_DEFAULT:
        return 0u;
    default:
        return 0u;
    }
}

static lib_status ibmpc_hardware_board_base_register_reset_rom_alias(void *owner)
{
    ibmpc_hardware_board_base_state *board = owner;
    x86_core_base_machine_context *machine;
    lib_u32 reset_alias;

    if (board == LIB_NULL || board->system_facade !=
            IBMPC_HARDWARE_BOARD_BASE_SYSTEM_FACADE_PC_AT) return LIB_STATUS_OK;
    machine = board->core;
    reset_alias = board->reset_rom_alias;
    /* Keep the established source/target presence widths and explicit high
     * ROM precedence. PC address selection belongs only to this board. */
    if (reset_alias == 0u ||
        !x86_core_base_machine_immutable_rom_mapping_contains(machine, 0x000ffff0u, 15u) ||
        x86_core_base_machine_immutable_rom_mapping_contains(machine, reset_alias + 0xfff0u, 16u)) {
        return LIB_STATUS_OK;
    }
    return x86_core_base_machine_register_immutable_rom_mapping_reset_window(machine,
        0x000f0000u, reset_alias, 0x00010000u);
}

static lib_status ibmpc_hardware_board_base_memory_admission(void *owner,
    lib_size memory_bytes)
{
    const ibmpc_hardware_board_base_state *board = owner;
    ibmpc_hardware_board_at_planar_parity_observation parity = {0};

    if (board == LIB_NULL || memory_bytes < IBMPC_HARDWARE_BOARD_BASE_MINIMUM_MEMORY_BYTES ||
        memory_bytes > IBMPC_HARDWARE_BOARD_BASE_MAXIMUM_MEMORY_BYTES) {
        return LIB_STATUS_INVALID_STATE;
    }
    ibmpc_hardware_board_at_parity_observe(board->planar_parity, &parity);
    if (parity.configured) {
        return LIB_STATUS_INVALID_STATE;
    }
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_board_base_observe_a20(const ibmpc_hardware_board_base_state *board,
    lib_bool *out_enabled)
{
    lib_u32 clear_mask;
    lib_status status;

    if (board == LIB_NULL || out_enabled == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    status = x86_core_base_machine_observe_address_clear_mask(board->core, &clear_mask);
    if (status == LIB_STATUS_OK)
        *out_enabled = (clear_mask & IBMPC_HARDWARE_BOARD_BASE_A20_ADDRESS_BIT) == 0u;
    return status;
}

static lib_status ibmpc_hardware_board_base_read_system_control(void *owner, lib_u16 port_id, lib_u64 tick,
    lib_u32 *out_value)
{
    const ibmpc_hardware_board_base_state *board = owner;

    (void)tick;
    (void)port_id;
    if (out_value == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_value = board->system_control;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_board_base_write_system_control(void *owner, lib_u16 port_id,
    lib_u8 access_bytes, lib_u32 value)
{
    ibmpc_hardware_board_base_state *board = owner;
    const lib_u8 previous = board->system_control;
    lib_status status;

    (void)access_bytes;
    (void)port_id;
    board->system_control = (lib_u8)(value & IBMPC_HARDWARE_BOARD_BASE_SYSTEM_RESET_BIT);
    status = ibmpc_hardware_board_base_set_fast_a20(board, (value & IBMPC_HARDWARE_BOARD_BASE_A20_BIT) != 0u);
    if (status != LIB_STATUS_OK) return status;
    if ((board->system_control & IBMPC_HARDWARE_BOARD_BASE_SYSTEM_RESET_BIT) != 0u &&
        (previous & IBMPC_HARDWARE_BOARD_BASE_SYSTEM_RESET_BIT) == 0u)
        x86_core_base_machine_signal_processor_reset(board->core);
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_board_base_register_system_control_port(ibmpc_hardware_board_base_state *board)
{
    x86_core_base_machine_port_route route;

    if (board == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    route = (x86_core_base_machine_port_route) {0x0092u, ibmpc_hardware_board_base_read_system_control,
        ibmpc_hardware_board_base_write_system_control, board, LIB_FALSE, 0u};
    return x86_core_base_machine_install_port_routes(board->core, &route, 1u);
}

static lib_bool ibmpc_hardware_board_base_rtc_cmos_config_is_valid(
    const ibmpc_hardware_board_base_rtc_cmos_config *config)
{
    lib_size index;

    if (config == LIB_NULL || config->data_port !=
        (lib_u16)(config->index_port + 1u) || config->nmi_mask_bit == 0u ||
        config->ticks_per_second == 0u || config->default_count > IBMPC_HARDWARE_BOARD_BASE_RTC_DEFAULT_CAPACITY ||
        (config->extended_registers != LIB_FALSE &&
         config->extended_registers != LIB_TRUE) ||
        (config->extended_registers && config->nmi_mask_bit != 0x80u) ||
        (config->timing.provenance != IBMPC_HARDWARE_BOARD_BASE_RTC_TIMING_L2_RATIO &&
         config->timing.provenance != IBMPC_HARDWARE_BOARD_BASE_RTC_TIMING_L3_SOURCE) ||
        (config->timing.provenance == IBMPC_HARDWARE_BOARD_BASE_RTC_TIMING_L3_SOURCE &&
         (config->timing.uip_lead_ticks == 0u || config->timing.update_ticks == 0u ||
          (lib_u64)config->timing.uip_lead_ticks +
              config->timing.update_ticks >= config->ticks_per_second))) {
        return LIB_FALSE;
    }
    for (index = 0u; index < config->default_count; ++index) {
        lib_u8 register_index = config->defaults[index].index;

        if (register_index >= (config->extended_registers ? IBMPC_HARDWARE_CHIPS_RTC146818_REGISTER_COUNT :
                IBMPC_HARDWARE_CHIPS_RTC146818_DEFAULT_REGISTER_COUNT) ||
            register_index == IBMPC_HARDWARE_CHIPS_RTC146818_REG_A ||
            register_index == IBMPC_HARDWARE_CHIPS_RTC146818_REG_B ||
            register_index == IBMPC_HARDWARE_CHIPS_RTC146818_REG_C ||
            register_index == IBMPC_HARDWARE_CHIPS_RTC146818_REG_D) {
            return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

static lib_u8 *ibmpc_hardware_board_base_rtc_cmos_override(ibmpc_hardware_board_base_state *board)
{
    const ibmpc_hardware_board_base_profile_binding *profile = &board->profile_binding;

    return profile->rtc_cmos_override == LIB_NULL ? LIB_NULL :
        profile->rtc_cmos_override(profile->context, board->rtc_selected_register);
}

static lib_status ibmpc_hardware_board_base_rtc_cmos_port_read(void *owner,
    lib_u16 port, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)tick;
    ibmpc_hardware_board_base_state *board = (ibmpc_hardware_board_base_state *)owner;

    if (board == LIB_NULL || out_value == LIB_NULL ||
        port != board->rtc_cmos_config.data_port) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    const lib_u8 *override = ibmpc_hardware_board_base_rtc_cmos_override(board);
    *out_value = override != LIB_NULL ? *override :
        ibmpc_hardware_chips_rtc146818_read_register(board->shared_rtc, board->rtc_selected_register);
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_board_base_rtc_cmos_port_write(void *owner,
    lib_u16 port, lib_u8 access_bytes, lib_u32 value)
{
    ibmpc_hardware_board_base_state *board = (ibmpc_hardware_board_base_state *)owner;

    (void)access_bytes;
    if (board == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (port == board->rtc_cmos_config.index_port) {
        (void)x86_core_base_machine_set_nmi_mask(board->core,
            (value & board->rtc_cmos_config.nmi_mask_bit) != 0u ?
            LIB_TRUE : LIB_FALSE);
        board->rtc_selected_register = (lib_u8)(value &
            (board->rtc_cmos_config.extended_registers ? 0x7fu : 0x3fu));
        return LIB_STATUS_OK;
    }
    if (port == board->rtc_cmos_config.data_port) {
        lib_u8 *override = ibmpc_hardware_board_base_rtc_cmos_override(board);
        if (override != LIB_NULL) *override = (lib_u8)value;
        else ibmpc_hardware_chips_rtc146818_write_register(board->shared_rtc,
            board->rtc_selected_register, (lib_u8)value);
        return LIB_STATUS_OK;
    }
    return LIB_STATUS_INVALID_ARGUMENT;
}


static void ibmpc_hardware_board_base_refresh_pit_output(void *owner,
    lib_u8 asserted);

/* AT parity wiring programs the fixed counter-1 refresh divider on reset.
 * Firmware retains channel 0 and channel 2 programming. */
static void ibmpc_hardware_board_base_pc_at_refresh_timer_program(ibmpc_hardware_board_base_state *board)
{
    if (board == LIB_NULL) return;
    (void)ibmpc_hardware_chips_pit825x_write_register(board->shared_pit, 3u, 0x74u);
    (void)ibmpc_hardware_chips_pit825x_write_register(board->shared_pit, 1u, 18u);
    (void)ibmpc_hardware_chips_pit825x_write_register(board->shared_pit, 1u, 0u);
}

static lib_u8 ibmpc_hardware_board_base_speaker_source_value(
    const ibmpc_hardware_board_base_state *board)
{
    return board == LIB_NULL ? 0u : board->speaker_lines;
}

static void ibmpc_hardware_board_base_speaker_refresh(ibmpc_hardware_board_base_state *board)
{
    lib_u8 value;

    if (board == LIB_NULL) return;
    value = ibmpc_hardware_board_base_speaker_source_value(board);
    board->speaker_output = (value & 0x02u) != 0u &&
        ibmpc_hardware_chips_pit825x_get_output(board->shared_pit, 2u);
}

void ibmpc_hardware_board_base_speaker_timer_output(void *owner,
    lib_u8 asserted)
{
    ibmpc_hardware_board_base_state *board = (ibmpc_hardware_board_base_state *)owner;

    (void)asserted;
    ibmpc_hardware_board_base_speaker_refresh(board);
}

void ibmpc_hardware_board_base_speaker_set_gate(ibmpc_hardware_board_base_state *board,
    lib_u8 value)
{
    if (board == LIB_NULL) return;
    board->speaker_lines = value & 0x03u;
    ibmpc_hardware_chips_pit825x_set_gate(board->shared_pit, 2u,
        (value & 0x01u) != 0u ? LIB_TRUE : LIB_FALSE);
    ibmpc_hardware_board_base_speaker_refresh(board);
}

static void ibmpc_hardware_board_base_at_speaker_output(void *owner, lib_u8 value)
{
    ibmpc_hardware_board_base_speaker_set_gate(owner, value);
}

lib_status ibmpc_hardware_board_base_construct_profile(ibmpc_hardware_board_base_state *board,
    ibmpc_hardware_board_base_profile_factory factory, void *context)
{
    ibmpc_hardware_board_base_profile_binding binding = {0};
    lib_status status;

    if (board == LIB_NULL || !x86_core_base_machine_configuration_is_open(board->core) ||
        board->profile_binding.context != LIB_NULL) return LIB_STATUS_INVALID_STATE;
    if (factory == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    const ibmpc_hardware_board_base_profile_services services = {
        board->core, board->shared_pit,
        board->auxiliary_pit,
        ibmpc_hardware_board_base_at_speaker_output, board,
        board->shared_pic_master, board->shared_pic_slave, board->shared_dma,
        ibmpc_hardware_board_base_set_fast_a20, board
    };
    status = factory(&services, context, &binding);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_hardware_board_base_bind_profile(board, &binding);
    if (status != LIB_STATUS_OK) {
        if (binding.finalize != LIB_NULL) binding.finalize(binding.context);
        return status;
    }
    ibmpc_hardware_chips_pit825x_set_output(board->shared_pit, 2u,
        ibmpc_hardware_board_base_speaker_timer_output, board);
    binding.reset(binding.context, IBMPC_HARDWARE_BOARD_BASE_RESET_AFTER_PIT);
    return LIB_STATUS_OK;
}

void ibmpc_hardware_board_base_reset_devices(void *owner)
{
    ibmpc_hardware_board_base_state *board = owner;

    board->system_control = 0u;
    board->keyboard_a20_enabled = LIB_FALSE;
    if (board->profile_binding.reset != LIB_NULL)
        board->profile_binding.reset(board->profile_binding.context,
            IBMPC_HARDWARE_BOARD_BASE_RESET_BEFORE_DEVICES);
    if (board->keyboard_topology == IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI) {
        board->keyboard_binding->reset(board);
    } else if (ibmpc_hardware_board_base_keyboard_is_8042(board->keyboard_topology)) {
        ibmpc_hardware_board_at_kbc_reset(board->shared_kbc);
        if (board->kbc_input_port_configured) {
            ibmpc_hardware_board_at_kbc_set_input_port(board->shared_kbc,
                board->kbc_input_port);
        }
        if (board->kbc_reset_system_flag_configured) {
            ibmpc_hardware_board_at_kbc_set_reset_system_flag(board->shared_kbc,
                board->kbc_reset_system_flag != 0u);
        }
    }
    ibmpc_hardware_board_base_dma_reset(board->shared_dma);
    board->refresh_hold_pending = LIB_FALSE;
    board->refresh_row = 0u;
    if (board->rtc_cmos_configured) ibmpc_hardware_chips_rtc146818_reset(board->shared_rtc);
    ibmpc_hardware_board_at_parity_reset(board->planar_parity);
    board->speaker_output = LIB_FALSE;
    board->speaker_lines = 0u;
    if (board->profile_binding.reset != LIB_NULL)
        board->profile_binding.reset(board->profile_binding.context,
            IBMPC_HARDWARE_BOARD_BASE_RESET_PORT_LATCHES);
    ibmpc_hardware_board_base_fdc_reset(board->fdc);
    ibmpc_hardware_board_base_hdc_reset(board->hdc);
    ibmpc_hardware_board_base_pic_reset(board->shared_pic_master,
        board->shared_pic_slave);
    ibmpc_hardware_chips_pit825x_reset(board->shared_pit);
    if (board->auxiliary_pit != LIB_NULL) {
        ibmpc_hardware_chips_pit825x_reset(board->auxiliary_pit);
    }
    ibmpc_hardware_board_base_after_pit_reset(board);
    if (board->profile_binding.reset != LIB_NULL)
        board->profile_binding.reset(board->profile_binding.context,
            IBMPC_HARDWARE_BOARD_BASE_RESET_FINAL_REFRESH);
    ibmpc_hardware_board_base_vadp_reset(board->shared_vadp);
}

void ibmpc_hardware_board_base_finalize_devices(void *owner)
{
    ibmpc_hardware_board_base_state *board = owner;
    if (board == LIB_NULL) return;
    ibmpc_hardware_board_at_parity_destroy(board->planar_parity);
    if (board->profile_binding.finalize != LIB_NULL)
        board->profile_binding.finalize(board->profile_binding.context);
    /* Input finalizers may still drive PIT speaker gates and PIC IRQ lines. */
    if (board->keyboard_topology == IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI) {
        board->keyboard_binding->destroy(board);
    } else if (ibmpc_hardware_board_base_keyboard_is_8042(board->keyboard_topology)) {
        ibmpc_hardware_board_at_kbc_destroy(board->shared_kbc);
    }
    ibmpc_hardware_chips_pit825x_destroy(board->shared_pit);
    ibmpc_hardware_chips_pit825x_destroy(board->auxiliary_pit);
    ibmpc_hardware_board_base_hdc_destroy(board->hdc);
    ibmpc_hardware_board_base_fdc_destroy(board->fdc);
    ibmpc_hardware_board_base_dma_finalize(board->shared_dma);
    ibmpc_hardware_chips_rtc146818_destroy(board->shared_rtc);
    ibmpc_hardware_board_base_vadp_destroy(board->shared_vadp);
    ibmpc_hardware_board_base_pic_finalize(board->shared_pic_master,
        board->shared_pic_slave);
    lib_release(board);
}

static lib_bool ibmpc_hardware_board_base_refresh_connected(const ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_dma_wiring *wiring)
{
    return !wiring->refresh_disconnected && !board->profile_binding.owns_refresh_output;
}

void ibmpc_hardware_board_base_after_pit_reset(ibmpc_hardware_board_base_state *board)
{
    if (board == LIB_NULL) return;
    if (board->dma_configured && ibmpc_hardware_board_base_refresh_connected(board, &board->dma_wiring)) {
        ibmpc_hardware_chips_pit825x_set_output(board->shared_pit, 1u,
            ibmpc_hardware_board_base_refresh_pit_output, board);
    }
    if (board->planar_parity != LIB_NULL) {
        ibmpc_hardware_board_base_pc_at_refresh_timer_program(board);
    }
    if (board->planar_parity != LIB_NULL) {
        ibmpc_hardware_board_base_speaker_set_gate(board,
            board->speaker_lines);
    }
    if (board->profile_binding.reset != LIB_NULL)
        board->profile_binding.reset(board->profile_binding.context,
            IBMPC_HARDWARE_BOARD_BASE_RESET_AFTER_PIT);
}

void ibmpc_hardware_board_base_refresh_nmi(void *owner)
{
    ibmpc_hardware_board_base_state *board = owner;
    if (board == LIB_NULL) return;
    if (board->keyboard_topology ==
            IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI) {
        board->keyboard_binding->refresh_nmi(board->xt_ppi_keyboard);
    }
    ibmpc_hardware_board_at_parity_refresh_nmi(board->planar_parity);
    if (board->profile_binding.refresh_nmi != LIB_NULL)
        board->profile_binding.refresh_nmi(board->profile_binding.context);
}

static lib_bool ibmpc_hardware_board_base_dma_request_matches(
    const ibmpc_hardware_board_base_dma_request_binding *binding,
    const ibmpc_hardware_board_base_dma_request_binding *expected)
{
    return binding != LIB_NULL && binding->core_token == expected->core_token &&
        binding->channel == expected->channel;
}

static void ibmpc_hardware_board_base_fdc_dma_request_assert(void *owner,
    const ibmpc_hardware_board_base_dma_request_binding *binding)
{
    ibmpc_hardware_board_base_state *board = owner;

    if (board != LIB_NULL && ibmpc_hardware_board_base_dma_request_matches(binding, &board->fdc_dma_request))
        ibmpc_hardware_board_base_dma_request_assert(board->shared_dma, binding);
}

static void ibmpc_hardware_board_base_fdc_dma_request_deassert(void *owner,
    const ibmpc_hardware_board_base_dma_request_binding *binding)
{
    ibmpc_hardware_board_base_state *board = owner;

    if (board != LIB_NULL && ibmpc_hardware_board_base_dma_request_matches(binding, &board->fdc_dma_request))
        ibmpc_hardware_board_base_dma_request_deassert(board->shared_dma, binding);
}

static void ibmpc_hardware_board_base_hdc_dma_request_assert(void *owner,
    const ibmpc_hardware_board_base_dma_request_binding *binding)
{
    ibmpc_hardware_board_base_state *board = owner;

    if (board != LIB_NULL && ibmpc_hardware_board_base_dma_request_matches(binding, &board->hdc_dma_request))
        ibmpc_hardware_board_base_dma_request_assert(board->shared_dma, binding);
}

static void ibmpc_hardware_board_base_hdc_dma_request_deassert(void *owner,
    const ibmpc_hardware_board_base_dma_request_binding *binding)
{
    ibmpc_hardware_board_base_state *board = owner;

    if (board != LIB_NULL && ibmpc_hardware_board_base_dma_request_matches(binding, &board->hdc_dma_request))
        ibmpc_hardware_board_base_dma_request_deassert(board->shared_dma, binding);
}

static void ibmpc_hardware_board_base_refresh_pit_output(void *owner, lib_u8 asserted)
{
    ibmpc_hardware_board_base_state *board = owner;

    if (board == LIB_NULL) return;
    if (board->planar_parity != LIB_NULL) {
        /* AT OUT1 clocks a set-only request latch. REFRESH completion clears
         * it; a falling OUT1 edge cannot withdraw the accepted request. */
        if (asserted) {
            if (board->profile_binding.refresh_request == LIB_NULL)
                board->refresh_hold_pending = LIB_TRUE;
            x86_core_base_machine_cpu_bus_refresh_pulse(board->core);
        }
        return;
    }
    if (asserted) {
        ibmpc_hardware_board_base_dma_request_deassert(board->shared_dma, &board->refresh_dma_request);
    } else {
        ibmpc_hardware_board_base_dma_request_assert(board->shared_dma, &board->refresh_dma_request);
    }
}

static const ibmpc_hardware_board_base_dma_channel_provider ibmpc_hardware_board_base_dma_refresh_provider = {
    LIB_NULL, LIB_NULL, LIB_NULL
};

static lib_bool ibmpc_hardware_board_base_dma_wiring_is_valid(
    const ibmpc_hardware_board_base_dma_wiring *wiring)
{
    if (wiring == LIB_NULL) return LIB_FALSE;
    if (wiring->fdc_channel == IBMPC_HARDWARE_BOARD_BASE_DMA_FDC_CHANNEL_UNBOUND) return LIB_TRUE;
    if (wiring->fdc_channel == 0u || wiring->fdc_channel >= 4u) return LIB_FALSE;
    return (wiring->controller_count == 1u && wiring->cascade_channel == 0u) ||
        (wiring->controller_count == IBMPC_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT &&
            wiring->cascade_channel == IBMPC_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL);
}

lib_status ibmpc_hardware_board_base_configure_dma(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_dma_wiring *wiring,
    ibmpc_hardware_board_base_dma_request_binding *out_fdc_request)
{
    lib_status status;

    if (board == LIB_NULL || !x86_core_base_machine_configuration_is_open(board->core) ||
        board->dma_configured) {
        return LIB_STATUS_INVALID_STATE;
    }
    if (!ibmpc_hardware_board_base_dma_wiring_is_valid(wiring) || out_fdc_request == LIB_NULL ||
        wiring->controller_count != board->dma_wiring.controller_count) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    board->fdc_dma_request = (ibmpc_hardware_board_base_dma_request_binding) {0};
    if (wiring->fdc_channel != IBMPC_HARDWARE_BOARD_BASE_DMA_FDC_CHANNEL_UNBOUND) {
        status = ibmpc_hardware_board_base_dma_bind_channel(board->shared_dma,
            wiring->fdc_channel, ibmpc_hardware_board_base_fdc_dma_provider(), board->fdc,
            &board->fdc_dma_request);
        if (status != LIB_STATUS_OK) return status;
    }
    if (ibmpc_hardware_board_base_refresh_connected(board, wiring)) {
        if (board->planar_parity == LIB_NULL) {
            status = ibmpc_hardware_board_base_dma_bind_channel(board->shared_dma, 0u,
                &ibmpc_hardware_board_base_dma_refresh_provider, board, &board->refresh_dma_request);
            if (status != LIB_STATUS_OK) return status;
        }
        ibmpc_hardware_chips_pit825x_set_output(board->shared_pit, 1u,
            ibmpc_hardware_board_base_refresh_pit_output, board);
    }
    board->dma_wiring = *wiring;
    board->dma_configured = LIB_TRUE;
    *out_fdc_request = board->fdc_dma_request;
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_board_base_get_fdc_dma_request_binding(const ibmpc_hardware_board_base_state *board,
    ibmpc_hardware_board_base_dma_request_binding *out_binding)
{
    if (board == LIB_NULL || out_binding == LIB_NULL || !board->dma_configured ||
        board->fdc_dma_request.core_token == 0u) {
        return LIB_STATUS_INVALID_STATE;
    }
    *out_binding = board->fdc_dma_request;
    return LIB_STATUS_OK;
}

static void ibmpc_hardware_board_base_rtc_irq_output(void *context, lib_bool asserted)
{
    ibmpc_hardware_board_base_pic_irq_source *source = context;
    if (asserted) ibmpc_hardware_board_base_pic_irq_source_assert(source);
    else ibmpc_hardware_board_base_pic_irq_source_deassert(source);
}

lib_status ibmpc_hardware_board_base_configure_rtc_cmos(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_rtc_cmos_config *config)
{
    ibmpc_hardware_chips_rtc146818_config rtc_config;
    x86_core_base_machine_port_route routes[2];
    lib_status status;
    lib_size index;

    if (board == LIB_NULL || !x86_core_base_machine_configuration_is_open(board->core) ||
        board->rtc_cmos_configured) {
        return LIB_STATUS_INVALID_STATE;
    }
    if (!ibmpc_hardware_board_base_rtc_cmos_config_is_valid(config)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    rtc_config.ticks_per_second = config->ticks_per_second;
    rtc_config.uip_lead_ticks = config->timing.uip_lead_ticks;
    rtc_config.update_ticks = config->timing.update_ticks;
    rtc_config.extended_registers = config->extended_registers;
    status = ibmpc_hardware_board_base_pic_irq_source_bind(&board->rtc_irq_source,
        board->shared_pic_master, board->shared_pic_slave, config->irq);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_hardware_chips_rtc146818_create(&rtc_config, ibmpc_hardware_board_base_rtc_irq_output,
        board->rtc_irq_source, &board->shared_rtc);
    if (status != LIB_STATUS_OK) return status;
    routes[0] = (x86_core_base_machine_port_route) {
        .address = config->index_port,
        .write = ibmpc_hardware_board_base_rtc_cmos_port_write, .owner = board
    };
    routes[1] = (x86_core_base_machine_port_route) {
        .address = config->data_port,
        .read = ibmpc_hardware_board_base_rtc_cmos_port_read,
        .write = ibmpc_hardware_board_base_rtc_cmos_port_write, .owner = board
    };
    status = x86_core_base_machine_install_port_routes(board->core, routes, 2u);
    if (status != LIB_STATUS_OK) {
        ibmpc_hardware_chips_rtc146818_destroy(board->shared_rtc);
        board->shared_rtc = LIB_NULL;
        return status;
    }
    for (index = 0u; index < config->default_count; ++index) {
        if (config->defaults[index].index <= IBMPC_HARDWARE_CHIPS_RTC146818_REG_D) continue;
        ibmpc_hardware_chips_rtc146818_write_register(board->shared_rtc,
            config->defaults[index].index, config->defaults[index].value);
    }
    if (config->derive_configuration_checksum) {
        lib_u16 checksum = 0u;

        /* The selected board owns a frozen CMOS image.  MC146818-compatible
         * firmware validates the complete configuration range, so derive its
         * checksum here after every configured byte has its sole owner value. */
        for (index = 0x10u; index < 0x2eu; ++index) {
            checksum = (lib_u16)(checksum +
                ibmpc_hardware_chips_rtc146818_read_register(board->shared_rtc, (lib_u8)index));
        }
        ibmpc_hardware_chips_rtc146818_write_register(board->shared_rtc, 0x2eu,
            ((lib_u8)(checksum >> 8u)));
        ibmpc_hardware_chips_rtc146818_write_register(board->shared_rtc, 0x2fu,
            ((lib_u8)(checksum)));
    }
    board->rtc_cmos_config = *config;
    board->rtc_cmos_configured = LIB_TRUE;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_board_base_validate_cmos_access(const ibmpc_hardware_board_base_state *board,
    const lib_u8 *bytes, lib_size byte_count)
{
    lib_size count;

    if (board == LIB_NULL || bytes == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (!board->rtc_cmos_configured || board->shared_rtc == LIB_NULL)
        return LIB_STATUS_INVALID_STATE;
    count = (board->rtc_cmos_config.extended_registers ? IBMPC_HARDWARE_CHIPS_RTC146818_REGISTER_COUNT :
        IBMPC_HARDWARE_CHIPS_RTC146818_DEFAULT_REGISTER_COUNT) - (IBMPC_HARDWARE_CHIPS_RTC146818_REG_D + 1u);
    return byte_count == count ? LIB_STATUS_OK : LIB_STATUS_INVALID_ARGUMENT;
}

lib_status ibmpc_hardware_board_base_capture_cmos(ibmpc_hardware_board_base_state *board,
    lib_u8 *bytes, lib_size byte_count)
{
    lib_status status = ibmpc_hardware_board_base_validate_cmos_access(board, bytes, byte_count);

    if (status != LIB_STATUS_OK) return status;
    for (lib_size index = 0u; index < byte_count; ++index)
        bytes[index] = ibmpc_hardware_chips_rtc146818_read_register(board->shared_rtc,
            (lib_u8)(IBMPC_HARDWARE_CHIPS_RTC146818_REG_D + 1u + index));
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_board_base_restore_cmos(ibmpc_hardware_board_base_state *board,
    const lib_u8 *bytes, lib_size byte_count)
{
    lib_status status = ibmpc_hardware_board_base_validate_cmos_access(board, bytes, byte_count);

    if (status != LIB_STATUS_OK) return status;
    for (lib_size index = 0u; index < byte_count; ++index)
        ibmpc_hardware_chips_rtc146818_write_register(board->shared_rtc,
            (lib_u8)(IBMPC_HARDWARE_CHIPS_RTC146818_REG_D + 1u + index), bytes[index]);
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_board_base_capture_rtc(ibmpc_hardware_board_base_state *board,
    lib_u8 *bytes, lib_size byte_count)
{
    if (board == LIB_NULL || bytes == LIB_NULL || byte_count != IBMPC_HARDWARE_CHIPS_RTC146818_REG_D + 1u)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (!board->rtc_cmos_configured || board->shared_rtc == LIB_NULL)
        return LIB_STATUS_INVALID_STATE;
    for (lib_size index = 0u; index <= IBMPC_HARDWARE_CHIPS_RTC146818_REG_B; ++index)
        bytes[index] = ibmpc_hardware_chips_rtc146818_read_register(board->shared_rtc, (lib_u8)index);
    bytes[IBMPC_HARDWARE_CHIPS_RTC146818_REG_C] = 0u;
    bytes[IBMPC_HARDWARE_CHIPS_RTC146818_REG_D] = ibmpc_hardware_chips_rtc146818_read_register(board->shared_rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_D);
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_board_base_restore_rtc(ibmpc_hardware_board_base_state *board,
    const lib_u8 *bytes, lib_size byte_count)
{
    if (board == LIB_NULL || bytes == LIB_NULL || byte_count != IBMPC_HARDWARE_CHIPS_RTC146818_REG_D + 1u)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (!board->rtc_cmos_configured || board->shared_rtc == LIB_NULL)
        return LIB_STATUS_INVALID_STATE;
    /* Set the guest's encoding before writing the encoded calendar. */
    ibmpc_hardware_chips_rtc146818_write_register(board->shared_rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B, bytes[IBMPC_HARDWARE_CHIPS_RTC146818_REG_B]);
    for (lib_size index = 0u; index <= IBMPC_HARDWARE_CHIPS_RTC146818_REG_A; ++index)
        ibmpc_hardware_chips_rtc146818_write_register(board->shared_rtc, (lib_u8)index, bytes[index]);
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_board_base_configure_planar_parity(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_at_planar_parity_config *config)
{
    lib_status status;

    if (board == LIB_NULL || !x86_core_base_machine_configuration_is_open(board->core) || board->planar_parity != LIB_NULL)
        return LIB_STATUS_INVALID_STATE;
    status = ibmpc_hardware_board_at_parity_create(board->core, board->shared_pit, config,
        ibmpc_hardware_board_base_at_speaker_output, board, &board->planar_parity);
    if (status != LIB_STATUS_OK) return status;
    ibmpc_hardware_chips_pit825x_set_output(board->shared_pit, 2u,
        ibmpc_hardware_board_base_speaker_timer_output, board);
    ibmpc_hardware_board_base_pc_at_refresh_timer_program(board);
    ibmpc_hardware_board_base_speaker_set_gate(board, board->speaker_lines);
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_board_base_report_planar_parity_fault(ibmpc_hardware_board_base_state *board)
{
    return board == LIB_NULL ? LIB_STATUS_INVALID_STATE :
        ibmpc_hardware_board_at_parity_report_fault(board->planar_parity);
}

static lib_status ibmpc_hardware_board_base_absent_memory_read(void *owner,
    lib_u32 physical, lib_uptr destination,
    lib_uptr bytes, lib_bool observe_only)
{
    const ibmpc_hardware_board_base_absent_memory *absent =
        (const ibmpc_hardware_board_base_absent_memory *)owner;

    (void)physical;
    (void)observe_only;
    if (absent == LIB_NULL || !absent->configured || destination == 0u ||
        bytes == 0u) return LIB_STATUS_INTERNAL_ERROR;
    lib_memory_set((void *)destination, absent->config.read_value, bytes);
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_board_base_absent_memory_write(void *owner,
    lib_u32 physical, lib_uptr source,
    lib_uptr bytes)
{
    const ibmpc_hardware_board_base_absent_memory *absent =
        (const ibmpc_hardware_board_base_absent_memory *)owner;

    (void)physical;
    if (absent == LIB_NULL || !absent->configured || source == 0u ||
        bytes == 0u) return LIB_STATUS_INTERNAL_ERROR;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_board_base_absent_memory_query(void *owner,
    lib_u32 physical, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    const ibmpc_hardware_board_base_absent_memory *absent =
        (const ibmpc_hardware_board_base_absent_memory *)owner;

    (void)physical;
    if (absent == LIB_NULL || !absent->configured || bytes == 0u ||
        (access != X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ &&
        access != X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE)) return LIB_STATUS_INTERNAL_ERROR;
    return LIB_STATUS_OK;
}

lib_bool ibmpc_hardware_board_base_refresh_request(void *owner, lib_u8 *out_address)
{
    const ibmpc_hardware_board_base_state *board = owner;
    if (board == LIB_NULL || out_address == LIB_NULL) return LIB_FALSE;
    if (board->profile_binding.refresh_request != LIB_NULL)
        return board->profile_binding.refresh_request(board->profile_binding.context, out_address);
    if (!board->refresh_hold_pending) return LIB_FALSE;
    *out_address = board->refresh_row;
    return LIB_TRUE;
}

lib_bool ibmpc_hardware_board_base_cpu_hold_asserted(void *owner)
{
    ibmpc_hardware_board_base_state *board = owner;

    return board != LIB_NULL && board->profile_binding.cpu_hold_asserted != LIB_NULL &&
        board->profile_binding.cpu_hold_asserted(board->profile_binding.context);
}

void ibmpc_hardware_board_base_refresh_complete(void *owner)
{
    ibmpc_hardware_board_base_state *board = owner;
    if (board == LIB_NULL) return;
    if (board->profile_binding.refresh_complete != LIB_NULL)
        board->profile_binding.refresh_complete(board->profile_binding.context);
    else if (board->refresh_hold_pending) {
        board->refresh_hold_pending = LIB_FALSE;
        board->refresh_row = (lib_u8)(board->refresh_row + 1u);
    }
}









lib_status ibmpc_hardware_board_base_get_speaker_observation(const ibmpc_hardware_board_base_state *board,
    ibmpc_hardware_board_base_speaker_observation *out_observation)
{
    lib_u8 value;

    if (board == LIB_NULL || out_observation == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    value = ibmpc_hardware_board_base_speaker_source_value(board);
    out_observation->configured = board->keyboard_topology == IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI ||
        board->profile_binding.context != LIB_NULL || board->planar_parity != LIB_NULL;
    out_observation->timer_gate = (value & 0x01u) != 0u;
    out_observation->data_enabled = (value & 0x02u) != 0u;
    out_observation->timer_output = ibmpc_hardware_chips_pit825x_get_output(
        board->shared_pit, 2u);
    out_observation->output = board->speaker_output;
    return LIB_STATUS_OK;
}
lib_status ibmpc_hardware_board_base_configure_absent_memory(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_absent_memory_config *config)
{
    ibmpc_hardware_board_base_absent_memory *absent;
    x86_core_base_machine_memory_device_route route;
    lib_status status;
    lib_uptr index;

    if (board == LIB_NULL || !x86_core_base_machine_configuration_is_open(board->core)) return LIB_STATUS_INVALID_STATE;
    if (config == LIB_NULL || config->bytes == 0u ||
        (lib_u64)config->physical_start + config->bytes >
            (lib_u64)LIB_UINT32_MAX + 1u) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    absent = LIB_NULL;
    for (index = 0u; index < IBMPC_HARDWARE_BOARD_BASE_ABSENT_MEMORY_WINDOW_COUNT; ++index) {
        if (!board->absent_memory[index].configured) {
            absent = &board->absent_memory[index];
            break;
        }
    }
    if (absent == LIB_NULL) return LIB_STATUS_INVALID_STATE;
    absent->config = *config;
    absent->configured = LIB_TRUE;
    /* An unpopulated board window is a fallback, not an installed device:
     * a dynamically decoded video aperture may own part of the same physical
     * range while the remaining addresses still read as open bus. */
    route = (x86_core_base_machine_memory_device_route) {
        .physical_start = config->physical_start,
        .bytes = config->bytes,
        .callbacks = {ibmpc_hardware_board_base_absent_memory_read, ibmpc_hardware_board_base_absent_memory_write,
            ibmpc_hardware_board_base_absent_memory_query},
        .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_FALLBACK,
        .failure = LIB_NULL
    };
    status = x86_core_base_machine_install_memory_device_routes(board->core, &route, 1u,
        LIB_NULL, LIB_NULL, absent);
    if (status != LIB_STATUS_OK) {
        lib_memory_set(absent, 0, sizeof(*absent));
        return status;
    }
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_board_base_get_planar_parity_observation(const ibmpc_hardware_board_base_state *board,
    ibmpc_hardware_board_at_planar_parity_observation *out_observation)
{
    if (board == LIB_NULL || out_observation == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    ibmpc_hardware_board_at_parity_observe(board->planar_parity, out_observation);
    return LIB_STATUS_OK;
}

static lib_bool ibmpc_hardware_board_base_fdc_topology_is_valid(
    const ibmpc_hardware_board_base_fdc_topology *topology)
{
    lib_size first;
    lib_size second;

    if (topology == LIB_NULL || topology->media_registry == LIB_NULL ||
        topology->config.dma_channel != topology->dma_request.channel ||
        (topology->config.ready_mask & (lib_u8)~((1u <<
            IBMPC_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT) - 1u)) != 0u) {
        return LIB_FALSE;
    }
    for (first = 0u; first < IBMPC_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT; ++first) {
        if (topology->drives.media_id[first] == IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID) {
            continue;
        }
        for (second = first + 1u; second < IBMPC_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT; ++second) {
            if (topology->drives.media_id[first] == topology->drives.media_id[second]) {
                return LIB_FALSE;
            }
        }
    }
    return LIB_TRUE;
}

static lib_size ibmpc_hardware_board_base_hdc_port_addresses(
    const ibmpc_hardware_board_base_hdc_config *config, lib_u16 ports[9])
{
    if (config->protocol == IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_XEBEC_XT) {
        ports[0] = config->bus.xebec.data_port;
        ports[1] = config->bus.xebec.hardware_status_reset_port;
        ports[2] = config->bus.xebec.jumpers_select_port;
        ports[3] = config->bus.xebec.dma_irq_mask_port;
        return 4u;
    }
    ports[0] = config->bus.task_file.data_port;
    ports[1] = config->bus.task_file.error_features_port;
    ports[2] = config->bus.task_file.sector_count_port;
    ports[3] = config->bus.task_file.sector_number_port;
    ports[4] = config->bus.task_file.cylinder_low_port;
    ports[5] = config->bus.task_file.cylinder_high_port;
    ports[6] = config->bus.task_file.drive_head_port;
    ports[7] = config->bus.task_file.status_command_port;
    ports[8] = config->bus.task_file.alternate_status_device_control_port;
    return 9u;
}

static lib_bool ibmpc_hardware_board_base_hdc_topology_is_valid(
    const ibmpc_hardware_board_base_hdc_topology *topology)
{
    const ibmpc_hardware_board_base_hdc_config *config;
    lib_u16 ports[9];
    lib_size port_count;
    lib_size first;
    lib_size second;

    if (topology == LIB_NULL || topology->media_registry == LIB_NULL ||
        topology->media_id == IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID ||
        topology->slave_media_id == topology->media_id) return LIB_FALSE;
    config = &topology->config;
    port_count = ibmpc_hardware_board_base_hdc_port_addresses(config, ports);
    if (config->protocol == IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_XEBEC_XT) {
        if (!config->model || !config->model->dma ||
            config->irq != 5u || config->bus.xebec.dma_channel != 3u ||
            config->bus.xebec.drive_type != IBMPC_HARDWARE_BOARD_BASE_XEBEC_DRIVE_TYPE_2 ||
            config->bus.xebec.expected_media_geometry.logical_sector_count !=
                IBMPC_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_LOGICAL_SECTOR_COUNT ||
            config->bus.xebec.expected_media_geometry.bytes_per_sector !=
                IBMPC_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_BYTES_PER_SECTOR ||
            config->bus.xebec.expected_media_geometry.cylinders !=
                IBMPC_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_CYLINDERS ||
            config->bus.xebec.expected_media_geometry.heads !=
                IBMPC_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_HEADS ||
            config->bus.xebec.expected_media_geometry.sectors_per_track !=
                IBMPC_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_SECTORS_PER_TRACK) return LIB_FALSE;
    } else {
        if (config->bus.task_file.lba28_supported != LIB_FALSE &&
            config->bus.task_file.lba28_supported != LIB_TRUE) return LIB_FALSE;
        if (config->protocol != IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO &&
            config->protocol != IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_IBM_WD1003_ST506) return LIB_FALSE;
        if (config->protocol == IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_IBM_WD1003_ST506 &&
            (!config->model || config->bus.task_file.lba28_supported ||
                config->bus.task_file.clock_ticks_per_second == 0u ||
                config->bus.task_file.clock_ticks_per_second % 1000000u != 0u)) return LIB_FALSE;
    }
    for (first = 0u; first < port_count; ++first) {
        if (ports[first] == 0u) return LIB_FALSE;
        for (second = first + 1u; second < port_count; ++second) {
            if (ports[first] == ports[second]) return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

lib_status ibmpc_hardware_board_base_configure_fdc(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_fdc_topology *topology)
{
    lib_status status;

    if (board == LIB_NULL || !x86_core_base_machine_configuration_is_open(board->core) ||
        !board->dma_configured || board->fdc_configured) {
        return LIB_STATUS_INVALID_STATE;
    }
    if (!ibmpc_hardware_board_base_fdc_topology_is_valid(topology) ||
        topology->dma_request.core_token != board->fdc_dma_request.core_token ||
        topology->dma_request.channel != board->fdc_dma_request.channel) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    board->fdc_topology = *topology;
    status = ibmpc_hardware_board_base_fdc_configure(board->fdc, board->fdc_topology.media_registry,
        &board->fdc_topology.drives, &board->fdc_topology.dma_request,
        ibmpc_hardware_board_base_fdc_dma_request_assert,
        ibmpc_hardware_board_base_fdc_dma_request_deassert, board,
        board->shared_pic_master, board->shared_pic_slave,
        board->core, &board->fdc_topology.config,
        &board->fdc_topology.observation_provider);
    if (status != LIB_STATUS_OK) {
        lib_memory_set(&board->fdc_topology, 0u,
            sizeof(board->fdc_topology));
        return status;
    }
    board->fdc_configured = LIB_TRUE;
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_board_base_configure_hdc(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_hdc_topology *topology)
{
    const x86_core_base_machine_port_provider *provider;
    x86_core_base_machine_port_route routes[10];
    lib_u16 ports[9];
    lib_size port_count;
    lib_size index;
    lib_status status;
    lib_bool xebec;

    if (board == LIB_NULL || !x86_core_base_machine_configuration_is_open(board->core) ||
        board->hdc_configured) {
        return LIB_STATUS_INVALID_STATE;
    }
    if (!ibmpc_hardware_board_base_hdc_topology_is_valid(topology)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    xebec = topology->config.protocol == IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_XEBEC_XT;
    if (xebec && !board->dma_configured) return LIB_STATUS_INVALID_STATE;
    provider = ibmpc_hardware_board_base_hdc_port_provider();
    if (provider == LIB_NULL) return LIB_STATUS_INTERNAL_ERROR;
    port_count = ibmpc_hardware_board_base_hdc_port_addresses(&topology->config, ports);
    for (index = 0u; index < port_count; ++index) {
        routes[index] = (x86_core_base_machine_port_route) {ports[index],
            xebec && index == 3u ? LIB_NULL : provider->read,
            provider->write, board->hdc, LIB_FALSE, 0u};
    }
    board->hdc_topology = *topology;
    status = ibmpc_hardware_board_base_hdc_configure(board->hdc, board->hdc_topology.media_registry,
        board->hdc_topology.media_id, board->hdc_topology.slave_media_id,
        board->shared_pic_master,
        board->shared_pic_slave, &board->hdc_topology.config);
    if (status == LIB_STATUS_OK)
        status = x86_core_base_machine_install_port_routes(board->core, routes, port_count);
    const lib_bool burst = topology->config.protocol == IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO &&
        topology->config.service.immediate_polled_read;
    if (status == LIB_STATUS_OK && (xebec || burst)) {
        if (burst)
            status = x86_core_base_machine_bind_port_words(board->core,
                topology->config.bus.task_file.data_port, board->hdc, ibmpc_hardware_board_base_hdc_read_words);
        else
            status = ibmpc_hardware_board_base_dma_bind_channel(board->shared_dma,
                board->hdc_topology.config.bus.xebec.dma_channel,
                topology->config.model->dma, board->hdc, &board->hdc_dma_request);
        if (status != LIB_STATUS_OK) {
            lib_status rollback = x86_core_base_machine_remove_port_routes(board->core, board->hdc);

            if (rollback != LIB_STATUS_OK) status = rollback;
        }
    }
    if (status != LIB_STATUS_OK) {
        ibmpc_hardware_board_base_hdc_clear_configuration(board->hdc);
        lib_memory_set(&board->hdc_topology, 0u,
            sizeof(board->hdc_topology));
        return status;
    }
    if (xebec) {
        ibmpc_hardware_board_base_hdc_bind_dma_request(board->hdc, &board->hdc_dma_request,
            ibmpc_hardware_board_base_hdc_dma_request_assert, ibmpc_hardware_board_base_hdc_dma_request_deassert,
            board);
    }
    board->hdc_configured = LIB_TRUE;
    return LIB_STATUS_OK;
}
