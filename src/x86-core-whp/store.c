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
    X86_CORE_WHP_PAIR_HINT = 65535, X86_CORE_WHP_STORE_LIMIT = 1023, X86_CORE_WHP_PAGE_MASK = 4095,
    X86_CORE_WHP_PAGE_ACCESSED_PRESENT = 0x21, X86_CORE_WHP_PAGE_LARGE = 0x80, X86_CORE_WHP_PAGE_DIRTY = 0x40,
    X86_CORE_WHP_FLAG_TRACE_RESUME_VM = 0x30100
};

static const WHV_REGISTER_NAME x86_core_whp_names[] = {
    WHvX64RegisterRax, WHvX64RegisterRcx, WHvX64RegisterRdx, WHvX64RegisterRbx,
    WHvX64RegisterRsp, WHvX64RegisterRbp, WHvX64RegisterRsi, WHvX64RegisterRdi,
    WHvX64RegisterRip, WHvX64RegisterRflags, WHvX64RegisterDs, WHvX64RegisterSs,
    WHvX64RegisterDr7, WHvRegisterPendingInterruption, WHvRegisterInterruptState,
    WHvX64RegisterCr0, WHvX64RegisterCr3, WHvX64RegisterCr4, WHvX64RegisterEs
};

static const lib_u8 *x86_core_whp_plain(x86_core_base_machine_memory_map *map, lib_u32 address)
{
    const x86_core_base_region page = x86_core_base_machine_memory_map_page(map, address & ~4095u);
    if (!page.backing || page.parity_map) return LIB_NULL;
    return (const lib_u8 *)lib_uptr_to_pointer(page.backing) + x86_core_base_cpu_address_offset(address);
}

static lib_u32 x86_core_whp_word(const lib_u8 *entry)
{
    lib_u32 value;
    lib_memory_copy(&value, entry, sizeof(value));
    return value;
}

static lib_u64 x86_core_whp_entry64(const lib_u8 *entry)
{
    lib_u64 value;
    lib_memory_copy(&value, entry, sizeof(value));
    return value;
}

/* Snapshot all levels used by 32-bit PAE. Never truncate a physical
 * address into Machine RAM. WHP authorizes each access, including NX. */
static lib_bool x86_core_whp_snapshot_pae(const x86_core_whp_store *s, x86_core_whp_translation *p, x86_core_base_machine_memory_map *map,
    lib_u32 base, lib_u32 linear, lib_u32 *offset)
{
    const lib_u64 high = 0x000fffff00000000ull;
    /* The initial code proof starts each grant. Reuse only its physical
     * page backing, never permissions or the values read from it. */
    const x86_core_whp_translation *code = &s->code;
    const lib_u32 delta = linear ^ s->instruction;
    const lib_bool shared_root = p != code && !(delta >> 30u);
    p->pointer = shared_root ? code->pointer :
        x86_core_whp_plain(map, (base & ~31u) + (linear >> 30u) * 8u);
    if (!p->pointer) return LIB_FALSE;
    p->pointer_value = x86_core_whp_entry64(p->pointer);
    if ((p->pointer_value & (high | 1u)) != 1u) return LIB_FALSE;
    const lib_u32 directory = (lib_u32)p->pointer_value & ~4095u;
    const lib_u32 index = ((linear >> 21u) & 511u) * 8u;
    const lib_bool shared_directory = shared_root && p->pointer_value == code->pointer_value;
    p->directory = shared_directory ?
        code->directory - ((s->instruction >> 21u) & 511u) * 8u + index :
        x86_core_whp_plain(map, directory + index);
    if (!p->directory) return LIB_FALSE;
    p->directory_value = x86_core_whp_entry64(p->directory);
    if ((p->directory_value & (high | X86_CORE_WHP_PAGE_ACCESSED_PRESENT)) != X86_CORE_WHP_PAGE_ACCESSED_PRESENT)
        return LIB_FALSE;
    if (p->directory_value & X86_CORE_WHP_PAGE_LARGE) {
        p->table = p->directory;
        *offset = 0x1fffffu;
    } else {
        const lib_u32 table = (lib_u32)p->directory_value & ~4095u;
        const lib_u32 slot = ((linear >> 12u) & 511u) * 8u;
        p->table = shared_directory && !(delta >> 21u) && p->directory_value == code->directory_value ?
            code->table - ((s->instruction >> 12u) & 511u) * 8u + slot :
            x86_core_whp_plain(map, table + slot);
        if (!p->table) return LIB_FALSE;
    }
    p->table_value = x86_core_whp_entry64(p->table);
    return !(p->table_value & high);
}

static lib_bool x86_core_whp_snapshot_legacy(x86_core_whp_translation *page, x86_core_base_machine_memory_map *map,
    lib_u32 root, lib_u32 address, lib_u32 *offset)
{
    page->pointer = LIB_NULL;
    page->directory = x86_core_whp_plain(map, x86_core_base_cpu_address_directory(root, address));
    if (!page->directory) return LIB_FALSE;
    page->directory_value = x86_core_whp_word(page->directory);
    if ((page->directory_value & X86_CORE_WHP_PAGE_ACCESSED_PRESENT) != X86_CORE_WHP_PAGE_ACCESSED_PRESENT)
        return LIB_FALSE;
    if (page->directory_value & X86_CORE_WHP_PAGE_LARGE) {
        /* Non-PAE PSE. Reject extended physical addresses. WHP validates
         * page size and permissions. Still stop at each 4 KiB boundary. */
        if (page->directory_value & 0x003fe000u) return LIB_FALSE;
        page->table = page->directory;
        *offset = 0x003fffffu;
    } else {
        page->table = x86_core_whp_plain(map, x86_core_base_cpu_address_table((lib_u32)page->directory_value, address));
        if (!page->table) return LIB_FALSE;
    }
    page->table_value = x86_core_whp_word(page->table);
    return LIB_TRUE;
}

/* A legacy supervisor walk has no hidden PDPTEs. Re-read both
 * descriptors on every admission. Remember permission only, never
 * a host pointer or content, and only under the same control state. */
