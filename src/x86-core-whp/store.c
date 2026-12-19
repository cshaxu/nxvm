#include "x86-core-whp/store.h"
#include "lib/types/win32/scalar_interface.h"
#include "x86-core-base/machine/memory_map_interface.h"

/* One VP, protected 32-bit flat segments, ordinary two-level paging.
 * A native MOV store seeds at most fifteen owner-controlled continuations.
 * Each additional transfer returns to Machine before the next iteration. */
enum {
    STORE_LIMIT = 15, PAGE_MASK = 4095, PAGE_SHIFT = 12,
    IP = 8, FLAGS, DS, SS, DEBUG, PENDING, INTERRUPT, CR0, CR3, CR4,
    PAGE_ACCESSED_PRESENT = 0x21, PAGE_LARGE = 0x80, PAGE_DIRTY = 0x40,
    FLAG_TRACE_RESUME_VM = 0x30100
};

static const WHV_REGISTER_NAME names[] = {
    WHvX64RegisterRax, WHvX64RegisterRcx, WHvX64RegisterRdx, WHvX64RegisterRbx,
    WHvX64RegisterRsp, WHvX64RegisterRbp, WHvX64RegisterRsi, WHvX64RegisterRdi,
    WHvX64RegisterRip, WHvX64RegisterRflags, WHvX64RegisterDs, WHvX64RegisterSs,
    WHvX64RegisterDr7, WHvRegisterPendingInterruption, WHvRegisterInterruptState,
    WHvX64RegisterCr0, WHvX64RegisterCr3, WHvX64RegisterCr4
};

static const lib_u8 *plain(x86_core_memory_map *map, lib_u32 address)
{
    const x86_core_region page = x86_core_memory_map_page(map, address & ~4095u);
    if (!page.backing || page.parity_map) return LIB_NULL;
    return (const lib_u8 *)lib_uptr_to_pointer(page.backing) + (address & PAGE_MASK);
}

static lib_u32 word(const lib_u8 *entry)
{
    lib_u32 value;
    lib_memory_copy(&value, entry, sizeof(value));
    return value;
}

/* WHP decides permissions and addresses. The snapshot merely detects
 * changes by other bus masters. Never populate A/D bits speculatively. */
static lib_bool prove(whp_translation *page, WHV_PARTITION_HANDLE partition,
    x86_core_memory_map *map, lib_u32 root, lib_u32 address, WHV_TRANSLATE_GVA_FLAGS access)
{
    WHV_TRANSLATE_GVA_RESULT result;
    WHV_GUEST_PHYSICAL_ADDRESS physical;
    page->directory = plain(map, (root & ~4095u) + (address >> 22u) * 4u);
    if (!page->directory) return LIB_FALSE;
    page->directory_value = word(page->directory);
    if ((page->directory_value & PAGE_ACCESSED_PRESENT) != PAGE_ACCESSED_PRESENT)
        return LIB_FALSE;
    lib_u32 offset = PAGE_MASK;
    if (page->directory_value & PAGE_LARGE) {
        /* Non-PAE PSE. Reject extended physical addresses. WHP validates
         * page size and permissions. Still stop at each 4 KiB boundary. */
        if (page->directory_value & 0x003fe000u) return LIB_FALSE;
        page->table = page->directory;
        offset = 0x003fffffu;
    } else {
        const lib_u32 base = page->directory_value & ~4095u;
        page->table = plain(map, base + ((address >> PAGE_SHIFT) & 1023u) * 4u);
        if (!page->table) return LIB_FALSE;
    }
    page->table_value = word(page->table);
    if ((page->table_value & PAGE_ACCESSED_PRESENT) != PAGE_ACCESSED_PRESENT)
        return LIB_FALSE;
    if (access == WHvTranslateGvaFlagValidateWrite && !(page->table_value & PAGE_DIRTY))
        return LIB_FALSE;
    if (FAILED(WHvTranslateGva(partition, 0u, address, access, &result, &physical)) ||
        result.ResultCode != WHvTranslateGvaResultSuccess ||
        physical != ((page->table_value & ~offset) | (address & offset)))
        return LIB_FALSE;
    page->physical = (lib_u32)physical;
    return LIB_TRUE;
}

static lib_bool unchanged(const whp_translation *page)
{
    return word(page->directory) == page->directory_value &&
        word(page->table) == page->table_value;
}

