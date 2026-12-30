#include "lib/types/memory_interface.h"
#include "ibmpc-machine/runtime/debug_adapter.h"

#include "x86-core-base/machine/debug_interface.h"
#include "x86-debug/product/linear_interface.h"
#include "ibmpc-machine/runtime/debug.h"
#include "ibmpc-machine/runtime/machine_private.h"

/* Preserve the adapter's existing classification policy: recognized Core
 * statuses pass through; internal or unrecognized failures become IO_ERROR. */
static lib_status ibmpc_machine_runtime_debug_status_from_type(lib_status status)
{
    switch (status) {
    case LIB_STATUS_OK:
    case LIB_STATUS_INVALID_ARGUMENT:
    case LIB_STATUS_INVALID_STATE:
    case LIB_STATUS_UNSUPPORTED:
    case LIB_STATUS_NO_MEMORY:
        return status;
    }
    return LIB_STATUS_IO_ERROR;
}

static lib_status ibmpc_machine_runtime_debug_map_watch(
    x86_debug_watch_kind source,
    x86_core_base_cpu_debug_watch_kind *out_target)
{
    switch (source) {
    case X86_DEBUG_WATCH_READ: *out_target = X86_CORE_BASE_CPU_DEBUG_WATCH_READ; return LIB_STATUS_OK;
    case X86_DEBUG_WATCH_WRITE: *out_target = X86_CORE_BASE_CPU_DEBUG_WATCH_WRITE; return LIB_STATUS_OK;
    case X86_DEBUG_WATCH_EXECUTE: *out_target = X86_CORE_BASE_CPU_DEBUG_WATCH_EXECUTE; return LIB_STATUS_OK;
    default: return LIB_STATUS_INVALID_ARGUMENT;
    }
}

static void ibmpc_machine_runtime_debug_copy_observation(x86_debug_observation *out_observation,
    const x86_core_base_cpu_debug_instruction_observation *source)
{
    lib_u8 index;

    out_observation->count = source->memory_access_count;
    for (index = 0u; index < source->memory_access_count; ++index) {
        out_observation->accesses[index] = (x86_debug_memory_access) {
            .write = source->memory_accesses[index].write ? LIB_TRUE : LIB_FALSE,
            .linear = source->memory_accesses[index].linear,
            .bytes = source->memory_accesses[index].bytes,
            .data = source->memory_accesses[index].data
        };
    }
    if (!source->watch_hit) return;
    out_observation->watch_hit = LIB_TRUE;
    out_observation->watch_kind = (x86_debug_watch_kind)source->watch_kind;
    out_observation->watch_address = source->watch_address;
}

static void ibmpc_machine_runtime_debug_copy_segment(
    x86_debug_segment_snapshot *out_segment,
    const x86_core_base_cpu_debug_segment_snapshot *source)
{
    *out_segment = (x86_debug_segment_snapshot) {
        .selector = source->selector, .base = source->base,
        .limit = source->limit, .dpl = source->dpl,
        .type = source->type, .accessed = source->accessed,
        .executable = source->executable, .conform = source->conform,
        .readable = source->readable, .defsize = source->defsize,
        .big = source->big, .expdown = source->expdown,
        .writable = source->writable
    };
}

static lib_status ibmpc_machine_runtime_debug_capture_cpu(ibmpc_machine_runtime_instance *machine,
    x86_debug_cpu_snapshot *out_snapshot)
{
    x86_core_base_cpu_debug_cpu_snapshot state;
    lib_status status;

    status = x86_core_base_machine_debug_capture_cpu_snapshot(machine->x86_core_base_machine_context,
        X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &state);
    if (status != LIB_STATUS_OK) return ibmpc_machine_runtime_debug_status_from_type(status);
    ibmpc_machine_runtime_debug_copy_segment(&out_snapshot->es, &state.es);
    ibmpc_machine_runtime_debug_copy_segment(&out_snapshot->cs, &state.cs);
    ibmpc_machine_runtime_debug_copy_segment(&out_snapshot->ss, &state.ss);
    ibmpc_machine_runtime_debug_copy_segment(&out_snapshot->ds, &state.ds);
    ibmpc_machine_runtime_debug_copy_segment(&out_snapshot->fs, &state.fs);
    ibmpc_machine_runtime_debug_copy_segment(&out_snapshot->gs, &state.gs);
    ibmpc_machine_runtime_debug_copy_segment(&out_snapshot->tr, &state.tr);
    ibmpc_machine_runtime_debug_copy_segment(&out_snapshot->ldtr, &state.ldtr);
    ibmpc_machine_runtime_debug_copy_segment(&out_snapshot->gdtr, &state.gdtr);
    ibmpc_machine_runtime_debug_copy_segment(&out_snapshot->idtr, &state.idtr);
    out_snapshot->cr0 = state.cr0;
    out_snapshot->cr2 = state.cr2;
    out_snapshot->cr3 = state.cr3;
    return LIB_STATUS_OK;
}

