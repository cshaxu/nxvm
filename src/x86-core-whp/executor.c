#include "x86-core-base/executor_interface.h"
#include "lib/types/win32/scalar.h"
#include <winhvplatform.h>

struct x86_core_executor {
    WHV_PARTITION_HANDLE partition;
    lib_u16 cs;
    lib_u16 ip;
    void *owner;
    x86_core_io_read read;
    x86_core_io_write write;
    lib_bool created;
    lib_bool runnable;
};

static lib_status whp_map(WHV_PARTITION_HANDLE partition,
    const x86_core_region *region)
{
    WHV_MAP_GPA_RANGE_FLAGS flags = WHvMapGpaRangeFlagRead | WHvMapGpaRangeFlagExecute;

    if (region->writable) flags |= WHvMapGpaRangeFlagWrite;
    return FAILED(WHvMapGpaRange(partition, lib_uptr_to_pointer(region->backing),
        region->address, region->bytes, flags)) ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}

static lib_status whp_remove_processor(x86_core_executor *executor)
{
    executor->runnable = LIB_FALSE;
    if (!executor->created) return LIB_STATUS_OK;
    if (FAILED(WHvDeleteVirtualProcessor(executor->partition, 0u)))
        return LIB_STATUS_IO_ERROR;
    executor->created = LIB_FALSE;
    return LIB_STATUS_OK;
}