void whp_store_observe(whp_store *store, const WHV_RUN_VP_EXIT_CONTEXT *event)
{
    const WHV_MEMORY_ACCESS_CONTEXT *memory = &event->MemoryAccess;
    const WHV_VP_EXIT_CONTEXT *vp = &event->VpContext;
    store->remaining = 0u;
    if (event->ExitReason != WHvRunVpExitReasonMemoryAccess ||
        memory->AccessInfo.AccessType != WHvMemoryAccessWrite ||
        !memory->AccessInfo.GpaUnmapped || memory->Gpa > LIB_UINT32_MAX ||
        memory->InstructionByteCount < 2u || memory->InstructionBytes[0] != 0x88u ||
        (memory->InstructionBytes[1] & 0xe0u) != 0u) return;
    /* A partial exit window can rule out the two register increments.
     * It cannot authorize an access. Re-read the translated code later. */
    const lib_u8 *bytes = memory->InstructionBytes;
    if (memory->InstructionByteCount >= 4u &&
        (bytes[2] != 0x40u + (bytes[1] & 7u) || (bytes[3] & 0xf8u) != 0x40u))
        return;
    /* WHP exposes the effective byte limit independently of granularity. */
    if (vp->ExecutionState.Cpl || vp->ExecutionState.InterruptShadow ||
        vp->ExecutionState.InterruptionPending || (vp->Cs.Attributes & 0x7fffu) != 0x409bu ||
        vp->Cs.Base || vp->Cs.Limit != LIB_UINT32_MAX ||
        (vp->Rflags & FLAG_TRACE_RESUME_VM)) return;
    /* Require the whole loop in the code page of the retired store. */
    if ((vp->Rip & PAGE_MASK) < 4u || (vp->Rip & PAGE_MASK) > 4089u) return;
    store->instruction = (lib_u32)vp->Rip;
    store->destination = (lib_u32)memory->Gpa;
    store->remaining = STORE_LIMIT;
}

static lib_bool data_segment(const WHV_X64_SEGMENT_REGISTER *segment, lib_bool stack)
{
    if (segment->Base || segment->Limit != LIB_UINT32_MAX ||
        !(segment->Selector & 0xfffcu)) return LIB_FALSE;
    if (!stack && (segment->Attributes & 0x7fffu) == 0x40f3u) return LIB_TRUE;
    return (segment->Attributes & 0x7fffu) == 0x4093u && !(segment->Selector & 3u);
}

/* MOV low-byte,[EBP+index+disp8], MOV [dest],low-byte, two INCs,
 * DEC count, JNZ back. The four modified registers must be distinct.
 * Only DEC defines the arithmetic flags visible at the next store. */
static lib_bool copy_loop(const lib_u8 *op)
{
    if (op[0] != 0x8au || (op[1] & 0xe7u) != 0x44u || (op[2] & 0xc7u) != 5u ||
        op[4] != 0x88u || (op[5] & 0xf8u) != (op[1] & 0x18u) ||
        (op[8] & 0xf8u) != 0x48u || op[9] != 0x75u || op[10] != 0xf5u)
        return LIB_FALSE;
    const lib_u8 dest = op[5] & 7u, index = (op[2] >> 3u) & 7u;
    if (op[6] != 0x40u + dest || op[7] != 0x40u + index) return LIB_FALSE;
    lib_u32 used = (1u << 4u) | (1u << 5u);
    const lib_u8 modified[] = {dest, index, op[8] & 7u, (op[1] >> 3u) & 3u};
    for (lib_size i = 0; i < 4u; ++i) {
        const lib_u32 bit = 1u << modified[i];
        if (used & bit) return LIB_FALSE;
        used |= bit;
    }
    return LIB_TRUE;
}

