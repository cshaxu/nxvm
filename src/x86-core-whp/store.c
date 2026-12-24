#include "lib/types/memory_interface.h"
#include "x86-core-whp/scalar.h"
#include "lib/types/win32/sync_interface.h"
#include "x86-core-base/cpu/alu_interface.h"
#include "x86-core-base/cpu/decode_interface.h"
#include "x86-core-base/cpu/address_interface.h"
#include "lib/types/win32/scalar_interface.h"
#include "x86-core-base/machine/memory_map_interface.h"

/* One VP, flat 32-bit paging or conventional real-mode segments below 1 MiB.
 * A native transfer seeds at most 1023 owner-controlled continuations.
 * Each additional transfer returns to Machine before the next iteration. */
enum {
    PAIR_HINT = 255, STORE_LIMIT = 1023, PAGE_MASK = 4095,
    PAGE_ACCESSED_PRESENT = 0x21, PAGE_LARGE = 0x80, PAGE_DIRTY = 0x40,
    FLAG_TRACE_RESUME_VM = 0x30100
};

static const WHV_REGISTER_NAME names[] = {
    WHvX64RegisterRax, WHvX64RegisterRcx, WHvX64RegisterRdx, WHvX64RegisterRbx,
    WHvX64RegisterRsp, WHvX64RegisterRbp, WHvX64RegisterRsi, WHvX64RegisterRdi,
    WHvX64RegisterRip, WHvX64RegisterRflags, WHvX64RegisterDs, WHvX64RegisterSs,
    WHvX64RegisterDr7, WHvRegisterPendingInterruption, WHvRegisterInterruptState,
    WHvX64RegisterCr0, WHvX64RegisterCr3, WHvX64RegisterCr4, WHvX64RegisterEs
};

static const lib_u8 *plain(x86_core_base_machine_memory_map *map, lib_u32 address)
{
    const x86_core_base_region page = x86_core_base_machine_memory_map_page(map, address & ~4095u);
    if (!page.backing || page.parity_map) return LIB_NULL;
    return (const lib_u8 *)lib_uptr_to_pointer(page.backing) + x86_core_base_cpu_address_offset(address);
}

static lib_u32 word(const lib_u8 *entry)
{
    lib_u32 value;
    lib_memory_copy(&value, entry, sizeof(value));
    return value;
}

static lib_u64 entry64(const lib_u8 *entry)
{
    lib_u64 value;
    lib_memory_copy(&value, entry, sizeof(value));
    return value;
}

/* Snapshot all levels used by 32-bit PAE. Never truncate a physical
 * address into Machine RAM. WHP authorizes each access, including NX. */
static lib_bool snapshot_pae(whp_translation *p, x86_core_base_machine_memory_map *map,
    lib_u32 base, lib_u32 linear, lib_u32 *offset)
{
    const lib_u64 high = 0x000fffff00000000ull;
    p->pointer = plain(map, (base & ~31u) + (linear >> 30u) * 8u);
    if (!p->pointer) return LIB_FALSE;
    p->pointer_value = entry64(p->pointer);
    if ((p->pointer_value & (high | 1u)) != 1u) return LIB_FALSE;
    const lib_u32 directory = (lib_u32)p->pointer_value & ~4095u;
    p->directory = plain(map, directory + ((linear >> 21u) & 511u) * 8u);
    if (!p->directory) return LIB_FALSE;
    p->directory_value = entry64(p->directory);
    if ((p->directory_value & (high | PAGE_ACCESSED_PRESENT)) != PAGE_ACCESSED_PRESENT)
        return LIB_FALSE;
    if (p->directory_value & PAGE_LARGE) {
        p->table = p->directory;
        *offset = 0x1fffffu;
    } else {
        const lib_u32 table = (lib_u32)p->directory_value & ~4095u;
        p->table = plain(map, table + ((linear >> 12u) & 511u) * 8u);
        if (!p->table) return LIB_FALSE;
    }
    p->table_value = entry64(p->table);
    return !(p->table_value & high);
}

static lib_bool snapshot_legacy(whp_translation *page, x86_core_base_machine_memory_map *map,
    lib_u32 root, lib_u32 address, lib_u32 *offset)
{
    page->pointer = LIB_NULL;
    page->directory = plain(map, x86_core_base_cpu_address_directory(root, address));
    if (!page->directory) return LIB_FALSE;
    page->directory_value = word(page->directory);
    if ((page->directory_value & PAGE_ACCESSED_PRESENT) != PAGE_ACCESSED_PRESENT)
        return LIB_FALSE;
    if (page->directory_value & PAGE_LARGE) {
        /* Non-PAE PSE. Reject extended physical addresses. WHP validates
         * page size and permissions. Still stop at each 4 KiB boundary. */
        if (page->directory_value & 0x003fe000u) return LIB_FALSE;
        page->table = page->directory;
        *offset = 0x003fffffu;
    } else {
        page->table = plain(map, x86_core_base_cpu_address_table((lib_u32)page->directory_value, address));
        if (!page->table) return LIB_FALSE;
    }
    page->table_value = word(page->table);
    return LIB_TRUE;
}

/* A legacy supervisor walk has no hidden PDPTEs. Re-read both
 * descriptors on every admission. Remember permission only, never
 * a host pointer or content, and only under the same control state. */
static lib_bool reuse_legacy(whp_store *s, const WHV_REGISTER_VALUE *v,
    whp_translation *page, lib_u32 frame, WHV_TRANSLATE_GVA_FLAGS access,
    whp_proof_pair **replacement)
{
    if (!s->scalar_port || (v[CR4].Reg32 & ~0x7ffu) || (v[CR4].Reg32 & 0x20u))
        return LIB_FALSE;
    /* Mix high and low page bits before selecting six index bits. */
    const lib_u32 key = ((frame >> 12u) * 2654435761u) >> 26u;
    whp_access_proof *pair = s->proofs[key].slot;
    lib_u8 *recent = &s->proofs[key].recent;
    for (lib_u8 i = 0; i < 2u; ++i) {
        const whp_access_proof *proof = &pair[*recent ^ i];
        if ((proof->access & access) && proof->frame == frame &&
            proof->cr0 == v[CR0].Reg32 && proof->cr3 == v[CR3].Reg32 && proof->cr4 == v[CR4].Reg32 &&
            proof->directory == page->directory_value && proof->table == page->table_value) {
            if (i) *recent ^= 1u;
            page->access = proof->access;
            return LIB_TRUE;
        }
    }
    *replacement = &s->proofs[key];
    return LIB_FALSE;
}

/* WHP decides permissions and addresses. Never set A/D bits speculatively. */
static lib_bool prove(whp_store *store, whp_translation *page, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map, const WHV_REGISTER_VALUE *root, lib_u32 address, WHV_TRANSLATE_GVA_FLAGS access)
{
    WHV_TRANSLATE_GVA_RESULT result;
    WHV_GUEST_PHYSICAL_ADDRESS physical;
    lib_u32 offset = PAGE_MASK;
    const lib_u32 base = root[CR3].Reg32;
    if (root[CR4].Reg32 & 0x20u) {
        if (!snapshot_pae(page, map, base, address, &offset)) return LIB_FALSE;
    } else if (!snapshot_legacy(page, map, base, address, &offset)) return LIB_FALSE;
    if ((page->table_value & PAGE_ACCESSED_PRESENT) != PAGE_ACCESSED_PRESENT)
        return LIB_FALSE;
    if (access == WHvTranslateGvaFlagValidateWrite && !(page->table_value & PAGE_DIRTY))
        return LIB_FALSE;
    whp_proof_pair *replacement = LIB_NULL;
    const lib_u32 frame = address & ~4095u;
    if (reuse_legacy(store, root, page, frame, access, &replacement)) {
        page->physical = x86_core_base_cpu_address_physical((lib_u32)page->table_value, address, offset);
        return LIB_TRUE;
    }
    page->access = access;
    /* Ask WHP for both permissions on dirty writable data pages. A
     * rejected combined request never authorizes the narrower access. */
    const WHV_TRANSLATE_GVA_FLAGS both = WHvTranslateGvaFlagValidateRead | WHvTranslateGvaFlagValidateWrite;
    if (access != WHvTranslateGvaFlagValidateExecute && (page->table_value & PAGE_DIRTY) &&
        (page->directory_value & page->table_value & 2u) &&
        SUCCEEDED(WHvTranslateGva(partition, 0u, address, both, &result, &physical)) &&
        result.ResultCode == WHvTranslateGvaResultSuccess) {
        page->access = both;
    } else if (FAILED(WHvTranslateGva(partition, 0u, address, access, &result, &physical)) ||
        result.ResultCode != WHvTranslateGvaResultSuccess) return LIB_FALSE;
    if (physical != x86_core_base_cpu_address_physical((lib_u32)page->table_value, address, offset))
        return LIB_FALSE;
    if (replacement) {
        replacement->recent ^= 1u;
        replacement->slot[replacement->recent] = (whp_access_proof){
            frame, root[CR0].Reg32, base, root[CR4].Reg32, (lib_u32)page->directory_value,
            (lib_u32)page->table_value, page->access
        };
    }
    page->physical = (lib_u32)physical;
    return LIB_TRUE;
}

