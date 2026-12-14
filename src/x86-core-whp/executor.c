#include "x86-core-base/machine/memory_map_interface.h"
#include "lib/types/win32/scalar.h"
#include <winhvplatform.h>
#include <winhvemulation.h>

struct x86_core_executor {
    WHV_PARTITION_HANDLE partition;
    lib_u16 cs;
    lib_u16 ip;
    void *owner;
    x86_core_port_bus ports;
    x86_core_devices devices;
    WHV_EMULATOR_HANDLE emulator;
    x86_core_region tracked;
    lib_bool created;
    lib_bool runnable;
};

static lib_status whp_map(WHV_PARTITION_HANDLE partition,
    const x86_core_region *region)
{
    WHV_MAP_GPA_RANGE_FLAGS flags = WHvMapGpaRangeFlagRead | WHvMapGpaRangeFlagExecute;

    if (region->backing == 0u)
        return FAILED(WHvUnmapGpaRange(partition, region->address, region->bytes)) ?
            LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
    if (region->parity_map != LIB_NULL) flags |= WHvMapGpaRangeFlagTrackDirtyPages;
    if (region->writable) flags |= WHvMapGpaRangeFlagWrite;
    return FAILED(WHvMapGpaRange(partition, lib_uptr_to_pointer(region->backing),
        region->address, region->bytes, flags)) ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}

lib_status x86_core_executor_map(x86_core_executor *executor,
    const x86_core_region *region)
{
    if (executor == LIB_NULL || !x86_core_region_valid(region))
        return LIB_STATUS_INVALID_ARGUMENT;
    if (!executor->runnable) return LIB_STATUS_INVALID_STATE;
    const x86_core_region *tracked = &executor->tracked;
    if (region->parity_map != LIB_NULL || (tracked->bytes != 0u &&
        region->address < tracked->address + tracked->bytes &&
        tracked->address < region->address + region->bytes))
        return LIB_STATUS_UNSUPPORTED;
    lib_status status = whp_map(executor->partition, region);
    executor->runnable = status == LIB_STATUS_OK;
    return status;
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
    if (executor->emulator != LIB_NULL) {
        if (FAILED(WHvEmulatorDestroyEmulator(executor->emulator))) return LIB_STATUS_IO_ERROR;
        executor->emulator = LIB_NULL;
    }
    /* Partition deletion releases its entire GPA map before the owner
     * can reclaim any of the lent backing pages. */
    if (FAILED(WHvDeletePartition(executor->partition))) return LIB_STATUS_IO_ERROR;
    lib_release(executor);
    return LIB_STATUS_OK;
}

/* A native emulation call is synchronous. Preserve the device error
 * across its HRESULT boundary without keeping per-exit state in the VP. */
typedef struct whp_access {
    x86_core_executor *executor;
    lib_status status;
    const WHV_X64_IO_PORT_ACCESS_CONTEXT *io;
    lib_bool accepted;
} whp_access;

/* REP may invoke several port callbacks in one native instruction.
 * Complete each accepted operand before admitting the next one. */
static void whp_complete(whp_access *call)
{
    if (!call->accepted) return;
    const WHV_X64_IO_PORT_ACCESS_CONTEXT *io = call->io;
    x86_core_executor *executor = call->executor;
    executor->ports.complete(executor->owner, io->PortNumber,
        io->AccessInfo.AccessSize, io->AccessInfo.IsWrite ? LIB_TRUE : LIB_FALSE);
    call->accepted = LIB_FALSE;
}

static HRESULT CALLBACK whp_port(void *opaque, WHV_EMULATOR_IO_ACCESS_INFO *access)
{
    whp_access *call = opaque;
    x86_core_executor *executor = call->executor;

    if (call->io == LIB_NULL || call->status != LIB_STATUS_OK) return E_FAIL;
    whp_complete(call);
    call->status = executor->ports.transfer(executor->owner, access->Port,
        (lib_u8)access->AccessSize, access->Direction ? LIB_TRUE : LIB_FALSE, &access->Data);
    call->accepted = call->status == LIB_STATUS_OK;
    return call->accepted ? S_OK : E_FAIL;
}

static HRESULT CALLBACK whp_memory(void *opaque, WHV_EMULATOR_MEMORY_ACCESS_INFO *access)
{
    whp_access *call = opaque;
    x86_core_executor *executor = call->executor;

    if (call->status != LIB_STATUS_OK) return E_FAIL;
    if (executor->devices.memory == LIB_NULL || access->AccessSize == 0u ||
        access->AccessSize > sizeof(access->Data) ||
        access->GpaAddress > LIB_UINT32_MAX - (access->AccessSize - 1u))
        return E_INVALIDARG;
    if (!access->Direction) whp_complete(call);
    call->status = executor->devices.memory(executor->owner,
        (lib_u32)access->GpaAddress, access->AccessSize,
        access->Direction ? LIB_TRUE : LIB_FALSE, access->Data);
    return call->status == LIB_STATUS_OK ? S_OK : E_FAIL;
}