lib_status x86_core_executor_reset(x86_core_executor *executor)
{
    const WHV_REGISTER_NAME names[] = {WHvX64RegisterCs, WHvX64RegisterRip};
    WHV_REGISTER_VALUE values[2] = {0};
    lib_status status;

    if (executor == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    /* Recreate all architectural and hidden state, including the x87 stack. */
    status = whp_remove_processor(executor);
    if (status != LIB_STATUS_OK) return status;
    if (FAILED(WHvCreateVirtualProcessor(executor->partition, 0u, 0u)))
        return LIB_STATUS_IO_ERROR;
    executor->created = LIB_TRUE;
    values[0].Segment.Selector = executor->cs;
    values[0].Segment.Base = (lib_u32)executor->cs << 4u;
    values[0].Segment.Limit = LIB_UINT16_MAX;
    values[0].Segment.Attributes = 0x9bu;
    values[1].Reg64 = executor->ip;
    if (FAILED(WHvSetVirtualProcessorRegisters(executor->partition, 0u, names, 2u, values)))
        return LIB_STATUS_IO_ERROR;
    executor->runnable = LIB_TRUE;
    return LIB_STATUS_OK;
}

lib_status x86_core_executor_destroy(x86_core_executor *executor)
{
    lib_status status;

    if (executor == LIB_NULL) return LIB_STATUS_OK;
    status = whp_remove_processor(executor);
    if (status != LIB_STATUS_OK) return status;
    /* Partition deletion releases its entire GPA map before the owner
     * can reclaim any of the lent backing pages. */
    if (FAILED(WHvDeletePartition(executor->partition))) return LIB_STATUS_IO_ERROR;
    lib_release(executor);
    return LIB_STATUS_OK;
}

static lib_status whp_setup(x86_core_executor *executor, const x86_core_plan *plan)
{
    const lib_u32 count = 1u;

    if (FAILED(WHvSetPartitionProperty(executor->partition,
            WHvPartitionPropertyCodeProcessorCount, &count, sizeof(count))) ||
        FAILED(WHvSetupPartition(executor->partition))) return LIB_STATUS_IO_ERROR;
    for (lib_size i = 0u; i < plan->count; ++i) {
        lib_status status = whp_map(executor->partition, &plan->regions[i]);
        if (status != LIB_STATUS_OK) return status;
    }
    executor->cs = plan->cs;
    executor->ip = plan->ip;
    executor->owner = plan->owner;
    executor->read = plan->read;
    executor->write = plan->write;
    return x86_core_executor_reset(executor);
}

lib_status x86_core_executor_create(const x86_core_plan *plan, x86_core_executor **out)
{
    lib_win32_bool present;
    x86_core_executor *executor;
    lib_status status;

    if (out == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out = LIB_NULL;
    if (!x86_core_plan_valid(plan)) return LIB_STATUS_INVALID_ARGUMENT;
    if (FAILED(WHvGetCapability(WHvCapabilityCodeHypervisorPresent, &present,
            sizeof(present), LIB_NULL))) return LIB_STATUS_IO_ERROR;
    if (!present) return LIB_STATUS_UNSUPPORTED;
    executor = lib_allocate_zero(1u, sizeof(*executor));
    if (executor == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    if (FAILED(WHvCreatePartition(&executor->partition))) {
        lib_release(executor);
        return LIB_STATUS_IO_ERROR;
    }
    status = whp_setup(executor, plan);
    if (status == LIB_STATUS_OK || x86_core_executor_destroy(executor) != LIB_STATUS_OK)
        *out = executor;
    return status;
}

static lib_status whp_port(x86_core_executor *executor,
    const WHV_RUN_VP_EXIT_CONTEXT *event)
{
    const WHV_X64_IO_PORT_ACCESS_CONTEXT *io = &event->IoPortAccess;
    const lib_u8 width = io->AccessInfo.AccessSize;
    const WHV_REGISTER_NAME names[] = {WHvX64RegisterRip, WHvX64RegisterRax};
    WHV_REGISTER_VALUE values[2] = {0};
    lib_u32 count = 1u;
    lib_status status;

    if (io->AccessInfo.StringOp) return LIB_STATUS_UNSUPPORTED;
    const lib_u32 mask = LIB_UINT32_MAX >> ((4u - width) * 8u);
    if (io->AccessInfo.IsWrite) {
        if (executor->write == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
        status = executor->write(executor->owner, io->PortNumber, width,
            (lib_u32)io->Rax & mask);
    } else {
        lib_u32 value;
        if (executor->read == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
        status = executor->read(executor->owner, io->PortNumber, width, &value);
        if (status == LIB_STATUS_OK) {
            values[1].Reg64 = (width == 4u ? 0u : io->Rax & ~(lib_u64)mask) | (value & mask);
            count = 2u;
        }
    }
    if (status != LIB_STATUS_OK) return status;
    values[0].Reg64 = event->VpContext.Rip + event->VpContext.InstructionLength;
    return FAILED(WHvSetVirtualProcessorRegisters(executor->partition, 0u,
        names, count, values)) ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}

lib_status x86_core_executor_run(x86_core_executor *executor, x86_core_exit *out)
{
    WHV_RUN_VP_EXIT_CONTEXT event;

    if (executor == LIB_NULL || out == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (!executor->runnable) return LIB_STATUS_INVALID_STATE;
    executor->runnable = LIB_FALSE;
    for (;;) {
        if (FAILED(WHvRunVirtualProcessor(executor->partition, 0u, &event, sizeof(event))))
            return LIB_STATUS_IO_ERROR;
        switch (event.ExitReason) {
        case WHvRunVpExitReasonX64IoPortAccess: {
            lib_status status = whp_port(executor, &event);
            if (status != LIB_STATUS_OK) return status;
            break;
        }
        case WHvRunVpExitReasonX64Halt:
            *out = X86_CORE_EXIT_HALT;
            return LIB_STATUS_OK;
        case WHvRunVpExitReasonCanceled:
            executor->runnable = LIB_TRUE;
            *out = X86_CORE_EXIT_CANCELLED;
            return LIB_STATUS_OK;
        default:
            return LIB_STATUS_UNSUPPORTED;
        }
    }
}

lib_status x86_core_executor_cancel(x86_core_executor *executor)
{
    if (executor == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return FAILED(WHvCancelRunVirtualProcessor(executor->partition, 0u, 0u)) ?
        LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}
