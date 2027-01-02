#include "lib/types/atomic_interface.h"
#include "lib/types/memory_interface.h"
#include "x86-core-whp/management.h"
#include "x86-core-whp/scalar.h"
#include "x86-core-whp/observation.h"
#include "x86-core-whp/population.h"
#include "x86-core-base/machine/memory_map_interface.h"
#include "x86-core-base/machine/clock_interface.h"
#include "lib/types/win32/clock_interface.h"
#include "lib/types/win32/scalar_interface.h"
#include "lib/types/win32/sync_interface.h"
#include "lib/types/win32/window_interface.h"
#include <winhvplatform.h>
#include <winhvemulation.h>

lib_u32 x86_core_base_machine_execution_capabilities(void)
{
    WHV_CAPABILITY_FEATURES features = {0};
    const lib_bool apic = SUCCEEDED(WHvGetCapability(WHvCapabilityCodeFeatures,
        &features, sizeof(features), LIB_NULL)) && features.LocalApicEmulation;
    return (apic ? X86_CORE_BASE_MACHINE_CAP_LOCAL_APIC : 0u) |
        X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE | X86_CORE_BASE_MACHINE_CAP_SXLV_EXTERNAL_SMI |
        X86_CORE_BASE_MACHINE_CAP_STOP_CLOCK | X86_CORE_BASE_MACHINE_CAP_SX_EXTERNAL_SMI |
        X86_CORE_BASE_MACHINE_CAP_POLL_INTERVAL;
}

/* A HLT exit leaves RIP after the instruction. WHP does not retain
 * that wait for the next entry. Only an injected wake may release it. */
typedef enum x86_core_whp_readiness {
    X86_CORE_WHP_UNAVAILABLE, X86_CORE_WHP_READY, X86_CORE_WHP_HALTED, X86_CORE_WHP_HALTED_MASKED
} x86_core_whp_readiness;

struct x86_core_base_executor {
    WHV_PARTITION_HANDLE partition;
    HRESULT (LIB_WIN32_WINAPI *advise)(WHV_PARTITION_HANDLE, const WHV_MEMORY_RANGE_ENTRY *,
        UINT32, WHV_ADVISE_GPA_RANGE_CODE, const void *, UINT32);
    x86_core_whp_population population;
    lib_u16 cs;
    lib_u16 ip;
    lib_u32 cs_base;
    const x86_core_base_machine_interrupt_source *interrupts;
    PTP_TIMER timer;
    lib_win32_srwlock timer_lock;
    lib_u64 active_until;
    lib_u64 armed_until;
    x86_core_base_machine_clock_domain service_clock;
    lib_bool observe_input_repeats;
    lib_bool previous_input;
    lib_u64 input_ip;
    lib_u64 input_base;
    lib_u16 input_selector;
    lib_u16 input_port;
    lib_u8 input_width;
    lib_status timer_status;
    lib_bool window_requested;
    lib_bool debug_event;
    lib_bool local_apic;
    lib_bool nmi;
    void *owner;
    x86_core_base_port_bus ports;
    x86_core_base_devices devices;
    WHV_EMULATOR_HANDLE emulator;
    x86_core_base_machine_memory_map *memory;
    lib_u64 revision;
    x86_core_base_region *regions;
    lib_size count;
    lib_size capacity;
    lib_size first_parity;
    x86_core_base_region observed;
    lib_bool tracking_unavailable;
    lib_bool created;
    x86_core_whp_readiness readiness;
    x86_core_base_cpu_state cursor;
    lib_bool cursor_valid;
    x86_core_whp_management management;
    x86_core_whp_store store;
};

/* Sample on existing VP grants at most 32 times per second. */
static void x86_core_whp_pressure(x86_core_base_executor *executor, lib_u64 now)
{
    x86_core_whp_population *state = &executor->population;
    struct WHV_PROCESSOR_INTERCEPT_COUNTERS counters;
    if (FAILED(WHvGetVirtualProcessorCounters(executor->partition, 0u,
            WHvProcessorCounterSetIntercepts, &counters, sizeof(counters), LIB_NULL))) {
        state->due = LIB_UINT64_MAX;
        return;
    }
    x86_core_whp_population_sample(state, now, executor->service_clock.denominator,
        counters.NestedPageFaultIntercepts.Time100ns);
}

/* Walk the current loans, never a saved pointer. The map builder has
 * already removed explicit aliases. Skip folded address lines too. */
static void x86_core_whp_populate(x86_core_base_executor *executor, lib_u32 budget_us, lib_u64 now)
{
    x86_core_whp_population *state = &executor->population;
    const lib_u64 window = executor->service_clock.denominator / 32u;
    if (state->refresh || state->cursor == LIB_UINT64_MAX) {
        if (now - state->sample >= window) x86_core_whp_pressure(executor, now);
        if (state->due > now) return;
        if (state->cursor == LIB_UINT64_MAX) {
            state->due = state->sample + window;
            return;
        }
    }
    if (x86_core_base_machine_memory_map_mask(executor->memory)) return;
    const x86_core_base_region ram = x86_core_base_machine_memory_map_storage(executor->memory);
    WHV_MEMORY_RANGE_ENTRY range = {0};
    for (lib_size i = 0u; i < executor->count; ++i) {
        const x86_core_base_region *region = &executor->regions[i];
        if (state->cursor < region->address) state->cursor = region->address;
        range.SizeInBytes = x86_core_whp_population_slice(&ram, region, state->cursor, budget_us);
        if (range.SizeInBytes) break;
    }
    if (!range.SizeInBytes) {
        state->cursor = LIB_UINT64_MAX;
        if (state->refresh) state->due = LIB_UINT64_MAX;
        return;
    }
    range.GuestAddress = state->cursor;
    const WHV_ADVISE_GPA_RANGE_POPULATE options = {.AccessType = WHvMemoryAccessWrite};
    const HRESULT result = executor->advise(executor->partition, &range, 1u, WHvAdviseGpaRangeCodePopulate,
        &options, sizeof(options));
    if (FAILED(result)) state->due = LIB_UINT64_MAX;
    state->cursor += range.SizeInBytes;
}

/* Only an active Machine grant lends time to the optional hint.
 * Charge elapsed work even if a wake arrives during the host call. */
static lib_u32 x86_core_whp_prepare(x86_core_base_executor *executor, lib_u32 budget_us,
    const lib_atomic_i32 *yield_budget, lib_u64 start)
{
    x86_core_whp_population *state = &executor->population;
    if (!x86_core_whp_population_due(state, start) || !executor->advise ||
        budget_us < X86_CORE_WHP_POPULATION_MIN_US || !yield_budget ||
        lib_atomic_i32_load_explicit(yield_budget, LIB_MEMORY_ORDER_ACQUIRE) ||
        executor->management.active || executor->window_requested || executor->debug_event)
        return budget_us;
    lib_win32_counter before, after;
    lib_win32_query_performance_counter(&before);
    const lib_u64 frequency = executor->service_clock.denominator;
    const lib_u64 used = ((before.QuadPart - start) * 1000000u + frequency - 1u) / frequency;
    if (used + X86_CORE_WHP_POPULATION_MIN_US > budget_us) return budget_us;
    x86_core_whp_populate(executor, budget_us - (lib_u32)used, before.QuadPart);
    lib_win32_query_performance_counter(&after);
    const lib_u64 cost = after.QuadPart - before.QuadPart;
    /* Initial mapping replaces eager population. Leave at least an
     * equal interval for execution. Speculative refresh has only the
     * one-eighth share that qualified it. */
    if (state->due <= (lib_u64)before.QuadPart)
        state->due = after.QuadPart + (state->refresh ? 7u : 1u) * cost;
    const lib_u64 elapsed = ((after.QuadPart - start) * 1000000u + frequency - 1u) / frequency;
    return elapsed < budget_us ? budget_us - (lib_u32)elapsed : 0u;
}

static lib_status x86_core_whp_map(x86_core_base_executor *executor,
    const x86_core_base_region *region)
{
    WHV_MAP_GPA_RANGE_FLAGS flags = WHvMapGpaRangeFlagRead | WHvMapGpaRangeFlagExecute;

    if (region->writable) flags |= WHvMapGpaRangeFlagWrite;
    if (region->track_dirty && !executor->tracking_unavailable) {
        if (SUCCEEDED(WHvMapGpaRange(executor->partition, lib_uptr_to_pointer(region->backing),
                region->address, region->bytes, flags | WHvMapGpaRangeFlagTrackDirtyPages)))
            return LIB_STATUS_OK;
        /* Optional observation must never prevent an ordinary RAM loan. */
        executor->tracking_unavailable = LIB_TRUE;
    }
    if (region->parity_map != LIB_NULL) flags |= WHvMapGpaRangeFlagTrackDirtyPages;
    if (FAILED(WHvMapGpaRange(executor->partition, lib_uptr_to_pointer(region->backing),
        region->address, region->bytes, flags))) return LIB_STATUS_IO_ERROR;
    return LIB_STATUS_OK;
}

/* Consume the front of an old run only after its pages were withdrawn
 * or incorporated in the accepted prefix. All remaining entries describe
 * live mappings, including after an allocation or host failure. */