static lib_bool unchanged(const whp_translation *page)
{
    if (page->pointer)
        return entry64(page->pointer) == page->pointer_value &&
            entry64(page->directory) == page->directory_value &&
            entry64(page->table) == page->table_value;
    return word(page->directory) == page->directory_value &&
        word(page->table) == page->table_value;
}

static lib_u8 fast_width(const lib_u8 *bytes, lib_u8 count)
{
    if (count < 2u || bytes[0] != 0x88u || (bytes[1] & 0xa0u)) return 0u;
    const lib_u8 dest = bytes[1] & 7u;
    if (dest == 4u || dest == 5u) return 0u;
    const lib_u8 width = (bytes[1] & 0x40u) ? 3u : 2u;
    if (count < width) return 0u;
    if (count > width && !(width == 2u && bytes[2] == 0x83u) &&
        bytes[width] != (width == 3u ? 0x88u : 0x40u + dest)) return 0u;
    return width;
}

/* Exit bytes guide admission only. The proven live page supplies the
 * instructions. Leave paired reads to their following store so the
 * specialized latch and stack-spill paths get first refusal. */
static lib_bool memory_candidate(const WHV_MEMORY_ACCESS_CONTEXT *memory, lib_bool real)
{
    const lib_u8 *op = memory->InstructionBytes;
    const lib_u8 count = memory->InstructionByteCount;
    if (!count || memory->AccessInfo.AccessType == WHvMemoryAccessExecute) return LIB_FALSE;
    if (op[0] == 0xf3u) return LIB_TRUE;
    if (memory->AccessInfo.AccessType == WHvMemoryAccessRead)
        return (op[0] & 0xfeu) == 0xacu || (count >= 2u && (op[0] & 0xfeu) == 0x8au &&
            (op[1] & 0xc0u) == 0u && (!real || (count >= 3u && (op[2] & 0xf0u) == 0x40u)));
    return LIB_TRUE;
}

/* Independent of optional lookahead bytes. A collision can only change
 * when to try the next grant. REP and memory have separate histories. */
static lib_u8 *probe_delay(whp_store *s)
{
    if (!s->port) return &s->defer_probe;
    return s->scalar_port || s->real_dx ? &s->delay[s->site] : &s->defer_port;
}