/* Each search start is an independent Core read, even for overlapping windows. */
static lib_status ibmpc_machine_runtime_debug_linear_access(void *context, lib_u32 address,
    lib_u8 *data, lib_u8 size, lib_bool write)
{
    return write ? x86_core_base_machine_debug_write_linear(context, address, data, size) :
        x86_core_base_machine_debug_read_linear(context, address, data, size);
}

static lib_status ibmpc_machine_runtime_debug_transfer(ibmpc_machine_runtime_instance *machine,
    const x86_debug_request *request, x86_debug_response *out_result)
{
    lib_status status;
    if (request->bytes == 0u) return LIB_STATUS_INVALID_ARGUMENT;
    if (request->operation == X86_DEBUG_READ_LINEAR || request->operation == X86_DEBUG_WRITE_LINEAR) {
        status = request->operation == X86_DEBUG_READ_LINEAR ?
            x86_core_base_machine_debug_read_linear(machine->x86_core_base_machine_context, request->address,
                out_result->data, request->bytes) :
            x86_core_base_machine_debug_write_linear(machine->x86_core_base_machine_context, request->address,
                request->data, request->bytes);
    } else {
        status = request->operation == X86_DEBUG_READ_REAL ?
            x86_core_base_machine_debug_read_real(machine->x86_core_base_machine_context, request->segment,
                request->offset, out_result->data, request->bytes) :
            x86_core_base_machine_debug_write_real(machine->x86_core_base_machine_context, request->segment,
                request->offset, request->data, request->bytes);
    }
    if (status == LIB_STATUS_OK) out_result->bytes = request->bytes;
    return ibmpc_machine_runtime_debug_status_from_type(status);
}