static void x86_core_whp_consume(x86_core_base_executor *executor, lib_size index, lib_u64 bytes)
{
    x86_core_base_region *old = &executor->regions[index];
    if (bytes == old->bytes) {
        --executor->count;
        lib_memory_move(old, old + 1, (executor->count - index) * sizeof(*old));
    } else {
        old->address += (lib_u32)bytes;
        old->backing += (lib_uptr)bytes;
        old->bytes -= bytes;
    }
}

static lib_status x86_core_whp_discard(x86_core_base_executor *executor, lib_size index, lib_u64 bytes)
{
    if (FAILED(WHvUnmapGpaRange(executor->partition, executor->regions[index].address, bytes)))
        return LIB_STATUS_IO_ERROR;
    x86_core_whp_consume(executor, index, bytes);
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_update(x86_core_base_executor *executor, lib_size index,
    const x86_core_base_region *region)
{
    const lib_u64 end = region->bytes == 0u ? (lib_u64)LIB_UINT32_MAX + 1u :
        region->address + region->bytes;
    lib_u64 cursor = region->bytes == 0u ? end : region->address;

    /* Walk both views in GPA order. The completed prefix occupies one
     * slot even when the new run spans many old mappings and holes. */
    for (;;) {
        const lib_bool started = cursor > region->address && region->bytes != 0u;
        const lib_size next = started ? index + 1u : index;
        x86_core_base_region *old = next < executor->count ? &executor->regions[next] : LIB_NULL;
        if (old != LIB_NULL && old->address < cursor) {
            const lib_u64 gap = cursor - old->address;
            const lib_u64 discard = gap < old->bytes ? gap : old->bytes;
            const lib_status status = x86_core_whp_discard(executor, next, discard);
            if (status != LIB_STATUS_OK) return status;
            continue;
        }
        if (cursor == end) return LIB_STATUS_OK;

        x86_core_base_region part = *region;
        part.address = (lib_u32)cursor;
        part.backing += (lib_uptr)(cursor - region->address);
        part.bytes = end - cursor;
        const lib_bool covered = old != LIB_NULL && old->address == cursor;
        if (covered) {
            if (old->bytes < part.bytes) part.bytes = old->bytes;
            if (old->backing != part.backing || old->writable != part.writable ||
                old->parity_map != part.parity_map || old->track_dirty != part.track_dirty) {
                const lib_status status = x86_core_whp_discard(executor, next, part.bytes);
                if (status != LIB_STATUS_OK) return status;
                continue;
            }
            if (!started && old->bytes == part.bytes) {
                cursor += part.bytes;
                continue;
            }
        } else if (old != LIB_NULL && old->address < end) {
            part.bytes = old->address - cursor;
        }

        if (!started && executor->count == executor->capacity) {
            const lib_size size = executor->count == 0u ? 8u : executor->count * 2u;
            x86_core_base_region *ranges = lib_reallocate(executor->regions, size * sizeof(part));
            if (ranges == LIB_NULL) return LIB_STATUS_NO_MEMORY;
            executor->regions = ranges;
            executor->capacity = size;
        }
        if (covered) {
            x86_core_whp_consume(executor, next, part.bytes);
        } else {
            const lib_status status = x86_core_whp_map(executor, &part);
            if (status != LIB_STATUS_OK) return status;
        }
        x86_core_base_region *run = &executor->regions[index];
        if (started) {
            run->bytes += part.bytes;
        } else {
            lib_memory_move(run + 1, run, (executor->count - index) * sizeof(*run));
            *run = part;
            ++executor->count;
        }
        cursor += part.bytes;
    }
}

static lib_status x86_core_whp_refresh(x86_core_base_executor *executor)
{
    const lib_u64 revision = x86_core_base_machine_memory_map_revision(executor->memory);
    lib_u64 cursor = 0u;

    if (revision == 0u) return LIB_STATUS_INVALID_STATE;
    x86_core_whp_management *management = &executor->management;
    const lib_bool private_window = management->active && management->input->physical == LIB_NULL;
    if (private_window) {
        lib_bool changed;
        lib_status status = x86_core_whp_management_window(management, &changed);
        if (status != LIB_STATUS_OK) return status;
        if (changed) executor->revision = 0u;
    }
    if (executor->revision == revision) return LIB_STATUS_OK;
    executor->observed.bytes = 0u;
    lib_memory_set(executor->store.proofs, 0, sizeof(executor->store.proofs));
    executor->store.remaining = 0u;
    for (lib_size index = 0u; ; ++index) {
        x86_core_base_region region = x86_core_base_machine_memory_map_next(executor->memory, cursor);
        /* The management window replaces a contiguous, plain RAM span.
         * Split the ordinary run at each boundary. The normal diff then
         * removes all stale pages before installing a changed bank. */
        if (private_window && cursor <= management->window.address) {
            const x86_core_base_region *window = &management->window;
            if (region.bytes == 0u || region.address > window->address)
                return LIB_STATUS_UNSUPPORTED;
            if (region.address == window->address) {
                if (!region.writable || region.parity_map || region.track_dirty || region.bytes < window->bytes)
                    return LIB_STATUS_UNSUPPORTED;
                region = *window;
            } else if (region.address + region.bytes > window->address) {
                region.bytes = window->address - region.address;
            }
        }
        if (region.bytes != 0u && !x86_core_base_region_valid(&region)) return LIB_STATUS_INVALID_STATE;
        lib_status status = x86_core_whp_update(executor, index, &region);
        if (status != LIB_STATUS_OK) return status;
        if (region.bytes == 0u) break;
        cursor = region.address + region.bytes;
    }
    /* Rebuild this bound only when the GPA layout changes. */
    executor->first_parity = 0u;
    while (executor->first_parity < executor->count &&
        executor->regions[executor->first_parity].parity_map == LIB_NULL)
        ++executor->first_parity;
    executor->revision = revision;
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_remove_processor(x86_core_base_executor *executor)
{
    executor->readiness = X86_CORE_WHP_UNAVAILABLE;
    if (!executor->created) return LIB_STATUS_OK;
    /* The owner has joined run. No idle callback can rearm. Drain even
     * on a failed deletion so a retry cannot inherit a pending kick. */
    SetThreadpoolTimer(executor->timer, LIB_NULL, 0u, 0u);
    WaitForThreadpoolTimerCallbacks(executor->timer, LIB_TRUE);
    executor->armed_until = 0u;
    if (FAILED(WHvDeleteVirtualProcessor(executor->partition, 0u)))
        return LIB_STATUS_IO_ERROR;
    if (executor->management.active) {
        x86_core_whp_management_release(&executor->management);
        executor->revision = 0u;
    }
    executor->created = LIB_FALSE;
    return LIB_STATUS_OK;
}

lib_status x86_core_base_executor_reset(x86_core_base_executor *executor)
{
    const WHV_REGISTER_NAME names[] = {WHvX64RegisterCs, WHvX64RegisterRip};
    WHV_REGISTER_VALUE values[2] = {0};
    lib_status status;

    if (executor == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    executor->observed.bytes = 0u;
    /* Recreate all architectural and hidden state, including the x87 stack. */
    status = x86_core_whp_remove_processor(executor);
    if (status != LIB_STATUS_OK) return status;
    if (executor->management.input != LIB_NULL) {
        executor->management.smbase = X86_CORE_BASE_SX_RESET_BASE;
        executor->management.tr6 = 0u;
        executor->management.tr7 = 0u;
        executor->management.io_valid = LIB_FALSE;
        const lib_u64 disabled = 0u;
        if (FAILED(WHvSetPartitionProperty(executor->partition,
                WHvPartitionPropertyCodeExceptionExitBitmap, &disabled, sizeof(disabled))))
            return LIB_STATUS_UNSUPPORTED;
    }
    executor->debug_event = LIB_FALSE;
    lib_memory_set(executor->store.proofs, 0, sizeof(executor->store.proofs));
    lib_memory_set(executor->store.origin, 0, sizeof(executor->store.origin));
    lib_memory_set(executor->store.recent, 0, sizeof(executor->store.recent));
    executor->store.partial = LIB_FALSE;
    executor->store.dirty = LIB_FALSE;
    if (FAILED(WHvCreateVirtualProcessor(executor->partition, 0u, 0u)))
        return LIB_STATUS_IO_ERROR;
    executor->created = LIB_TRUE;
    executor->population = (x86_core_whp_population){0};
    executor->store.remaining = 0u;
    executor->cursor_valid = LIB_FALSE;
    executor->window_requested = LIB_FALSE;
    executor->previous_input = LIB_FALSE;
    x86_core_base_machine_clock_domain_reset(&executor->service_clock);
    executor->nmi = LIB_FALSE;
    values[0].Segment.Selector = executor->cs;
    values[0].Segment.Base = executor->cs_base;
    values[0].Segment.Limit = LIB_UINT16_MAX;
    values[0].Segment.Attributes = 0x9bu;
    values[1].Reg64 = executor->ip;
    if (FAILED(WHvSetVirtualProcessorRegisters(executor->partition, 0u, names, 2u, values)))
        return LIB_STATUS_IO_ERROR;
    executor->readiness = X86_CORE_WHP_READY;
    return LIB_STATUS_OK;
}

lib_status x86_core_base_executor_destroy(x86_core_base_executor *executor)
{
    lib_status status;

    if (executor == LIB_NULL) return LIB_STATUS_OK;
    status = x86_core_whp_remove_processor(executor);
    if (status != LIB_STATUS_OK) return status;
    if (executor->emulator != LIB_NULL) {
        if (FAILED(WHvEmulatorDestroyEmulator(executor->emulator))) return LIB_STATUS_IO_ERROR;
        executor->emulator = LIB_NULL;
    }
    /* Partition deletion releases its entire GPA map before the owner
     * can reclaim any of the lent backing pages. */
    if (FAILED(WHvDeletePartition(executor->partition))) return LIB_STATUS_IO_ERROR;
    lib_release(executor->regions);
    if (executor->timer != LIB_NULL) CloseThreadpoolTimer(executor->timer);
    lib_release(executor);
    return LIB_STATUS_OK;
}

/* A native emulation call is synchronous. Preserve the device error
 * across its HRESULT boundary without keeping per-exit state in the VP. */
typedef struct x86_core_whp_access {
    x86_core_base_executor *executor;
    lib_status status;
    const WHV_X64_IO_PORT_ACCESS_CONTEXT *io;
    const WHV_RUN_VP_EXIT_CONTEXT *event;
    lib_bool accepted;
    lib_u32 *segment_pages;
} x86_core_whp_access;

/* REP may invoke several port callbacks in one native instruction.
 * Complete each accepted operand before admitting the next one. */
static void x86_core_whp_complete(x86_core_whp_access *call)
{
    if (!call->accepted) return;
    const WHV_X64_IO_PORT_ACCESS_CONTEXT *io = call->io;
    x86_core_base_executor *executor = call->executor;
    executor->ports.complete(executor->owner, io->PortNumber,
        io->AccessInfo.AccessSize, io->AccessInfo.IsWrite ? LIB_TRUE : LIB_FALSE);
    call->accepted = LIB_FALSE;
}

static HRESULT LIB_WIN32_CALLBACK x86_core_whp_port(void *opaque, WHV_EMULATOR_IO_ACCESS_INFO *access)
{
    x86_core_whp_access *call = opaque;
    x86_core_base_executor *executor = call->executor;

    if (call->io == LIB_NULL || call->status != LIB_STATUS_OK) return E_FAIL;
    x86_core_whp_complete(call);
    call->status = executor->ports.transfer(executor->owner, access->Port,
        (lib_u8)access->AccessSize, access->Direction ? LIB_TRUE : LIB_FALSE, &access->Data);
    call->accepted = call->status == LIB_STATUS_OK;
    return call->accepted ? S_OK : E_FAIL;
}

static HRESULT LIB_WIN32_CALLBACK x86_core_whp_memory(void *opaque, WHV_EMULATOR_MEMORY_ACCESS_INFO *access)
{
    x86_core_whp_access *call = opaque;
    x86_core_base_executor *executor = call->executor;

    if (call->status != LIB_STATUS_OK) return E_FAIL;
    if (executor->devices.memory == LIB_NULL || access->AccessSize == 0u ||
        access->AccessSize > sizeof(access->Data) ||
        access->GpaAddress > LIB_UINT32_MAX - (access->AccessSize - 1u))
        return E_INVALIDARG;
    if (!access->Direction) x86_core_whp_complete(call);
    call->status = executor->devices.memory(executor->owner,
        (lib_u32)access->GpaAddress, access->AccessSize,
        access->Direction ? LIB_TRUE : LIB_FALSE, access->Data);
    return call->status == LIB_STATUS_OK ? S_OK : E_FAIL;
}

static HRESULT LIB_WIN32_CALLBACK x86_core_whp_get(void *opaque, const WHV_REGISTER_NAME *names,
    UINT32 count, WHV_REGISTER_VALUE *values)
{
    x86_core_whp_access *call = opaque;
    HRESULT hr = WHvGetVirtualProcessorRegisters(call->executor->partition,
        0u, names, count, values);
    if (FAILED(hr) || call->segment_pages == LIB_NULL) return hr;

    /* The native instruction emulator rejects real-mode operands above
     * one MiB. Give each copied segment a disjoint 128 KiB slot, preserving
     * page offsets. A 64 KiB segment may span seventeen pages. */
    for (UINT32 i = 0u; i < count; ++i) {
        if (names[i] < WHvX64RegisterEs || names[i] > WHvX64RegisterGs) continue;
        WHV_X64_SEGMENT_REGISTER *segment = &values[i].Segment;
        const lib_u32 index = names[i] - WHvX64RegisterEs;
        if (segment->Limit != 0xffffu || segment->Base > 0xffff0u) return E_FAIL;
        call->segment_pages[index] = (lib_u32)segment->Base & ~0xfffu;
        segment->Base = (index << 17u) | (segment->Base & 0xfffu);
    }
    return S_OK;
}

static HRESULT LIB_WIN32_CALLBACK x86_core_whp_set(void *opaque, const WHV_REGISTER_NAME *names,
    UINT32 count, const WHV_REGISTER_VALUE *values)
{
    x86_core_whp_access *call = opaque;
    if (call->segment_pages != LIB_NULL) {
        for (UINT32 i = 0u; i < count; ++i)
            if (names[i] >= WHvX64RegisterEs && names[i] <= WHvX64RegisterGs)
                return E_FAIL;
    }
    if (call->io && call->accepted && call->executor->store.remaining &&
        (call->executor->store.scalar_port || call->executor->store.real_dx)) {
        x86_core_whp_store *store = &call->executor->store;
        if (!store->dirty && x86_core_whp_store_retire(store, call->event, names, count, values))
            return S_OK;
        if (x86_core_whp_store_flush(store, call->executor->partition) != LIB_STATUS_OK) return E_FAIL;
    }
    return WHvSetVirtualProcessorRegisters(call->executor->partition, 0u, names, count, values);
}

static HRESULT LIB_WIN32_CALLBACK x86_core_whp_translate(void *opaque, WHV_GUEST_VIRTUAL_ADDRESS address,
    WHV_TRANSLATE_GVA_FLAGS flags, WHV_TRANSLATE_GVA_RESULT_CODE *code,
    WHV_GUEST_PHYSICAL_ADDRESS *physical)
{
    x86_core_whp_access *call = opaque;
    WHV_TRANSLATE_GVA_RESULT result = {0};
    if (call->segment_pages != LIB_NULL) {
        /* Restore the original page for both data and instruction fetch. */
        const lib_u64 index = address >> 17u;
        const lib_u32 offset = (lib_u32)address & 0x1ffffu;
        if (index > WHvX64RegisterGs - WHvX64RegisterEs || offset > 0x10000u ||
            call->segment_pages[index] == LIB_UINT32_MAX) return E_FAIL;
        address = call->segment_pages[index] + offset;
    }
    /* Real mode has no page walk. The exit identifies the data page,
     * but the SDK can also ask for code, other pages or remapped data.
     * Keep those translations native and dispatch every device access. */
    const WHV_RUN_VP_EXIT_CONTEXT *event = call->event;
    if (call->io == LIB_NULL && !event->VpContext.ExecutionState.Cr0Pe &&
        call->segment_pages == LIB_NULL && address == (event->MemoryAccess.Gpa & ~(lib_u64)0xfffu) &&
        ((event->MemoryAccess.AccessInfo.AccessType == WHvMemoryAccessRead &&
            flags == (WHvTranslateGvaFlagValidateRead | WHvTranslateGvaFlagSetPageTableBits)) ||
         (event->MemoryAccess.AccessInfo.AccessType == WHvMemoryAccessWrite &&
            flags == (WHvTranslateGvaFlagValidateRead | WHvTranslateGvaFlagValidateWrite |
                WHvTranslateGvaFlagSetPageTableBits)))) {
        *physical = address;
        *code = WHvTranslateGvaResultSuccess;
        return S_OK;
    }
    HRESULT hr = WHvTranslateGva(call->executor->partition, 0u, address, flags,
        &result, physical);

    *code = result.ResultCode;
    return hr;
}

/* A direct transfer leaves CS unchanged. Keep its retired cursor for
 * the budget snapshot only until the next dispatch or reset. */
static void x86_core_whp_remember_transfer(x86_core_base_executor *executor, const WHV_VP_EXIT_CONTEXT *vp,
    lib_u32 ip)
{
    executor->cursor = (x86_core_base_cpu_state){vp->Cs.Selector, (lib_u32)vp->Cs.Base,
        ip, (lib_u32)vp->Rflags, LIB_FALSE};
    executor->cursor_valid = LIB_TRUE;
}

static lib_status x86_core_whp_string_word(x86_core_whp_access *call, lib_u32 address)
{
    const WHV_X64_IO_PORT_ACCESS_CONTEXT *io = call->io;
    x86_core_base_executor *ex = call->executor;
    const lib_u8 width = io->AccessInfo.AccessSize;
    const lib_bool write = io->AccessInfo.IsWrite;
    lib_u32 value = 0u;
    lib_status status;
    if (write) {
        status = ex->devices.memory(ex->owner, address, width, LIB_FALSE, (lib_u8 *)&value);
        if (status != LIB_STATUS_OK) return status;
    }
    status = ex->ports.transfer(ex->owner, io->PortNumber, width, write, &value);
    if (status != LIB_STATUS_OK) return status;
    if (!write) status = ex->devices.memory(ex->owner, address, width, LIB_TRUE, (lib_u8 *)&value);
    ex->ports.complete(ex->owner, io->PortNumber, width, write);
    return status;
}

/* The complete register update is ready before the first side effect.
 * A rejected operation is terminal. Never retry part of a stream in the SDK. */
static lib_status x86_core_whp_transfer_string(x86_core_whp_access *call, const x86_core_whp_string *plan)
{
    x86_core_base_executor *ex = call->executor;
    const lib_u8 width = plan->width;
    const lib_bool copied = plan->kind == X86_CORE_WHP_STRING_INS && width == 2u &&
        plan->step == width && ex->store.input_words &&
        ex->store.input_words(ex->owner, call->io->PortNumber, plan->target, plan->count);
    if (copied && plan->batch_input && ex->store.remaining && !ex->management.input &&
        x86_core_whp_store_input(&ex->store, ex->partition, plan->values[2].Reg32)) return LIB_STATUS_OK;
    lib_u32 source = plan->source, target = plan->target;
    for (lib_u32 i = 0u; !copied && i < plan->count; ++i) {
        lib_status status;
        if (call->io) {
            status = x86_core_whp_string_word(call, plan->kind == X86_CORE_WHP_STRING_INS ? target : source);
        } else {
            lib_u32 data = plan->value;
            if (plan->kind == X86_CORE_WHP_STRING_MOVS) {
                status = ex->devices.memory(ex->owner, source, width, LIB_FALSE, (lib_u8 *)&data);
                if (status != LIB_STATUS_OK) return status;
            }
            status = ex->devices.memory(ex->owner, target, width, LIB_TRUE, (lib_u8 *)&data);
        }
        if (status != LIB_STATUS_OK) return status;
        source += plan->step;
        target += plan->step;
    }
    if (plan->values[0].Reg32 == call->event->VpContext.Rip) {
        ex->store.remaining = 0u;
        ex->population.resume_string = LIB_TRUE;
    }
    if (FAILED(WHvSetVirtualProcessorRegisters(ex->partition, 0u, plan->ids,
            plan->used, plan->values))) return LIB_STATUS_IO_ERROR;
    x86_core_whp_remember_transfer(ex, &call->event->VpContext, plan->values[0].Reg32);
    return LIB_STATUS_OK;
}

enum { X86_CORE_WHP_PORT_TF = 0x100u, X86_CORE_WHP_PORT_RF = 0x10000u, X86_CORE_WHP_DEBUG_STEP = 0x4000u };

/* A native I/O exit is already past the instruction and I/O permission
 * checks, including the VM86 TSS bitmap. Do not extend this grant to
 * a second instruction. String operands retain their restart protocol. */
static lib_bool x86_core_whp_direct_port(const WHV_VP_EXIT_CONTEXT *vp,
    const WHV_X64_IO_PORT_ACCESS_CONTEXT *io)
{
    const lib_u8 bytes = io->AccessInfo.AccessSize;
    return !io->AccessInfo.StringOp &&
        (bytes == 1u || bytes == 2u || bytes == 4u) &&
        vp->InstructionLength && vp->Rip + vp->InstructionLength <= vp->Cs.Limit &&
        !vp->ExecutionState.EferLma;
}

static lib_u32 x86_core_whp_port_breakpoints(const WHV_X64_IO_PORT_ACCESS_CONTEXT *io,
    const WHV_REGISTER_VALUE *v)
{
    const lib_u32 dr7 = v[4].Reg32;
    if (!(v[5].Reg32 & 8u)) return 0u; /* CR4.DE */
    lib_u32 hits = 0u;
    for (lib_u32 i = 0u; i < 4u; ++i) {
        const lib_u32 control = dr7 >> (16u + i * 4u);
        if (!(dr7 & (3u << (2u * i))) || (control & 3u) != 2u) continue;
        const lib_u32 length[] = {1u, 2u, 8u, 4u};
        const lib_u32 start = v[i].Reg16;
        if (start < io->PortNumber + (lib_u32)io->AccessInfo.AccessSize &&
            io->PortNumber < start + length[(control >> 2u) & 3u])
            hits |= 1u << i;
    }
    return hits;
}

/* Prepare every fallible read before accepting the device operation.
 * Only consume the instruction shadow, never NMI masking or a queued
 * interruption. Queue a trap at the advanced IP, ahead of external IRQ. */
static lib_status x86_core_whp_port_events(x86_core_whp_access *call, WHV_REGISTER_NAME *ids,
    WHV_REGISTER_VALUE *values, UINT32 *count, lib_bool *trap)
{
    const WHV_VP_EXIT_CONTEXT *vp = &call->event->VpContext;
    WHV_PARTITION_HANDLE partition = call->executor->partition;
    if (vp->Rflags & X86_CORE_WHP_PORT_RF) {
        ids[*count] = WHvX64RegisterRflags;
        values[(*count)++] = (WHV_REGISTER_VALUE){.Reg64 = vp->Rflags & ~(lib_u64)X86_CORE_WHP_PORT_RF};
    }
    if (vp->ExecutionState.InterruptShadow) {
        ids[*count] = WHvRegisterInterruptState;
        if (FAILED(WHvGetVirtualProcessorRegisters(partition, 0u, ids + *count, 1u,
                values + *count))) return LIB_STATUS_IO_ERROR;
        values[(*count)++].InterruptState.InterruptShadow = 0u;
    }
    if (!(vp->Rflags & X86_CORE_WHP_PORT_TF) && !vp->ExecutionState.DebugActive) return LIB_STATUS_OK;
    const WHV_REGISTER_NAME debug[] = {WHvX64RegisterDr0, WHvX64RegisterDr1,
        WHvX64RegisterDr2, WHvX64RegisterDr3, WHvX64RegisterDr7, WHvX64RegisterCr4,
        WHvX64RegisterDr6, WHvRegisterPendingEvent};
    WHV_REGISTER_VALUE v[8];
    if (FAILED(WHvGetVirtualProcessorRegisters(partition, 0u, debug, 8u, v)))
        return LIB_STATUS_IO_ERROR;
    lib_u32 cause = x86_core_whp_port_breakpoints(call->io, v);
    if (vp->Rflags & X86_CORE_WHP_PORT_TF) cause |= X86_CORE_WHP_DEBUG_STEP;
    if (!cause) return LIB_STATUS_OK;
    if (v[7].ExceptionEvent.EventPending) return LIB_STATUS_INVALID_STATE;
    ids[*count] = WHvX64RegisterDr6;
    values[(*count)++] = (WHV_REGISTER_VALUE){.Reg64 = (v[6].Reg64 & ~(lib_u64)0x200fu) | cause};
    ids[*count] = WHvRegisterPendingEvent;
    WHV_REGISTER_VALUE *event = &values[(*count)++];
    *event = (WHV_REGISTER_VALUE){0};
    event->ExceptionEvent.EventPending = 1u;
    event->ExceptionEvent.EventType = WHvX64PendingEventException;
    event->ExceptionEvent.Vector = 1u;
    *trap = LIB_TRUE;
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_scalar_port(x86_core_whp_access *call)
{
    const WHV_X64_IO_PORT_ACCESS_CONTEXT *io = call->io;
    const WHV_VP_EXIT_CONTEXT *vp = &call->event->VpContext;
    const lib_u8 bytes = io->AccessInfo.AccessSize;
    const lib_bool write = io->AccessInfo.IsWrite;
    x86_core_base_executor *executor = call->executor;
    /* Only submitted slots need values. Keep event storage off the
     * ordinary one- or two-register retirement path. */
    WHV_REGISTER_NAME ids[6];
    WHV_REGISTER_VALUE values[6];
    ids[0] = WHvX64RegisterRip;
    if (!write) ids[1] = WHvX64RegisterRax;
    UINT32 count = write ? 1u : 2u;
    lib_bool trap = LIB_FALSE;
    if (vp->ExecutionState.DebugActive || vp->ExecutionState.InterruptShadow ||
        (vp->Rflags & (X86_CORE_WHP_PORT_TF | X86_CORE_WHP_PORT_RF))) {
        lib_status prepared = x86_core_whp_port_events(call, ids, values, &count, &trap);
        if (prepared != LIB_STATUS_OK) return prepared;
    }
    lib_u32 data = write ? x86_core_whp_scalar_field((lib_u32)io->Rax, LIB_FALSE, bytes) : 0u;
    lib_status status = executor->ports.transfer(executor->owner, io->PortNumber, bytes, write, &data);
    if (status != LIB_STATUS_OK) return status;

    values[0] = (WHV_REGISTER_VALUE){.Reg64 = vp->Rip + vp->InstructionLength};
    if (!write) {
        values[1] = (WHV_REGISTER_VALUE){.Reg64 = io->Rax};
        x86_core_whp_scalar_write(&values[1], 0u, bytes, data);
    }
    call->accepted = LIB_TRUE;
    HRESULT hr = x86_core_whp_set(call, ids, count, values);
    if (SUCCEEDED(hr) && !executor->store.dirty && !trap &&
        !(vp->Rflags & (X86_CORE_WHP_PORT_TF | X86_CORE_WHP_PORT_RF)) && !vp->ExecutionState.DebugActive)
        x86_core_whp_remember_transfer(executor, vp, values[0].Reg32);
    executor->debug_event = trap;
    x86_core_whp_complete(call);
    return FAILED(hr) ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}

static lib_status x86_core_whp_transfer_move(x86_core_base_executor *executor,
    const WHV_RUN_VP_EXIT_CONTEXT *event, x86_core_whp_operand *op)
{
    x86_core_whp_store *s = &executor->store;
    lib_status status = executor->devices.memory(executor->owner, (lib_u32)event->MemoryAccess.Gpa,
        op->bytes, op->write, (lib_u8 *)&op->value);
    if (status != LIB_STATUS_OK) return status;
    if (!op->write) x86_core_whp_scalar_result(s->registers, op, op->value);
    if (s->remaining) {
        x86_core_whp_store_commit(s);
        return LIB_STATUS_OK;
    }
    const lib_u8 reg = op->bytes == 1u ? op->reg & 3u : op->reg;
    const WHV_REGISTER_NAME ids[] = {WHvX64RegisterRip, (WHV_REGISTER_NAME)(WHvX64RegisterRax + reg)};
    const WHV_REGISTER_VALUE v[] = {s->registers[X86_CORE_WHP_IP], s->registers[reg]};
    if (FAILED(WHvSetVirtualProcessorRegisters(executor->partition, 0u, ids,
            op->write ? 1u : 2u, v))) return LIB_STATUS_IO_ERROR;
    x86_core_whp_remember_transfer(executor, &event->VpContext, v[0].Reg32);
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_transfer(x86_core_base_executor *executor, const WHV_RUN_VP_EXIT_CONTEXT *event)
{
    x86_core_whp_access call = {.event = event, .executor = executor, .status = LIB_STATUS_OK};
    WHV_EMULATOR_STATUS result = {0};
    HRESULT hr;

    if (event->ExitReason == WHvRunVpExitReasonX64IoPortAccess) {
        if (executor->ports.transfer == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
        call.io = &event->IoPortAccess;
        if (x86_core_whp_direct_port(&event->VpContext, call.io)) return x86_core_whp_scalar_port(&call);
        x86_core_whp_string stream;
        if (executor->devices.memory && x86_core_whp_prepare_transfer(&executor->store,
                executor->partition, event, LIB_NULL, &stream)) return x86_core_whp_transfer_string(&call, &stream);
        hr = WHvEmulatorTryIoEmulation(executor->emulator, &call,
            &event->VpContext, call.io, &result);
        x86_core_whp_complete(&call);
    } else {
        if (executor->devices.memory == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
        x86_core_whp_operand move = {0};
        x86_core_whp_string stream;
        if (x86_core_whp_prepare_transfer(&executor->store, executor->partition, event, &move, &stream)) {
            if (move.bytes) return x86_core_whp_transfer_move(executor, event, &move);
            return x86_core_whp_transfer_string(&call, &stream);
        }
        lib_u32 pages[WHvX64RegisterGs - WHvX64RegisterEs + 1];
        if (!event->VpContext.ExecutionState.Cr0Pe && event->MemoryAccess.Gpa >= 0x100000u) {
            lib_memory_set(pages, 0xff, sizeof(pages));
            call.segment_pages = pages;
        }
        hr = WHvEmulatorTryMmioEmulation(executor->emulator, &call,
            &event->VpContext, &event->MemoryAccess, &result);
    }
    if (call.status != LIB_STATUS_OK) return call.status;
    if (FAILED(hr)) return LIB_STATUS_IO_ERROR;
    return result.EmulationSuccessful ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

/* Never query across a hole. Consume every word, even on the first
 * observation. Parity and optional owner observation use disjoint pages. */
static lib_status x86_core_whp_consume_dirty(x86_core_base_executor *executor,
    const x86_core_base_region *bank, lib_bool *clean)
{
    lib_u64 bitmap[32];
    const lib_u64 page = 4096u;
    const lib_u64 capacity = sizeof(bitmap) * 8u * page;

    for (lib_u64 offset = 0u; offset < bank->bytes; offset += capacity) {
        const lib_u64 start = bank->address + offset;
        const lib_u64 left = bank->bytes - offset;
        const lib_u64 bytes = left < capacity ? left : capacity;
        const lib_u32 words = (lib_u32)((bytes / page + 63u) / 64u);
        /* A partial final word may receive only its low DWORD. */
        bitmap[words - 1u] = 0u;
        if (FAILED(WHvQueryGpaRangeDirtyBitmap(executor->partition, start, bytes,
                bitmap, words * sizeof(*bitmap)))) return LIB_STATUS_IO_ERROR;
        const lib_u32 tail = (lib_u32)(bytes / page % 64u);
        if (tail) bitmap[words - 1u] &= ((lib_u64)1u << tail) - 1u;
        for (lib_u32 i = 0u; i < words; ++i) {
            if (clean) {
                if (bitmap[i]) *clean = LIB_FALSE;
                continue;
            }
            lib_u64 address = start + i * 64u * page;
            for (lib_u64 bits = bitmap[i]; bits != 0u; bits >>= 1u, address += page)
                if ((bits & 1u) != 0u)
                    x86_core_base_machine_memory_map_sync_parity(bank->parity_map,
                        (lib_u32)address, (lib_size)page);
        }
    }
    return LIB_STATUS_OK;
}

/* A second writable GPA would have its own dirty bit for the same byte.
 * Require exactly one writable loan covering the complete observation. */
static lib_bool x86_core_whp_unique_loan(const x86_core_base_executor *executor,
    const x86_core_base_region *span)
{
    lib_bool found = LIB_FALSE;
    for (lib_size i = 0u; i < executor->count; ++i) {
        const x86_core_base_region *run = &executor->regions[i];
        if (!run->writable || run->backing + (run->bytes - 1u) < span->backing ||
            span->backing + (span->bytes - 1u) < run->backing) continue;
        if (found || !run->track_dirty || span->address < run->address ||
            span->address + span->bytes > run->address + run->bytes ||
            run->backing + (span->address - run->address) != span->backing) return LIB_FALSE;
        found = LIB_TRUE;
    }
    return found;
}

lib_bool x86_core_whp_take_clean(x86_core_base_executor *executor,
    lib_u32 address, lib_uptr backing, lib_size bytes)
{
    const x86_core_base_region span = {address, bytes, backing, LIB_TRUE, LIB_NULL, LIB_TRUE};
    lib_bool clean = executor->observed.bytes == bytes && executor->observed.address == address &&
        executor->observed.backing == backing;
    executor->observed.bytes = 0u;
    if (executor->tracking_unavailable || executor->readiness == X86_CORE_WHP_UNAVAILABLE ||
        executor->revision != x86_core_base_machine_memory_map_revision(executor->memory) ||
        !x86_core_base_region_valid(&span) || !x86_core_whp_unique_loan(executor, &span) ||
        x86_core_whp_consume_dirty(executor, &span, &clean) != LIB_STATUS_OK) return LIB_FALSE;
    executor->observed = span;
    return clean;
}

/* A pending wake is a chance to check the live deadline, never a
 * cancellation token for the entry which first armed it. Hold timer_lock
 * through cancellation so the owner cannot move on to another run. */
static void x86_core_whp_arm(x86_core_base_executor *executor, lib_u64 now)
{
    const lib_u64 frequency = executor->service_clock.denominator;
    const lib_u64 remaining = executor->active_until - now;
    /* Split before scaling to cover the full 32-bit microsecond range. */
    const lib_u64 units = frequency == 10000000u ? remaining : remaining / frequency * 10000000u +
        (remaining % frequency * 10000000u + frequency - 1u) / frequency;
    const lib_u64 relative = 0u - units;
    FILETIME due = {(lib_u32)relative, (lib_u32)(relative >> 32u)};
    executor->armed_until = executor->active_until;
    SetThreadpoolTimer(executor->timer, &due, 0u, 0u);
}

static void x86_core_whp_cancel_active(x86_core_base_executor *executor)
{
    executor->timer_status = x86_core_base_executor_cancel(executor);
    executor->active_until = 0u;
}

static void LIB_WIN32_CALLBACK x86_core_whp_deadline(PTP_CALLBACK_INSTANCE instance, void *owner,
    PTP_TIMER timer)
{
    x86_core_base_executor *executor = owner;
    (void)instance;
    (void)timer;
    lib_win32_acquire_srwlock_exclusive(&executor->timer_lock);
    executor->armed_until = 0u;
    if (executor->active_until != 0u) {
        lib_win32_counter now;
        lib_win32_query_performance_counter(&now);
        if ((lib_u64)now.QuadPart < executor->active_until) {
            x86_core_whp_arm(executor, (lib_u64)now.QuadPart);
        } else {
            x86_core_whp_cancel_active(executor);
        }
    }
    lib_win32_release_srwlock_exclusive(&executor->timer_lock);
}

/* Serialize the wake against VP exit and the next entry. Only the
 * run owner consumes cancellation errors and publishes elapsed time. */
void x86_core_whp_wake_active(x86_core_base_executor *executor)
{
    lib_win32_acquire_srwlock_exclusive(&executor->timer_lock);
    if (executor->active_until) x86_core_whp_cancel_active(executor);
    lib_win32_release_srwlock_exclusive(&executor->timer_lock);
}

lib_status x86_core_whp_partition_time(x86_core_base_executor *executor, lib_bool running)
{
    /* Native VP entry resumes partition time. Software continuations and
     * halted service can consume a budget without entering the VP. */
    if (running && executor->readiness == X86_CORE_WHP_READY && !executor->store.remaining)
        return LIB_STATUS_OK;
    const HRESULT result = running ? WHvResumePartitionTime(executor->partition) :
        WHvSuspendPartitionTime(executor->partition);
    return FAILED(result) ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}

static lib_status x86_core_whp_setup(x86_core_base_executor *executor, const x86_core_base_plan *plan)
{
    const lib_u32 count = 1u;
    lib_win32_counter frequency;

    lib_win32_query_performance_frequency(&frequency);
    if (frequency.QuadPart <= 0 || frequency.QuadPart > LIB_UINT32_MAX)
        return LIB_STATUS_UNSUPPORTED;
    executor->observe_input_repeats = plan->observe_input_repeats;
    const x86_core_base_machine_clock_ratio ratio = {plan->ticks_per_second, (lib_u32)frequency.QuadPart, 0u};
    lib_status status = x86_core_base_machine_clock_domain_initialize(&executor->service_clock, &ratio);
    if (status != LIB_STATUS_OK) return status;

    status = x86_core_whp_management_setup(&executor->management, executor->partition, plan->smi);
    if (status != LIB_STATUS_OK) return status;
    executor->local_apic = plan->local_apic;
    if (plan->local_apic) {
        const WHV_X64_LOCAL_APIC_EMULATION_MODE mode = WHvX64LocalApicEmulationModeXApic;
        if (FAILED(WHvSetPartitionProperty(executor->partition,
                WHvPartitionPropertyCodeLocalApicEmulationMode, &mode, sizeof(mode))))
            return LIB_STATUS_UNSUPPORTED;
    }
    if (FAILED(WHvSetPartitionProperty(executor->partition,
            WHvPartitionPropertyCodeProcessorCount, &count, sizeof(count)))) return LIB_STATUS_IO_ERROR;
    if (plan->local_apic) {
        /* The VP cannot service all machine-check banks. Do not advertise
         * MCE or MCA to the guest when providing the native APIC profile. */
        const WHV_X64_CPUID_RESULT2 features = {
            .Function = 1u, .Mask.Edx = (1u << 7) | (1u << 14)
        };
        if (FAILED(WHvSetPartitionProperty(executor->partition,
                WHvPartitionPropertyCodeCpuidResultList2, &features, sizeof(features))))
            return LIB_STATUS_UNSUPPORTED;
    }
    if (FAILED(WHvSetupPartition(executor->partition))) return LIB_STATUS_IO_ERROR;
    executor->memory = plan->memory;
    const lib_win32_farproc entry = lib_win32_get_proc_address(
        lib_win32_get_module_handle_a("WinHvPlatform.dll"), "WHvAdviseGpaRange");
    lib_memory_copy(&executor->advise, &entry, sizeof(executor->advise));
    status = x86_core_whp_refresh(executor);
    if (status != LIB_STATUS_OK) return status;
    executor->devices = plan->devices;
    if (plan->devices.memory != LIB_NULL || plan->ports.transfer != LIB_NULL) {
        const WHV_EMULATOR_CALLBACKS callbacks = {
            sizeof(callbacks), 0u, x86_core_whp_port, x86_core_whp_memory, x86_core_whp_get, x86_core_whp_set, x86_core_whp_translate
        };
        if (FAILED(WHvEmulatorCreateEmulator(&callbacks, &executor->emulator)))
            return LIB_STATUS_IO_ERROR;
    }
    executor->timer_lock = (lib_win32_srwlock)LIB_WIN32_SRWLOCK_INIT;
    executor->timer = CreateThreadpoolTimer(x86_core_whp_deadline, executor, LIB_NULL);
    if (executor->timer == LIB_NULL) return LIB_STATUS_IO_ERROR;
    executor->cs_base = plan->cs_base;
    executor->cs = plan->cs;
    executor->ip = plan->ip;
    executor->owner = plan->owner;
    executor->ports = plan->ports;
    executor->store.input_words = plan->input_words;
    if (!plan->observe_input_repeats && plan->ports.transfer) executor->store.bus = &executor->ports;
    return x86_core_base_executor_reset(executor);
}

lib_status x86_core_base_executor_create(const x86_core_base_plan *plan, x86_core_base_executor **out)
{
    lib_win32_bool present;
    x86_core_base_executor *executor;
    lib_status status;

    if (out == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out = LIB_NULL;
    if (!x86_core_base_plan_valid(plan)) return LIB_STATUS_INVALID_ARGUMENT;
    if (FAILED(WHvGetCapability(WHvCapabilityCodeHypervisorPresent, &present,
            sizeof(present), LIB_NULL))) return LIB_STATUS_IO_ERROR;
    if (!present) return LIB_STATUS_UNSUPPORTED;
    executor = lib_allocate_zero(1u, sizeof(*executor));
    if (executor == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    if (FAILED(WHvCreatePartition(&executor->partition))) {
        lib_release(executor);
        return LIB_STATUS_IO_ERROR;
    }
    status = x86_core_whp_setup(executor, plan);
    if (status == LIB_STATUS_OK || x86_core_base_executor_destroy(executor) != LIB_STATUS_OK)
        *out = executor;
    return status;
}

lib_status x86_core_whp_read_ds(const x86_core_base_executor *executor, lib_u32 *out)
{
    const WHV_REGISTER_NAME name = WHvX64RegisterDs;
    WHV_REGISTER_VALUE value = {0};
    if (executor->readiness == X86_CORE_WHP_UNAVAILABLE) return LIB_STATUS_INVALID_STATE;
    if (FAILED(WHvGetVirtualProcessorRegisters(executor->partition, 0u, &name, 1u, &value)))
        return LIB_STATUS_IO_ERROR;
    *out = value.Segment.Selector;
    return LIB_STATUS_OK;
}

lib_status x86_core_base_executor_capture_state(const x86_core_base_executor *executor,
    x86_core_base_cpu_state *out)
{
    const WHV_REGISTER_NAME names[] = {WHvX64RegisterCs, WHvX64RegisterRip,
        WHvX64RegisterRflags, WHvRegisterInternalActivityState};
    WHV_REGISTER_VALUE values[4];

    if (executor == LIB_NULL || out == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (executor->readiness == X86_CORE_WHP_UNAVAILABLE) return LIB_STATUS_INVALID_STATE;
    if (executor->cursor_valid) {
        *out = executor->cursor;
        return LIB_STATUS_OK;
    }
    /* A staged transfer came from an awake VP. No native entry,
     * segment change or HLT can occur before the staged state is
     * flushed. Use the committed cursor, never speculative registers. */
    if (executor->store.dirty) {
        const x86_core_whp_store *s = &executor->store;
        *out = (x86_core_base_cpu_state){s->code_selector, s->code_base,
            s->committed[X86_CORE_WHP_STORE_IP].Reg32, s->committed[X86_CORE_WHP_STORE_FLAGS].Reg32, LIB_FALSE};
        return LIB_STATUS_OK;
    }
    /* Native APIC handles HLT without an exit. Observe its suspend bit in
     * the same snapshot without changing the execution stop reason. */
    const UINT32 count = executor->local_apic ? 4u : 3u;
    if (FAILED(WHvGetVirtualProcessorRegisters(executor->partition, 0u, names, count, values)))
        return LIB_STATUS_IO_ERROR;
    *out = (x86_core_base_cpu_state){values[0].Segment.Selector, (lib_u32)values[0].Segment.Base,
        values[1].Reg32, values[2].Reg32, executor->readiness != X86_CORE_WHP_READY ||
        (executor->local_apic && values[3].InternalActivity.HaltSuspend)};
    return LIB_STATUS_OK;
}

lib_status x86_core_base_executor_signal_nmi(x86_core_base_executor *executor)
{
    if (executor == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (executor->readiness == X86_CORE_WHP_UNAVAILABLE) return LIB_STATUS_INVALID_STATE;
    executor->nmi = LIB_TRUE;
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_inject(x86_core_base_executor *executor, lib_u8 vector, lib_bool nmi,
    WHV_REGISTER_VALUE activity)
{
    const WHV_REGISTER_NAME names[] = {WHvRegisterPendingInterruption, WHvRegisterInternalActivityState};
    WHV_REGISTER_VALUE values[2] = {0};
    executor->previous_input = LIB_FALSE;
    executor->window_requested = LIB_FALSE;
    values[0].PendingInterruption.InterruptionPending = 1u;
    values[0].PendingInterruption.InterruptionVector = vector;
    if (nmi) values[0].PendingInterruption.InterruptionType = WHvX64PendingNmi;
    /* With a native LAPIC, HLT can suspend inside WHP. A legacy PIC
     * injection must release that halt in the same register update.
     * Preserve startup and idle suspension and the post-HLT RIP. */
    const UINT32 count = activity.InternalActivity.HaltSuspend ? 2u : 1u;
    activity.InternalActivity.HaltSuspend = 0u;
    values[1] = activity;
    if (FAILED(WHvSetVirtualProcessorRegisters(executor->partition, 0u, names, count, values)))
        return LIB_STATUS_IO_ERROR;
    executor->readiness = X86_CORE_WHP_READY;
    return LIB_STATUS_OK;
}

void x86_core_whp_connect_interrupts(x86_core_base_executor *executor,
    const x86_core_base_machine_interrupt_source *source)
{
    executor->interrupts = source;
}

static lib_status x86_core_whp_request(x86_core_base_executor *executor)
{
    const x86_core_base_machine_interrupt_source *source = executor->interrupts;
    x86_core_base_machine_interrupt_message pending;
    if (!source->take(source->owner, &pending)) return LIB_STATUS_OK;
    const WHV_INTERRUPT_CONTROL message = {
        .Type = pending.lowest_priority ? WHvX64InterruptTypeLowestPriority : WHvX64InterruptTypeFixed,
        .DestinationMode = pending.logical ? WHvX64InterruptDestinationModeLogical :
            WHvX64InterruptDestinationModePhysical,
        .TriggerMode = pending.level ? WHvX64InterruptTriggerModeLevel : WHvX64InterruptTriggerModeEdge,
        .Destination = pending.destination,
        .Vector = pending.vector
    };
    executor->store.remaining = 0u;
    if (x86_core_whp_store_flush(&executor->store, executor->partition) != LIB_STATUS_OK) return LIB_STATUS_IO_ERROR;
    return FAILED(WHvRequestInterrupt(executor->partition, &message, sizeof(message))) ?
        LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}

static lib_status x86_core_whp_arm_window(x86_core_base_executor *executor)
{
    if (executor->window_requested) return LIB_STATUS_OK;
    const WHV_REGISTER_NAME window = WHvX64RegisterDeliverabilityNotifications;
    WHV_REGISTER_VALUE request = {0};
    request.DeliverabilityNotifications.InterruptNotification = 1u;
    if (FAILED(WHvSetVirtualProcessorRegisters(executor->partition, 0u,
        &window, 1u, &request))) return LIB_STATUS_IO_ERROR;
    executor->window_requested = LIB_TRUE;
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_interrupt(x86_core_base_executor *executor)
{
    lib_u8 vector;
    const lib_bool irq = executor->readiness != X86_CORE_WHP_HALTED_MASKED &&
        executor->devices.interrupt_pending != LIB_NULL &&
        executor->devices.interrupt_pending(executor->owner);

    if (!executor->nmi && !irq) return LIB_STATUS_OK;
    /* Continuations start without pending injection or shadow. With IF
     * still clear we can arm the window without flushing the committed
     * registers or terminating the chain. NMI and SMI need live state. */
    if (!executor->nmi && !executor->management.input) {
        if (executor->store.dirty &&
            !(executor->store.committed[X86_CORE_WHP_STORE_FLAGS].Reg32 & 0x200u))
            return x86_core_whp_arm_window(executor);
        if (executor->window_requested && executor->cursor_valid && !(executor->cursor.eflags & 0x200u))
            return LIB_STATUS_OK;
    }
    if (x86_core_whp_store_flush(&executor->store, executor->partition) != LIB_STATUS_OK) return LIB_STATUS_IO_ERROR;
    const WHV_REGISTER_NAME names[] = {WHvX64RegisterRflags,
        WHvRegisterPendingInterruption, WHvRegisterInterruptState, WHvRegisterInternalActivityState};
    WHV_REGISTER_VALUE values[4] = {0};
    if (FAILED(WHvGetVirtualProcessorRegisters(executor->partition, 0u, names,
            executor->local_apic ? 4u : 3u, values)))
        return LIB_STATUS_IO_ERROR;
    if (!executor->nmi && executor->window_requested && !(values[0].Reg64 & 0x200u) &&
        !values[1].PendingInterruption.InterruptionPending) return LIB_STATUS_OK;
    executor->store.remaining = 0u;
    if (values[1].PendingInterruption.InterruptionPending) return LIB_STATUS_OK;
    if (executor->nmi && !values[2].InterruptState.NmiMasked) {
        executor->nmi = LIB_FALSE;
        if (executor->local_apic) {
            /* Native HLT needs a controller request. NMI has no programmable vector. */
            const WHV_INTERRUPT_CONTROL nmi = {.Type = WHvX64InterruptTypeNmi};
            executor->store.remaining = 0u;
            return FAILED(WHvRequestInterrupt(executor->partition, &nmi, sizeof(nmi))) ?
                LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
        }
        return x86_core_whp_inject(executor, 2u, LIB_TRUE, values[3]);
    }
    if (!irq) return LIB_STATUS_OK;
    if (!(values[0].Reg64 & 0x200u) || values[2].InterruptState.InterruptShadow) {
        return x86_core_whp_arm_window(executor);
    }
    lib_status status = executor->devices.acknowledge_interrupt(executor->owner, &vector);
    return status == LIB_STATUS_OK ? x86_core_whp_inject(executor, vector, LIB_FALSE, values[3]) : status;
}

static lib_bool x86_core_whp_begin(x86_core_base_executor *executor, lib_u32 budget_us,
    const lib_atomic_i32 *yield_budget)
{
    const lib_u64 duration = ((lib_u64)budget_us * executor->service_clock.denominator +
        999999u) / 1000000u;
    lib_win32_counter now;
    lib_win32_acquire_srwlock_exclusive(&executor->timer_lock);
    /* Pair the last budget check with publishing active_until. A wake
     * before publication cannot cancel an inactive VP. */
    if (yield_budget && lib_atomic_i32_load_explicit(yield_budget, LIB_MEMORY_ORDER_ACQUIRE)) {
        lib_win32_release_srwlock_exclusive(&executor->timer_lock);
        return LIB_FALSE;
    }
    lib_win32_query_performance_counter(&now);
    executor->timer_status = LIB_STATUS_OK;
    executor->active_until = (lib_u64)now.QuadPart + duration;
    if (!executor->armed_until || executor->active_until < executor->armed_until)
        x86_core_whp_arm(executor, (lib_u64)now.QuadPart);
    lib_win32_release_srwlock_exclusive(&executor->timer_lock);
    return LIB_TRUE;
}

static lib_status x86_core_whp_enter(x86_core_base_executor *executor, WHV_RUN_VP_EXIT_CONTEXT *event)
{
    HRESULT result = WHvRunVirtualProcessor(executor->partition, 0u, event, sizeof(*event));

    lib_win32_acquire_srwlock_exclusive(&executor->timer_lock);
    executor->active_until = 0u;
    const lib_status timer_status = executor->timer_status;
    lib_win32_release_srwlock_exclusive(&executor->timer_lock);
    if (FAILED(result)) return LIB_STATUS_IO_ERROR;
    if (timer_status != LIB_STATUS_OK) return timer_status;
    for (lib_size i = executor->first_parity; i < executor->count; ++i) {
        const x86_core_base_region *region = &executor->regions[i];
        if (region->parity_map == LIB_NULL) continue;
        lib_status status = x86_core_whp_consume_dirty(executor, region, LIB_NULL);
        if (status != LIB_STATUS_OK) return status;
    }
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_complete_exit(x86_core_base_executor *executor,
    const WHV_RUN_VP_EXIT_CONTEXT *event, x86_core_base_exit *reason)
{
    x86_core_whp_management *state = &executor->management;
    if (state->input != LIB_NULL && state->input->physical != LIB_NULL && !state->active) {
        state->io_valid = event->ExitReason == WHvRunVpExitReasonX64IoPortAccess;
        if (state->io_valid) {
            state->io_eip = (lib_u32)event->VpContext.Rip;
            state->io_esi = (lib_u32)event->IoPortAccess.Rsi;
            state->io_edi = (lib_u32)event->IoPortAccess.Rdi;
            state->io_ecx = (lib_u32)event->IoPortAccess.Rcx;
        }
    }
    if (event->ExitReason != WHvRunVpExitReasonX64IoPortAccess &&
        event->ExitReason != WHvRunVpExitReasonMemoryAccess)
        executor->window_requested = LIB_FALSE;
    switch (event->ExitReason) {
    case WHvRunVpExitReasonX64IoPortAccess:
    case WHvRunVpExitReasonMemoryAccess:
        *reason = X86_CORE_BASE_EXIT_TRANSFER;
        return x86_core_whp_transfer(executor, event);
    case WHvRunVpExitReasonException:
        executor->revision = 0u;
        return x86_core_whp_management_return(&executor->management, executor->partition, event, reason);
    case WHvRunVpExitReasonX64ApicEoi:
        if (!executor->interrupts) return LIB_STATUS_UNSUPPORTED;
        executor->interrupts->eoi(executor->interrupts->owner, (lib_u8)event->ApicEoi.InterruptVector);
        *reason = X86_CORE_BASE_EXIT_TRANSFER;
        break;
    case WHvRunVpExitReasonX64InterruptWindow:
        *reason = X86_CORE_BASE_EXIT_INTERRUPT_WINDOW;
        break;
    case WHvRunVpExitReasonX64Halt:
        /* No register changes between this exit and the next VP entry.
         * A management return to halt still needs a live register read. */
        executor->cursor_valid = LIB_TRUE;
        executor->cursor = (x86_core_base_cpu_state){event->VpContext.Cs.Selector,
            (lib_u32)event->VpContext.Cs.Base, (lib_u32)event->VpContext.Rip,
            (lib_u32)event->VpContext.Rflags, LIB_TRUE};
        *reason = (event->VpContext.Rflags & 0x200u) != 0u ?
            X86_CORE_BASE_EXIT_HALT : X86_CORE_BASE_EXIT_HALT_MASKED;
        break;
    case WHvRunVpExitReasonCanceled:
        /* A kick can race either side of trap delivery. Keep IRQs pending
         * only while the VP still owns the queued debug event. */
        if (executor->debug_event) {
            const WHV_REGISTER_NAME id = WHvRegisterPendingEvent;
            WHV_REGISTER_VALUE value;
            if (FAILED(WHvGetVirtualProcessorRegisters(executor->partition, 0u, &id, 1u, &value)))
                return LIB_STATUS_IO_ERROR;
            executor->debug_event = value.ExceptionEvent.EventPending;
        }
        *reason = X86_CORE_BASE_EXIT_CANCELLED;
        break;
    default:
        return LIB_STATUS_UNSUPPORTED;
    }
    return LIB_STATUS_OK;
}

static lib_bool x86_core_whp_repeated_input(x86_core_base_executor *executor,
    const WHV_RUN_VP_EXIT_CONTEXT *event)
{
    const WHV_X64_IO_PORT_ACCESS_CONTEXT *io = &event->IoPortAccess;
    if (event->ExitReason != WHvRunVpExitReasonX64IoPortAccess ||
        io->AccessInfo.IsWrite || io->AccessInfo.StringOp) {
        executor->previous_input = LIB_FALSE;
        return LIB_FALSE;
    }
    const WHV_VP_EXIT_CONTEXT *site = &event->VpContext;
    const lib_bool repeated = executor->previous_input && executor->input_ip == site->Rip &&
        executor->input_base == site->Cs.Base && executor->input_selector == site->Cs.Selector &&
        executor->input_port == io->PortNumber && executor->input_width == io->AccessInfo.AccessSize;
    executor->previous_input = LIB_TRUE;
    executor->input_ip = site->Rip;
    executor->input_base = site->Cs.Base;
    executor->input_selector = site->Cs.Selector;
    executor->input_port = io->PortNumber;
    executor->input_width = io->AccessInfo.AccessSize;
    return repeated;
}

static lib_status x86_core_whp_run_interval(x86_core_base_executor *executor, lib_u32 budget_us,
    const struct x86_core_base_machine_context *machine, lib_u64 remaining, x86_core_whp_interval interval,
    const lib_atomic_i32 *yield_budget,
    x86_core_base_run_result *out)
{
    lib_win32_counter start, end;
    WHV_RUN_VP_EXIT_CONTEXT event;
    x86_core_base_exit reason;

    if (executor->readiness == X86_CORE_WHP_UNAVAILABLE) return LIB_STATUS_INVALID_STATE;
    lib_win32_query_performance_counter(&start);
    lib_status status = LIB_STATUS_OK;
    x86_core_whp_management *management = &executor->management;
    if (!executor->debug_event && management->input != LIB_NULL &&
        management->input->pending && !management->active) {
        executor->previous_input = LIB_FALSE;
        executor->window_requested = LIB_FALSE;
        status = x86_core_whp_management_enter(management, executor->partition,
            executor->readiness != X86_CORE_WHP_READY);
        if (status == LIB_STATUS_OK && management->active) executor->readiness = X86_CORE_WHP_READY;
    }
    if (status == LIB_STATUS_OK) status = x86_core_whp_refresh(executor);
    if (!executor->debug_event) {
        if (status == LIB_STATUS_OK && executor->interrupts) status = x86_core_whp_request(executor);
        if (status == LIB_STATUS_OK) status = x86_core_whp_interrupt(executor);
    }
    if (status == LIB_STATUS_OK && executor->readiness != X86_CORE_WHP_READY) {
        *out = (x86_core_base_run_result){executor->readiness == X86_CORE_WHP_HALTED ?
            X86_CORE_BASE_EXIT_HALT : X86_CORE_BASE_EXIT_HALT_MASKED, 0u, LIB_FALSE};
        return LIB_STATUS_OK;
    }
    executor->readiness = X86_CORE_WHP_UNAVAILABLE;
    if (status != LIB_STATUS_OK) return status;
    executor->cursor_valid = LIB_FALSE;
    lib_bool completed = LIB_FALSE;
    if (executor->store.remaining)
        status = x86_core_whp_store_next(&executor->store, executor->partition, executor->memory,
            &executor->devices, executor->owner, &completed);
    if (status != LIB_STATUS_OK) return status;
    if (completed) {
        reason = X86_CORE_BASE_EXIT_TRANSFER;
        executor->previous_input = LIB_FALSE;
    } else {
        status = x86_core_whp_store_flush(&executor->store, executor->partition);
        if (status == LIB_STATUS_OK && !budget_us) {
            /* A candidate missed or was interrupted. Exclude the deadline
             * query from service time, just as on ordinary native entry. */
            lib_win32_counter before, after;
            lib_win32_query_performance_counter(&before);
            budget_us = interval(machine, remaining);
            lib_win32_query_performance_counter(&after);
            start.QuadPart += after.QuadPart - before.QuadPart;
        }
        if (status != LIB_STATUS_OK) return status;
        const lib_u32 grant_us = x86_core_whp_prepare(executor, budget_us, yield_budget, start.QuadPart);
        if (!grant_us || !x86_core_whp_begin(executor, grant_us, yield_budget)) {
            executor->readiness = X86_CORE_WHP_READY;
            *out = (x86_core_base_run_result){X86_CORE_BASE_EXIT_CANCELLED, 0u, LIB_FALSE};
            if (grant_us != budget_us) {
                lib_win32_query_performance_counter(&end);
                out->service_ticks = x86_core_base_machine_clock_domain_advance(
                    &executor->service_clock, (lib_u64)(end.QuadPart - start.QuadPart));
            }
            return LIB_STATUS_OK;
        }
        status = x86_core_whp_enter(executor, &event);
        if (status == LIB_STATUS_OK && event.ExitReason != WHvRunVpExitReasonCanceled)
            executor->debug_event = LIB_FALSE;
        if (status == LIB_STATUS_OK && !management->input &&
            (!executor->window_requested || (!(event.VpContext.Rflags & 0x200u) &&
            (event.ExitReason == WHvRunVpExitReasonX64IoPortAccess ||
                (event.VpContext.ExecutionState.Cr0Pe &&
                 event.ExitReason == WHvRunVpExitReasonMemoryAccess)))))
            x86_core_whp_store_observe(&executor->store, &event);
        if (status == LIB_STATUS_OK) status = x86_core_whp_complete_exit(executor, &event, &reason);
    }
    if (status != LIB_STATUS_OK) return status;

    lib_win32_query_performance_counter(&end);
    out->reason = reason;
    out->service_ticks = x86_core_base_machine_clock_domain_advance(&executor->service_clock,
        (lib_u64)(end.QuadPart - start.QuadPart));
    out->repeated_input = !completed && executor->observe_input_repeats && x86_core_whp_repeated_input(executor, &event);
    executor->readiness = reason == X86_CORE_BASE_EXIT_HALT ? X86_CORE_WHP_HALTED :
        reason == X86_CORE_BASE_EXIT_HALT_MASKED ? X86_CORE_WHP_HALTED_MASKED : X86_CORE_WHP_READY;
    return LIB_STATUS_OK;
}

lib_status x86_core_base_executor_run(x86_core_base_executor *executor,
    lib_u32 budget_us, x86_core_base_run_result *out)
{
    if (executor == LIB_NULL || out == LIB_NULL || budget_us == 0u)
        return LIB_STATUS_INVALID_ARGUMENT;
    return x86_core_whp_run_interval(executor, budget_us, LIB_NULL, 0u, LIB_NULL, LIB_NULL, out);
}

lib_status x86_core_whp_run_scheduled(x86_core_base_executor *executor, const struct x86_core_base_machine_context *machine,
    lib_u64 remaining, x86_core_whp_interval interval,
    const lib_atomic_i32 *yield_budget, x86_core_base_run_result *out)
{
    const lib_u32 budget = executor->store.remaining ? 0u : interval(machine, remaining);
    return x86_core_whp_run_interval(executor, budget, machine, remaining, interval, yield_budget, out);
}

lib_status x86_core_base_executor_cancel(x86_core_base_executor *executor)
{
    if (executor == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return FAILED(WHvCancelRunVirtualProcessor(executor->partition, 0u, 0u)) ?
        LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}