static lib_bool x86_core_whp_reuse_legacy(x86_core_whp_store *s, const WHV_REGISTER_VALUE *v,
    x86_core_whp_translation *page, lib_u32 frame, WHV_TRANSLATE_GVA_FLAGS access,
    x86_core_whp_proof_pair **replacement)
{
    if (!s->scalar_port || (v[X86_CORE_WHP_CR4].Reg32 & ~0x7ffu) || (v[X86_CORE_WHP_CR4].Reg32 & 0x20u))
        return LIB_FALSE;
    /* Mix high and low page bits before selecting six index bits. */
    const lib_u32 key = ((frame >> 12u) * 2654435761u) >> 26u;
    x86_core_whp_access_proof *pair = s->proofs[key].slot;
    lib_u8 *recent = &s->proofs[key].recent;
    for (lib_u8 i = 0; i < 2u; ++i) {
        const x86_core_whp_access_proof *proof = &pair[*recent ^ i];
        if ((proof->access & access) && proof->frame == frame &&
            proof->cr0 == v[X86_CORE_WHP_CR0].Reg32 && proof->cr3 == v[X86_CORE_WHP_CR3].Reg32 && proof->cr4 == v[X86_CORE_WHP_CR4].Reg32 &&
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
static lib_bool x86_core_whp_translate(x86_core_whp_store *s, WHV_PARTITION_HANDLE partition, lib_u32 address,
    WHV_TRANSLATE_GVA_FLAGS access, WHV_GUEST_PHYSICAL_ADDRESS *physical)
{
    WHV_TRANSLATE_GVA_RESULT result;
    ++s->walks;
    return SUCCEEDED(WHvTranslateGva(partition, 0u, address, access, &result, physical)) &&
        result.ResultCode == WHvTranslateGvaResultSuccess;
}

static lib_bool x86_core_whp_prove(x86_core_whp_store *store, x86_core_whp_translation *page, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map, const WHV_REGISTER_VALUE *root, lib_u32 address, WHV_TRANSLATE_GVA_FLAGS access)
{
    WHV_GUEST_PHYSICAL_ADDRESS physical;
    lib_u32 offset = X86_CORE_WHP_PAGE_MASK;
    const lib_u32 base = root[X86_CORE_WHP_CR3].Reg32;
    if (root[X86_CORE_WHP_CR4].Reg32 & 0x20u) {
        if (!x86_core_whp_snapshot_pae(store, page, map, base, address, &offset)) return LIB_FALSE;
    } else if (!x86_core_whp_snapshot_legacy(page, map, base, address, &offset)) return LIB_FALSE;
    if ((page->table_value & X86_CORE_WHP_PAGE_ACCESSED_PRESENT) != X86_CORE_WHP_PAGE_ACCESSED_PRESENT)
        return LIB_FALSE;
    if (access == WHvTranslateGvaFlagValidateWrite && !(page->table_value & X86_CORE_WHP_PAGE_DIRTY))
        return LIB_FALSE;
    x86_core_whp_proof_pair *replacement = LIB_NULL;
    const lib_u32 frame = address & ~4095u;
    if (x86_core_whp_reuse_legacy(store, root, page, frame, access, &replacement)) {
        page->physical = x86_core_base_cpu_address_physical((lib_u32)page->table_value, address, offset);
        return LIB_TRUE;
    }
    page->access = access;
    /* Ask WHP for both permissions on dirty writable data pages. A
     * rejected combined request never authorizes the narrower access. */
    const WHV_TRANSLATE_GVA_FLAGS both = WHvTranslateGvaFlagValidateRead | WHvTranslateGvaFlagValidateWrite;
    if (access != WHvTranslateGvaFlagValidateExecute && (page->table_value & X86_CORE_WHP_PAGE_DIRTY) &&
        (page->directory_value & page->table_value & 2u) &&
        x86_core_whp_translate(store, partition, address, both, &physical)) {
        page->access = both;
    } else if (!x86_core_whp_translate(store, partition, address, access, &physical)) return LIB_FALSE;
    if (physical != x86_core_base_cpu_address_physical((lib_u32)page->table_value, address, offset))
        return LIB_FALSE;
    if (replacement) {
        replacement->recent ^= 1u;
        replacement->slot[replacement->recent] = (x86_core_whp_access_proof){
            frame, root[X86_CORE_WHP_CR0].Reg32, base, root[X86_CORE_WHP_CR4].Reg32, (lib_u32)page->directory_value,
            (lib_u32)page->table_value, page->access
        };
    }
    page->physical = (lib_u32)physical;
    return LIB_TRUE;
}

static lib_bool x86_core_whp_unchanged(const x86_core_whp_translation *page)
{
    if (page->pointer)
        return x86_core_whp_entry64(page->pointer) == page->pointer_value &&
            x86_core_whp_entry64(page->directory) == page->directory_value &&
            x86_core_whp_entry64(page->table) == page->table_value;
    return x86_core_whp_word(page->directory) == page->directory_value &&
        x86_core_whp_word(page->table) == page->table_value;
}

static lib_u8 x86_core_whp_fast_width(const lib_u8 *bytes, lib_u8 count)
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
static lib_bool x86_core_whp_memory_candidate(const WHV_MEMORY_ACCESS_CONTEXT *memory, lib_bool real)
{
    const lib_u8 *op = memory->InstructionBytes;
    const lib_u8 count = memory->InstructionByteCount;
    if (!count || memory->AccessInfo.AccessType == WHvMemoryAccessExecute) return LIB_FALSE;
    if (op[0] == 0xf3u) return LIB_TRUE;
    if (real && memory->AccessInfo.AccessType == WHvMemoryAccessRead) {
        x86_core_base_cpu_decode_instruction d;
        if (x86_core_whp_scalar_decode(&d, op, count, real) && !d.extended &&
            ((d.opcode & 0xfcu) == 0x38u || (d.opcode & 0xfeu) == 0x84u ||
             ((d.opcode & 0xfcu) == 0x80u && x86_core_base_cpu_decode_reg(d.operand.modrm) == 7u) ||
             ((d.opcode & 0xfeu) == 0xf6u && !x86_core_base_cpu_decode_reg(d.operand.modrm)))) return LIB_TRUE;
    }
    if (memory->AccessInfo.AccessType == WHvMemoryAccessRead)
        return (op[0] & 0xfeu) == 0xacu || (count >= 2u && (op[0] & 0xfeu) == 0x8au &&
            (op[1] & 0xc0u) == 0u && (!real || (count >= 3u && (op[2] & 0xf0u) == 0x40u)));
    return LIB_TRUE;
}

/* Index by the entire IP and endpoint. A mismatch loses scheduling
 * history only. Never consult a hint to authorize an operand. */
static lib_u8 x86_core_whp_select_origin(x86_core_whp_store *s, lib_u32 context)
{
    const lib_u32 ip = s->instruction;
    const lib_u32 set = ((ip ^ (ip >> 16u) ^ context) * 2654435761u) >> 26u;
    lib_u8 site = (lib_u8)(2u * set + s->recent[set]);
    const x86_core_whp_origin *first = &s->origin[site];
    if (first->ip == ip && first->context == context) return site;

    site ^= 1u;
    s->recent[set] ^= 1u;
    x86_core_whp_origin *other = &s->origin[site];
    if (other->ip != ip || other->context != context) {
        *other = (x86_core_whp_origin){.ip = ip, .context = context};
    }
    return site;
}

void x86_core_whp_store_observe(x86_core_whp_store *store, const WHV_RUN_VP_EXIT_CONTEXT *event)
{
    const WHV_VP_EXIT_CONTEXT *vp = &event->VpContext;
    store->remaining = 0u;
    if (vp->ExecutionState.Cpl || vp->ExecutionState.DebugActive || vp->ExecutionState.InterruptShadow ||
        vp->ExecutionState.InterruptionPending || (vp->Rflags & X86_CORE_WHP_FLAG_TRACE_RESUME_VM)) return;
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
    store->stream = LIB_FALSE;
    store->port = event->ExitReason == WHvRunVpExitReasonX64IoPortAccess;
    store->scalar_port = store->real_dx = LIB_FALSE;
    lib_u32 context;
    if (store->port) {
        const WHV_X64_IO_PORT_ACCESS_CONTEXT *io = &event->IoPortAccess;
        if (!store->bus) return;
        if (store->real) {
            store->real_dx = !io->AccessInfo.StringOp &&
                (io->AccessInfo.IsWrite || io->PortNumber > 255u);
            if ((vp->Rflags & 0x200u) && (!store->real_dx || io->AccessInfo.IsWrite)) return;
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
        store->stream = io->AccessInfo.StringOp;
        context = io->PortNumber | (io->AccessInfo.IsWrite << 16u) |
            (io->AccessInfo.StringOp << 17u) | (io->AccessInfo.AccessSize << 18u);
        store->destination = io->PortNumber;
    } else {
        const WHV_MEMORY_ACCESS_CONTEXT *memory = &event->MemoryAccess;
        if (event->ExitReason != WHvRunVpExitReasonMemoryAccess ||
            !memory->AccessInfo.GpaUnmapped || memory->Gpa > LIB_UINT32_MAX ||
            !x86_core_whp_memory_candidate(memory, store->real)) return;
        store->destination = (lib_u32)memory->Gpa;
        /* Keep adjacent pixels together, separate apertures and directions. */
        context = (store->destination >> 16u) | (memory->AccessInfo.AccessType << 16u) | (1u << 22u);
        if (!store->real && memory->AccessInfo.AccessType == WHvMemoryAccessWrite && x86_core_base_cpu_address_offset(vp->Rip) <= 4090u)
            store->width = x86_core_whp_fast_width(memory->InstructionBytes, memory->InstructionByteCount);
        const lib_u8 op = memory->InstructionBytes[0];
        store->stream = store->width || op == 0xf3u || (op & 0xfeu) == 0xa4u || (op & 0xfeu) == 0xaau;
        if (store->stream) context |= 1u << 21u;
        if (store->width) lib_memory_copy(store->loop, memory->InstructionBytes, store->width);
    }
    /* Back off expensive VP state reads after a failed continuation,
     * never device transfers. A mode change can only delay speculation. */
    store->site = x86_core_whp_select_origin(store, context | ((lib_u32)store->real << 23u));
    lib_u16 *delay = &store->origin[store->site].delay;
    if ((!store->real || store->real_dx) && *delay && *delay != X86_CORE_WHP_PAIR_HINT) {
        --*delay;
        return;
    }
    store->remaining = X86_CORE_WHP_STORE_LIMIT;
}

static lib_bool x86_core_whp_data_segment(const WHV_X64_SEGMENT_REGISTER *segment, lib_bool stack)
{
    if (segment->Base || segment->Limit != LIB_UINT32_MAX ||
        !(segment->Selector & 0xfffcu)) return LIB_FALSE;
    if (!stack && (segment->Attributes & 0x7fffu) == 0x40f3u) return LIB_TRUE;
    return (segment->Attributes & 0x7fffu) == 0x4093u && !(segment->Selector & 3u);
}

/* MOV low-byte,[EBP+index+disp8], MOV [dest],low-byte, two INCs,
 * DEC count, JNZ back. The four modified registers must be distinct.
 * Only DEC defines the arithmetic flags visible at the next store. */
static lib_bool x86_core_whp_copy_loop(const lib_u8 *op)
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
static lib_bool x86_core_whp_masked_loop(x86_core_whp_store *s, const lib_u8 *op, lib_u32 offset)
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
        s->kind = X86_CORE_WHP_STORE_MASK;
    } else {
        if (offset < 7u || offset > 4085u || s->counter == 5u ||
            op[6] != 0x89u || op[7] != 0x45u + 8u * s->dest ||
            op[9] != 0x75u || op[10] != 0xeeu ||
            op[-7] != 0x8bu || op[-6] != op[7] || op[-5] != op[8]) return LIB_FALSE;
        s->length = 18u;
        s->kind = X86_CORE_WHP_STORE_SPILL;
    }
    s->stride = op[4];
    s->input = s->value;
    const lib_u32 prefix = s->length == 12u ? 4u : 7u;
    s->code.physical -= prefix;
    lib_memory_copy(s->loop, op - prefix, s->length);
    return LIB_TRUE;
}

static lib_bool x86_core_whp_byte_loop(x86_core_whp_store *store, const lib_u8 *op, lib_u32 offset)
{
    if ((op[3] & 0xf8u) != 0x48u || op[4] != 0x75u) return LIB_FALSE;
    store->counter = op[3] & 7u;
    if (store->counter == store->dest || store->counter == store->value ||
        store->dest == store->value || store->counter == 4u) return LIB_FALSE;
    if (op[5] == 0xfau) {
        store->kind = X86_CORE_WHP_STORE_FILL;
        store->length = 6u;
    } else if (op[5] == 0xf7u && offset >= 3u && op[-3] == 0x8au &&
        op[-2] == 0x45u + store->value * 8u && store->counter != 5u) {
        store->kind = X86_CORE_WHP_STORE_RELOAD;
        store->length = 9u;
        store->code.physical -= 3u;
    } else {
        if (offset < 2u || op[5] != 0xf8u || op[-2] != 0x8au ||
            (op[-1] & 0xe7u) != store->dest) return LIB_FALSE;
        store->input = op[-1] >> 3u;
        if (store->input == store->dest || store->input == store->counter)
            return LIB_FALSE;
        store->kind = X86_CORE_WHP_STORE_LATCH;
        store->length = 8u;
        store->code.physical -= 2u;
    }
    return LIB_TRUE;
}

/* All branches return to a byte load or the retired store. Keep the
 * entire sequence in one proven code page, including backward targets. */
static lib_bool x86_core_whp_decode(x86_core_whp_store *store, const lib_u8 *op)
{
    const lib_u32 offset = x86_core_base_cpu_address_offset(store->instruction);
    if (lib_memory_compare(op, store->loop, store->width)) return LIB_FALSE;
    store->dest = op[1] & 7u;
    store->value = (op[1] >> 3u) & 3u;
    store->pending_write = LIB_FALSE;
    store->stride = 1u;
    store->source.directory = LIB_NULL;
    if (store->width == 2u && op[2] == 0x83u) return x86_core_whp_masked_loop(store, op, offset);
    if (store->width == 3u) {
        store->kind = X86_CORE_WHP_STORE_SEQUENCE;
        store->length = 3u;
        return LIB_TRUE;
    }
    if (op[2] != 0x40u + store->dest) return LIB_FALSE;
    if (offset >= 4u && offset <= 4089u && x86_core_whp_copy_loop(op - 4)) {
        store->kind = X86_CORE_WHP_STORE_COPY;
        store->length = 11u;
        store->index = op[3] & 7u;
        store->counter = op[4] & 7u;
        store->code.physical -= 4u;
    } else if (!x86_core_whp_byte_loop(store, op, offset)) return LIB_FALSE;
    op -= offset - x86_core_base_cpu_address_offset(store->code.physical);
    lib_memory_copy(store->loop, op, store->length);
    return LIB_TRUE;
}

/* A spilled pointer must be an ordinary aligned writable DWORD. Reject
 * aliases of instruction bytes and any translation used by this run. */
static lib_bool x86_core_whp_separate(const x86_core_whp_translation *page, lib_uptr start)
{
    return (!page->pointer || lib_pointer_to_uptr(page->pointer) - start >= 4096u) &&
        lib_pointer_to_uptr(page->directory) - start >= 4096u &&
        lib_pointer_to_uptr(page->table) - start >= 4096u;
}

static lib_bool x86_core_whp_prove_spill(x86_core_whp_store *s, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map, const WHV_REGISTER_VALUE *root)
{
    const lib_u32 address = x86_core_base_cpu_address_add(s->registers[5].Reg32,
            (lib_u32)x86_core_base_cpu_data_signed(s->loop[2], 8u), 32u);
    if ((address & 3u) || !x86_core_whp_prove(s, &s->source, partition, map, root, address,
            WHvTranslateGvaFlagValidateWrite)) return LIB_FALSE;
    const x86_core_base_region page = x86_core_base_machine_memory_map_page(map, s->source.physical & ~4095u);
    if (!page.backing || !page.writable || page.parity_map || page.track_dirty ||
        lib_pointer_to_uptr(x86_core_whp_plain(map, s->code.physical)) - page.backing < 4096u ||
        !x86_core_whp_separate(&s->source, page.backing) || !x86_core_whp_separate(&s->target, page.backing) ||
        !x86_core_whp_separate(&s->code, page.backing)) return LIB_FALSE;
    s->spill = lib_uptr_to_pointer(page.backing + x86_core_base_cpu_address_offset(address));
    return LIB_TRUE;
}

static lib_bool x86_core_whp_conventional(const WHV_X64_SEGMENT_REGISTER *segment)
{
    return segment->Base == (lib_u32)segment->Selector * 16u &&
        segment->Limit >= 65535u && (segment->Attributes & 0x7fffu) == 0x93u;
}

void x86_core_whp_store_commit(x86_core_whp_store *store)
{
    lib_memory_copy(store->committed, store->registers, sizeof(store->committed));
    store->partial = LIB_FALSE;
    store->dirty = LIB_TRUE;
}

/* A partial snapshot owns only the accumulator, RIP and flags. */
lib_bool x86_core_whp_store_retire(x86_core_whp_store *s, const WHV_RUN_VP_EXIT_CONTEXT *event,
    const WHV_REGISTER_NAME *ids, UINT32 count, const WHV_REGISTER_VALUE *values)
{
    lib_bool rip = LIB_FALSE, accumulator = event->IoPortAccess.AccessInfo.IsWrite;
    s->committed[0].Reg64 = event->IoPortAccess.Rax;
    s->committed[X86_CORE_WHP_FLAGS].Reg64 = event->VpContext.Rflags;
    for (UINT32 i = 0; i < count; ++i) {
        switch (ids[i]) {
        case WHvX64RegisterRip: s->committed[X86_CORE_WHP_IP] = values[i]; rip = LIB_TRUE; break;
        case WHvX64RegisterRax: s->committed[0] = values[i]; accumulator = LIB_TRUE; break;
        case WHvX64RegisterRflags: s->committed[X86_CORE_WHP_FLAGS] = values[i]; break;
        default: return LIB_FALSE;
        }
    }
    if (!rip || !accumulator) return LIB_FALSE;
    s->dirty = s->partial = LIB_TRUE;
    return LIB_TRUE;
}

/* The REP transfer has retired. Keep its result separate from the
 * speculative cursor, including when the following IN cannot run. */
lib_bool x86_core_whp_store_input(x86_core_whp_store *store, WHV_PARTITION_HANDLE partition, lib_u32 end)
{
    WHV_REGISTER_VALUE *v = store->registers;
    if (FAILED(WHvGetVirtualProcessorRegisters(partition, 0u, x86_core_whp_names, X86_CORE_WHP_ES + 1u, v)))
        return LIB_FALSE;
    v[X86_CORE_WHP_IP].Reg64 += store->length;
    v[7].Reg64 = end;
    v[1].Reg64 = 0u;
    x86_core_whp_store_commit(store);
    return LIB_TRUE;
}

static lib_bool x86_core_whp_interrupted(const WHV_REGISTER_VALUE *v, lib_bool vm86)
{
    return (v[X86_CORE_WHP_FLAGS].Reg32 & X86_CORE_WHP_FLAG_TRACE_RESUME_VM) != (vm86 ? 0x20000u : 0u) ||
        (v[X86_CORE_WHP_DEBUG].Reg32 & 255u) ||
        v[X86_CORE_WHP_SCALAR_PENDING].PendingInterruption.InterruptionPending || v[X86_CORE_WHP_INTERRUPT].InterruptState.InterruptShadow;
}

/* Prove one contiguous piece of each stream. Leave a straddling
 * element, a fault or a non-flat descriptor to the SDK before any I/O. */
static lib_bool x86_core_whp_string_page(WHV_PARTITION_HANDLE partition, const WHV_VP_EXIT_CONTEXT *vp,
    const WHV_X64_SEGMENT_REGISTER *segment, lib_u32 cursor, lib_u32 mask, lib_bool write,
    x86_core_whp_string *plan)
{
    const lib_bool vm86 = (vp->Rflags & 0x20000u) != 0u;
    if (vm86) {
        if (segment->Attributes != 0xf3u || segment->Limit != 65535u ||
            segment->Base != (lib_u32)segment->Selector * 16u) return LIB_FALSE;
    } else if (!vp->ExecutionState.Cr0Pe) {
        if (!x86_core_whp_conventional(segment)) return LIB_FALSE;
    } else if (!x86_core_whp_data_segment(segment, LIB_FALSE)) return LIB_FALSE;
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

static void x86_core_whp_string_register(x86_core_whp_string *plan, WHV_REGISTER_NAME id, lib_u32 value)
{
    plan->ids[plan->used] = id;
    plan->values[plan->used++] = (WHV_REGISTER_VALUE){.Reg32 = value};
}

/* WHP can omit the linear address. Reconstruct only ordinary MOV
 * operands, cross-check the full translation before any device callback
 * and retain the register snapshot for a possible continuation. */
static lib_bool x86_core_whp_store_move(x86_core_whp_store *s, WHV_PARTITION_HANDLE partition,
    const WHV_RUN_VP_EXIT_CONTEXT *event, x86_core_whp_operand *op)
{
    const WHV_VP_EXIT_CONTEXT *vp = &event->VpContext;
    const WHV_MEMORY_ACCESS_CONTEXT *m = &event->MemoryAccess;
    const lib_bool wide = vp->ExecutionState.Cr0Pe;
    WHV_REGISTER_VALUE *v = s->registers;
    if (FAILED(WHvGetVirtualProcessorRegisters(partition, 0u, x86_core_whp_names, X86_CORE_WHP_ES + 1u, v)) ||
        x86_core_whp_interrupted(v, LIB_FALSE) || v[X86_CORE_WHP_IP].Reg64 != vp->Rip) return LIB_FALSE;
    if (!wide) v[X86_CORE_WHP_REAL_CS].Segment = vp->Cs;
    if (!x86_core_whp_scalar_step(s, m->InstructionBytes, m->InstructionByteCount, op) ||
        !op->bytes || v[X86_CORE_WHP_IP].Reg64 <= vp->Rip || v[X86_CORE_WHP_IP].Reg64 > vp->Cs.Limit ||
        (!wide && v[X86_CORE_WHP_IP].Reg64 > 65535u) ||
        (vp->InstructionLength && v[X86_CORE_WHP_IP].Reg64 != vp->Rip + vp->InstructionLength) ||
        m->AccessInfo.AccessType != (op->write ? WHvMemoryAccessWrite : WHvMemoryAccessRead) ||
        x86_core_base_cpu_address_offset(op->address) + op->bytes > 4096u) return LIB_FALSE;
    if (!(v[X86_CORE_WHP_CR0].Reg32 & 0x80000000u)) return op->address == m->Gpa;
    WHV_TRANSLATE_GVA_RESULT result;
    WHV_GUEST_PHYSICAL_ADDRESS physical;
    return SUCCEEDED(WHvTranslateGva(partition, 0u, op->address,
        op->write ? WHvTranslateGvaFlagValidateWrite : WHvTranslateGvaFlagValidateRead,
        &result, &physical)) && result.ResultCode == WHvTranslateGvaResultSuccess && physical == m->Gpa;
}

/* Limit one admitted string operation to a contiguous stream and
 * prepare the register changes for exactly that many iterations. */
static lib_bool x86_core_whp_string_plan(x86_core_whp_store *store, WHV_PARTITION_HANDLE partition,
    const WHV_RUN_VP_EXIT_CONTEXT *event, const x86_core_base_cpu_decode_instruction *d,
    x86_core_whp_string *plan)
{
    const WHV_VP_EXIT_CONTEXT *vp = &event->VpContext;
    const WHV_MEMORY_ACCESS_CONTEXT *m = &event->MemoryAccess;
    const WHV_X64_IO_PORT_ACCESS_CONTEXT *io = &event->IoPortAccess;
    const lib_bool port = event->ExitReason == WHvRunVpExitReasonX64IoPortAccess;
    const WHV_REGISTER_VALUE *v = store->registers;
    const lib_u32 mask = d->address == 4u ? LIB_UINT32_MAX : 65535u;
    const lib_u32 cx = port ? (lib_u32)io->Rcx : v[1].Reg32;
    const lib_u32 si = port ? (lib_u32)io->Rsi : v[6].Reg32;
    const lib_u32 di = port ? (lib_u32)io->Rdi : v[7].Reg32;
    const lib_u32 count = d->repeat ? cx & mask : 1u;
    if (!count) return LIB_FALSE;
    plan->count = count;
    const WHV_X64_SEGMENT_REGISTER *es = port ? &io->Es : &v[X86_CORE_WHP_ES].Segment;
    const lib_bool source = plan->kind == X86_CORE_WHP_STRING_MOVS || plan->kind == X86_CORE_WHP_STRING_OUTS;
    if (source) {
        if (d->segment && d->segment != 0x3eu && d->segment != 0x26u) return LIB_FALSE;
        const WHV_X64_SEGMENT_REGISTER *ds = port ? &io->Ds : &v[X86_CORE_WHP_DS].Segment;
        if (!x86_core_whp_string_page(partition, vp, d->segment == 0x26u ? es : ds, si, mask, LIB_FALSE, plan))
            return LIB_FALSE;
    }
    if (plan->kind != X86_CORE_WHP_STRING_OUTS &&
        !x86_core_whp_string_page(partition, vp, es, di, mask, LIB_TRUE, plan)) return LIB_FALSE;
    if (!port) {
        const lib_bool read = m->AccessInfo.AccessType == WHvMemoryAccessRead;
        if ((read ? plan->source : plan->target) != m->Gpa) return LIB_FALSE;
        /* A paged RAM destination could itself change the next walk. */
        if (read && vp->ExecutionState.Cr0Pe) plan->count = 1u;
    }
    const lib_u32 left = count - plan->count;
    const lib_u32 delta = plan->step * plan->count;
    x86_core_whp_string_register(plan, WHvX64RegisterRip, (lib_u32)vp->Rip + (left ? 0u : d->length));
    if (d->repeat) x86_core_whp_string_register(plan, WHvX64RegisterRcx, (cx & ~mask) | left);
    if (source) x86_core_whp_string_register(plan, WHvX64RegisterRsi, (si & ~mask) | ((si + delta) & mask));
    if (plan->kind != X86_CORE_WHP_STRING_OUTS)
        x86_core_whp_string_register(plan, WHvX64RegisterRdi, (di & ~mask) | ((di + delta) & mask));
    plan->batch_input = plan->kind == X86_CORE_WHP_STRING_INS && !left && !vp->ExecutionState.Cr0Pe && d->repeat &&
        d->address == 4u;
    if (plan->batch_input) store->length = d->length;
    return LIB_TRUE;
}

lib_bool x86_core_whp_prepare_transfer(x86_core_whp_store *store, WHV_PARTITION_HANDLE partition,
    const WHV_RUN_VP_EXIT_CONTEXT *event, x86_core_whp_operand *move, x86_core_whp_string *plan)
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
    if (!port && (!m->AccessInfo.GpaUnmapped || m->Gpa > LIB_UINT32_MAX)) return LIB_FALSE;
    x86_core_base_cpu_decode_instruction d;
    if (!x86_core_base_cpu_decode_head(&d, port ? io->InstructionBytes : m->InstructionBytes,
            port ? io->InstructionByteCount : m->InstructionByteCount, wide,
            LIB_TRUE, LIB_FALSE, LIB_TRUE) || d.locked || d.extended) return LIB_FALSE;
    /* MOV and string opcodes are disjoint. Only MOV requires a matching
     * PE and CS.D pair. Its complete length comes from the scalar decoder. */
    if (!port && ((d.opcode & 0xfcu) == 0x88u || (d.opcode & 0xfcu) == 0xa0u))
        return !vm86 && !d.repeat && wide == vp->ExecutionState.Cr0Pe &&
            x86_core_whp_store_move(store, partition, event, move);
    if ((vp->InstructionLength && vp->InstructionLength != d.length) ||
        vp->Rip + d.length > vp->Cs.Limit || (!wide && vp->Rip + d.length > 65535u))
        return LIB_FALSE;
    const lib_u8 opcode = d.opcode & 0xfeu;
    *plan = (x86_core_whp_string){0};
    plan->width = d.opcode & 1u ? d.wide : 1u;
    plan->step = vp->Rflags & 0x400u ? 0u - plan->width : plan->width;
    WHV_REGISTER_VALUE *v = store->registers;
    if (port) {
        if (!io->AccessInfo.StringOp || opcode != (io->AccessInfo.IsWrite ? 0x6eu : 0x6cu) ||
            io->AccessInfo.AccessSize != plan->width || !!d.repeat != !!io->AccessInfo.RepPrefix)
            return LIB_FALSE;
        plan->kind = io->AccessInfo.IsWrite ? X86_CORE_WHP_STRING_OUTS : X86_CORE_WHP_STRING_INS;
    } else {
        if ((opcode != 0xa4u && opcode != 0xaau) ||
            (m->AccessInfo.AccessType != WHvMemoryAccessWrite &&
                !(opcode == 0xa4u && m->AccessInfo.AccessType == WHvMemoryAccessRead)) ||
            FAILED(WHvGetVirtualProcessorRegisters(partition, 0u, x86_core_whp_names, X86_CORE_WHP_ES + 1u, v)) ||
            x86_core_whp_interrupted(v, vm86) || v[X86_CORE_WHP_IP].Reg64 != vp->Rip) return LIB_FALSE;
        move->bytes = 0u;
        plan->kind = opcode == 0xa4u ? X86_CORE_WHP_STRING_MOVS : X86_CORE_WHP_STRING_STOS;
        plan->value = v[0].Reg32;
    }

    return x86_core_whp_string_plan(store, partition, event, &d, plan);
}

static lib_bool x86_core_whp_begin_store(x86_core_whp_store *store, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map)
{
    WHV_REGISTER_VALUE *v = store->registers;
    if ((!store->dirty || store->partial) &&
        FAILED(WHvGetVirtualProcessorRegisters(partition, 0u, x86_core_whp_names, X86_CORE_WHP_ES + 1u, v)))
        return LIB_FALSE;
    if (store->partial) {
        v[0] = store->committed[0];
        v[X86_CORE_WHP_IP] = store->committed[X86_CORE_WHP_IP];
        v[X86_CORE_WHP_FLAGS] = store->committed[X86_CORE_WHP_FLAGS];
    }
    if (x86_core_whp_interrupted(v, LIB_FALSE)) return LIB_FALSE;
    if (store->real) {
        if (v[X86_CORE_WHP_CR0].Reg32 & 0x80000001u || store->instruction >= 0x100000u ||
            !x86_core_whp_conventional(&v[X86_CORE_WHP_DS].Segment) || !x86_core_whp_conventional(&v[X86_CORE_WHP_SS].Segment) ||
            !x86_core_whp_conventional(&v[X86_CORE_WHP_ES].Segment)) return LIB_FALSE;
        store->code_count = 0u;
        store->source.region.bytes = store->target.region.bytes = 0u;
        v[X86_CORE_WHP_REAL_CS].Segment = (WHV_X64_SEGMENT_REGISTER){.Base = store->code_base, .Limit = 65535u};
        store->code.physical = store->instruction;
        store->first_code = x86_core_whp_plain(map, store->instruction & ~4095u);
        if (store->port) {
            const lib_u32 offset = x86_core_base_cpu_address_offset(store->instruction);
            if (!store->first_code) return LIB_FALSE;
            if (store->real_dx) {
                const lib_u8 *code = store->first_code + offset;
                const lib_u32 length = store->code_base + v[X86_CORE_WHP_IP].Reg32 - store->instruction;
                if (length == 1u) {
                    if ((code[0] & 0xfcu) != 0xecu) return LIB_FALSE;
                } else if (length != 2u || offset == X86_CORE_WHP_PAGE_MASK || code[0] != 0x66u ||
                    (code[1] & 0xfdu) != 0xedu) return LIB_FALSE;
            } else if (store->after_ins) {
                if (v[1].Reg32 || !store->length || offset + store->length > 4096u ||
                    store->code_base + v[X86_CORE_WHP_IP].Reg32 != store->instruction + store->length) return LIB_FALSE;
            } else if (offset > 4094u ||
                store->first_code[offset] != 0xe4u ||
                store->first_code[offset + 1u] != store->destination ||
                store->code_base + v[X86_CORE_WHP_IP].Reg32 != store->instruction + 2u) return LIB_FALSE;
        }
        store->kind = X86_CORE_WHP_STORE_SCALAR;
        return LIB_TRUE;
    }
    if (!(v[X86_CORE_WHP_CR0].Reg32 & 0x80000000u) ||
        !x86_core_whp_data_segment(&v[X86_CORE_WHP_DS].Segment, LIB_FALSE) || !x86_core_whp_data_segment(&v[X86_CORE_WHP_SS].Segment, LIB_TRUE))
        return LIB_FALSE;
    if (!x86_core_whp_prove(store, &store->code, partition, map, v, store->instruction,
            WHvTranslateGvaFlagValidateExecute)) return LIB_FALSE;
    const lib_u8 *code = x86_core_whp_plain(map, store->code.physical);
    if (!code) return LIB_FALSE;
    if (!store->width || v[X86_CORE_WHP_IP].Reg64 != store->instruction + store->width || !x86_core_whp_decode(store, code)) {
        store->kind = X86_CORE_WHP_STORE_SCALAR;
        store->source.directory = LIB_NULL;
        store->target.directory = LIB_NULL;
        store->scratch.directory = LIB_NULL;
        store->first_code = code - x86_core_base_cpu_address_offset(store->instruction);
        store->used = 0u;
        store->steps = store->credit = 0u;
        store->writable_page = 0u;
        store->code_count = 0u;
        return x86_core_whp_data_segment(&v[X86_CORE_WHP_ES].Segment, LIB_FALSE);
    }
    lib_u32 address = v[store->dest].Reg32;
    if (store->kind == X86_CORE_WHP_STORE_SEQUENCE)
        address += (lib_u32)(lib_i32)(lib_i8)code[2];
    if (!x86_core_whp_prove(store, &store->target, partition, map, v, address,
            WHvTranslateGvaFlagValidateWrite) || store->target.physical != store->destination)
        return LIB_FALSE;
    if (store->kind == X86_CORE_WHP_STORE_SPILL && !x86_core_whp_prove_spill(store, partition, map, v))
        return LIB_FALSE;
    if (store->kind == X86_CORE_WHP_STORE_LATCH || store->kind == X86_CORE_WHP_STORE_MASK || store->kind == X86_CORE_WHP_STORE_SPILL) {
        x86_core_whp_translation read;
        return x86_core_whp_prove(store, &read, partition, map, v, address,
            WHvTranslateGvaFlagValidateRead) && read.physical == store->destination;
    }
    if (store->kind == X86_CORE_WHP_STORE_RELOAD) {
        const lib_u32 slot = x86_core_base_cpu_address_add(v[5].Reg32,
            (lib_u32)x86_core_base_cpu_data_signed(store->loop[2], 8u), 32u);
        return x86_core_whp_prove(store, &store->source, partition, map, v, slot, WHvTranslateGvaFlagValidateRead);
    }
    if (store->kind != X86_CORE_WHP_STORE_COPY) return LIB_TRUE;
    const lib_u32 source = x86_core_base_cpu_address_indexed(v[5].Reg32,
        v[store->index].Reg32, 0u, (lib_u32)x86_core_base_cpu_data_signed(store->loop[3], 8u));
    return x86_core_whp_prove(store, &store->source, partition, map, v, source, WHvTranslateGvaFlagValidateRead);
}

static lib_bool x86_core_whp_still_valid(const x86_core_whp_store *store, x86_core_base_machine_memory_map *map)
{
    if (store->kind == X86_CORE_WHP_STORE_SCALAR) return store->real || x86_core_whp_unchanged(&store->code);
    const lib_u8 *code = x86_core_whp_plain(map, store->code.physical);
    return code && x86_core_whp_unchanged(&store->code) && x86_core_whp_unchanged(&store->target) &&
        (!store->source.directory || x86_core_whp_unchanged(&store->source)) &&
        !lib_memory_compare(store->loop, code, store->length);
}

/* Retire pointer arithmetic, DEC and taken JNZ. A proven stack store
 * precedes the device read. Device or VP failure is terminal, never replay. */
static lib_bool x86_core_whp_advance_loop(x86_core_whp_store *store, x86_core_base_machine_memory_map *map)
{
    WHV_REGISTER_VALUE *v = store->registers;
    const x86_core_base_cpu_alu_result step = x86_core_base_cpu_alu_step(v[store->counter].Reg32, 32u, LIB_TRUE);
    const lib_u32 count = step.value;
    if (!count) return LIB_FALSE;
    if (store->kind == X86_CORE_WHP_STORE_COPY || store->kind == X86_CORE_WHP_STORE_RELOAD) {
        const lib_bool indexed = store->kind == X86_CORE_WHP_STORE_COPY;
        const lib_u32 source = store->source.physical + (indexed ? 1u : 0u);
        if (indexed && !x86_core_base_cpu_address_offset(source)) return LIB_FALSE;
        const lib_u8 *byte = x86_core_whp_plain(map, source);
        if (!byte) return LIB_FALSE;
        store->source.physical = source;
        if (indexed) v[store->index].Reg64 = x86_core_base_cpu_address_add(v[store->index].Reg32, 1u, 32u);
        v[store->value].Reg8 = *byte;
    }
    v[store->dest].Reg64 = x86_core_base_cpu_address_add(v[store->dest].Reg32, store->stride, 32u);
    if (store->kind == X86_CORE_WHP_STORE_SPILL)
        lib_memory_copy(store->spill, &v[store->dest].Reg32, sizeof(lib_u32));
    if (store->kind == X86_CORE_WHP_STORE_MASK || store->kind == X86_CORE_WHP_STORE_SPILL)
        v[X86_CORE_WHP_FLAGS].Reg32 &= ~1u; /* positive ADD proven not to cross a page */
    v[store->counter].Reg64 = count;
    v[X86_CORE_WHP_FLAGS].Reg64 = (v[X86_CORE_WHP_FLAGS].Reg32 & ~X86_CORE_BASE_CPU_ALU_STEP) | step.flags;
    return LIB_TRUE;
}

/* Adjacent MOV [base+disp8],low-byte. No wrap from +127 to -128. */
static lib_bool x86_core_whp_advance_sequence(x86_core_whp_store *store, x86_core_base_machine_memory_map *map)
{
    if (x86_core_base_cpu_address_offset(store->code.physical) > 4090u || store->loop[2] == 127u)
        return LIB_FALSE;
    const lib_u8 *next = x86_core_whp_plain(map, store->code.physical + 3u);
    if (!next || next[0] != 0x88u || next[1] != store->loop[1] ||
        next[2] != (lib_u8)(store->loop[2] + 1u)) return LIB_FALSE;
    store->loop[2] = next[2];
    store->code.physical += 3u;
    store->registers[X86_CORE_WHP_IP].Reg64 += 3u;
    return LIB_TRUE;
}

static void x86_core_whp_apply_mask(x86_core_whp_store *store)
{
    WHV_REGISTER_VALUE *v = store->registers;
    const x86_core_base_cpu_alu_result out = x86_core_base_cpu_alu_and(v[store->value].Reg32, v[store->mask].Reg32, 32u);
    v[store->value].Reg64 = out.value;
    /* AF is undefined. Keep the established VP choice of zero. */
    v[X86_CORE_WHP_FLAGS].Reg64 = (v[X86_CORE_WHP_FLAGS].Reg32 & ~X86_CORE_BASE_CPU_ALU_ALL) | out.flags;
}

static lib_status x86_core_whp_store_transfer(x86_core_whp_store *store,
    x86_core_base_machine_memory_map *map, const x86_core_base_devices *devices, void *owner, lib_bool *completed)
{
    WHV_REGISTER_VALUE *v = store->registers;
    if (!store->pending_write) {
        if (x86_core_base_cpu_address_offset(store->target.physical) + store->stride > X86_CORE_WHP_PAGE_MASK)
            return LIB_STATUS_OK;
        store->target.physical += store->stride;
        if (store->kind == X86_CORE_WHP_STORE_SEQUENCE ? !x86_core_whp_advance_sequence(store, map) :
            !x86_core_whp_advance_loop(store, map)) return LIB_STATUS_OK;
    }

    /* A latch read and its store are separate Machine turns. On interruption
     * the VP resumes at the store, with the actual read already committed. */
    const lib_bool masked = store->kind == X86_CORE_WHP_STORE_MASK || store->kind == X86_CORE_WHP_STORE_SPILL;
    const lib_bool paired = masked || store->kind == X86_CORE_WHP_STORE_LATCH;
    const lib_bool read = paired && !store->pending_write;
    if (masked && store->pending_write) x86_core_whp_apply_mask(store);
    lib_u8 data = read ? 0u : v[store->value].Reg8;
    lib_status status = devices->memory(owner, store->target.physical, 1u, !read, &data);
    if (status != LIB_STATUS_OK) return status;
    if (read) v[store->input].Reg8 = data;
    if (paired) {
        store->pending_write = read;
        v[X86_CORE_WHP_IP].Reg64 = read ? store->instruction - (masked ? 2u : 0u) : store->instruction + 2u;
    }
    x86_core_whp_store_commit(store);
    *completed = LIB_TRUE;
    return LIB_STATUS_OK;
}

/* Translation reuse is confined to the same linear page and access kind.
 * A changed walk always ends the grant, even if the new mapping is valid. */
static lib_bool x86_core_whp_resolve(x86_core_whp_store *s, x86_core_whp_translation *page, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map, const WHV_REGISTER_VALUE *root, lib_u32 address, lib_u8 bytes, lib_bool write,
    const x86_core_whp_translation *last)
{
    if (x86_core_base_cpu_address_offset(address) + bytes > X86_CORE_WHP_PAGE_MASK + 1u) return LIB_FALSE;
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
        if (page != last && !x86_core_whp_unchanged(page)) return LIB_FALSE;
        if (page->linear == (address & ~4095u) && (page->access & access)) {
            page->physical = (page->physical & ~4095u) | x86_core_base_cpu_address_offset(address);
            return LIB_TRUE;
        }
    }
    page->linear = address & ~4095u;
    page->access = access;
    if (!x86_core_whp_prove(s, page, partition, map, root, address, access)) return LIB_FALSE;
    page->region = x86_core_base_machine_memory_map_page(map, page->physical & ~4095u);
    return LIB_TRUE;
}

lib_status x86_core_whp_store_flush(x86_core_whp_store *s, WHV_PARTITION_HANDLE partition)
{
    if (!s->dirty) return LIB_STATUS_OK;
    if (s->partial) {
        const WHV_REGISTER_NAME ids[] = {WHvX64RegisterRax, WHvX64RegisterRip, WHvX64RegisterRflags};
        const WHV_REGISTER_VALUE data[] = {s->committed[0], s->committed[X86_CORE_WHP_IP], s->committed[X86_CORE_WHP_FLAGS]};
        if (FAILED(WHvSetVirtualProcessorRegisters(partition, 0u, ids, 3u, data)))
            return LIB_STATUS_IO_ERROR;
        s->partial = LIB_FALSE;
    } else if (FAILED(WHvSetVirtualProcessorRegisters(partition, 0u, x86_core_whp_names, X86_CORE_WHP_FLAGS + 1u, s->committed)))
        return LIB_STATUS_IO_ERROR;
    s->dirty = LIB_FALSE;
    return LIB_STATUS_OK;
}

/* An immediate-port pair can use the SDK accumulator and cursor without
 * fetching eight GPRs or data segments. Admit only operations whose entire
 * register footprint is AX/EAX, EIP and FLAGS. The normal decoder executes
 * them. On a changed shape the original retired operand is still committed. */
static lib_bool x86_core_whp_accumulator_step(const lib_u8 *code, lib_u32 left)
{
    if (left < 2u) return LIB_FALSE;
    switch (code[0]) {
    case 0x88u: case 0x8au: return (code[1] & 0xdbu) == 0xc0u;
    case 0xc1u: return (code[1] & 0xc7u) == 0xc0u;
    case 0xb0u: case 0xb4u: case 0xe4u: case 0xe5u: case 0xe6u: case 0xe7u: return LIB_TRUE;
    default: return LIB_FALSE;
    }
}

static lib_bool x86_core_whp_short_operand(x86_core_whp_store *s, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map, x86_core_whp_operand *op)
{
    WHV_REGISTER_VALUE *v = s->registers;
    if (FAILED(WHvGetVirtualProcessorRegisters(partition, 0u, x86_core_whp_names + X86_CORE_WHP_DEBUG,
            X86_CORE_WHP_CR4 - X86_CORE_WHP_DEBUG + 1u, v + X86_CORE_WHP_DEBUG))) return LIB_FALSE;
    v[0] = s->committed[0];
    v[X86_CORE_WHP_IP] = s->committed[X86_CORE_WHP_IP];
    v[X86_CORE_WHP_FLAGS] = s->committed[X86_CORE_WHP_FLAGS];
    if (x86_core_whp_interrupted(v, LIB_FALSE) || (v[X86_CORE_WHP_CR0].Reg32 & 0x80000001u) != 0x80000001u ||
        !x86_core_whp_prove(s, &s->code, partition, map, v, s->instruction, WHvTranslateGvaFlagValidateExecute))
        return LIB_FALSE;
    const lib_u8 *page = x86_core_whp_plain(map, s->code.physical & ~4095u);
    if (!page) return LIB_FALSE;
    for (lib_u8 i = 0u; i < 4u; ++i) {
        if ((v[X86_CORE_WHP_IP].Reg64 ^ s->instruction) > X86_CORE_WHP_PAGE_MASK) return LIB_FALSE;
        const lib_u32 offset = x86_core_base_cpu_address_offset(v[X86_CORE_WHP_IP].Reg32);
        const lib_u32 left = 4096u - offset;
        if (!x86_core_whp_accumulator_step(page + offset, left) ||
            !x86_core_whp_scalar_step(s, page + offset, left, op)) return LIB_FALSE;
        if (op->bytes) return op->action == X86_CORE_WHP_OPERAND_IMMEDIATE_PORT;
    }
    return LIB_FALSE;
}

static lib_status x86_core_whp_commit_operand(x86_core_whp_store *s,
    const x86_core_base_devices *devices, void *owner, x86_core_whp_operand *op,
    lib_u8 *destination, lib_bool *completed)
{
    const lib_u16 port = op->action == X86_CORE_WHP_OPERAND_IMMEDIATE_PORT ?
        (lib_u16)op->address : s->registers[2].Reg16;
    if (op->action == X86_CORE_WHP_OPERAND_INPUT_WORDS) {
        WHV_REGISTER_VALUE *v = s->registers;
        *completed = s->input_words(owner, port, op->address, v[1].Reg32);
        if (*completed) {
            v[7].Reg64 += v[1].Reg32 * 2u;
            v[1].Reg64 = 0u;
        } else {
            /* Prefix RAM and segments already retired. Resume on REP,
             * with the original destination and count and no bus effect. */
            v[X86_CORE_WHP_IP].Reg64 = op->start;
        }
        x86_core_whp_store_commit(s);
        return LIB_STATUS_OK;
    }
    /* Keep the decoded RHS distinct from the bytes returned by the bus. */
    if (op->action == X86_CORE_WHP_OPERAND_COMPARE) op->mask = op->value;
    lib_u32 data = op->write ? op->value : 0u;
    const lib_status status = op->port ?
        s->bus->transfer(owner, port, op->bytes, op->write, &data) :
        devices->memory(owner, op->address, op->bytes, op->write, (lib_u8 *)&data);
    if (status != LIB_STATUS_OK) return status;
    if (destination) lib_memory_copy(destination, &data, op->bytes);
    else if (!op->write) x86_core_whp_scalar_result(s->registers, op, data);
    s->partial = s->kind == X86_CORE_WHP_STORE_PAIR;
    if (s->partial) {
        s->committed[0] = s->registers[0];
        s->committed[X86_CORE_WHP_IP] = s->registers[X86_CORE_WHP_IP];
        s->committed[X86_CORE_WHP_FLAGS] = s->registers[X86_CORE_WHP_FLAGS];
        s->dirty = LIB_TRUE;
    } else x86_core_whp_store_commit(s);
    if (op->port) s->bus->complete(owner, port, op->bytes, op->write);
    *completed = LIB_TRUE;
    return LIB_STATUS_OK;
}

/* Tentative plain RAM changes are published only at a device boundary. */
typedef struct x86_core_whp_pending_update {
    lib_u8 *data;
    lib_u32 value;
    lib_u8 bytes;
    lib_u32 original;
} x86_core_whp_pending_update;

static lib_bool x86_core_whp_distinct(const x86_core_whp_pending_update *update, const x86_core_whp_translation *walk)
{
    return !update->data || x86_core_whp_separate(walk, lib_pointer_to_uptr(update->data) & ~(lib_uptr)4095u);
}

static lib_bool x86_core_whp_stage(x86_core_whp_store *s, x86_core_base_machine_memory_map *map, const x86_core_whp_operand *op,
    x86_core_base_region page)
{
    if (!page.backing || !page.writable || page.parity_map || page.track_dirty ||
        page.backing != x86_core_base_machine_memory_map_storage(map).backing + (op->address & ~4095u) ||
        lib_pointer_to_uptr(s->first_code) - page.backing < 4096u)
        return LIB_FALSE;
    if (!s->real && !x86_core_whp_separate(&s->code, page.backing)) return LIB_FALSE;
    for (lib_u8 i = 0u; i < s->code_count; ++i) {
        const x86_core_whp_translation *code = &s->code_pages[i];
        if (code->region.backing == page.backing || (!s->real && !x86_core_whp_separate(code, page.backing)))
            return LIB_FALSE;
    }
    if (s->real) return LIB_TRUE;
    for (lib_u8 i = 0u; i < s->used; ++i)
        if (!x86_core_whp_separate(&s->pages[i], page.backing)) return LIB_FALSE;
    s->writable_page = page.backing;
    return LIB_TRUE;
}

static lib_u32 x86_core_whp_staged_value(const lib_u8 *data, lib_u8 bytes,
    const x86_core_whp_pending_update *updates, lib_u8 count)
{
    lib_u32 value = 0u;
    const lib_uptr start = lib_pointer_to_uptr(data);
    /* A matching last store supplies every requested byte, including
     * a just-pushed return address. Older partial stores cannot win. */
    if (count && updates[count - 1u].data == data && updates[count - 1u].bytes == bytes)
        return x86_core_whp_scalar_field(updates[count - 1u].value, LIB_FALSE, bytes);
    if (bytes == 4u) value = x86_core_whp_word(data);
    else if (bytes == 1u) value = *data;
    else lib_memory_copy(&value, data, 2u);
    /* Read through partial stack writes, e.g. PUSH dword after MOV byte.
     * Apply overlaps in program order, newest bytes win. */
    for (lib_u8 i = 0u; i < count; ++i) {
        const x86_core_whp_pending_update *update = &updates[i];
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

static lib_bool x86_core_whp_ram_operand(x86_core_whp_store *s, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map, x86_core_whp_operand *op, lib_u8 **destination,
    const x86_core_whp_pending_update *updates, lib_u8 count)
{
    const lib_u32 linear = op->to_ram ? op->address : op->value;
    if (!x86_core_whp_resolve(s, &s->source, partition, map, s->registers, linear,
            op->bytes, op->to_ram, LIB_NULL)) return LIB_FALSE;
    const lib_u32 physical = s->source.physical;
    const x86_core_base_region page = s->source.region;
    if (!page.backing || page.parity_map) return LIB_FALSE;
    lib_u8 *data = lib_uptr_to_pointer(page.backing + x86_core_base_cpu_address_offset(physical));
    if (op->to_ram) {
        if (count || !page.writable || page.track_dirty || !x86_core_whp_separate(&s->source, page.backing) ||
            !x86_core_whp_separate(&s->code, page.backing) ||
            lib_pointer_to_uptr(x86_core_whp_plain(map, s->code.physical)) - page.backing < 4096u)
            return LIB_FALSE;
        *destination = data;
    } else {
        if (!s->real) {
            for (lib_u8 i = 0u; i < count; ++i)
                if (!x86_core_whp_distinct(&updates[i], &s->source)) return LIB_FALSE;
            s->writable_page = 0u;
        }
        op->value = x86_core_whp_staged_value(data, op->bytes, updates, count);
    }
    return LIB_TRUE;
}

static lib_bool x86_core_whp_read_ram(x86_core_whp_store *s, x86_core_base_region page, x86_core_whp_operand *op,
    const x86_core_whp_pending_update *updates, lib_u8 count)
{
    if (!page.backing || page.parity_map) return LIB_FALSE;
    const lib_u8 *data = lib_uptr_to_pointer(page.backing + x86_core_base_cpu_address_offset(op->address));
    return x86_core_whp_scalar_result(s->registers, op, x86_core_whp_staged_value(data, op->bytes, updates, count));
}

/* Near helpers can straddle a code-page boundary. Validate the new
 * instruction page independently, including against uncommitted stores. */
static const lib_u8 *x86_core_whp_instruction_page(x86_core_whp_store *s, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map, lib_u32 linear, const x86_core_whp_pending_update *updates, lib_u8 count)
{
    if (!((linear ^ s->instruction) & ~4095u)) return s->first_code;
    const lib_u32 base = linear & ~4095u;
    for (lib_u8 i = 0u; i < s->code_count; ++i) {
        const x86_core_whp_translation *prior = &s->code_pages[i];
        if (prior->linear == base)
            return (s->real || x86_core_whp_unchanged(prior)) ? lib_uptr_to_pointer(prior->region.backing) : LIB_NULL;
    }
    if (s->code_count == sizeof(s->code_pages) / sizeof(s->code_pages[0])) return LIB_NULL;
    x86_core_whp_translation *next = &s->code_pages[s->code_count++];
    if (s->real) {
        if (base >= 0x100000u) return LIB_NULL;
        next->physical = base;
    } else if (!x86_core_whp_prove(s, next, partition, map, s->registers, linear,
            WHvTranslateGvaFlagValidateExecute)) return LIB_NULL;
    s->writable_page = 0u;
    next->linear = base;
    const lib_u8 *page = x86_core_whp_plain(map, next->physical & ~4095u);
    if (!page) return LIB_NULL;
    next->region.backing = lib_pointer_to_uptr(page);
    for (lib_u8 i = 0; i < count; ++i)
        if ((!s->real && !x86_core_whp_distinct(&updates[i], next)) ||
            lib_pointer_to_uptr(updates[i].data) - lib_pointer_to_uptr(page) < 4096u)
            return LIB_NULL;
    return page;
}

static lib_bool x86_core_whp_covers(const x86_core_whp_translation *page, const x86_core_whp_operand *op)
{
    return page->linear == (op->address & ~4095u) &&
        (page->access & (op->write ? WHvTranslateGvaFlagValidateWrite : WHvTranslateGvaFlagValidateRead));
}

static x86_core_whp_translation *x86_core_whp_operand_page(x86_core_whp_store *s, const x86_core_whp_operand *op)
{
    if (s->real) return &s->target;
    for (lib_u8 i = 0u; i < s->used; ++i) {
        x86_core_whp_translation *page = &s->pages[i];
        if (x86_core_whp_covers(page, op))
            return page;
    }
    if (s->used == sizeof(s->pages) / sizeof(s->pages[0])) return LIB_NULL;
    x86_core_whp_translation *page = &s->pages[s->used++];
    page->directory = LIB_NULL;
    return page;
}

enum { X86_CORE_WHP_MAX_UPDATES = 24 };

static lib_bool x86_core_whp_save_update(x86_core_whp_store *s, x86_core_base_machine_memory_map *map,
    const x86_core_whp_operand *op, x86_core_whp_pending_update *updates, lib_u8 *count, const x86_core_whp_translation *walk)
{
    const lib_uptr base = walk->region.backing;
    if ((s->real || !base || s->writable_page != base) && !x86_core_whp_stage(s, map, op, walk->region))
        return LIB_FALSE;
    x86_core_whp_pending_update entry = {
        .data = lib_uptr_to_pointer(base + x86_core_base_cpu_address_offset(op->address)), .bytes = op->bytes
    };
    /* Fold into the most recent overlapping store only when it
     * contains the entire operand. Otherwise forward in write order. */
    const lib_uptr start = lib_pointer_to_uptr(entry.data);
    for (lib_u8 i = *count; i; --i) {
        x86_core_whp_pending_update *prior = &updates[i - 1u];
        const lib_uptr base_address = lib_pointer_to_uptr(prior->data);
        const lib_uptr offset = start - base_address;
        if (offset >= prior->bytes && base_address - start >= entry.bytes) continue;
        if (offset >= prior->bytes || offset + entry.bytes > prior->bytes) break;
        lib_u8 *part = (lib_u8 *)&prior->value + offset;
        lib_u32 value = op->value;
        if (op->action != X86_CORE_WHP_OPERAND_MOV) {
            value = 0u;
            lib_memory_copy(&value, part, entry.bytes);
            value = x86_core_whp_scalar_modify(s->registers, op, value);
        }
        lib_memory_copy(part, &value, entry.bytes);
        return LIB_TRUE;
    }
    if (*count == X86_CORE_WHP_MAX_UPDATES) return LIB_FALSE;
    if (op->action == X86_CORE_WHP_OPERAND_MOV) entry.value = op->value;
    else {
        entry.original = x86_core_whp_staged_value(entry.data, entry.bytes, updates, *count);
        entry.value = x86_core_whp_scalar_modify(s->registers, op, entry.original);
    }
    updates[(*count)++] = entry;
    return LIB_TRUE;
}

enum x86_core_whp_operand_route { X86_CORE_WHP_STOP_GRANT, X86_CORE_WHP_LOCAL_OPERAND, X86_CORE_WHP_DEVICE_OPERAND };

static enum x86_core_whp_operand_route x86_core_whp_route_memory(x86_core_whp_store *s, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map, x86_core_whp_operand *op, x86_core_whp_pending_update *updates,
    lib_u8 *count, lib_bool mixed, x86_core_whp_translation **last)
{
    const lib_u8 prior = s->used;
    x86_core_whp_translation *walk = *last && x86_core_whp_covers(*last, op) ? *last : x86_core_whp_operand_page(s, op);
    if (!walk || !x86_core_whp_resolve(s, walk, partition, map, s->registers,
            op->address, op->bytes, op->write, *last)) return X86_CORE_WHP_STOP_GRANT;
    if (!s->real) *last = walk;
    /* A new walk invalidates the stack proof. Existing walks were
     * already checked when each plain write was staged. */
    if (s->used != prior) {
        s->writable_page = 0u;
        for (lib_u8 i = 0; i < *count; ++i)
            if (!x86_core_whp_distinct(&updates[i], walk)) return X86_CORE_WHP_STOP_GRANT;
    }
    op->address = walk->physical;
    /* WHP handles the local APIC in the VP. A translated TPR access can
     * follow a port or MMIO exit without a Machine provider. Stop before
     * committing even the staged prefix and let the VP arbitrate it. */
    if ((op->address & ~4095u) == 0xfee00000u) return X86_CORE_WHP_STOP_GRANT;
    const lib_bool original = !s->port && !((op->address ^ s->destination) & ~4095u);
    if (original || (mixed && !walk->region.backing)) {
        if (op->stack) return X86_CORE_WHP_STOP_GRANT;
        const lib_bool compare = op->action == X86_CORE_WHP_OPERAND_COMPARE ||
            (s->real && (op->action == X86_CORE_WHP_OPERAND_CMP_IMM || op->action == X86_CORE_WHP_OPERAND_TEST_IMM ||
                (op->action == X86_CORE_WHP_OPERAND_REG_ALU && op->value >= 7u)));
        return op->action == X86_CORE_WHP_OPERAND_MOV || (!op->write && compare) ?
            X86_CORE_WHP_DEVICE_OPERAND : X86_CORE_WHP_STOP_GRANT;
    }
    if (op->from_ram || op->action == X86_CORE_WHP_OPERAND_COMPARE) return X86_CORE_WHP_STOP_GRANT;
    const lib_bool ok = op->write ? x86_core_whp_save_update(s, map, op, updates, count, walk) :
        x86_core_whp_read_ram(s, walk->region, op, updates, *count);
    return ok ? X86_CORE_WHP_LOCAL_OPERAND : X86_CORE_WHP_STOP_GRANT;
}

/* No device dispatch or RAM commit occurs inside this speculative
 * segment. Discard the fetch cursor before returning to Machine. */
typedef struct x86_core_whp_fetch_cursor {
    lib_u32 frame;
    const lib_u8 *page;
} x86_core_whp_fetch_cursor;

static lib_bool x86_core_whp_decode_next(x86_core_whp_store *s, x86_core_whp_fetch_cursor *fetch, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map, x86_core_whp_operand *op, const x86_core_whp_pending_update *updates, lib_u8 count)
{
    const lib_u32 ip = s->registers[X86_CORE_WHP_IP].Reg32;
    if (s->real && ip > 65520u) return LIB_FALSE;
    const lib_u32 linear = s->code_base + ip;
    const lib_u32 frame = linear & ~4095u;
    if (frame != fetch->frame) {
        fetch->page = x86_core_whp_instruction_page(s, partition, map, linear, updates, count);
        if (!fetch->page) return LIB_FALSE;
        fetch->frame = frame;
    }
    const lib_u32 offset = x86_core_base_cpu_address_offset(linear);
    const lib_u8 *code = fetch->page + offset;
    lib_u8 joined[15];
    lib_u32 available = 4096u - offset;
    if (available < sizeof(joined) && linear <= LIB_UINT32_MAX - 14u) {
        x86_core_base_cpu_decode_instruction local;
        if (x86_core_whp_scalar_decode(&local, code, available, s->real))
            return x86_core_whp_scalar_step(s, code, available, op);
        const lib_u8 *tail = x86_core_whp_instruction_page(s, partition, map, linear + available, updates, count);
        if (!tail) return LIB_FALSE;
        lib_memory_copy(joined, code, available);
        lib_memory_copy(joined + available, tail, sizeof(joined) - available);
        code = joined;
        available = sizeof(joined);
    }
    return x86_core_whp_scalar_step(s, code, available, op);
}

/* At most one bus operation. Keep all intermediate state local until
 * the final access is known to be valid and cannot require a retry. */
static lib_status x86_core_whp_scalar_transfer(x86_core_whp_store *s, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map, const x86_core_base_devices *devices, void *owner, lib_bool *completed)
{
    WHV_REGISTER_VALUE *v = s->registers;
    x86_core_whp_pending_update updates[X86_CORE_WHP_MAX_UPDATES];
    /* No CPU or device can change the page tables until commit. */
    x86_core_whp_translation *last = LIB_NULL;
    const lib_u16 es = v[X86_CORE_WHP_ES].Segment.Selector, ds = v[X86_CORE_WHP_DS].Segment.Selector;
    lib_u8 count = 0u;
    lib_u32 before = 0u, after = 0u;
    lib_bool locked = LIB_FALSE;
    const lib_bool mixed = !s->real && s->bus && devices->memory;
    /* Give the firmware DX path room to reach REP INSW. Keep the
     * ordinary MMIO bound and the journal size independent of this limit. */
    const lib_u8 limit = s->real ? (s->real_dx ? 64u : 48u) : (s->scalar_port ? 144u : 96u);
    x86_core_whp_fetch_cursor fetch = {s->instruction & ~4095u, s->first_code};
    lib_u8 attempts = 0u;
    while (attempts < limit) {
        ++attempts;
        x86_core_whp_operand op = {0};
        if (!x86_core_whp_decode_next(s, &fetch, partition, map, &op, updates, count)) break;
        if (!op.bytes) continue;
        lib_u8 *destination = LIB_NULL;
        if (op.port) {
            /* An interruptible real-mode poll may only continue through
             * scalar reads. Machine arbitrates IRQs between transfers. */
            if (s->real && (v[X86_CORE_WHP_FLAGS].Reg32 & 0x200u) &&
                (op.write || op.action != X86_CORE_WHP_OPERAND_MOV || op.to_ram)) break;
            if (op.action == X86_CORE_WHP_OPERAND_INPUT_WORDS) {
                if (!s->real_dx || !s->input_words || v[2].Reg16 == 65535u) break;
            } else if (s->real_dx) {
                if ((op.action != X86_CORE_WHP_OPERAND_IMMEDIATE_PORT && (lib_u32)v[2].Reg16 + op.bytes > 65536u) ||
                    op.from_ram || op.to_ram || (op.action != X86_CORE_WHP_OPERAND_MOV &&
                    op.action != X86_CORE_WHP_OPERAND_IMMEDIATE_PORT)) break;
            } else if (s->real) {
                if (!s->port || op.write || op.bytes != 1u || op.to_ram) break;
                if (s->after_ins) {
                    if (op.action != X86_CORE_WHP_OPERAND_MOV) break;
                } else if (op.action != X86_CORE_WHP_OPERAND_IMMEDIATE_PORT || op.address != s->destination ||
                    s->code_base + v[X86_CORE_WHP_IP].Reg32 != s->instruction + 2u) break;
            } else if (!s->bus || (op.action != X86_CORE_WHP_OPERAND_IMMEDIATE_PORT &&
                (lib_u32)v[2].Reg16 + op.bytes > 65536u)) break;
        } else {
            if (s->real && s->port && !s->after_ins && !s->real_dx) break;
            const lib_bool push = op.action == X86_CORE_WHP_OPERAND_PUSH || op.action == X86_CORE_WHP_OPERAND_CALL;
            if (op.action == X86_CORE_WHP_OPERAND_LOCK_OR && attempts > 1u) break;
            enum x86_core_whp_operand_route route = x86_core_whp_route_memory(s, partition, map, &op, updates, &count, mixed, &last);
            /* PUSH r/m reads the source before decrementing ESP. Both
             * addresses must be plain RAM before the stack can change. */
            if (push && route == X86_CORE_WHP_LOCAL_OPERAND)
                route = x86_core_whp_route_memory(s, partition, map, &op, updates, &count, mixed, &last);
            if (route == X86_CORE_WHP_STOP_GRANT) break;
            if (op.action == X86_CORE_WHP_OPERAND_LOCK_OR) {
                locked = LIB_TRUE;
                before = updates[0].original;
                after = updates[0].value;
            }
            if (route == X86_CORE_WHP_LOCAL_OPERAND) continue;
        }
        if (op.from_ram || op.to_ram) {
            if (!x86_core_whp_ram_operand(s, partition, map, &op, &destination, updates, count)) break;
        }
        /* The locked operation must be first. Only commit after all
         * translations and speculative operations have succeeded. */
        if (s->real && (v[X86_CORE_WHP_ES].Segment.Selector != es || v[X86_CORE_WHP_DS].Segment.Selector != ds)) {
            const WHV_REGISTER_NAME segments[] = {WHvX64RegisterEs, WHvX64RegisterDs};
            const WHV_REGISTER_VALUE values[] = {v[X86_CORE_WHP_ES], v[X86_CORE_WHP_DS]};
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
        s->steps += attempts;
        if (s->scalar_port && s->partial && op.action == X86_CORE_WHP_OPERAND_IMMEDIATE_PORT && !count && attempts <= 4u)
            s->origin[s->site].delay = X86_CORE_WHP_PAIR_HINT;
        return x86_core_whp_commit_operand(s, devices, owner, &op, destination, completed);
    }
    s->steps += attempts;
    return LIB_STATUS_OK;
}

/* A long scalar prefix can end with a single transfer requiring many
 * fresh walks. Hand that tail back before decoding it on repeat visits.
 * This is a cost hint only. The committed cursor still owns the next IP. */
static lib_bool x86_core_whp_costly_tail(x86_core_whp_origin *origin, lib_u32 ip, lib_u32 available)
{
    if (!origin->cooldown || origin->costly_remaining != available || origin->costly_ip != ip)
        return LIB_FALSE;
    --origin->cooldown;
    return LIB_TRUE;
}

/* Use the existing walk/step estimate in step units, without rounding
 * away a partial walk. Remember the best committed return point of this
 * grant. A later cheap suffix can repay an expensive middle transfer. */
enum { X86_CORE_WHP_WALK_STEPS = 64u, X86_CORE_WHP_EXIT_STEPS = 96u };

static lib_u32 x86_core_whp_work(const x86_core_whp_store *s)
{
    return s->steps + X86_CORE_WHP_WALK_STEPS * s->walks;
}

static void x86_core_whp_price_prefix(x86_core_whp_store *s, lib_u32 done, lib_bool completed)
{
    const lib_u32 budget = done * X86_CORE_WHP_EXIT_STEPS;
    const lib_u32 work = x86_core_whp_work(s);
    const lib_u32 left = X86_CORE_WHP_STORE_LIMIT - done;
    x86_core_whp_origin *origin = &s->origin[s->site];
    /* A failed probe must not rescue a losing grant from backoff. */
    if (!completed && (!s->credit || left != s->best_remaining || work > budget)) return;
    if (work + s->credit <= budget) {
        s->credit = budget - work;
        s->best_ip = s->committed[X86_CORE_WHP_IP].Reg32;
        s->best_remaining = left;
    }
    /* A search that ends without a transfer spends work but earns no
     * new budget. Allow one walk of slack and retire repaid cuts. */
    if (s->credit && work + s->credit > budget + X86_CORE_WHP_WALK_STEPS) {
        origin->costly_ip = s->best_ip;
        origin->costly_remaining = (lib_u16)s->best_remaining;
        origin->cooldown = 31u;
    } else if (left < origin->costly_remaining) {
        origin->cooldown = 0u;
    }
}

/* Score only the extra work after native retirement. Successful grants
 * earn a short grace period for an occasional miss. Losing origins
 * yield to hardware with bounded retries even in a long phase. */
static void x86_core_whp_price_grant(x86_core_whp_store *s, lib_u32 done)
{
    x86_core_whp_origin *origin = &s->origin[s->site];
    if (origin->delay == X86_CORE_WHP_PAIR_HINT) return;
    const lib_u32 work = x86_core_whp_work(s);
    if (s->stream && s->port && done < 8u) {
        origin->delay = 7u;
        return;
    }
    if (done && (work <= done * X86_CORE_WHP_EXIT_STEPS || (s->credit && origin->cooldown))) {
        origin->penalty = 0u;
        origin->productive = LIB_TRUE;
        return;
    }
    if (!done && origin->productive) {
        origin->productive = LIB_FALSE;
        return;
    }
    /* A stream can resume at the next scanline or REP. Retry early.
     * Price costly failed searches separately from isolated stops. */
    const lib_u16 retry = s->stream ? 7u : 127u;
    if (!done && !s->stream && work <= 2u * X86_CORE_WHP_WALK_STEPS) {
        origin->penalty = 0u;
        origin->delay = retry;
        return;
    }
    const lib_u16 limit = done || s->stream ? 127u : 4095u;
    const lib_u32 next = 2u * origin->penalty + 1u;
    origin->penalty = (lib_u16)(next > limit ? limit : next);
    if (!done && origin->penalty < retry) origin->penalty = retry;
    origin->delay = origin->penalty;
}

/* The cursor is the last committed transfer even when the following
 * search failed. A learned terminal never skips a device operation. */
static lib_bool x86_core_whp_terminal(x86_core_whp_store *s, lib_bool completed)
{
    x86_core_whp_origin *origin = &s->origin[s->site];
    const lib_u32 ip = s->code_base + s->committed[X86_CORE_WHP_IP].Reg32;
    if (!completed) {
        origin->tail_ip = ip;
        origin->tail_accumulator = s->committed[0].Reg32;
        origin->tail_delay = 7u;
        return LIB_FALSE;
    }
    if (!origin->tail_delay || origin->tail_ip != ip ||
        origin->tail_accumulator != s->committed[0].Reg32) return LIB_FALSE;
    --origin->tail_delay;
    return LIB_TRUE;
}

lib_status x86_core_whp_store_next(x86_core_whp_store *store, WHV_PARTITION_HANDLE partition,
    x86_core_base_machine_memory_map *map, const x86_core_base_devices *devices, void *owner, lib_bool *completed)
{
    const lib_u32 available = store->remaining;
    store->remaining = 0u;
    if (available == X86_CORE_WHP_STORE_LIMIT) store->walks = 0u;
    if (available == X86_CORE_WHP_STORE_LIMIT && store->scalar_port && store->partial && store->origin[store->site].delay == X86_CORE_WHP_PAIR_HINT) {
        x86_core_whp_operand op = {0};
        if (!x86_core_whp_short_operand(store, partition, map, &op)) {
            store->origin[store->site].delay = 127u;
            return LIB_STATUS_OK;
        }
        store->kind = X86_CORE_WHP_STORE_PAIR;
        return x86_core_whp_commit_operand(store, devices, owner, &op, LIB_NULL, completed);
    }
    if (available == X86_CORE_WHP_STORE_LIMIT ? !x86_core_whp_begin_store(store, partition, map) : !x86_core_whp_still_valid(store, map)) {
        if (store->scalar_port || store->real_dx) store->origin[store->site].delay = 127u;
        return LIB_STATUS_OK;
    }
    x86_core_whp_origin *origin = &store->origin[store->site];
    const lib_bool scalar = store->kind == X86_CORE_WHP_STORE_SCALAR;
    const lib_bool price = scalar && !store->real;
    const lib_u32 done = X86_CORE_WHP_STORE_LIMIT - available;
    if (price && done && x86_core_whp_costly_tail(origin, store->committed[X86_CORE_WHP_IP].Reg32, available)) {
        x86_core_whp_price_grant(store, done);
        return LIB_STATUS_OK;
    }
    lib_status status = scalar ?
        x86_core_whp_scalar_transfer(store, partition, map, devices, owner, completed) :
        x86_core_whp_store_transfer(store, map, devices, owner, completed);
    if (status != LIB_STATUS_OK) return status;
    if (price) x86_core_whp_price_prefix(store, done + (*completed ? 1u : 0u), *completed);
    if (!*completed) {
        if (price) x86_core_whp_price_grant(store, done);
        if (store->real_dx && !done) origin->delay = 3u;
        if (done && (store->scalar_port || store->real_dx)) x86_core_whp_terminal(store, LIB_FALSE);
        return status;
    }
    if ((store->scalar_port || store->real_dx) && x86_core_whp_terminal(store, LIB_TRUE)) {
        if (price) x86_core_whp_price_grant(store, done + 1u);
        return status;
    }
    if (store->real && store->port && store->after_ins) return status;
    if (store->scalar_port && done && origin->delay == X86_CORE_WHP_PAIR_HINT)
        origin->delay = 0u;
    /* Scalar MMIO and DX both return to Machine per transfer. A real
     * aperture also stops on crossing the original device page. */
    const lib_bool short_grant = !scalar || (store->real && store->port && !store->real_dx);
    store->remaining = short_grant && !done ? 62u : available - 1u;
    return status;
}
