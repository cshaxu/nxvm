#include "x86-core-whp/management.h"
#include "x86-core-whp/observation.h"
#include "x86-core-base/machine/runtime.h"

/* The VP owns its instruction clock. Only service intervals advance devices. */
const x86_core_processor_clock x86_core_machine_processor_clock = {0};

struct x86_core_cpu_execution_context {
    x86_core_executor *vp;
    x86_core_machine_service_reset service_reset;
    x86_core_cpu_state state;
    lib_bool nmi_masked;
    lib_bool nmi_pending;
    lib_bool nmi_level;
    lib_bool reset_pending;
    lib_bool stop_enabled;
    lib_u32 service_poll_ticks;
    lib_u32 deferred_ticks;
    lib_bool stop_asserted;
    lib_bool stop_polling;
    lib_bool stop_granted;
    lib_bool clock_stopped;
    x86_core_smi_input smi;
};

static lib_status read_register(const x86_core_cpu_execution_context *cpu,
    x86_core_cpu_debug_register id, lib_u32 *out)
{
    switch (id) {
    case X86_CORE_CPU_DEBUG_CS: *out = cpu->state.cs; break;
    case X86_CORE_CPU_DEBUG_DS:
        /* Before lazy VP creation the processor is still at reset. */
        if (cpu->vp != LIB_NULL) return whp_read_ds(cpu->vp, out);
        *out = 0u;
        break;
    case X86_CORE_CPU_DEBUG_EIP: *out = cpu->state.eip; break;
    case X86_CORE_CPU_DEBUG_EFLAGS: *out = cpu->state.eflags; break;
    default: return LIB_STATUS_UNSUPPORTED;
    }
    return LIB_STATUS_OK;
}

static lib_u32 code_base(const x86_core_cpu_execution_context *cpu)
{
    return cpu->state.cs_base;
}