static lib_bool begin_copy(whp_store *store, WHV_PARTITION_HANDLE partition,
    x86_core_memory_map *map)
{
    WHV_REGISTER_VALUE *v = store->registers;
    if (FAILED(WHvGetVirtualProcessorRegisters(partition, 0u, names, CR4 + 1u, v)))
        return LIB_FALSE;
    if (!(v[CR0].Reg32 & 0x80000000u) || (v[CR4].Reg32 & 0x20u) ||
        v[IP].Reg64 != store->instruction + 2u || (v[FLAGS].Reg32 & FLAG_TRACE_RESUME_VM) ||
        (v[DEBUG].Reg32 & 255u) || v[PENDING].PendingInterruption.InterruptionPending ||
        v[INTERRUPT].InterruptState.InterruptShadow ||
        !data_segment(&v[DS].Segment, LIB_FALSE) || !data_segment(&v[SS].Segment, LIB_TRUE))
        return LIB_FALSE;
    const lib_u32 root = v[CR3].Reg32;
    if (!prove(&store->code, partition, map, root, store->instruction - 4u,
            WHvTranslateGvaFlagValidateExecute)) return LIB_FALSE;
    const lib_u8 *code = plain(map, store->code.physical);
    if (!code || !copy_loop(code)) return LIB_FALSE;
    lib_memory_copy(store->loop, code, sizeof(store->loop));
    const lib_u32 address = v[code[5] & 7u].Reg32;
    if (!prove(&store->target, partition, map, root, address,
            WHvTranslateGvaFlagValidateWrite) || store->target.physical != store->destination)
        return LIB_FALSE;
    const lib_u32 source = v[5].Reg32 + v[(code[2] >> 3u) & 7u].Reg32 +
        (lib_u32)(lib_i32)(lib_i8)code[3];
    return prove(&store->source, partition, map, root, source, WHvTranslateGvaFlagValidateRead);
}

static lib_bool still_valid(const whp_store *store, x86_core_memory_map *map)
{
    const lib_u8 *code = plain(map, store->code.physical);
    return code && unchanged(&store->code) && unchanged(&store->target) &&
        unchanged(&store->source) && !lib_memory_compare(store->loop, code, sizeof(store->loop));
}

/* DEC preserves CF. A zero result always returns to the VP. */
static lib_u32 decrement_flags(lib_u32 flags, lib_u32 value)
{
    lib_u32 parity = value ^ (value >> 4u);
    parity = (0x9669u >> (parity & 15u)) & 1u;
    return (flags & ~0x8d4u) | (parity << 2u) |
        ((value & 15u) == 15u ? 0x10u : 0u) | ((value >> 24u) & 0x80u) |
        (value == 0x7fffffffu ? 0x800u : 0u);
}

static lib_status copy_byte(whp_store *store, WHV_PARTITION_HANDLE partition,
    x86_core_memory_map *map, const x86_core_devices *devices, void *owner, lib_bool *completed)
{
    const lib_u8 *op = store->loop;
    WHV_REGISTER_VALUE *v = store->registers;
    const lib_u8 index = op[7] & 7u, dest = op[6] & 7u, counter = op[8] & 7u;
    const lib_u32 count = v[counter].Reg32 - 1u;
    const lib_u32 source = store->source.physical + 1u;
    const lib_u32 target = store->target.physical + 1u;
    if (!count || !(source & PAGE_MASK) || !(target & PAGE_MASK)) return LIB_STATUS_OK;
    const lib_u8 *byte = plain(map, source);
    if (!byte) return LIB_STATUS_OK;
    const lib_u8 value = *byte;
    lib_u8 data = value;
    lib_status status = devices->memory(owner, target, 1u, LIB_TRUE, &data);
    if (status != LIB_STATUS_OK) return status;

    /* No fallback after the device has accepted a byte. RIP is unchanged
     * because both endpoints are just past the same MOV. */
    v[index].Reg64 = v[index].Reg32 + 1u;
    v[dest].Reg64 = v[dest].Reg32 + 1u;
    v[counter].Reg64 = count;
    v[(op[1] >> 3u) & 3u].Reg8 = value;
    v[FLAGS].Reg64 = decrement_flags(v[FLAGS].Reg32, count);
    if (FAILED(WHvSetVirtualProcessorRegisters(partition, 0u, names, FLAGS + 1u, v)))
        return LIB_STATUS_IO_ERROR;
    store->source.physical = source;
    store->target.physical = target;
    *completed = LIB_TRUE;
    return LIB_STATUS_OK;
}

lib_status whp_store_next(whp_store *store, WHV_PARTITION_HANDLE partition,
    x86_core_memory_map *map, const x86_core_devices *devices, void *owner, lib_bool *completed)
{
    const lib_u32 available = store->remaining;
    store->remaining = 0u;
    if (available == STORE_LIMIT ? !begin_copy(store, partition, map) : !still_valid(store, map))
        return LIB_STATUS_OK;
    lib_status status = copy_byte(store, partition, map, devices, owner, completed);
    if (*completed) store->remaining = available - 1u;
    return status;
}