static HRESULT CALLBACK whp_get(void *opaque, const WHV_REGISTER_NAME *names,
    UINT32 count, WHV_REGISTER_VALUE *values)
{
    whp_access *call = opaque;
    return WHvGetVirtualProcessorRegisters(call->executor->partition, 0u, names, count, values);
}

static HRESULT CALLBACK whp_set(void *opaque, const WHV_REGISTER_NAME *names,
    UINT32 count, const WHV_REGISTER_VALUE *values)
{
    whp_access *call = opaque;
    return WHvSetVirtualProcessorRegisters(call->executor->partition, 0u, names, count, values);
}

static HRESULT CALLBACK whp_translate(void *opaque, WHV_GUEST_VIRTUAL_ADDRESS address,
    WHV_TRANSLATE_GVA_FLAGS flags, WHV_TRANSLATE_GVA_RESULT_CODE *code,
    WHV_GUEST_PHYSICAL_ADDRESS *physical)
{
    whp_access *call = opaque;
    WHV_TRANSLATE_GVA_RESULT result = {0};
    HRESULT hr = WHvTranslateGva(call->executor->partition, 0u, address, flags,
        &result, physical);

    *code = result.ResultCode;
    return hr;
}

static lib_status whp_transfer(x86_core_executor *executor, const WHV_RUN_VP_EXIT_CONTEXT *event)
{
    whp_access call = {.executor = executor, .status = LIB_STATUS_OK};
    WHV_EMULATOR_STATUS result = {0};
    HRESULT hr;

    if (event->ExitReason == WHvRunVpExitReasonX64IoPortAccess) {
        if (executor->ports.transfer == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
        call.io = &event->IoPortAccess;
        hr = WHvEmulatorTryIoEmulation(executor->emulator, &call,
            &event->VpContext, call.io, &result);
        whp_complete(&call);
    } else {
        if (executor->devices.memory == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
        hr = WHvEmulatorTryMmioEmulation(executor->emulator, &call,
            &event->VpContext, &event->MemoryAccess, &result);
    }
    if (call.status != LIB_STATUS_OK) return call.status;
    if (FAILED(hr)) return LIB_STATUS_IO_ERROR;
    return result.EmulationSuccessful ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

/* Dirty queries must never span a hole. Only lend one fixed contiguous
 * parity bank, with identity decoding and no write observers. */
static lib_status whp_track(x86_core_region *bank, const x86_core_region *region)
{
    x86_core_region page = x86_core_memory_map_page(region->parity_map, region->address);
    if (page.parity_map == LIB_NULL || page.backing != region->backing ||
        page.bytes != region->bytes) return LIB_STATUS_INVALID_ARGUMENT;
    if (bank->bytes == 0u) *bank = page;
    else if (bank->parity_map == page.parity_map &&
        bank->address + bank->bytes == page.address) bank->bytes += page.bytes;
    else return LIB_STATUS_UNSUPPORTED;
    return LIB_STATUS_OK;
}

static lib_status whp_sync_parity(x86_core_executor *executor)
{
    const x86_core_region *bank = &executor->tracked;
    lib_u64 bitmap[4];
    const lib_u64 page = 4096u;
    const lib_u64 capacity = sizeof(bitmap) * 8u * page;

    for (lib_u64 offset = 0u; offset < bank->bytes; offset += capacity) {
        const lib_u64 start = bank->address + offset;
        const lib_u64 left = bank->bytes - offset;
        const lib_u64 bytes = left < capacity ? left : capacity;
        const lib_u32 words = (lib_u32)((bytes / page + 63u) / 64u);
        if (FAILED(WHvQueryGpaRangeDirtyBitmap(executor->partition, start, bytes,
                bitmap, words * sizeof(*bitmap)))) return LIB_STATUS_IO_ERROR;
        for (lib_u32 i = 0u; i < words; ++i) {
            lib_u64 address = start + i * 64u * page;
            for (lib_u64 bits = bitmap[i]; bits != 0u; bits >>= 1u, address += page)
                if ((bits & 1u) != 0u)
                    x86_core_memory_map_sync_parity(bank->parity_map,
                        (lib_u32)address, (lib_size)page);
        }
    }
    return LIB_STATUS_OK;
}

static lib_status whp_setup(x86_core_executor *executor, const x86_core_plan *plan)
{
    const lib_u32 count = 1u;

    if (FAILED(WHvSetPartitionProperty(executor->partition,
            WHvPartitionPropertyCodeProcessorCount, &count, sizeof(count))) ||
        FAILED(WHvSetupPartition(executor->partition))) return LIB_STATUS_IO_ERROR;
    for (lib_size i = 0u; i < plan->count; ++i) {
        const x86_core_region *region = &plan->regions[i];
        if (region->parity_map != LIB_NULL) {
            lib_status status = whp_track(&executor->tracked, region);
            if (status != LIB_STATUS_OK) return status;
        }
        lib_status status = whp_map(executor->partition, region);
        if (status != LIB_STATUS_OK) return status;
    }
    executor->devices = plan->devices;
    if (plan->devices.memory != LIB_NULL || plan->ports.transfer != LIB_NULL) {
        const WHV_EMULATOR_CALLBACKS callbacks = {
            sizeof(callbacks), 0u, whp_port, whp_memory, whp_get, whp_set, whp_translate
        };
        if (FAILED(WHvEmulatorCreateEmulator(&callbacks, &executor->emulator)))
            return LIB_STATUS_IO_ERROR;
    }
    executor->cs = plan->cs;
    executor->ip = plan->ip;
    executor->owner = plan->owner;
    executor->ports = plan->ports;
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

static lib_status whp_interrupt(x86_core_executor *executor)
{
    const WHV_REGISTER_NAME names[] = {WHvX64RegisterRflags,
        WHvRegisterPendingInterruption, WHvRegisterInterruptState};
    WHV_REGISTER_VALUE values[3] = {0};
    lib_u8 vector;

    if (executor->devices.interrupt_pending == LIB_NULL ||
        !executor->devices.interrupt_pending(executor->owner)) return LIB_STATUS_OK;
    if (FAILED(WHvGetVirtualProcessorRegisters(executor->partition, 0u, names, 3u, values)))
        return LIB_STATUS_IO_ERROR;
    if (values[1].PendingInterruption.InterruptionPending) return LIB_STATUS_OK;
    if (!(values[0].Reg64 & 0x200u) || values[2].InterruptState.InterruptShadow) {
        const WHV_REGISTER_NAME window = WHvX64RegisterDeliverabilityNotifications;
        WHV_REGISTER_VALUE request = {0};
        request.DeliverabilityNotifications.InterruptNotification = 1u;
        return FAILED(WHvSetVirtualProcessorRegisters(executor->partition, 0u,
            &window, 1u, &request)) ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
    }
    lib_status status = executor->devices.acknowledge_interrupt(executor->owner, &vector);
    if (status != LIB_STATUS_OK) return status;
    values[1].PendingInterruption.InterruptionPending = 1u;
    values[1].PendingInterruption.InterruptionVector = vector;
    return FAILED(WHvSetVirtualProcessorRegisters(executor->partition, 0u,
        names + 1, 1u, values + 1)) ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}

lib_status x86_core_executor_run(x86_core_executor *executor, x86_core_exit *out)
{
    WHV_RUN_VP_EXIT_CONTEXT event;
    lib_status status;
    x86_core_exit reason;

    if (executor == LIB_NULL || out == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (!executor->runnable) return LIB_STATUS_INVALID_STATE;
    executor->runnable = LIB_FALSE;
    status = whp_interrupt(executor);
    if (status != LIB_STATUS_OK) return status;
    if (FAILED(WHvRunVirtualProcessor(executor->partition, 0u, &event, sizeof(event))))
        return LIB_STATUS_IO_ERROR;
    if (executor->tracked.bytes != 0u) {
        status = whp_sync_parity(executor);
        if (status != LIB_STATUS_OK) return status;
    }
    switch (event.ExitReason) {
    case WHvRunVpExitReasonX64IoPortAccess:
    case WHvRunVpExitReasonMemoryAccess:
        status = whp_transfer(executor, &event);
        reason = X86_CORE_EXIT_TRANSFER;
        break;
    case WHvRunVpExitReasonX64InterruptWindow:
        reason = X86_CORE_EXIT_INTERRUPT_WINDOW;
        break;
    case WHvRunVpExitReasonX64Halt:
        reason = (event.VpContext.Rflags & 0x200u) != 0u ?
            X86_CORE_EXIT_HALT : X86_CORE_EXIT_HALT_MASKED;
        break;
    case WHvRunVpExitReasonCanceled:
        reason = X86_CORE_EXIT_CANCELLED;
        break;
    default:
        return LIB_STATUS_UNSUPPORTED;
    }
    if (status != LIB_STATUS_OK) return status;
    *out = reason;
    executor->runnable = LIB_TRUE;
    return LIB_STATUS_OK;
}

lib_status x86_core_executor_cancel(x86_core_executor *executor)
{
    if (executor == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return FAILED(WHvCancelRunVirtualProcessor(executor->partition, 0u, 0u)) ?
        LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}