static lib_status set_smi(x86_core_cpu_execution_context *cpu, lib_bool asserted)
{
    if (cpu == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (cpu->smi.attachment == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    if (asserted && !cpu->smi.asserted) cpu->smi.pending = LIB_TRUE;
    cpu->smi.asserted = asserted;
    return LIB_STATUS_OK;
}

static lib_status set_stop_clock(x86_core_cpu_execution_context *cpu, lib_bool asserted)
{
    if (!cpu->stop_enabled) return LIB_STATUS_UNSUPPORTED;
    if (!asserted && cpu->clock_stopped) return LIB_STATUS_INVALID_STATE;
    cpu->stop_asserted = asserted;
    return LIB_STATUS_OK;
}

static lib_status set_clock_running(x86_core_cpu_execution_context *cpu, lib_bool running)
{
    if (!cpu->stop_enabled) return LIB_STATUS_UNSUPPORTED;
    if (!running && !cpu->stop_granted) return LIB_STATUS_INVALID_STATE;
    cpu->clock_stopped = !running;
    return LIB_STATUS_OK;
}

const x86_core_processor_operations x86_core_machine_processor = {
    .set_stop_clock = set_stop_clock,
    .set_clock_running = set_clock_running,
    .set_smi = set_smi,
    .read_register = read_register,
    .get_code_base = code_base
};

static lib_status memory_transfer(void *owner, lib_u32 address, lib_u8 bytes,
    lib_bool write, lib_u8 *data);

static lib_bool supports_service(const x86_core_machine_executor_config *config)
{
    const x86_core_cpu_instruction_timing *cost = &config->instruction_timing;
    const x86_core_machine_transaction_contract *bus = &config->transaction_contract;
    for (lib_size i = 0; i < X86_CORE_MACHINE_EXTERNAL_ACCESS_WAIT_WINDOW_CAPACITY; ++i)
        if (bus->external_access_wait_windows[i].wait_ticks != 0u) return LIB_FALSE;
    return (config->required_capabilities & ~x86_core_machine_execution_capabilities()) == 0u &&
        (config->required_capabilities & X86_CORE_MACHINE_CAP_HOST_SERVICE) != 0u &&
        (!(config->required_capabilities & X86_CORE_MACHINE_CAP_SX_EXTERNAL_SMI) ||
            config->service_reset == X86_CORE_MACHINE_SERVICE_RESET_32) &&
        (!(config->required_capabilities & X86_CORE_MACHINE_CAP_SXLV_EXTERNAL_SMI) ||
            (config->service_reset == X86_CORE_MACHINE_SERVICE_RESET_24 &&
                !(config->required_capabilities & X86_CORE_MACHINE_CAP_STOP_CLOCK))) &&
        config->retirement_time_contract == X86_CORE_MACHINE_RETIREMENT_TIME_HOST_SERVICE &&
        config->time_axis.ticks_per_second <= LIB_UINT32_MAX &&
        config->protected_data_reload_policy == X86_CORE_CPU_PROTECTED_DATA_RELOAD_STRICT &&
        config->ticks_per_instruction == 0u && cost->base_ticks == 0u &&
        cost->prefix_surcharge == 0u && cost->taken_branch_surcharge == 0u &&
        cost->data_memory_surcharge == 0u && cost->io_surcharge == 0u &&
        cost->rep_iteration_surcharge == 0u && !bus->cpu_cycle_bus_ready_gate_enabled &&
        !bus->cpu_prefetch_reservation_enabled && bus->external_cycle_timing.page_bytes == 0u;
}

lib_status x86_core_machine_neutral_create(const x86_core_machine_executor_config *config,
    x86_core_machine **out_machine)
{
    if (out_machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_machine = LIB_NULL;
    if (!x86_core_machine_neutral_config_is_valid(config)) return LIB_STATUS_INVALID_ARGUMENT;
    if (!supports_service(config)) return LIB_STATUS_UNSUPPORTED;
    x86_core_machine *machine = lib_allocate_zero(1u, sizeof(*machine));
    if (machine == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    machine->lifecycle = X86_CORE_MACHINE_INITIALIZED;
    machine->retirement_time_contract = config->retirement_time_contract;
    machine->transaction_contract = config->transaction_contract;
    machine->time_axis = config->time_axis;
    machine->l1_compatibility_policy = config->l1_compatibility_policy;
    machine->dma_cycle_bus_ready = LIB_TRUE;
    machine->cpu_cycle_bus_ready = LIB_TRUE;
    if (x86_core_machine_clock_domain_initialize(&machine->provider_clock,
            &config->provider_clock) != LIB_STATUS_OK) {
        lib_release(machine);
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    lib_atomic_i32_initialize(&machine->stop_requested, 0);
    lib_atomic_i32_initialize(&machine->destroy_pending, 0);
    x86_core_machine_trace_initialize(machine);
    x86_core_machine_transaction_initialize(&machine->transaction);
#if X86_CORE_MACHINE_RUNTIME_TRACE_ENABLED
    x86_core_machine_transaction_bind_trace(&machine->transaction,
        x86_core_machine_transaction_trace, machine);
#endif
    machine->executor_cpu_execution = lib_allocate_zero(1u, sizeof(*machine->executor_cpu_execution));
    machine->executor_port = x86_core_port_map_create();
    machine->executor_memory = x86_core_memory_map_create(config->memory_bytes,
        config->address_decode, LIB_NULL, LIB_NULL);
    if (machine->executor_cpu_execution == LIB_NULL || machine->executor_port == LIB_NULL ||
        machine->executor_memory == LIB_NULL) {
        /* No partition exists before the first run. */
        x86_core_machine_destroy(machine);
        return LIB_STATUS_NO_MEMORY;
    }
    machine->executor_cpu_execution->service_reset = config->service_reset;
    machine->executor_cpu_execution->service_poll_ticks = config->service_poll_ticks;
    machine->executor_cpu_execution->stop_enabled =
        (config->required_capabilities & X86_CORE_MACHINE_CAP_STOP_CLOCK) != 0u;
    const lib_bool sx = (config->required_capabilities & X86_CORE_MACHINE_CAP_SX_EXTERNAL_SMI) != 0u;
    if (sx || (config->required_capabilities & X86_CORE_MACHINE_CAP_SXLV_EXTERNAL_SMI))
        machine->executor_cpu_execution->smi = (x86_core_smi_input){
            .attachment = &machine->attachment, .transaction = &machine->transaction,
            .owner = machine, .physical = sx ? memory_transfer : LIB_NULL
        };
    *out_machine = machine;
    return LIB_STATUS_OK;
}

lib_status x86_core_machine_quiesce_processor(x86_core_machine *machine)
{
    x86_core_cpu_execution_context *cpu = machine->executor_cpu_execution;
    if (cpu == LIB_NULL) return LIB_STATUS_OK;
    if (cpu->stop_polling) {
        x86_core_machine_cpu_bus_cancel_special_cycle(machine, X86_CORE_CPU_SPECIAL_STOP_GRANT);
        cpu->stop_polling = LIB_FALSE;
    }
    lib_status status = x86_core_executor_destroy(cpu->vp);
    if (status == LIB_STATUS_OK) cpu->vp = LIB_NULL;
    return status;
}

void x86_core_machine_release_processor(x86_core_machine *machine)
{
    lib_release(machine->executor_cpu_execution);
}

lib_status x86_core_machine_reset_processor(x86_core_machine *machine)
{
    lib_status status = x86_core_machine_quiesce_processor(machine);
    if (status != LIB_STATUS_OK) {
        lib_atomic_i32_store_explicit(&machine->destroy_pending, 1, LIB_MEMORY_ORDER_RELEASE);
        return status;
    }
    x86_core_cpu_execution_context *cpu = machine->executor_cpu_execution;
    const x86_core_machine_service_reset reset = cpu->service_reset;
    const lib_u32 base = reset == X86_CORE_MACHINE_SERVICE_RESET_24 ? 0xff0000u : 0xffff0000u;
    *cpu = (x86_core_cpu_execution_context){
        .service_reset = reset, .stop_enabled = cpu->stop_enabled,
        .service_poll_ticks = cpu->service_poll_ticks,
        .smi = {.attachment = cpu->smi.attachment, .transaction = cpu->smi.transaction,
            .owner = cpu->smi.owner, .physical = cpu->smi.physical},
        .state = {0xf000u, base, 0xfff0u, 2u, LIB_FALSE}
    };
    return LIB_STATUS_OK;
}

void x86_core_machine_reset_observers(x86_core_machine *machine)
{
    machine->cpu_diagnostic = (x86_core_machine_cpu_diagnostic_state){0};
    machine->retirement_observation.pending = LIB_FALSE;
}

lib_u32 x86_core_machine_linear_pc(const x86_core_machine *machine)
{
    const x86_core_cpu_state *state = &machine->executor_cpu_execution->state;
    return state->cs_base + state->eip;
}

lib_status x86_core_machine_get_cpu_state(const x86_core_machine *machine,
    x86_core_cpu_state *out_state)
{
    if (machine == LIB_NULL || out_state == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (machine->lifecycle == X86_CORE_MACHINE_INITIALIZED ||
        machine->lifecycle == X86_CORE_MACHINE_RUNNING ||
        machine->lifecycle == X86_CORE_MACHINE_FAULTED ||
        lib_atomic_i32_load_explicit(&machine->destroy_pending, LIB_MEMORY_ORDER_ACQUIRE))
        return LIB_STATUS_INVALID_STATE;
    *out_state = machine->executor_cpu_execution->state;
    return LIB_STATUS_OK;
}

static lib_status memory_transfer(void *owner, lib_u32 address, lib_u8 bytes,
    lib_bool write, lib_u8 *data)
{
    x86_core_machine *machine = owner;
    /* INS writes its destination while the accepted port read still owns
     * the bus. Keep that owner through every fragment, including failure.
     * The executor completes the operand once after writeback. */
    if (write && machine->transaction.owner == X86_CORE_MACHINE_TRANSACTION_OWNER_CPU &&
        machine->transaction.kind == X86_CORE_MACHINE_TRANSACTION_CPU_PORT_READ)
        return x86_core_machine_memory_write_physical(machine->executor_memory, address,
            (lib_uptr)data, bytes, LIB_TRUE);
    lib_status status = x86_core_machine_transaction_begin(&machine->transaction,
        X86_CORE_MACHINE_TRANSACTION_OWNER_CPU, write ?
            X86_CORE_MACHINE_TRANSACTION_CPU_MEMORY_WRITE :
            X86_CORE_MACHINE_TRANSACTION_CPU_MEMORY_READ, address, 0u, bytes);
    if (status != LIB_STATUS_OK) return status;
    status = write ?
        x86_core_machine_memory_write_physical(machine->executor_memory, address,
            (lib_uptr)data, bytes, LIB_TRUE) :
        x86_core_machine_memory_read_physical(machine->executor_memory, address,
            (lib_uptr)data, bytes, LIB_TRUE);
    if (status == LIB_STATUS_OK) x86_core_machine_transaction_commit(&machine->transaction);
    else x86_core_machine_transaction_cancel(&machine->transaction);
    return status;
}

static lib_status port_transfer(void *owner, lib_u16 port, lib_u8 bytes,
    lib_bool write, lib_u32 *value)
{
    x86_core_machine *machine = owner;
    const lib_u32 prior = machine->port_value;
    lib_status status = x86_core_machine_transaction_begin(&machine->transaction,
        X86_CORE_MACHINE_TRANSACTION_OWNER_CPU, write ?
            X86_CORE_MACHINE_TRANSACTION_CPU_PORT_WRITE :
            X86_CORE_MACHINE_TRANSACTION_CPU_PORT_READ, port, write ? *value : prior, bytes);
    if (status != LIB_STATUS_OK) return status;
    if (write) {
        machine->port_value = *value;
        status = x86_core_port_map_write(machine->executor_port, port, bytes, *value);
    } else {
        status = x86_core_port_map_read(machine->executor_port, port, bytes,
            machine->elapsed_ticks, &machine->port_value);
        if (status == LIB_STATUS_OK) {
            *value = machine->port_value;
            x86_core_machine_transaction_set_value(&machine->transaction, *value);
        }
    }
    if (status != LIB_STATUS_OK) {
        machine->port_value = prior;
        x86_core_machine_transaction_cancel(&machine->transaction);
    }
    return status;
}

static void port_complete(void *owner, lib_u16 port, lib_u8 bytes, lib_bool write)
{
    x86_core_machine *machine = owner;
    x86_core_machine_transaction_commit(&machine->transaction);
    x86_core_machine_trace_record(machine, write ? X86_CORE_MACHINE_TRACE_PORT_WRITE :
        X86_CORE_MACHINE_TRACE_PORT_READ, port, machine->port_value, bytes);
}

static lib_bool interrupt_pending(void *owner)
{
    x86_core_machine *machine = owner;
    return machine->attachment.interrupt_pending != LIB_NULL &&
        machine->attachment.interrupt_pending(machine->attachment.context);
}

static lib_status interrupt_acknowledge(void *owner, lib_u8 *vector)
{
    x86_core_machine *machine = owner;
    if (machine->attachment.interrupt_acknowledge == LIB_NULL)
        return LIB_STATUS_INVALID_STATE;
    *vector = machine->attachment.interrupt_acknowledge(machine->attachment.context);
    return LIB_STATUS_OK;
}

static lib_status start_processor(x86_core_machine *machine)
{
    x86_core_cpu_execution_context *cpu = machine->executor_cpu_execution;
    const x86_core_plan plan = {
        .memory = machine->executor_memory, .owner = machine,
        .observe_input_repeats = cpu->service_poll_ticks != 0u,
        .smi = cpu->smi.attachment != LIB_NULL ? &cpu->smi : LIB_NULL,
        .cs = cpu->state.cs, .ip = (lib_u16)cpu->state.eip, .cs_base = cpu->state.cs_base,
        .ticks_per_second = (lib_u32)machine->time_axis.ticks_per_second,
        .ports = {port_transfer, port_complete},
        .devices = {memory_transfer, interrupt_pending, interrupt_acknowledge}
    };
    lib_status status = x86_core_executor_create(&plan, &cpu->vp);
    if (status != LIB_STATUS_OK && cpu->vp != LIB_NULL)
        lib_atomic_i32_store_explicit(&machine->destroy_pending, 1, LIB_MEMORY_ORDER_RELEASE);
    return status;
}

lib_bool x86_core_machine_signal_nmi(x86_core_machine *machine)
{
    if (machine == LIB_NULL || machine->executor_cpu_execution->nmi_masked ||
        machine->executor_cpu_execution->stop_granted) return LIB_FALSE;
    machine->executor_cpu_execution->nmi_pending = LIB_TRUE;
    return LIB_TRUE;
}

lib_status x86_core_machine_set_nmi(x86_core_machine *machine, lib_bool asserted)
{
    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    x86_core_cpu_execution_context *cpu = machine->executor_cpu_execution;
    if (asserted && !cpu->nmi_level) x86_core_machine_signal_nmi(machine);
    cpu->nmi_level = asserted;
    return LIB_STATUS_OK;
}

lib_status x86_core_machine_set_nmi_mask(x86_core_machine *machine, lib_i32 masked)
{
    if (!x86_core_machine_mutable_operation_is_allowed(machine)) return LIB_STATUS_INVALID_ARGUMENT;
    machine->executor_cpu_execution->nmi_masked = masked != 0;
    if (!masked && machine->attachment.refresh_nmi != LIB_NULL)
        machine->attachment.refresh_nmi(machine->attachment.context);
    return LIB_STATUS_OK;
}

lib_status x86_core_machine_get_nmi_mask(const x86_core_machine *machine, lib_i32 *out_masked)
{
    if (machine == LIB_NULL || out_masked == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_masked = machine->executor_cpu_execution->nmi_masked;
    return LIB_STATUS_OK;
}

void x86_core_machine_signal_processor_reset(x86_core_machine *machine)
{
    if (machine != LIB_NULL) machine->executor_cpu_execution->reset_pending = LIB_TRUE;
}

static lib_bool stopped(const x86_core_machine *machine)
{
    return lib_atomic_i32_load_explicit(&machine->stop_requested, LIB_MEMORY_ORDER_ACQUIRE) != 0;
}

/* Cap host occupancy independently of guest time. Only the measured service
 * interval is published. Rounding up the kick does not credit a guest tick. */
static lib_u32 service_interval(const x86_core_machine *machine, lib_u64 remaining)
{
    x86_core_machine_time_observation time;
    const lib_u64 rate = machine->time_axis.ticks_per_second;
    x86_core_machine_capture_time_observation_private(machine, &time);
    if (time.next_deadline_valid && time.next_deadline_tick > time.elapsed_ticks &&
        time.next_deadline_tick - time.elapsed_ticks < remaining)
        remaining = time.next_deadline_tick - time.elapsed_ticks;
    if (remaining > rate / 1000u) return 1000u;
    return (lib_u32)((remaining * 1000000u + rate - 1u) / rate);
}

/* A caller budget is not a new input site. Carry the balance across
 * ordinary slices. Drain before pause, processor reset or clock stop.
 * Cold reset starts a new time axis with an empty processor context. */
static lib_status settle_poll(x86_core_machine *machine)
{
    x86_core_cpu_execution_context *cpu = machine->executor_cpu_execution;
    const lib_u32 ticks = cpu->deferred_ticks;
    cpu->deferred_ticks = 0u;
    return x86_core_machine_publish_elapsed_ticks(machine, ticks,
        X86_CORE_MACHINE_TIME_PUBLICATION_CPU_EXECUTION);
}

static lib_status service_once(x86_core_machine *machine, lib_u64 remaining,
    x86_core_run_result *result)
{
    x86_core_cpu_execution_context *cpu = machine->executor_cpu_execution;
    lib_status status;
    if (cpu->vp == LIB_NULL) {
        status = start_processor(machine);
        if (status != LIB_STATUS_OK) return status;
    }
    if (cpu->nmi_pending && !cpu->nmi_masked) {
        status = x86_core_executor_signal_nmi(cpu->vp);
        if (status != LIB_STATUS_OK) return status;
        cpu->nmi_pending = LIB_FALSE;
    }
    status = x86_core_executor_run(cpu->vp, service_interval(machine, remaining), result);
    if (status != LIB_STATUS_OK) return status;
    lib_u64 ticks = result->service_ticks + cpu->deferred_ticks;
    cpu->deferred_ticks = 0u;
    if (result->repeated_input && ticks > cpu->service_poll_ticks) {
        const lib_u64 excess = ticks - cpu->service_poll_ticks;
        const lib_u64 limit = machine->time_axis.ticks_per_second *
            X86_CORE_MACHINE_POLL_MAX_DEFERRED_MS / 1000u;
        if (excess <= limit) {
            cpu->deferred_ticks = (lib_u32)excess;
            ticks = cpu->service_poll_ticks;
        }
    }
    if (ticks != 0u)
        status = x86_core_machine_publish_elapsed_ticks(machine, ticks,
            X86_CORE_MACHINE_TIME_PUBLICATION_CPU_EXECUTION);
    return status;
}

/* STOP GRANT is a Board-visible transaction. Do not run a VP to
 * measure a wait. The scheduler owns time between polls. */
static lib_status service_stop_clock(x86_core_machine *machine, lib_bool *waiting)
{
    x86_core_cpu_execution_context *cpu = machine->executor_cpu_execution;
    *waiting = LIB_TRUE;
    if (cpu->stop_granted) {
        if (cpu->stop_asserted || cpu->clock_stopped) return LIB_STATUS_OK;
        cpu->stop_granted = LIB_FALSE;
        if (cpu->nmi_level && !cpu->nmi_masked) cpu->nmi_pending = LIB_TRUE;
        *waiting = LIB_FALSE;
        return x86_core_machine_publish_elapsed_ticks(machine, X86_CORE_CPU_STOP_RELEASE_TICKS,
            X86_CORE_MACHINE_TIME_PUBLICATION_EXTERNAL_WAIT);
    }
    lib_bool ready = LIB_FALSE;
    lib_status status = x86_core_machine_cpu_bus_special_cycle(machine,
        X86_CORE_CPU_SPECIAL_STOP_GRANT, &ready);
    if (status != LIB_STATUS_OK) {
        x86_core_machine_cpu_bus_cancel_special_cycle(machine, X86_CORE_CPU_SPECIAL_STOP_GRANT);
        cpu->stop_polling = LIB_FALSE;
        return status;
    }
    cpu->stop_polling = !ready;
    if (!ready) return LIB_STATUS_OK;
    cpu->stop_granted = LIB_TRUE;
    return x86_core_machine_publish_elapsed_ticks(machine, X86_CORE_CPU_SPECIAL_SERVICE_TICKS,
        X86_CORE_MACHINE_TIME_PUBLICATION_EXTERNAL_WAIT);
}

lib_status x86_core_machine_run(x86_core_machine *machine, x86_core_machine_run_budget budget,
    x86_core_machine_run_result *result)
{
    if (result == LIB_NULL || !x86_core_machine_mutable_operation_is_allowed(machine))
        return LIB_STATUS_INVALID_ARGUMENT;
    *result = (x86_core_machine_run_result){
        .elapsed_ticks = machine->elapsed_ticks,
        .linear_pc = x86_core_machine_linear_pc(machine)
    };
    if (machine->lifecycle == X86_CORE_MACHINE_FAULTED) {
        result->reason = X86_CORE_MACHINE_STOP_FAULT;
        result->detail = machine->fault_detail;
        return LIB_STATUS_INTERNAL_ERROR;
    }
    if (machine->resetting || (machine->lifecycle != X86_CORE_MACHINE_STOPPED &&
        machine->lifecycle != X86_CORE_MACHINE_PAUSED)) return LIB_STATUS_INVALID_STATE;
    if (budget.instructions != 0u) return LIB_STATUS_UNSUPPORTED;
    if (budget.ticks == 0u) return LIB_STATUS_INVALID_ARGUMENT;
    x86_core_cpu_execution_context *cpu = machine->executor_cpu_execution;
    if (stopped(machine) && !cpu->deferred_ticks) return x86_core_machine_stop_run(machine, result);

    const lib_u64 start = machine->elapsed_ticks;
    x86_core_machine_stop_reason reason = X86_CORE_MACHINE_STOP_BUDGET;
    lib_status status = LIB_STATUS_OK;
    machine->lifecycle = X86_CORE_MACHINE_RUNNING;
    while (result->ticks < budget.ticks && !stopped(machine)) {
        x86_core_run_result service;
        if (cpu->deferred_ticks && (cpu->reset_pending || cpu->stop_asserted ||
                cpu->stop_polling || cpu->stop_granted)) {
            status = settle_poll(machine);
            result->ticks = machine->elapsed_ticks - start;
            if (status != LIB_STATUS_OK || machine->lifecycle == X86_CORE_MACHINE_FAULTED) break;
            continue;
        }
        if (cpu->reset_pending) {
            status = x86_core_machine_reset_processor(machine);
            if (status != LIB_STATUS_OK) break;
        }
        /* A VP entry may perform I/O before the next exit. Honor bus
         * ownership before entry, including refresh split across quanta. */
        const lib_u64 refresh = x86_core_machine_refresh_budget(machine,
            budget.ticks - result->ticks);
        if (refresh != 0u || (machine->attachment.cpu_hold_asserted != LIB_NULL &&
                machine->attachment.cpu_hold_asserted(machine->attachment.context))) {
            status = x86_core_machine_publish_elapsed_ticks(machine, refresh != 0u ? refresh : 1u,
                refresh != 0u ? X86_CORE_MACHINE_TIME_PUBLICATION_DEADLINE :
                    X86_CORE_MACHINE_TIME_PUBLICATION_EXTERNAL_WAIT);
            result->ticks = machine->elapsed_ticks - start;
            if (status != LIB_STATUS_OK) break;
            continue;
        }
        if (cpu->stop_asserted || cpu->stop_polling || cpu->stop_granted) {
            lib_bool waiting;
            status = service_stop_clock(machine, &waiting);
            result->ticks = machine->elapsed_ticks - start;
            if (status != LIB_STATUS_OK || machine->lifecycle == X86_CORE_MACHINE_FAULTED) break;
            if (cpu->reset_pending || !waiting) continue;
            reason = X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
            break;
        }
        status = service_once(machine, budget.ticks - result->ticks, &service);
        result->ticks = machine->elapsed_ticks - start;
        if (status != LIB_STATUS_OK || machine->lifecycle == X86_CORE_MACHINE_FAULTED) break;
        if (cpu->reset_pending) continue;
        if (service.reason == X86_CORE_EXIT_HALT || service.reason == X86_CORE_EXIT_HALT_MASKED) {
            reason = X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
            break;
        }
    }
    if (status == LIB_STATUS_OK && machine->lifecycle != X86_CORE_MACHINE_FAULTED &&
        stopped(machine)) {
        if (cpu->deferred_ticks) {
            status = settle_poll(machine);
            result->ticks = machine->elapsed_ticks - start;
        }
        if (status == LIB_STATUS_OK && machine->lifecycle != X86_CORE_MACHINE_FAULTED) {
            machine->lifecycle = X86_CORE_MACHINE_PAUSED;
            result->elapsed_ticks = machine->elapsed_ticks;
            return x86_core_machine_stop_run(machine, result);
        }
    }
    if (status == LIB_STATUS_OK && cpu->vp != LIB_NULL)
        status = x86_core_executor_capture_state(cpu->vp, &cpu->state);
    if (status != LIB_STATUS_OK || machine->lifecycle == X86_CORE_MACHINE_FAULTED) {
        machine->lifecycle = X86_CORE_MACHINE_FAULTED;
        result->reason = X86_CORE_MACHINE_STOP_FAULT;
        result->detail = machine->fault_detail;
        result->elapsed_ticks = machine->elapsed_ticks;
        return status == LIB_STATUS_OK ? LIB_STATUS_INTERNAL_ERROR : status;
    }
    return x86_core_machine_complete_run_boundary(machine, result, reason);
}