static lib_status ibmpc_machine_runtime_debug_execute_request(ibmpc_machine_runtime_instance *machine,
    const x86_debug_request *request, x86_debug_response *out_result)
{
    x86_core_base_cpu_debug_register register_id;
    x86_core_base_cpu_debug_watch_kind watch_kind;
    lib_u32 value = 0u;
    lib_status status;

    if (request->bytes > X86_DEBUG_BYTES) return LIB_STATUS_INVALID_ARGUMENT;
    lib_memory_set(out_result, 0, sizeof(*out_result));
    switch (request->operation) {
    case X86_DEBUG_SEARCH_LINEAR:
    case X86_DEBUG_DUMP_LINEAR:
    case X86_DEBUG_COMPARE_LINEAR:
    case X86_DEBUG_MOVE_LINEAR:
    case X86_DEBUG_FILL_LINEAR:
        status = x86_debug_linear_execute(ibmpc_machine_runtime_debug_linear_access, machine->x86_core_base_machine_context,
            request, out_result);
        return ibmpc_machine_runtime_debug_status_from_type(status);
    case X86_DEBUG_READ_REGISTER:
    case X86_DEBUG_WRITE_REGISTER:
        if (request->register_id >= X86_CORE_BASE_CPU_DEBUG_REGISTER_COUNT)
            return LIB_STATUS_INVALID_ARGUMENT;
        register_id = (x86_core_base_cpu_debug_register)request->register_id;
        status = request->operation == X86_DEBUG_READ_REGISTER ?
            x86_core_base_machine_debug_read_register(machine->x86_core_base_machine_context,
                register_id, &out_result->value) :
            x86_core_base_machine_debug_write_register(machine->x86_core_base_machine_context,
                register_id, request->address);
        break;
    case X86_DEBUG_READ_LINEAR:
    case X86_DEBUG_WRITE_LINEAR:
    case X86_DEBUG_READ_REAL:
    case X86_DEBUG_WRITE_REAL:
        return ibmpc_machine_runtime_debug_transfer(machine, request, out_result);
    case X86_DEBUG_READ_PORT:
        status = x86_core_base_machine_debug_read_port(machine->x86_core_base_machine_context,
            request->port, &value);
        if (status == LIB_STATUS_OK) out_result->value = value;
        break;
    case X86_DEBUG_WRITE_PORT:
        status = x86_core_base_machine_debug_write_port(machine->x86_core_base_machine_context,
            request->port, request->address);
        break;
    case X86_DEBUG_GET_CODE_DEFAULT_SIZE: {
        lib_i32 code_size;
        status = x86_core_base_machine_debug_get_code_default_size(machine->x86_core_base_machine_context,
            &code_size);
        if (status == LIB_STATUS_OK) out_result->value = (lib_u32)code_size;
        break;
    }
    case X86_DEBUG_GET_CODE_BASE:
        status = x86_core_base_machine_debug_get_code_base(machine->x86_core_base_machine_context,
            &out_result->value);
        break;
    case X86_DEBUG_GET_CPU_SNAPSHOT:
        return ibmpc_machine_runtime_debug_capture_cpu(machine, &out_result->cpu);
    case X86_DEBUG_GET_WATCH:
    case X86_DEBUG_SET_WATCH:
    case X86_DEBUG_CLEAR_WATCH:
        if (ibmpc_machine_runtime_debug_map_watch(request->watch_kind, &watch_kind) != LIB_STATUS_OK)
            return LIB_STATUS_INVALID_ARGUMENT;
        if (request->operation == X86_DEBUG_GET_WATCH) {
            lib_u8 enabled;
            status = x86_core_base_machine_debug_get_watchpoint(machine->x86_core_base_machine_context,
                watch_kind, &enabled, &out_result->value);
            if (status == LIB_STATUS_OK) out_result->enabled = enabled ? LIB_TRUE : LIB_FALSE;
        } else {
            status = request->operation == X86_DEBUG_SET_WATCH ?
                x86_core_base_machine_debug_set_watchpoint(machine->x86_core_base_machine_context,
                    watch_kind, request->address) :
                x86_core_base_machine_debug_clear_watchpoint(machine->x86_core_base_machine_context, watch_kind);
        }
        break;
    case X86_DEBUG_SET_EXECUTION_PLAN:
        if (machine->construction.core_config.retirement_time_contract ==
                X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE)
            return LIB_STATUS_UNSUPPORTED;
        return ibmpc_machine_runtime_debug_set_execution_plan(&machine->debug, request) ==
            LIB_STATUS_OK ? LIB_STATUS_OK : LIB_STATUS_INVALID_ARGUMENT;
    case X86_DEBUG_CLEAR_EXECUTION_PLAN:
        ibmpc_machine_runtime_debug_clear_execution_plan(&machine->debug);
        return LIB_STATUS_OK;
    case X86_DEBUG_GET_EXECUTION_RESULT: {
        ibmpc_machine_runtime_debug_stop_reason reason;
        lib_u64 executed;

        if (!ibmpc_machine_runtime_debug_take_completion(&machine->debug, &reason,
                &executed)) return LIB_STATUS_OK;
        out_result->enabled = LIB_TRUE;
        out_result->value = executed > LIB_UINT32_MAX ? LIB_UINT32_MAX :
            (lib_u32)executed;
        if (machine->debug.observation_valid)
            ibmpc_machine_runtime_debug_copy_observation(&out_result->observation,
                &machine->debug.observation);
        return reason == IBMPC_MACHINE_RUNTIME_DEBUG_STOP_TRACE ||
            reason == IBMPC_MACHINE_RUNTIME_DEBUG_STOP_BREAKPOINT ||
            reason == IBMPC_MACHINE_RUNTIME_DEBUG_STOP_WATCHPOINT ? LIB_STATUS_OK :
            LIB_STATUS_INVALID_STATE;
    }
    default:
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    return ibmpc_machine_runtime_debug_status_from_type(status);
}

lib_status ibmpc_machine_runtime_debug_execute(void *context,
    const void *request, lib_size request_size,
    void *response, lib_size response_capacity, lib_size *response_size)
{
    lib_status status;

    if (response_size == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *response_size = 0u;
    if (context == LIB_NULL || request == LIB_NULL || request_size != sizeof(x86_debug_request) ||
        response == LIB_NULL || response_capacity < sizeof(x86_debug_response))
        return LIB_STATUS_INVALID_ARGUMENT;
    status = ibmpc_machine_runtime_debug_execute_request(context, request, response);
    if (status == LIB_STATUS_OK) *response_size = sizeof(x86_debug_response);
    return status;
}
