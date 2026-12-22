#include "lib/types/memory_interface.h"
#include "x86-nxvm/machine/debug_adapter.h"

#include "x86-core-base/machine/debug_interface.h"
#include "x86-nxvm/machine/debug.h"
#include "x86-nxvm/machine/machine_private.h"

/* Preserve the adapter's existing classification policy: recognized Core
 * statuses pass through; internal or unrecognized failures become IO_ERROR. */
static lib_status x86_nxvm_machine_debug_status_from_type(lib_status status)
{
    switch (status) {
    case LIB_STATUS_OK: return LIB_STATUS_OK;
    case LIB_STATUS_INVALID_ARGUMENT: return LIB_STATUS_INVALID_ARGUMENT;
    case LIB_STATUS_INVALID_STATE: return LIB_STATUS_INVALID_STATE;
    case LIB_STATUS_UNSUPPORTED: return LIB_STATUS_UNSUPPORTED;
    case LIB_STATUS_NO_MEMORY: return LIB_STATUS_NO_MEMORY;
    case LIB_STATUS_INTERNAL_ERROR: return LIB_STATUS_IO_ERROR;
    }
    return LIB_STATUS_IO_ERROR;
}

static lib_status x86_nxvm_machine_debug_map_watch(
    x86_debug_watch_kind source,
    x86_core_cpu_debug_watch_kind *out_target)
{
    if (out_target == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    switch (source) {
    case X86_DEBUG_WATCH_READ: *out_target = X86_CORE_CPU_DEBUG_WATCH_READ; return LIB_STATUS_OK;
    case X86_DEBUG_WATCH_WRITE: *out_target = X86_CORE_CPU_DEBUG_WATCH_WRITE; return LIB_STATUS_OK;
    case X86_DEBUG_WATCH_EXECUTE: *out_target = X86_CORE_CPU_DEBUG_WATCH_EXECUTE; return LIB_STATUS_OK;
    default: return LIB_STATUS_INVALID_ARGUMENT;
    }
}

static void x86_nxvm_machine_debug_copy_observation(x86_debug_observation *out_observation,
    const x86_core_cpu_debug_instruction_observation *source)
{
    lib_u8 index;

    if (out_observation == LIB_NULL || source == LIB_NULL) return;
    lib_memory_set(out_observation, 0, sizeof(*out_observation));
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

static void x86_nxvm_machine_debug_copy_segment(
    x86_debug_segment_snapshot *out_segment,
    const x86_core_cpu_debug_segment_snapshot *source)
{
    if (out_segment == LIB_NULL || source == LIB_NULL) return;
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

static lib_status x86_nxvm_machine_debug_capture_cpu(x86_nxvm_machine *machine,
    x86_debug_cpu_snapshot *out_snapshot)
{
    x86_core_cpu_debug_cpu_snapshot state;
    lib_status status;

    if (machine == LIB_NULL || out_snapshot == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    status = x86_core_machine_debug_capture_cpu_snapshot(machine->x86_core_machine,
        X86_CORE_CPU_SNAPSHOT_CURRENT, &state);
    if (status != LIB_STATUS_OK) return x86_nxvm_machine_debug_status_from_type(status);
    lib_memory_set(out_snapshot, 0, sizeof(*out_snapshot));
    x86_nxvm_machine_debug_copy_segment(&out_snapshot->es, &state.es);
    x86_nxvm_machine_debug_copy_segment(&out_snapshot->cs, &state.cs);
    x86_nxvm_machine_debug_copy_segment(&out_snapshot->ss, &state.ss);
    x86_nxvm_machine_debug_copy_segment(&out_snapshot->ds, &state.ds);
    x86_nxvm_machine_debug_copy_segment(&out_snapshot->fs, &state.fs);
    x86_nxvm_machine_debug_copy_segment(&out_snapshot->gs, &state.gs);
    x86_nxvm_machine_debug_copy_segment(&out_snapshot->tr, &state.tr);
    x86_nxvm_machine_debug_copy_segment(&out_snapshot->ldtr, &state.ldtr);
    x86_nxvm_machine_debug_copy_segment(&out_snapshot->gdtr, &state.gdtr);
    x86_nxvm_machine_debug_copy_segment(&out_snapshot->idtr, &state.idtr);
    out_snapshot->cr0 = state.cr0;
    out_snapshot->cr2 = state.cr2;
    out_snapshot->cr3 = state.cr3;
    return LIB_STATUS_OK;
}

/* Each search start is an independent Core read, even for overlapping windows. */
static lib_status debug_search_linear(x86_core_machine *core,
    const x86_debug_request *request, x86_debug_response *result)
{
    lib_u8 sample[X86_DEBUG_BYTES];
    if (!request->windows || request->windows > X86_DEBUG_SEARCH_WINDOWS ||
        request->windows - 1u > LIB_UINT32_MAX - request->address - (request->bytes - 1u))
        return LIB_STATUS_INVALID_ARGUMENT;

    for (lib_u32 i = 0; i < request->windows; ++i) {
        lib_status status = x86_core_machine_debug_read_linear(core,
            request->address + i, sample, request->bytes);
        if (status != LIB_STATUS_OK) return status;
        if (!lib_memory_compare(sample, request->data, request->bytes))
            result->value |= 1u << i;
    }
    return LIB_STATUS_OK;
}

/* Preserve byte ordering and the successful prefix on a bus fault. */
static lib_status debug_transfer_linear(x86_core_machine *core,
    const x86_debug_request *request, x86_debug_response *result)
{
    const lib_bool move = request->operation == X86_DEBUG_MOVE_LINEAR;
    const lib_bool compare = request->operation == X86_DEBUG_COMPARE_LINEAR;
    const lib_bool reverse = move && request->second_address > request->address;
    const lib_u32 last = request->bytes - 1u;
    if (request->bytes > X86_DEBUG_TRANSFER_BYTES ||
        ((compare || move) && last > LIB_UINT32_MAX - request->second_address))
        return LIB_STATUS_INVALID_ARGUMENT;

    for (lib_u32 i = 0; i < request->bytes; ++i) {
        const lib_u32 offset = reverse ? last - i : i;
        lib_u8 *byte = &result->data[compare ? 2u * i : i];
        lib_status status;
        if (request->operation == X86_DEBUG_FILL_LINEAR) {
            *byte = request->data[i];
            status = x86_core_machine_debug_write_linear(core, request->address + i, byte, 1u);
        } else {
            status = x86_core_machine_debug_read_linear(core, request->address + offset, byte, 1u);
            if (status != LIB_STATUS_OK) return status;
            if (move)
                status = x86_core_machine_debug_write_linear(core, request->second_address + offset, byte, 1u);
            else if (compare)
                status = x86_core_machine_debug_read_linear(core, request->second_address + i, byte + 1, 1u);
        }
        if (status != LIB_STATUS_OK) return status;
    }
    result->bytes = request->bytes;
    return LIB_STATUS_OK;
}

static lib_status x86_nxvm_machine_debug_execute_request(x86_nxvm_machine *machine,
    const x86_debug_request *request, x86_debug_response *out_result)
{
    x86_core_cpu_debug_register register_id;
    x86_core_cpu_debug_watch_kind watch_kind;
    lib_u32 value = 0u;
    lib_status status;

    if (machine == LIB_NULL || request == LIB_NULL || out_result == LIB_NULL ||
        request->bytes > X86_DEBUG_BYTES) return LIB_STATUS_INVALID_ARGUMENT;
    lib_memory_set(out_result, 0, sizeof(*out_result));
    switch (request->operation) {
    case X86_DEBUG_SEARCH_LINEAR:
    case X86_DEBUG_DUMP_LINEAR:
    case X86_DEBUG_COMPARE_LINEAR:
    case X86_DEBUG_MOVE_LINEAR:
    case X86_DEBUG_FILL_LINEAR:
        if (!request->bytes || request->bytes - 1u > LIB_UINT32_MAX - request->address)
            return LIB_STATUS_INVALID_ARGUMENT;
        status = request->operation == X86_DEBUG_SEARCH_LINEAR ?
            debug_search_linear(machine->x86_core_machine, request, out_result) :
            debug_transfer_linear(machine->x86_core_machine, request, out_result);
        return x86_nxvm_machine_debug_status_from_type(status);
    default:
        break;
    }
    if (request->operation == X86_DEBUG_READ_REGISTER || request->operation == X86_DEBUG_WRITE_REGISTER) {
        if (request->register_id >= X86_CORE_CPU_DEBUG_REGISTER_COUNT) return LIB_STATUS_INVALID_ARGUMENT;
        register_id = (x86_core_cpu_debug_register)request->register_id;
        if (request->operation == X86_DEBUG_READ_REGISTER) {
            status = x86_core_machine_debug_read_register(machine->x86_core_machine,
                register_id, &out_result->value);
        } else {
            status = x86_core_machine_debug_write_register(machine->x86_core_machine,
                register_id, request->address);
        }
        if (status != LIB_STATUS_OK) return x86_nxvm_machine_debug_status_from_type(status);
        return LIB_STATUS_OK;
    }
    if (request->operation == X86_DEBUG_READ_LINEAR || request->operation == X86_DEBUG_WRITE_LINEAR) {
        if (request->bytes == 0u) return LIB_STATUS_INVALID_ARGUMENT;
        status = request->operation == X86_DEBUG_READ_LINEAR ?
            x86_core_machine_debug_read_linear(machine->x86_core_machine, request->address,
                out_result->data, request->bytes) :
            x86_core_machine_debug_write_linear(machine->x86_core_machine, request->address,
                request->data, request->bytes);
        if (status != LIB_STATUS_OK) return x86_nxvm_machine_debug_status_from_type(status);
        out_result->bytes = request->bytes; return LIB_STATUS_OK;
    }
    if (request->operation == X86_DEBUG_READ_REAL || request->operation == X86_DEBUG_WRITE_REAL) {
        if (request->bytes == 0u) return LIB_STATUS_INVALID_ARGUMENT;
        status = request->operation == X86_DEBUG_READ_REAL ?
            x86_core_machine_debug_read_real(machine->x86_core_machine, request->segment,
                request->offset, out_result->data, request->bytes) :
            x86_core_machine_debug_write_real(machine->x86_core_machine, request->segment,
                request->offset, request->data, request->bytes);
        if (status != LIB_STATUS_OK) return x86_nxvm_machine_debug_status_from_type(status);
        out_result->bytes = request->bytes; return LIB_STATUS_OK;
    }
    if (request->operation == X86_DEBUG_READ_PORT) {
        status = x86_core_machine_debug_read_port(machine->x86_core_machine, request->port, &value);
        if (status != LIB_STATUS_OK) return x86_nxvm_machine_debug_status_from_type(status);
        out_result->value = value; return LIB_STATUS_OK;
    }
    if (request->operation == X86_DEBUG_WRITE_PORT) {
        status = x86_core_machine_debug_write_port(machine->x86_core_machine, request->port,
            request->address);
        return x86_nxvm_machine_debug_status_from_type(status);
    }
    if (request->operation == X86_DEBUG_GET_CODE_DEFAULT_SIZE) {
        lib_i32 code_size;
        status = x86_core_machine_debug_get_code_default_size(machine->x86_core_machine,
            &code_size);
        if (status != LIB_STATUS_OK) return x86_nxvm_machine_debug_status_from_type(status);
        out_result->value = (lib_u32)code_size; return LIB_STATUS_OK;
    }
    if (request->operation == X86_DEBUG_GET_CODE_BASE) {
        status = x86_core_machine_debug_get_code_base(machine->x86_core_machine,
            &out_result->value);
        return x86_nxvm_machine_debug_status_from_type(status);
    }
    if (request->operation == X86_DEBUG_GET_CPU_SNAPSHOT)
        return x86_nxvm_machine_debug_capture_cpu(machine, &out_result->cpu);
    if (request->operation == X86_DEBUG_SET_WATCH || request->operation == X86_DEBUG_CLEAR_WATCH) {
        if (x86_nxvm_machine_debug_map_watch(request->watch_kind, &watch_kind) != LIB_STATUS_OK) return LIB_STATUS_INVALID_ARGUMENT;
        status = request->operation == X86_DEBUG_SET_WATCH ?
            x86_core_machine_debug_set_watchpoint(machine->x86_core_machine, watch_kind,
                request->address) :
            x86_core_machine_debug_clear_watchpoint(machine->x86_core_machine, watch_kind);
        return x86_nxvm_machine_debug_status_from_type(status);
    }
    if (request->operation == X86_DEBUG_GET_WATCH) {
        lib_u8 enabled;

        if (x86_nxvm_machine_debug_map_watch(request->watch_kind, &watch_kind) != LIB_STATUS_OK) return LIB_STATUS_INVALID_ARGUMENT;
        status = x86_core_machine_debug_get_watchpoint(machine->x86_core_machine, watch_kind,
            &enabled, &out_result->value);
        if (status != LIB_STATUS_OK) return x86_nxvm_machine_debug_status_from_type(status);
        out_result->enabled = enabled ? LIB_TRUE : LIB_FALSE;
        return LIB_STATUS_OK;
    }
    if (request->operation == X86_DEBUG_SET_EXECUTION_PLAN) {
        if (machine->construction.core_config.retirement_time_contract ==
                X86_CORE_MACHINE_RETIREMENT_TIME_HOST_SERVICE)
            return LIB_STATUS_UNSUPPORTED;
        return x86_nxvm_machine_debug_set_execution_plan(&machine->debug, request) ==
            LIB_STATUS_OK ? LIB_STATUS_OK : LIB_STATUS_INVALID_ARGUMENT;
    }
    if (request->operation == X86_DEBUG_CLEAR_EXECUTION_PLAN) {
        x86_nxvm_machine_debug_clear_execution_plan(&machine->debug);
        return LIB_STATUS_OK;
    }
    if (request->operation == X86_DEBUG_GET_EXECUTION_RESULT) {
        x86_nxvm_machine_debug_stop_reason reason;
        lib_u64 executed;

        if (!x86_nxvm_machine_debug_take_completion(&machine->debug, &reason,
                &executed)) return LIB_STATUS_OK;
        out_result->enabled = LIB_TRUE;
        out_result->value = executed > LIB_UINT32_MAX ? LIB_UINT32_MAX :
            (lib_u32)executed;
        if (machine->debug.observation_valid)
            x86_nxvm_machine_debug_copy_observation(&out_result->observation,
                &machine->debug.observation);
        return reason == X86_NXVM_MACHINE_DEBUG_STOP_TRACE ||
            reason == X86_NXVM_MACHINE_DEBUG_STOP_BREAKPOINT ||
            reason == X86_NXVM_MACHINE_DEBUG_STOP_WATCHPOINT ? LIB_STATUS_OK :
            LIB_STATUS_INVALID_STATE;
    }
    return LIB_STATUS_INVALID_ARGUMENT;
}

lib_status x86_nxvm_machine_debug_execute(void *context,
    const void *request, lib_size request_size,
    void *response, lib_size response_capacity, lib_size *response_size)
{
    lib_status status;

    if (response_size == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *response_size = 0u;
    if (request == LIB_NULL || request_size != sizeof(x86_debug_request) ||
        response == LIB_NULL || response_capacity < sizeof(x86_debug_response))
        return LIB_STATUS_INVALID_ARGUMENT;
    status = x86_nxvm_machine_debug_execute_request(context, request, response);
    if (status == LIB_STATUS_OK) *response_size = sizeof(x86_debug_response);
    return status;
}
