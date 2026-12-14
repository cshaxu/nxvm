#include "lib/types/types_interface.h"

#define X86_CORE_MACHINE_TRACE_IMPLEMENTATION 1
#include "x86-core-base/machine/runtime.h"



static void x86_core_machine_trace_flush(x86_core_machine *machine)
{
    x86_core_machine_trace_state *trace = &machine->trace;
    lib_size index = 0u;

    if (trace->provider.callback == LIB_NULL || trace->flushing) {
        return;
    }

    trace->flushing = 1;
    while (index < trace->count) {
        trace->provider.callback(trace->provider.context, &trace->events[index]);
        ++index;
    }
    trace->count = 0u;
    trace->flushing = 0;
}

void x86_core_machine_trace_initialize(x86_core_machine *machine)
{
    if (machine != LIB_NULL) {
        lib_memory_set(&machine->trace, 0, sizeof(machine->trace));
    }
}

void x86_core_machine_trace_finalize(x86_core_machine *machine)
{
    if (machine != LIB_NULL) {
        lib_memory_set(&machine->trace, 0, sizeof(machine->trace));
    }
}

lib_status x86_core_machine_set_trace_provider(
    x86_core_machine *machine,
    const x86_core_machine_trace_provider *provider)
{
    if (machine == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }

    if (machine->lifecycle == X86_CORE_MACHINE_RUNNING) {
        return LIB_STATUS_INVALID_STATE;
    }

    lib_memory_set(&machine->trace.provider, 0, sizeof(machine->trace.provider));
    if (provider != LIB_NULL) {
        if (provider->callback == LIB_NULL) {
            return LIB_STATUS_INVALID_ARGUMENT;
        }
        machine->trace.provider = *provider;
    }
    machine->trace.count = 0u;
    machine->trace.flushing = 0;
    return LIB_STATUS_OK;
}

void x86_core_machine_trace_record(
    x86_core_machine *machine,
    lib_u32 type,
    lib_u32 address,
    lib_u32 value,
    lib_u32 detail)
{
    x86_core_machine_trace_state *trace;
    x86_core_machine_trace_event *event;

    if (machine == LIB_NULL) {
        return;
    }

    trace = &machine->trace;
    if (trace->provider.callback == LIB_NULL) {
        return;
    }

    if (trace->count == X86_CORE_MACHINE_TRACE_CAPACITY) {
        if (trace->flushing) {
            return;
        }
        x86_core_machine_trace_flush(machine);
    }

    event = &trace->events[trace->count++];
    event->type = type;
    event->sequence = trace->next_sequence++;
    event->elapsed_ticks = machine->elapsed_ticks;
    event->linear_pc = x86_core_machine_linear_pc(machine);
    event->address = address;
    event->value = value;
    event->detail = detail;
    x86_core_machine_trace_flush(machine);
}

/* Transaction trace publishes already-applied bus state. */
#if X86_CORE_MACHINE_RUNTIME_TRACE_ENABLED
void x86_core_machine_transaction_trace(void *opaque,
    x86_core_machine_transaction_owner owner, x86_core_machine_transaction_kind kind,
    x86_core_machine_transaction_phase phase, lib_u32 address,
    lib_u32 value, lib_u32 detail)
{
    x86_core_machine *machine = (x86_core_machine *)opaque;
    x86_core_machine_trace_event_type type;

    if (machine == LIB_NULL) return;
    switch (phase) {
    case X86_CORE_MACHINE_TRANSACTION_PHASE_BEGIN:
        type = X86_CORE_MACHINE_TRACE_TRANSACTION_BEGIN;
        break;
    case X86_CORE_MACHINE_TRANSACTION_PHASE_COMMIT:
        type = X86_CORE_MACHINE_TRACE_TRANSACTION_COMMIT;
        break;
    case X86_CORE_MACHINE_TRANSACTION_PHASE_CANCEL:
        type = X86_CORE_MACHINE_TRACE_TRANSACTION_CANCEL;
        break;
    case X86_CORE_MACHINE_TRANSACTION_PHASE_HOLD_REQUEST:
        type = X86_CORE_MACHINE_TRACE_TRANSACTION_HOLD_REQUEST;
        break;
    case X86_CORE_MACHINE_TRANSACTION_PHASE_HOLD_ACKNOWLEDGE:
        type = X86_CORE_MACHINE_TRACE_TRANSACTION_HOLD_ACKNOWLEDGE;
        break;
    case X86_CORE_MACHINE_TRANSACTION_PHASE_HOLD_RELEASE:
        type = X86_CORE_MACHINE_TRACE_TRANSACTION_HOLD_RELEASE;
        break;
    default:
        return;
    }
    x86_core_machine_trace_record(machine, type, address, value,
        (lib_u32)owner | ((lib_u32)kind << 8u) |
        (detail << 16u));
}

#endif