void whp_store_observe(whp_store *store, const WHV_RUN_VP_EXIT_CONTEXT *event)
{
    const WHV_VP_EXIT_CONTEXT *vp = &event->VpContext;
    store->remaining = 0u;
    if (vp->ExecutionState.Cpl || vp->ExecutionState.DebugActive || vp->ExecutionState.InterruptShadow ||
        vp->ExecutionState.InterruptionPending || (vp->Rflags & FLAG_TRACE_RESUME_VM)) return;
    store->real = (vp->Cs.Attributes & 0x7fffu) == 0x9bu && !vp->ExecutionState.Cr0Pe;
    if (store->real) {
        if (vp->Cs.Base >= 0x100000u || vp->Cs.Limit < 65535u ||
            vp->Cs.Base != (lib_u32)vp->Cs.Selector * 16u) return;
    } else if ((vp->Cs.Attributes & 0x7fffu) != 0x409bu ||
        vp->Cs.Base || vp->Cs.Limit != LIB_UINT32_MAX) return;
    store->code_selector = vp->Cs.Selector;
    store->code_base = (lib_u32)vp->Cs.Base;
    store->instruction = store->code_base + (lib_u32)vp->Rip;
    store->width = 0u;
    store->port = event->ExitReason == WHvRunVpExitReasonX64IoPortAccess;
    store->scalar_port = store->real_dx = LIB_FALSE;
    if (store->port) {
        const WHV_X64_IO_PORT_ACCESS_CONTEXT *io = &event->IoPortAccess;
        if (!store->bus) return;
        if (store->real) {
            if (vp->Rflags & 0x200u) return;
            store->real_dx = !io->AccessInfo.StringOp &&
                (io->AccessInfo.IsWrite || io->PortNumber > 255u);
            store->after_ins = io->AccessInfo.StringOp;
            store->length = 0u;
            if (store->after_ins && (io->AccessInfo.IsWrite || !io->AccessInfo.RepPrefix))
                return;
        } else if (io->AccessInfo.StringOp) {
            if (!io->AccessInfo.RepPrefix) return;
        } else {
            if (vp->ExecutionState.EferLma) return;
            store->scalar_port = LIB_TRUE;
        }
        if (store->scalar_port || store->real_dx) {
            store->site = (lib_u8)((store->instruction ^ (store->instruction >> 7u) ^
                io->PortNumber) & 63u);
            /* Only the same instruction and actual DX/immediate port
             * can reuse a probe delay or a short-pair prediction. */
            whp_origin *origin = &store->origin[store->site];
            if (origin->ip != store->instruction || origin->port != io->PortNumber) {
                store->delay[store->site] = 0u;
                *origin = (whp_origin){.ip = store->instruction, .port = io->PortNumber};
            }
        }
        store->destination = io->PortNumber;
    } else {
        const WHV_MEMORY_ACCESS_CONTEXT *memory = &event->MemoryAccess;
        if (event->ExitReason != WHvRunVpExitReasonMemoryAccess ||
            !memory->AccessInfo.GpaUnmapped || memory->Gpa > LIB_UINT32_MAX ||
            !memory_candidate(memory, store->real)) return;
        store->destination = (lib_u32)memory->Gpa;
        if (!store->real && memory->AccessInfo.AccessType == WHvMemoryAccessWrite && x86_core_base_cpu_address_offset(vp->Rip) <= 4090u)
            store->width = fast_width(memory->InstructionBytes, memory->InstructionByteCount);
        if (store->width) lib_memory_copy(store->loop, memory->InstructionBytes, store->width);
    }
    /* Back off expensive VP state reads after a failed continuation,
     * never device transfers. A mode change can only delay speculation. */
    lib_u8 *delay = probe_delay(store);
    if ((!store->real || store->real_dx) && *delay && *delay != PAIR_HINT) {
        --*delay;
        return;
    }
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

/* MOV low,[base]; AND reg,mask; MOV [base],low; ADD base,stride;
 * DEC count; optional save before JNZ and reload on the taken edge. */
static lib_bool masked_loop(whp_store *s, const lib_u8 *op, lib_u32 offset)
{
    if (offset < 4u || offset > 4088u || op[-4] != 0x8au || op[-3] != op[1] ||
        op[-2] != 0x23u || (op[-1] & 0xf8u) != 0xc0u + 8u * s->value ||
        op[3] != 0xc0u + s->dest || !op[4] || op[4] > 127u ||
        (op[5] & 0xf8u) != 0x48u) return LIB_FALSE;
    s->mask = op[-1] & 7u;
    s->counter = op[5] & 7u;
    if (s->counter == s->dest || s->counter == s->value || s->counter == 4u ||
        s->value == s->dest || s->mask == s->dest || s->mask == s->counter ||
        s->mask == s->value) return LIB_FALSE;
    if (op[6] == 0x75u && op[7] == 0xf4u) {
        s->length = 12u;
        s->kind = STORE_MASK;
    } else {
        if (offset < 7u || offset > 4085u || s->counter == 5u ||
            op[6] != 0x89u || op[7] != 0x45u + 8u * s->dest ||
            op[9] != 0x75u || op[10] != 0xeeu ||
            op[-7] != 0x8bu || op[-6] != op[7] || op[-5] != op[8]) return LIB_FALSE;
        s->length = 18u;
        s->kind = STORE_SPILL;
    }
    s->stride = op[4];
    s->input = s->value;
    const lib_u32 prefix = s->length == 12u ? 4u : 7u;
    s->code.physical -= prefix;
    lib_memory_copy(s->loop, op - prefix, s->length);
    return LIB_TRUE;
}

static lib_bool byte_loop(whp_store *store, const lib_u8 *op, lib_u32 offset)
{
    if ((op[3] & 0xf8u) != 0x48u || op[4] != 0x75u) return LIB_FALSE;
    store->counter = op[3] & 7u;
    if (store->counter == store->dest || store->counter == store->value ||
        store->dest == store->value || store->counter == 4u) return LIB_FALSE;
    if (op[5] == 0xfau) {
        store->kind = STORE_FILL;
        store->length = 6u;
    } else if (op[5] == 0xf7u && offset >= 3u && op[-3] == 0x8au &&
        op[-2] == 0x45u + store->value * 8u && store->counter != 5u) {
        store->kind = STORE_RELOAD;
        store->length = 9u;
        store->code.physical -= 3u;
    } else {
        if (offset < 2u || op[5] != 0xf8u || op[-2] != 0x8au ||
            (op[-1] & 0xe7u) != store->dest) return LIB_FALSE;
        store->input = op[-1] >> 3u;
        if (store->input == store->dest || store->input == store->counter)
            return LIB_FALSE;
        store->kind = STORE_LATCH;
        store->length = 8u;
        store->code.physical -= 2u;
    }
    return LIB_TRUE;
}

/* All branches return to a byte load or the retired store. Keep the
 * entire sequence in one proven code page, including backward targets. */
static lib_bool decode(whp_store *store, const lib_u8 *op)
{
    const lib_u32 offset = x86_core_base_cpu_address_offset(store->instruction);
    if (lib_memory_compare(op, store->loop, store->width)) return LIB_FALSE;
    store->dest = op[1] & 7u;
    store->value = (op[1] >> 3u) & 3u;
    store->pending_write = LIB_FALSE;
    store->stride = 1u;
    store->source.directory = LIB_NULL;
    if (store->width == 2u && op[2] == 0x83u) return masked_loop(store, op, offset);
    if (store->width == 3u) {
        store->kind = STORE_SEQUENCE;
        store->length = 3u;
        return LIB_TRUE;
    }
    if (op[2] != 0x40u + store->dest) return LIB_FALSE;
    if (offset >= 4u && offset <= 4089u && copy_loop(op - 4)) {
        store->kind = STORE_COPY;
        store->length = 11u;
        store->index = op[3] & 7u;
        store->counter = op[4] & 7u;
        store->code.physical -= 4u;
    } else if (!byte_loop(store, op, offset)) return LIB_FALSE;
    op -= offset - x86_core_base_cpu_address_offset(store->code.physical);
    lib_memory_copy(store->loop, op, store->length);
    return LIB_TRUE;
}

/* A spilled pointer must be an ordinary aligned writable DWORD. Reject
 * aliases of instruction bytes and any translation used by this run. */
static lib_bool separate(const whp_translation *page, lib_uptr start)
{
    return (!page->pointer || lib_pointer_to_uptr(page->pointer) - start >= 4096u) &&
        lib_pointer_to_uptr(page->directory) - start >= 4096u &&
        lib_pointer_to_uptr(page->table) - start >= 4096u;
}

static lib_bool prove_spill(whp_store *s, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map, const WHV_REGISTER_VALUE *root)
{
    const lib_u32 address = x86_core_base_cpu_address_add(s->registers[5].Reg32,
            (lib_u32)x86_core_base_cpu_data_signed(s->loop[2], 8u), 32u);
    if ((address & 3u) || !prove(s, &s->source, partition, map, root, address,
            WHvTranslateGvaFlagValidateWrite)) return LIB_FALSE;
    const x86_core_base_region page = x86_core_base_machine_memory_map_page(map, s->source.physical & ~4095u);
    if (!page.backing || !page.writable || page.parity_map ||
        lib_pointer_to_uptr(plain(map, s->code.physical)) - page.backing < 4096u ||
        !separate(&s->source, page.backing) || !separate(&s->target, page.backing) ||
        !separate(&s->code, page.backing)) return LIB_FALSE;
    s->spill = lib_uptr_to_pointer(page.backing + x86_core_base_cpu_address_offset(address));
    return LIB_TRUE;
}

static lib_bool conventional(const WHV_X64_SEGMENT_REGISTER *segment)
{
    return segment->Base == (lib_u32)segment->Selector * 16u &&
        segment->Limit >= 65535u && (segment->Attributes & 0x7fffu) == 0x93u;
}

void whp_store_commit(whp_store *store)
{
    lib_memory_copy(store->committed, store->registers, sizeof(store->committed));
    store->partial = LIB_FALSE;
    store->dirty = LIB_TRUE;
}

/* A partial snapshot owns only the accumulator, RIP and flags. */
lib_bool whp_store_retire(whp_store *s, const WHV_RUN_VP_EXIT_CONTEXT *event,
    const WHV_REGISTER_NAME *ids, UINT32 count, const WHV_REGISTER_VALUE *values)
{
    lib_bool rip = LIB_FALSE, accumulator = event->IoPortAccess.AccessInfo.IsWrite;
    s->committed[0].Reg64 = event->IoPortAccess.Rax;
    s->committed[FLAGS].Reg64 = event->VpContext.Rflags;
    for (UINT32 i = 0; i < count; ++i) {
        switch (ids[i]) {
        case WHvX64RegisterRip: s->committed[IP] = values[i]; rip = LIB_TRUE; break;
        case WHvX64RegisterRax: s->committed[0] = values[i]; accumulator = LIB_TRUE; break;
        case WHvX64RegisterRflags: s->committed[FLAGS] = values[i]; break;
        default: return LIB_FALSE;
        }
    }
    if (!rip || !accumulator) return LIB_FALSE;
    s->dirty = s->partial = LIB_TRUE;
    return LIB_TRUE;
}

/* The REP transfer has retired. Keep its result separate from the
 * speculative cursor, including when the following IN cannot run. */
lib_bool whp_store_input(whp_store *store, WHV_PARTITION_HANDLE partition, lib_u32 end)
{
    WHV_REGISTER_VALUE *v = store->registers;
    if (FAILED(WHvGetVirtualProcessorRegisters(partition, 0u, names, ES + 1u, v)))
        return LIB_FALSE;
    v[IP].Reg64 += store->length;
    v[7].Reg64 = end;
    v[1].Reg64 = 0u;
    whp_store_commit(store);
    return LIB_TRUE;
}

static lib_bool interrupted(const WHV_REGISTER_VALUE *v, lib_bool vm86)
{
    return (v[FLAGS].Reg32 & FLAG_TRACE_RESUME_VM) != (vm86 ? 0x20000u : 0u) ||
        (v[DEBUG].Reg32 & 255u) ||
        v[SCALAR_PENDING].PendingInterruption.InterruptionPending || v[INTERRUPT].InterruptState.InterruptShadow;
}

/* Prove one contiguous piece of each stream. Leave a straddling
 * element, a fault or a non-flat descriptor to the SDK before any I/O. */
static lib_bool string_page(WHV_PARTITION_HANDLE partition, const WHV_VP_EXIT_CONTEXT *vp,
    const WHV_X64_SEGMENT_REGISTER *segment, lib_u32 cursor, lib_u32 mask, lib_bool write,
    whp_string *plan)
{
    const lib_bool vm86 = (vp->Rflags & 0x20000u) != 0u;
    if (vm86) {
        if (segment->Attributes != 0xf3u || segment->Limit != 65535u ||
            segment->Base != (lib_u32)segment->Selector * 16u) return LIB_FALSE;
    } else if (!vp->ExecutionState.Cr0Pe) {
        if (!conventional(segment)) return LIB_FALSE;
    } else if (!data_segment(segment, LIB_FALSE)) return LIB_FALSE;
    const lib_u32 width = plan->width;
    const lib_u32 index = cursor & mask;
    const lib_u32 limit = segment->Limit < mask ? segment->Limit : mask;
    lib_u32 *address = write ? &plan->target : &plan->source;
    if (index > limit || limit - index < width - 1u) return LIB_FALSE;
    const lib_u64 linear = segment->Base + index;
    if ((!vp->ExecutionState.Cr0Pe || vm86) && linear + width > 0x100000u) return LIB_FALSE;
    const lib_u32 offset = x86_core_base_cpu_address_offset((lib_u32)linear);
    if (offset + width > 4096u) return LIB_FALSE;
    const lib_u32 room = plan->step == width ? (4096u - offset) / width : offset / width + 1u;
    if (plan->count > room) plan->count = room;
    const lib_u32 delta = (plan->count - 1u) * width;
    if (plan->step == width ? delta > limit - index - (width - 1u) : delta > index)
        return LIB_FALSE;
    *address = (lib_u32)linear;
    if (!vp->ExecutionState.Cr0Pe) return LIB_TRUE;

    WHV_TRANSLATE_GVA_RESULT result;
    WHV_GUEST_PHYSICAL_ADDRESS physical;
    const WHV_TRANSLATE_GVA_FLAGS mode = write ?
        WHvTranslateGvaFlagValidateWrite : WHvTranslateGvaFlagValidateRead;
    if (FAILED(WHvTranslateGva(partition, 0u, linear, mode | WHvTranslateGvaFlagSetPageTableBits,
            &result, &physical)) || result.ResultCode != WHvTranslateGvaResultSuccess ||
        physical > LIB_UINT32_MAX) return LIB_FALSE;
    *address = (lib_u32)physical;
    return LIB_TRUE;
}

static void string_register(whp_string *plan, WHV_REGISTER_NAME id, lib_u32 value)
{
    plan->ids[plan->used] = id;
    plan->values[plan->used++] = (WHV_REGISTER_VALUE){.Reg32 = value};
}

lib_bool whp_string_prepare(whp_store *store, WHV_PARTITION_HANDLE partition,
    const WHV_RUN_VP_EXIT_CONTEXT *event, whp_string *plan)
{
    const WHV_VP_EXIT_CONTEXT *vp = &event->VpContext;
    const WHV_MEMORY_ACCESS_CONTEXT *m = &event->MemoryAccess;
    const WHV_X64_IO_PORT_ACCESS_CONTEXT *io = &event->IoPortAccess;
    const lib_bool port = event->ExitReason == WHvRunVpExitReasonX64IoPortAccess;
    const lib_bool vm86 = (vp->Rflags & 0x20000u) != 0u;
    const lib_bool wide = (vp->Cs.Attributes & 0x4000u) != 0u;
    if (vp->ExecutionState.Cpl != (vm86 ? 3u : 0u) || vp->ExecutionState.EferLma ||
        vp->ExecutionState.DebugActive || vp->ExecutionState.InterruptShadow ||
        vp->ExecutionState.InterruptionPending || (vp->Rflags & 0x10100u)) return LIB_FALSE;
    x86_core_base_cpu_decode_instruction d;
    if (!x86_core_base_cpu_decode_head(&d, port ? io->InstructionBytes : m->InstructionBytes,
            port ? io->InstructionByteCount : m->InstructionByteCount, wide,
            LIB_TRUE, LIB_FALSE, LIB_TRUE) || d.locked || d.extended ||
        (vp->InstructionLength && vp->InstructionLength != d.length) ||
        vp->Rip + d.length > vp->Cs.Limit || (!wide && vp->Rip + d.length > 65535u))
        return LIB_FALSE;
    const lib_u8 opcode = d.opcode & 0xfeu;
    plan->width = d.opcode & 1u ? d.wide : 1u;
    plan->step = vp->Rflags & 0x400u ? 0u - plan->width : plan->width;
    WHV_REGISTER_VALUE *v = store->registers;
    if (port) {
        if (!io->AccessInfo.StringOp || opcode != (io->AccessInfo.IsWrite ? 0x6eu : 0x6cu) ||
            io->AccessInfo.AccessSize != plan->width || !!d.repeat != !!io->AccessInfo.RepPrefix)
            return LIB_FALSE;
        plan->kind = io->AccessInfo.IsWrite ? STRING_OUTS : STRING_INS;
    } else {
        if ((opcode != 0xa4u && opcode != 0xaau) || !m->AccessInfo.GpaUnmapped ||
            (m->AccessInfo.AccessType != WHvMemoryAccessWrite &&
                !(opcode == 0xa4u && m->AccessInfo.AccessType == WHvMemoryAccessRead)) ||
            m->Gpa > LIB_UINT32_MAX ||
            FAILED(WHvGetVirtualProcessorRegisters(partition, 0u, names, ES + 1u, v)) ||
            interrupted(v, vm86) || v[IP].Reg64 != vp->Rip) return LIB_FALSE;
        plan->kind = opcode == 0xa4u ? STRING_MOVS : STRING_STOS;
        plan->value = v[0].Reg32;
    }

    const lib_u32 mask = d.address == 4u ? LIB_UINT32_MAX : 65535u;
    const lib_u32 cx = port ? (lib_u32)io->Rcx : v[1].Reg32;
    const lib_u32 si = port ? (lib_u32)io->Rsi : v[6].Reg32;
    const lib_u32 di = port ? (lib_u32)io->Rdi : v[7].Reg32;
    const lib_u32 count = d.repeat ? cx & mask : 1u;
    if (!count) return LIB_FALSE;
    plan->count = count;
    const WHV_X64_SEGMENT_REGISTER *es = port ? &io->Es : &v[ES].Segment;
    const lib_bool source = plan->kind == STRING_MOVS || plan->kind == STRING_OUTS;
    if (source) {
        if (d.segment && d.segment != 0x3eu && d.segment != 0x26u) return LIB_FALSE;
        const WHV_X64_SEGMENT_REGISTER *ds = port ? &io->Ds : &v[DS].Segment;
        if (!string_page(partition, vp, d.segment == 0x26u ? es : ds, si, mask, LIB_FALSE, plan))
            return LIB_FALSE;
    }
    if (plan->kind != STRING_OUTS &&
        !string_page(partition, vp, es, di, mask, LIB_TRUE, plan)) return LIB_FALSE;
    if (!port) {
        const lib_bool read = m->AccessInfo.AccessType == WHvMemoryAccessRead;
        if ((read ? plan->source : plan->target) != m->Gpa) return LIB_FALSE;
        /* A paged RAM destination could itself change the next walk. */
        if (read && vp->ExecutionState.Cr0Pe) plan->count = 1u;
    }
    const lib_u32 left = count - plan->count;
    const lib_u32 delta = plan->step * plan->count;
    string_register(plan, WHvX64RegisterRip, (lib_u32)vp->Rip + (left ? 0u : d.length));
    if (d.repeat) string_register(plan, WHvX64RegisterRcx, (cx & ~mask) | left);
    if (source) string_register(plan, WHvX64RegisterRsi, (si & ~mask) | ((si + delta) & mask));
    if (plan->kind != STRING_OUTS)
        string_register(plan, WHvX64RegisterRdi, (di & ~mask) | ((di + delta) & mask));
    plan->batch_input = plan->kind == STRING_INS && !left && !vp->ExecutionState.Cr0Pe && d.repeat &&
        d.address == 4u;
    if (plan->batch_input) store->length = d.length;
    return LIB_TRUE;
}

/* WHP can omit the linear address. Reconstruct only ordinary MOV
 * operands, cross-check the full translation before any device callback
 * and retain the register snapshot for a possible continuation. */
lib_bool whp_store_move(whp_store *s, WHV_PARTITION_HANDLE partition,
    const WHV_RUN_VP_EXIT_CONTEXT *event, whp_operand *op)
{
    const WHV_VP_EXIT_CONTEXT *vp = &event->VpContext;
    const WHV_MEMORY_ACCESS_CONTEXT *m = &event->MemoryAccess;
    const lib_bool vm86 = (vp->Rflags & 0x20000u) != 0u;
    if (!m->AccessInfo.GpaUnmapped || m->Gpa > LIB_UINT32_MAX ||
        vp->ExecutionState.Cpl != (vm86 ? 3u : 0u) || vp->ExecutionState.EferLma || vp->ExecutionState.DebugActive ||
        vp->ExecutionState.InterruptShadow || vp->ExecutionState.InterruptionPending ||
        (vp->Rflags & 0x10100u)) return LIB_FALSE;
    const lib_bool wide = vp->ExecutionState.Cr0Pe;
    if (wide != !!(vp->Cs.Attributes & 0x4000u)) return LIB_FALSE;
    if (vm86) return LIB_FALSE;
    x86_core_base_cpu_decode_instruction d;
    if (!x86_core_base_cpu_decode_head(&d, m->InstructionBytes, m->InstructionByteCount, wide,
            LIB_TRUE, LIB_FALSE, LIB_TRUE) || d.locked || d.repeat || d.extended ||
        ((d.opcode & 0xfcu) != 0x88u && (d.opcode & 0xfcu) != 0xa0u)) return LIB_FALSE;

    WHV_REGISTER_VALUE *v = s->registers;
    if (FAILED(WHvGetVirtualProcessorRegisters(partition, 0u, names, ES + 1u, v)) ||
        interrupted(v, vm86) || v[IP].Reg64 != vp->Rip) return LIB_FALSE;
    if (!wide) v[REAL_CS].Segment = vp->Cs;
    if (!whp_scalar_step(s, m->InstructionBytes, m->InstructionByteCount, op) ||
        !op->bytes || v[IP].Reg64 <= vp->Rip || v[IP].Reg64 > vp->Cs.Limit ||
        (!wide && v[IP].Reg64 > 65535u) ||
        (vp->InstructionLength && v[IP].Reg64 != vp->Rip + vp->InstructionLength) ||
        m->AccessInfo.AccessType != (op->write ? WHvMemoryAccessWrite : WHvMemoryAccessRead) ||
        x86_core_base_cpu_address_offset(op->address) + op->bytes > 4096u) return LIB_FALSE;
    if (!(v[CR0].Reg32 & 0x80000000u)) return op->address == m->Gpa;
    WHV_TRANSLATE_GVA_RESULT result;
    WHV_GUEST_PHYSICAL_ADDRESS physical;
    return SUCCEEDED(WHvTranslateGva(partition, 0u, op->address,
        op->write ? WHvTranslateGvaFlagValidateWrite : WHvTranslateGvaFlagValidateRead,
        &result, &physical)) && result.ResultCode == WHvTranslateGvaResultSuccess && physical == m->Gpa;
}

static lib_bool begin_store(whp_store *store, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map)
{
    WHV_REGISTER_VALUE *v = store->registers;
    if ((!store->dirty || store->partial) &&
        FAILED(WHvGetVirtualProcessorRegisters(partition, 0u, names, ES + 1u, v)))
        return LIB_FALSE;
    if (store->partial) {
        v[0] = store->committed[0];
        v[IP] = store->committed[IP];
        v[FLAGS] = store->committed[FLAGS];
    }
    if (interrupted(v, LIB_FALSE)) return LIB_FALSE;
    if (store->real) {
        if (v[CR0].Reg32 & 0x80000001u || store->instruction >= 0x100000u ||
            !conventional(&v[DS].Segment) || !conventional(&v[SS].Segment) ||
            !conventional(&v[ES].Segment)) return LIB_FALSE;
        store->code_count = 0u;
        store->source.region.bytes = store->target.region.bytes = 0u;
        v[REAL_CS].Segment = (WHV_X64_SEGMENT_REGISTER){.Base = store->code_base, .Limit = 65535u};
        store->code.physical = store->instruction;
        store->first_code = plain(map, store->instruction & ~4095u);
        if (store->port) {
            const lib_u32 offset = x86_core_base_cpu_address_offset(store->instruction);
            if (!store->first_code) return LIB_FALSE;
            if (store->real_dx) {
                const lib_u8 *code = store->first_code + offset;
                const lib_u32 length = store->code_base + v[IP].Reg32 - store->instruction;
                if (length == 1u) {
                    if ((code[0] & 0xfcu) != 0xecu) return LIB_FALSE;
                } else if (length != 2u || offset == PAGE_MASK || code[0] != 0x66u ||
                    (code[1] & 0xfdu) != 0xedu) return LIB_FALSE;
            } else if (store->after_ins) {
                if (v[1].Reg32 || !store->length || offset + store->length > 4096u ||
                    store->code_base + v[IP].Reg32 != store->instruction + store->length) return LIB_FALSE;
            } else if (offset > 4094u ||
                store->first_code[offset] != 0xe4u ||
                store->first_code[offset + 1u] != store->destination ||
                store->code_base + v[IP].Reg32 != store->instruction + 2u) return LIB_FALSE;
        }
        store->kind = STORE_SCALAR;
        return LIB_TRUE;
    }
    if (!(v[CR0].Reg32 & 0x80000000u) ||
        !data_segment(&v[DS].Segment, LIB_FALSE) || !data_segment(&v[SS].Segment, LIB_TRUE))
        return LIB_FALSE;
    if (!prove(store, &store->code, partition, map, v, store->instruction,
            WHvTranslateGvaFlagValidateExecute)) return LIB_FALSE;
    const lib_u8 *code = plain(map, store->code.physical);
    if (!code) return LIB_FALSE;
    if (!store->width || v[IP].Reg64 != store->instruction + store->width || !decode(store, code)) {
        store->kind = STORE_SCALAR;
        store->source.directory = LIB_NULL;
        store->target.directory = LIB_NULL;
        store->scratch.directory = LIB_NULL;
        store->first_code = code - x86_core_base_cpu_address_offset(store->instruction);
        store->used = 0u;
        store->steps = 0u;
        store->writable_page = 0u;
        store->code_count = 0u;
        return data_segment(&v[ES].Segment, LIB_FALSE);
    }
    lib_u32 address = v[store->dest].Reg32;
    if (store->kind == STORE_SEQUENCE)
        address += (lib_u32)(lib_i32)(lib_i8)code[2];
    if (!prove(store, &store->target, partition, map, v, address,
            WHvTranslateGvaFlagValidateWrite) || store->target.physical != store->destination)
        return LIB_FALSE;
    if (store->kind == STORE_SPILL && !prove_spill(store, partition, map, v))
        return LIB_FALSE;
    if (store->kind == STORE_LATCH || store->kind == STORE_MASK || store->kind == STORE_SPILL) {
        whp_translation read;
        return prove(store, &read, partition, map, v, address,
            WHvTranslateGvaFlagValidateRead) && read.physical == store->destination;
    }
    if (store->kind == STORE_RELOAD) {
        const lib_u32 slot = x86_core_base_cpu_address_add(v[5].Reg32,
            (lib_u32)x86_core_base_cpu_data_signed(store->loop[2], 8u), 32u);
        return prove(store, &store->source, partition, map, v, slot, WHvTranslateGvaFlagValidateRead);
    }
    if (store->kind != STORE_COPY) return LIB_TRUE;
    const lib_u32 source = x86_core_base_cpu_address_indexed(v[5].Reg32,
        v[store->index].Reg32, 0u, (lib_u32)x86_core_base_cpu_data_signed(store->loop[3], 8u));
    return prove(store, &store->source, partition, map, v, source, WHvTranslateGvaFlagValidateRead);
}

static lib_bool still_valid(const whp_store *store, x86_core_base_machine_memory_map *map)
{
    if (store->kind == STORE_SCALAR) return store->real || unchanged(&store->code);
    const lib_u8 *code = plain(map, store->code.physical);
    return code && unchanged(&store->code) && unchanged(&store->target) &&
        (!store->source.directory || unchanged(&store->source)) &&
        !lib_memory_compare(store->loop, code, store->length);
}

/* Retire pointer arithmetic, DEC and taken JNZ. A proven stack store
 * precedes the device read. Device or VP failure is terminal, never replay. */
static lib_bool advance_loop(whp_store *store, x86_core_base_machine_memory_map *map)
{
    WHV_REGISTER_VALUE *v = store->registers;
    const x86_core_base_cpu_alu_result step = x86_core_base_cpu_alu_step(v[store->counter].Reg32, 32u, LIB_TRUE);
    const lib_u32 count = step.value;
    if (!count) return LIB_FALSE;
    if (store->kind == STORE_COPY || store->kind == STORE_RELOAD) {
        const lib_bool indexed = store->kind == STORE_COPY;
        const lib_u32 source = store->source.physical + (indexed ? 1u : 0u);
        if (indexed && !x86_core_base_cpu_address_offset(source)) return LIB_FALSE;
        const lib_u8 *byte = plain(map, source);
        if (!byte) return LIB_FALSE;
        store->source.physical = source;
        if (indexed) v[store->index].Reg64 = x86_core_base_cpu_address_add(v[store->index].Reg32, 1u, 32u);
        v[store->value].Reg8 = *byte;
    }
    v[store->dest].Reg64 = x86_core_base_cpu_address_add(v[store->dest].Reg32, store->stride, 32u);
    if (store->kind == STORE_SPILL)
        lib_memory_copy(store->spill, &v[store->dest].Reg32, sizeof(lib_u32));
    if (store->kind == STORE_MASK || store->kind == STORE_SPILL)
        v[FLAGS].Reg32 &= ~1u; /* positive ADD proven not to cross a page */
    v[store->counter].Reg64 = count;
    v[FLAGS].Reg64 = (v[FLAGS].Reg32 & ~X86_CORE_BASE_CPU_ALU_STEP) | step.flags;
    return LIB_TRUE;
}

/* Adjacent MOV [base+disp8],low-byte. No wrap from +127 to -128. */
static lib_bool advance_sequence(whp_store *store, x86_core_base_machine_memory_map *map)
{
    if (x86_core_base_cpu_address_offset(store->code.physical) > 4090u || store->loop[2] == 127u)
        return LIB_FALSE;
    const lib_u8 *next = plain(map, store->code.physical + 3u);
    if (!next || next[0] != 0x88u || next[1] != store->loop[1] ||
        next[2] != (lib_u8)(store->loop[2] + 1u)) return LIB_FALSE;
    store->loop[2] = next[2];
    store->code.physical += 3u;
    store->registers[IP].Reg64 += 3u;
    return LIB_TRUE;
}

static void apply_mask(whp_store *store)
{
    WHV_REGISTER_VALUE *v = store->registers;
    const x86_core_base_cpu_alu_result out = x86_core_base_cpu_alu_and(v[store->value].Reg32, v[store->mask].Reg32, 32u);
    v[store->value].Reg64 = out.value;
    /* AF is undefined. Keep the established VP choice of zero. */
    v[FLAGS].Reg64 = (v[FLAGS].Reg32 & ~X86_CORE_BASE_CPU_ALU_ALL) | out.flags;
}

static lib_status transfer(whp_store *store,
    x86_core_base_machine_memory_map *map, const x86_core_base_devices *devices, void *owner, lib_bool *completed)
{
    WHV_REGISTER_VALUE *v = store->registers;
    if (!store->pending_write) {
        if (x86_core_base_cpu_address_offset(store->target.physical) + store->stride > PAGE_MASK)
            return LIB_STATUS_OK;
        store->target.physical += store->stride;
        if (store->kind == STORE_SEQUENCE ? !advance_sequence(store, map) :
            !advance_loop(store, map)) return LIB_STATUS_OK;
    }

    /* A latch read and its store are separate Machine turns. On interruption
     * the VP resumes at the store, with the actual read already committed. */
    const lib_bool masked = store->kind == STORE_MASK || store->kind == STORE_SPILL;
    const lib_bool paired = masked || store->kind == STORE_LATCH;
    const lib_bool read = paired && !store->pending_write;
    if (masked && store->pending_write) apply_mask(store);
    lib_u8 data = read ? 0u : v[store->value].Reg8;
    lib_status status = devices->memory(owner, store->target.physical, 1u, !read, &data);
    if (status != LIB_STATUS_OK) return status;
    if (read) v[store->input].Reg8 = data;
    if (paired) {
        store->pending_write = read;
        v[IP].Reg64 = read ? store->instruction - (masked ? 2u : 0u) : store->instruction + 2u;
    }
    whp_store_commit(store);
    *completed = LIB_TRUE;
    return LIB_STATUS_OK;
}

/* Translation reuse is confined to the same linear page and access kind.
 * A changed walk always ends the grant, even if the new mapping is valid. */
static lib_bool resolve(whp_store *s, whp_translation *page, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map, const WHV_REGISTER_VALUE *root, lib_u32 address, lib_u8 bytes, lib_bool write)
{
    if (x86_core_base_cpu_address_offset(address) + bytes > PAGE_MASK + 1u) return LIB_FALSE;
    if (s->real) {
        if (address >= 0x100000u) return LIB_FALSE;
        page->physical = address;
        const lib_u32 frame = address & ~4095u;
        if (!page->region.bytes || page->region.address != frame)
            page->region = x86_core_base_machine_memory_map_page(map, frame);
        return LIB_TRUE;
    }
    const WHV_TRANSLATE_GVA_FLAGS access = write ? WHvTranslateGvaFlagValidateWrite : WHvTranslateGvaFlagValidateRead;
    if (page->directory) {
        if (!unchanged(page)) return LIB_FALSE;
        if (page->linear == (address & ~4095u) && (page->access & access)) {
            page->physical = (page->physical & ~4095u) | x86_core_base_cpu_address_offset(address);
            return LIB_TRUE;
        }
    }
    page->linear = address & ~4095u;
    page->access = access;
    if (!prove(s, page, partition, map, root, address, access)) return LIB_FALSE;
    page->region = x86_core_base_machine_memory_map_page(map, page->physical & ~4095u);
    return LIB_TRUE;
}

lib_status whp_store_flush(whp_store *s, WHV_PARTITION_HANDLE partition)
{
    if (!s->dirty) return LIB_STATUS_OK;
    if (s->partial) {
        const WHV_REGISTER_NAME ids[] = {WHvX64RegisterRax, WHvX64RegisterRip, WHvX64RegisterRflags};
        const WHV_REGISTER_VALUE data[] = {s->committed[0], s->committed[IP], s->committed[FLAGS]};
        if (FAILED(WHvSetVirtualProcessorRegisters(partition, 0u, ids, 3u, data)))
            return LIB_STATUS_IO_ERROR;
        s->partial = LIB_FALSE;
    } else if (FAILED(WHvSetVirtualProcessorRegisters(partition, 0u, names, FLAGS + 1u, s->committed)))
        return LIB_STATUS_IO_ERROR;
    s->dirty = LIB_FALSE;
    return LIB_STATUS_OK;
}

/* An immediate-port pair can use the SDK accumulator and cursor without
 * fetching eight GPRs or data segments. Admit only operations whose entire
 * register footprint is AX/EAX, EIP and FLAGS. The normal decoder executes
 * them. On a changed shape the original retired operand is still committed. */
static lib_bool accumulator_step(const lib_u8 *code, lib_u32 left)
{
    if (left < 2u) return LIB_FALSE;
    switch (code[0]) {
    case 0x88u: case 0x8au: return (code[1] & 0xdbu) == 0xc0u;
    case 0xc1u: return (code[1] & 0xc7u) == 0xc0u;
    case 0xb0u: case 0xb4u: case 0xe4u: case 0xe5u: case 0xe6u: case 0xe7u: return LIB_TRUE;
    default: return LIB_FALSE;
    }
}

static lib_bool short_operand(whp_store *s, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map, whp_operand *op)
{
    WHV_REGISTER_VALUE *v = s->registers;
    if (FAILED(WHvGetVirtualProcessorRegisters(partition, 0u, names + DEBUG,
            CR4 - DEBUG + 1u, v + DEBUG))) return LIB_FALSE;
    v[0] = s->committed[0];
    v[IP] = s->committed[IP];
    v[FLAGS] = s->committed[FLAGS];
    if (interrupted(v, LIB_FALSE) || (v[CR0].Reg32 & 0x80000001u) != 0x80000001u ||
        !prove(s, &s->code, partition, map, v, s->instruction, WHvTranslateGvaFlagValidateExecute))
        return LIB_FALSE;
    const lib_u8 *page = plain(map, s->code.physical & ~4095u);
    if (!page) return LIB_FALSE;
    for (lib_u8 i = 0u; i < 4u; ++i) {
        if ((v[IP].Reg64 ^ s->instruction) > PAGE_MASK) return LIB_FALSE;
        const lib_u32 offset = x86_core_base_cpu_address_offset(v[IP].Reg32);
        const lib_u32 left = 4096u - offset;
        if (!accumulator_step(page + offset, left) ||
            !whp_scalar_step(s, page + offset, left, op)) return LIB_FALSE;
        if (op->bytes) return op->action == OPERAND_IMMEDIATE_PORT;
    }
    return LIB_FALSE;
}

static lib_status commit_operand(whp_store *s, WHV_PARTITION_HANDLE partition,
    const x86_core_base_devices *devices, void *owner, whp_operand *op,
    lib_u8 *destination, lib_bool *completed)
{
    const lib_u16 port = op->action == OPERAND_IMMEDIATE_PORT ?
        (lib_u16)op->address : s->registers[2].Reg16;
    if (op->action == OPERAND_INPUT_WORDS) {
        WHV_REGISTER_VALUE *v = s->registers;
        *completed = s->input_words(owner, port, op->address, v[1].Reg32);
        if (*completed) {
            v[7].Reg64 += v[1].Reg32 * 2u;
            v[1].Reg64 = 0u;
        } else {
            /* Prefix RAM and segments already retired. Resume on REP,
             * with the original destination and count and no bus effect. */
            v[IP].Reg64 = op->start;
        }
        whp_store_commit(s);
        return LIB_STATUS_OK;
    }
    if (op->action == OPERAND_COMPARE) {
        op->mask = op->value;
        op->value = 0u;
    }
    lib_status status = op->port ?
        s->bus->transfer(owner, port, op->bytes, op->write, &op->value) :
        devices->memory(owner, op->address, op->bytes, op->write, (lib_u8 *)&op->value);
    if (status != LIB_STATUS_OK) return status;
    if (destination) lib_memory_copy(destination, &op->value, op->bytes);
    else if (!op->write) whp_scalar_result(s->registers, op, op->value);
    s->partial = s->kind == STORE_PAIR;
    if (s->partial) {
        s->committed[0] = s->registers[0];
        s->committed[IP] = s->registers[IP];
        s->committed[FLAGS] = s->registers[FLAGS];
        s->dirty = LIB_TRUE;
    } else whp_store_commit(s);
    if (s->real && !s->port) status = whp_store_flush(s, partition);
    if (op->port) s->bus->complete(owner, port, op->bytes, op->write);
    if (status != LIB_STATUS_OK) return status;
    *completed = LIB_TRUE;
    return LIB_STATUS_OK;
}

/* Tentative plain RAM changes are published only at a device boundary. */
typedef struct pending_update {
    lib_u8 *data;
    lib_u32 value;
    lib_u8 bytes;
    lib_u32 original;
} pending_update;

static lib_bool distinct(const pending_update *update, const whp_translation *walk)
{
    return !update->data || separate(walk, lib_pointer_to_uptr(update->data) & ~(lib_uptr)4095u);
}

static lib_bool stage(whp_store *s, x86_core_base_machine_memory_map *map, const whp_operand *op,
    x86_core_base_region page)
{
    if (!page.backing || !page.writable || page.parity_map ||
        page.backing != x86_core_base_machine_memory_map_storage(map).backing + (op->address & ~4095u) ||
        lib_pointer_to_uptr(s->first_code) - page.backing < 4096u)
        return LIB_FALSE;
    if (!s->real && !separate(&s->code, page.backing)) return LIB_FALSE;
    for (lib_u8 i = 0u; i < s->code_count; ++i) {
        const whp_translation *code = &s->code_pages[i];
        if (code->region.backing == page.backing || (!s->real && !separate(code, page.backing)))
            return LIB_FALSE;
    }
    if (s->real) return LIB_TRUE;
    for (lib_u8 i = 0u; i < s->used; ++i)
        if (!separate(&s->pages[i], page.backing)) return LIB_FALSE;
    s->writable_page = page.backing;
    return LIB_TRUE;
}

static lib_u32 staged_value(const lib_u8 *data, lib_u8 bytes,
    const pending_update *updates, lib_u8 count)
{
    lib_u32 value = 0u;
    const lib_uptr start = lib_pointer_to_uptr(data);
    if (bytes == 4u) value = word(data);
    else if (bytes == 1u) value = *data;
    else lib_memory_copy(&value, data, 2u);
    /* Read through partial stack writes, e.g. PUSH dword after MOV byte.
     * Apply overlaps in program order, newest bytes win. */
    for (lib_u8 i = 0u; i < count; ++i) {
        const pending_update *update = &updates[i];
        const lib_uptr prior = lib_pointer_to_uptr(update->data);
        if (start - prior >= update->bytes && prior - start >= bytes) continue;
        const lib_uptr first = prior > start ? prior : start;
        const lib_uptr last = prior + update->bytes < start + bytes ?
            prior + update->bytes : start + bytes;
        lib_memory_copy((lib_u8 *)&value + (first - start),
            (const lib_u8 *)&update->value + (first - prior), last - first);
    }
    return value;
}

static lib_bool ram_operand(whp_store *s, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map, whp_operand *op, lib_u8 **destination,
    const pending_update *updates, lib_u8 count)
{
    const lib_u32 linear = op->to_ram ? op->address : op->value;
    if (!resolve(s, &s->source, partition, map, s->registers, linear,
            op->bytes, op->to_ram)) return LIB_FALSE;
    const lib_u32 physical = s->source.physical;
    const x86_core_base_region page = s->source.region;
    if (!page.backing || page.parity_map) return LIB_FALSE;
    lib_u8 *data = lib_uptr_to_pointer(page.backing + x86_core_base_cpu_address_offset(physical));
    if (op->to_ram) {
        if (count || !page.writable || !separate(&s->source, page.backing) ||
            !separate(&s->code, page.backing) ||
            lib_pointer_to_uptr(plain(map, s->code.physical)) - page.backing < 4096u)
            return LIB_FALSE;
        *destination = data;
    } else {
        if (!s->real) {
            for (lib_u8 i = 0u; i < count; ++i)
                if (!distinct(&updates[i], &s->source)) return LIB_FALSE;
            s->writable_page = 0u;
        }
        op->value = staged_value(data, op->bytes, updates, count);
    }
    return LIB_TRUE;
}

static lib_bool read_ram(whp_store *s, x86_core_base_region page, whp_operand *op,
    const pending_update *updates, lib_u8 count)
{
    if (!page.backing || page.parity_map) return LIB_FALSE;
    const lib_u8 *data = lib_uptr_to_pointer(page.backing + x86_core_base_cpu_address_offset(op->address));
    return whp_scalar_result(s->registers, op, staged_value(data, op->bytes, updates, count));
}

/* Near helpers can straddle a code-page boundary. Validate the new
 * instruction page independently, including against uncommitted stores. */
static const lib_u8 *instruction_page(whp_store *s, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map, lib_u32 linear, const pending_update *updates, lib_u8 count)
{
    if (!((linear ^ s->instruction) & ~4095u)) return s->first_code;
    const lib_u32 base = linear & ~4095u;
    for (lib_u8 i = 0u; i < s->code_count; ++i) {
        const whp_translation *prior = &s->code_pages[i];
        if (prior->linear == base)
            return (s->real || unchanged(prior)) ? lib_uptr_to_pointer(prior->region.backing) : LIB_NULL;
    }
    if (s->code_count == sizeof(s->code_pages) / sizeof(s->code_pages[0])) return LIB_NULL;
    whp_translation *next = &s->code_pages[s->code_count++];
    if (s->real) {
        if (base >= 0x100000u) return LIB_NULL;
        next->physical = base;
    } else if (!prove(s, next, partition, map, s->registers, linear,
            WHvTranslateGvaFlagValidateExecute)) return LIB_NULL;
    s->writable_page = 0u;
    next->linear = base;
    const lib_u8 *page = plain(map, next->physical & ~4095u);
    if (!page) return LIB_NULL;
    next->region.backing = lib_pointer_to_uptr(page);
    for (lib_u8 i = 0; i < count; ++i)
        if ((!s->real && !distinct(&updates[i], next)) ||
            lib_pointer_to_uptr(updates[i].data) - lib_pointer_to_uptr(page) < 4096u)
            return LIB_NULL;
    return page;
}

static whp_translation *operand_page(whp_store *s, const whp_operand *op)
{
    if (s->real) return &s->target;
    for (lib_u8 i = 0u; i < s->used; ++i) {
        whp_translation *page = &s->pages[i];
        if (page->linear == (op->address & ~4095u) &&
            (page->access & (op->write ? WHvTranslateGvaFlagValidateWrite : WHvTranslateGvaFlagValidateRead)))
            return page;
    }
    if (s->used == sizeof(s->pages) / sizeof(s->pages[0])) return LIB_NULL;
    whp_translation *page = &s->pages[s->used++];
    page->directory = LIB_NULL;
    return page;
}

enum { MAX_UPDATES = 24 };

static lib_bool save_update(whp_store *s, x86_core_base_machine_memory_map *map,
    const whp_operand *op, pending_update *updates, lib_u8 *count, const whp_translation *walk)
{
    const lib_uptr base = walk->region.backing;
    if ((s->real || !base || s->writable_page != base) && !stage(s, map, op, walk->region))
        return LIB_FALSE;
    pending_update entry = {
        .data = lib_uptr_to_pointer(base + x86_core_base_cpu_address_offset(op->address)), .bytes = op->bytes
    };
    /* Fold into the most recent overlapping store only when it
     * contains the entire operand. Otherwise forward in write order. */
    const lib_uptr start = lib_pointer_to_uptr(entry.data);
    for (lib_u8 i = *count; i; --i) {
        pending_update *prior = &updates[i - 1u];
        const lib_uptr base_address = lib_pointer_to_uptr(prior->data);
        const lib_uptr offset = start - base_address;
        if (offset >= prior->bytes && base_address - start >= entry.bytes) continue;
        if (offset >= prior->bytes || offset + entry.bytes > prior->bytes) break;
        lib_u8 *part = (lib_u8 *)&prior->value + offset;
        lib_u32 value = op->value;
        if (op->action != OPERAND_MOV) {
            value = 0u;
            lib_memory_copy(&value, part, entry.bytes);
            value = whp_scalar_modify(s->registers, op, value);
        }
        lib_memory_copy(part, &value, entry.bytes);
        return LIB_TRUE;
    }
    if (*count == MAX_UPDATES) return LIB_FALSE;
    if (op->action == OPERAND_MOV) entry.value = op->value;
    else {
        entry.original = staged_value(entry.data, entry.bytes, updates, *count);
        entry.value = whp_scalar_modify(s->registers, op, entry.original);
    }
    updates[(*count)++] = entry;
    return LIB_TRUE;
}

enum operand_route { STOP_GRANT, LOCAL_OPERAND, DEVICE_OPERAND };

static enum operand_route route_memory(whp_store *s, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map, whp_operand *op, pending_update *updates,
    lib_u8 *count, lib_bool mixed)
{
    const lib_u8 prior = s->used;
    whp_translation *walk = operand_page(s, op);
    if (!walk || !resolve(s, walk, partition, map, s->registers,
            op->address, op->bytes, op->write)) return STOP_GRANT;
    /* A new walk invalidates the stack proof. Existing walks were
     * already checked when each plain write was staged. */
    if (s->used != prior) {
        s->writable_page = 0u;
        for (lib_u8 i = 0; i < *count; ++i)
            if (!distinct(&updates[i], walk)) return STOP_GRANT;
    }
    op->address = walk->physical;
    /* WHP handles the local APIC in the VP. A translated TPR access can
     * follow a port or MMIO exit without a Machine provider. Stop before
     * committing even the staged prefix and let the VP arbitrate it. */
    if ((op->address & ~4095u) == 0xfee00000u) return STOP_GRANT;
    const lib_bool original = !s->port && !((op->address ^ s->destination) & ~4095u);
    if (original || (mixed && !walk->region.backing)) {
        if (op->stack) return STOP_GRANT;
        return op->action == OPERAND_MOV || (!op->write && op->action == OPERAND_COMPARE) ?
            DEVICE_OPERAND : STOP_GRANT;
    }
    if (op->from_ram || op->action == OPERAND_COMPARE) return STOP_GRANT;
    const lib_bool ok = op->write ? save_update(s, map, op, updates, count, walk) :
        read_ram(s, walk->region, op, updates, *count);
    return ok ? LOCAL_OPERAND : STOP_GRANT;
}

static lib_bool decode_next(whp_store *s, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map, whp_operand *op, const pending_update *updates, lib_u8 count)
{
    const lib_u32 ip = s->registers[IP].Reg32;
    if (s->real && ip > 65520u) return LIB_FALSE;
    const lib_u32 linear = s->code_base + ip;
    const lib_u8 *page = instruction_page(s, partition, map, linear, updates, count);
    if (!page) return LIB_FALSE;
    const lib_u32 offset = x86_core_base_cpu_address_offset(linear);
    const lib_u8 *code = page + offset;
    lib_u8 joined[15];
    lib_u32 available = 4096u - offset;
    if (available < sizeof(joined) && linear <= LIB_UINT32_MAX - 14u) {
        const lib_u8 *tail = instruction_page(s, partition, map, linear + available, updates, count);
        if (!tail) return LIB_FALSE;
        lib_memory_copy(joined, code, available);
        lib_memory_copy(joined + available, tail, sizeof(joined) - available);
        code = joined;
        available = sizeof(joined);
    }
    return whp_scalar_step(s, code, available, op);
}

/* At most one bus operation. Keep all intermediate state local until
 * the final access is known to be valid and cannot require a retry. */
static lib_status scalar_transfer(whp_store *s, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map, const x86_core_base_devices *devices, void *owner, lib_bool *completed)
{
    WHV_REGISTER_VALUE *v = s->registers;
    pending_update updates[MAX_UPDATES];
    const lib_u16 es = v[ES].Segment.Selector, ds = v[DS].Segment.Selector;
    lib_u8 count = 0u;
    lib_u32 before = 0u, after = 0u;
    lib_bool locked = LIB_FALSE;
    const lib_bool mixed = !s->real && s->bus && devices->memory;
    /* Give the firmware DX path room to reach REP INSW. Keep the
     * ordinary MMIO bound and the journal size independent of this limit. */
    const lib_u8 limit = s->real ? (s->real_dx ? 64u : 48u) : (s->scalar_port ? 144u : 96u);
    for (lib_u8 i = 0u; i < limit; ++i) {
        whp_operand op = {0};
        if (!decode_next(s, partition, map, &op, updates, count)) break;
        if (!op.bytes) continue;
        lib_u8 *destination = LIB_NULL;
        if (op.port) {
            if (op.action == OPERAND_INPUT_WORDS) {
                if (!s->real_dx || !s->input_words || v[2].Reg16 == 65535u) break;
            } else if (s->real_dx) {
                if ((op.action != OPERAND_IMMEDIATE_PORT && (lib_u32)v[2].Reg16 + op.bytes > 65536u) ||
                    op.from_ram || op.to_ram || (op.action != OPERAND_MOV &&
                    op.action != OPERAND_IMMEDIATE_PORT)) break;
            } else if (s->real) {
                if (!s->port || op.write || op.bytes != 1u || op.to_ram) break;
                if (s->after_ins) {
                    if (op.action != OPERAND_MOV) break;
                } else if (op.action != OPERAND_IMMEDIATE_PORT || op.address != s->destination ||
                    s->code_base + v[IP].Reg32 != s->instruction + 2u) break;
            } else if (!s->bus || (op.action != OPERAND_IMMEDIATE_PORT &&
                (lib_u32)v[2].Reg16 + op.bytes > 65536u)) break;
        } else {
            if (s->real && s->port && !s->after_ins && !s->real_dx) break;
            const lib_bool push = op.action == OPERAND_PUSH || op.action == OPERAND_CALL;
            if (op.action == OPERAND_LOCK_OR && i) break;
            enum operand_route route = route_memory(s, partition, map, &op, updates, &count, mixed);
            /* PUSH r/m reads the source before decrementing ESP. Both
             * addresses must be plain RAM before the stack can change. */
            if (push && route == LOCAL_OPERAND)
                route = route_memory(s, partition, map, &op, updates, &count, mixed);
            if (route == STOP_GRANT) break;
            if (op.action == OPERAND_LOCK_OR) {
                locked = LIB_TRUE;
                before = updates[0].original;
                after = updates[0].value;
            }
            if (route == LOCAL_OPERAND) continue;
        }
        if (op.from_ram || op.to_ram) {
            if (!ram_operand(s, partition, map, &op, &destination, updates, count)) break;
        }
        /* The locked operation must be first. Only commit after all
         * translations and speculative operations have succeeded. */
        if (s->real && (v[ES].Segment.Selector != es || v[DS].Segment.Selector != ds)) {
            const WHV_REGISTER_NAME segments[] = {WHvX64RegisterEs, WHvX64RegisterDs};
            const WHV_REGISTER_VALUE values[] = {v[ES], v[DS]};
            if (FAILED(WHvSetVirtualProcessorRegisters(partition, 0u, segments, 2u, values)))
                return LIB_STATUS_IO_ERROR;
        }
        if (locked && (lib_u32)lib_win32_interlocked_compare_exchange(
                (volatile lib_win32_long *)updates[0].data,
                (lib_win32_long)after, (lib_win32_long)before) != before)
            break;
        for (lib_u8 j = locked && updates[0].value == after ? 1u : 0u; j < count; ++j)
            if (updates[j].bytes == 4u) lib_memory_copy(updates[j].data, &updates[j].value, 4u);
            else lib_memory_copy(updates[j].data, &updates[j].value, updates[j].bytes);
        if (s->scalar_port) s->steps += i + 1u;
        if (s->scalar_port && s->partial && op.action == OPERAND_IMMEDIATE_PORT && !count && i < 4u)
            *probe_delay(s) = PAIR_HINT;
        return commit_operand(s, partition, devices, owner, &op, destination, completed);
    }
    return LIB_STATUS_OK;
}

/* A long PAE prefix can end with a single transfer requiring many
 * fresh walks. Hand that tail back before decoding it on repeat visits.
 * This is a cost hint only. The committed cursor still owns the next IP. */
static lib_bool costly_tail(whp_origin *origin, lib_u32 ip, lib_u32 available)
{
    if (!origin->cooldown || origin->costly_remaining != available || origin->costly_ip != ip)
        return LIB_FALSE;
    --origin->cooldown;
    return LIB_TRUE;
}

/* PAE requires a fresh proof even for the initial code page. Price
 * roughly 64 local steps as one walk. Learn only at the end of a
 * productive grant. Allow two walk units per saved round trip,
 * including the state read and failed probe of the next native exit. */
static void price_grant(whp_store *s, lib_u32 done)
{
    if (!(s->registers[CR4].Reg32 & 0x20u) || *probe_delay(s) == PAIR_HINT) return;
    whp_origin *origin = &s->origin[s->site];
    const lib_u32 cost = 1u + s->used + s->code_count + s->steps / 64u;
    if (cost <= 2u * done) {
        origin->penalty = 0u;
        return;
    }
    if (origin->penalty < 127u)
        origin->penalty = (lib_u8)(2u * origin->penalty + 1u);
    *probe_delay(s) = origin->penalty;
}

lib_status whp_store_next(whp_store *store, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map, const x86_core_base_devices *devices, void *owner, lib_bool *completed)
{
    const lib_u32 available = store->remaining;
    store->remaining = 0u;
    if (available == STORE_LIMIT && store->scalar_port && store->partial && *probe_delay(store) == PAIR_HINT) {
        whp_operand op = {0};
        if (!short_operand(store, partition, map, &op)) {
            *probe_delay(store) = 127u;
            return LIB_STATUS_OK;
        }
        store->kind = STORE_PAIR;
        return commit_operand(store, partition, devices, owner, &op, LIB_NULL, completed);
    }
    if (available == STORE_LIMIT ? !begin_store(store, partition, map) : !still_valid(store, map)) {
        if (store->scalar_port || store->real_dx) *probe_delay(store) = 127u;
        return LIB_STATUS_OK;
    }
    whp_origin *origin = &store->origin[store->site];
    const lib_bool price = store->scalar_port && available <= STORE_LIMIT - 4u &&
        (store->registers[CR4].Reg32 & 0x20u);
    const lib_u32 cursor = store->committed[IP].Reg32;
    if (price && costly_tail(origin, cursor, available)) {
        price_grant(store, STORE_LIMIT - available);
        return LIB_STATUS_OK;
    }
    const lib_u32 pages = store->code_count + store->used;
    lib_status status = store->kind == STORE_SCALAR ?
        scalar_transfer(store, partition, map, devices, owner, completed) :
        transfer(store, map, devices, owner, completed);
    /* An eight-page PAE tail already costs several native round trips.
     * Keep shorter walks eligible and relearn after the bounded cooldown. */
    if (price && *completed && store->code_count + store->used >= pages + 8u) {
        origin->costly_ip = cursor;
        origin->costly_remaining = (lib_u16)available;
        origin->cooldown = 31u;
    }
    /* An OUT helper may both start a productive chain and end another.
     * Preserve that prefix. A cold miss keeps the original backoff. */
    if (store->real_dx || store->scalar_port) {
        if (!*completed && available == STORE_LIMIT) {
            if (store->scalar_port && origin->productive)
                origin->productive = LIB_FALSE;
            else
                *probe_delay(store) = store->real_dx ? 3u : 127u;
        } else {
            const lib_u32 ip = store->code_base + store->committed[IP].Reg32;
            const lib_u32 slot = (ip ^ (ip >> 6u) ^ store->site) & 63u;
            if (*completed && store->scalar_port) origin->productive = LIB_TRUE;
            if (!*completed) {
                if (store->scalar_port) price_grant(store, STORE_LIMIT - available);
                store->tail_ip[slot] = ip;
                store->tail_accumulator[slot] = store->committed[0].Reg32;
                store->tail_delay[slot] = 7u;
            } else if (store->tail_delay[slot] && store->tail_ip[slot] == ip &&
                store->tail_accumulator[slot] == store->committed[0].Reg32) {
                if (store->scalar_port) price_grant(store, STORE_LIMIT - available + 1u);
                --store->tail_delay[slot];
                return status;
            }
        }
    } else if (!*completed && available > STORE_LIMIT - 8u && !store->real &&
            (store->port || (store->registers[CR4].Reg32 & 0x20u))) {
        *probe_delay(store) = 127u;
    }
    if (*completed) {
        const lib_bool extended = !store->real && store->kind == STORE_SCALAR;
        if (store->real && store->port && store->after_ins) return status;
        if (store->scalar_port && available < STORE_LIMIT && *probe_delay(store) == PAIR_HINT)
            *probe_delay(store) = 0u;
        store->remaining = !extended && available == STORE_LIMIT ? 62u : available - 1u;
    }
    return status;
}
