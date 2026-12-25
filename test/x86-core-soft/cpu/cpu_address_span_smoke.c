#include "lib/types/memory_interface.h"
#include "support/cpu_instruction_fixture.h"
#include "lib/types/file_interface.h"

typedef struct x86_core_soft_test_cpu_span_fixture {
    x86_core_soft_test_cpu_support_instruction_fixture chip;
    lib_u32 tracked_first, tracked_last;
    lib_u32 reads, writes, bytes_read, fail_read;
    lib_u32 addresses[8];
    lib_u8 widths[8];
    lib_u32 sparse_address;
    lib_u8 sparse[8];
    lib_u8 sparse_bytes;
    lib_u32 first_gate;
    x86_core_base_cpu_memory_access_provenance tracked_read;
} x86_core_soft_test_cpu_span_fixture;

static lib_status x86_core_soft_test_cpu_span_read(void *opaque, lib_u32 address, void *destination,
    lib_u8 bytes, x86_core_base_cpu_memory_access_provenance provenance,
    lib_bool observe_only, lib_bool reset_fetch, lib_u8 cache_control)
{
    x86_core_soft_test_cpu_span_fixture *state = opaque;
    if (!observe_only && provenance == state->tracked_read &&
        address >= state->tracked_first && address <= state->tracked_last) {
        const lib_u32 index = state->reads++;
        if (index < 8u) {
            state->addresses[index] = address;
            state->widths[index] = bytes;
        }
        if (state->fail_read && state->reads == state->fail_read)
            return LIB_STATUS_IO_ERROR;
        state->bytes_read += bytes;
    }
    if (!observe_only && state->first_gate == LIB_UINT32_MAX &&
        address >= 0x600u && address < 0x680u) state->first_gate = address;
    if (state->sparse_bytes && address >= state->sparse_address &&
        (lib_u64)address + bytes <= (lib_u64)state->sparse_address + state->sparse_bytes) {
        lib_memory_copy(destination, state->sparse + address - state->sparse_address, bytes);
        return LIB_STATUS_OK;
    }
    return x86_core_soft_test_cpu_support_instruction_read(&state->chip, address, destination, bytes,
        provenance, observe_only, reset_fetch, cache_control);
}

static lib_status x86_core_soft_test_cpu_span_write(void *opaque, lib_u32 address, const void *source,
    lib_u8 bytes, x86_core_base_cpu_memory_access_provenance provenance, lib_u8 cache_control)
{
    x86_core_soft_test_cpu_span_fixture *state = opaque;
    if (address >= state->tracked_first && address <= state->tracked_last) {
        const lib_u32 index = state->writes++;
        if (index < 8u) {
            state->addresses[index] = address;
            state->widths[index] = bytes;
        }
    }
    if (state->sparse_bytes && address >= state->sparse_address &&
        (lib_u64)address + bytes <= (lib_u64)state->sparse_address + state->sparse_bytes) {
        lib_memory_copy(state->sparse + address - state->sparse_address, source, bytes);
        return LIB_STATUS_OK;
    }
    return x86_core_soft_test_cpu_support_instruction_write(&state->chip, address, source, bytes, provenance, cache_control);
}

static const x86_core_soft_cpu_bus_provider x86_core_soft_test_cpu_span_bus = {
    .read_memory = x86_core_soft_test_cpu_span_read, .write_memory = x86_core_soft_test_cpu_span_write,
    .interrupt_pending = x86_core_soft_test_cpu_support_instruction_interrupt_pending
};

static void x86_core_soft_test_cpu_span_prepare(x86_core_soft_test_cpu_span_fixture *state, x86_core_base_cpu_profile profile)
{
    lib_memory_set(state, 0, sizeof(*state));
    x86_core_soft_test_cpu_support_instruction_prepare_with_bus(&state->chip, profile, &x86_core_soft_test_cpu_span_bus, state);
    state->chip.cpu.data.ds.base = 0x10000u;
    state->chip.cpu.data.ds.selector = 0x1000u;
    state->chip.cpu.data.ss.base = 0x40000u;
    state->chip.cpu.data.ss.selector = 0x4000u;
    state->chip.cpu.data.sp = 0x700u;
    state->tracked_first = 0x10000u;
    state->tracked_last = 0x2ffffu;
    state->tracked_read = X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA;
    state->first_gate = LIB_UINT32_MAX;
    /* Code-owned real handlers let GP/SS report their actual vector without
     * inventing a firmware input. Protected rejection uses a zero IDT gate. */
    lib_memory_copy(state->chip.memory + 0x30u,
        (const lib_u8[]){0x00u,0x02u,0u,0u,0x00u,0x02u,0u,0u}, 8u);
}

static lib_i32 x86_core_soft_test_cpu_span_xlat(void)
{
    static x86_core_soft_test_cpu_span_fixture state;
    x86_core_soft_cpu_registers after;
    for (x86_core_base_cpu_profile profile = X86_CORE_BASE_CPU_PROFILE_8086;
        profile <= X86_CORE_BASE_CPU_PROFILE_80486SX; ++profile) {
        for (lib_u8 override = 0u; override < 2u; ++override) {
            const lib_u8 code[] = {override ? 0x26u : 0x3eu, 0xd7u};
            x86_core_soft_test_cpu_span_prepare(&state, profile);
            state.chip.cpu.data.es = state.chip.cpu.data.ds;
            state.chip.cpu.data.ebx = 0x1234ffffu;
            state.chip.cpu.data.eax = 0x12340001u;
            state.chip.memory[0x10000u] = 0xa5u;
            state.chip.memory[0x20000u] = 0x5au;
            if (x86_core_soft_test_cpu_support_instruction_run(&state.chip, code, sizeof(code), &after) !=
                LIB_STATUS_OK || after.data.eax != 0x123400a5u ||
                state.reads != 1u || state.addresses[0] != 0x10000u) return 1;
        }
        if (profile >= X86_CORE_BASE_CPU_PROFILE_80386) {
            x86_core_soft_test_cpu_span_prepare(&state, profile);
            state.chip.cpu.data.ds.limit = 0x1ffffu;
            state.chip.cpu.data.ebx = 0xffffu;
            state.chip.cpu.data.al = 1u;
            state.chip.memory[0x20000u] = 0x5au;
            if (x86_core_soft_test_cpu_support_instruction_run(&state.chip, (const lib_u8[]){0x67u,0xd7u}, 2u,
                &after) != LIB_STATUS_OK || after.data.al != 0x5au ||
                state.reads != 1u || state.addresses[0] != 0x20000u) return 1;
        }
    }
    return 0;
}

static lib_i32 x86_core_soft_test_cpu_span_real_limits(void)
{
    static x86_core_soft_test_cpu_span_fixture state;
    static const lib_u8 word[] = {0xa1u,0xffu,0xffu};
    static const lib_u8 store[] = {0xa3u,0xffu,0xffu};
    x86_core_soft_cpu_registers after;
    for (x86_core_base_cpu_profile profile = X86_CORE_BASE_CPU_PROFILE_8086;
        profile <= X86_CORE_BASE_CPU_PROFILE_80486SX; ++profile) {
        for (lib_u8 write = 0u; write < 2u; ++write) {
            x86_core_soft_test_cpu_span_prepare(&state, profile);
            state.chip.cpu.data.ax = 0x5678u;
            state.chip.memory[0x1ffffu] = 0x34u;
            state.chip.memory[0x10000u] = 0x12u;
            if (x86_core_soft_test_cpu_support_instruction_run(&state.chip, write ? store : word, 3u,
                &after) != LIB_STATUS_OK) return 1;
            if (profile < X86_CORE_BASE_CPU_PROFILE_80286) {
                if (write ? state.writes != 2u :
                    (after.data.ax != 0x1234u || state.reads != 2u ||
                    state.addresses[1] != 0x10000u)) return 1;
            } else if (state.reads || state.writes ||
                !state.chip.delivered_exception.valid ||
                state.chip.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_GP ||
                after.data.eip != 0x200u || after.data.ax != 0x5678u) return 1;
        }
        /* An ordinary SS operand has a valid delivery stack: it is not shutdown. */
        if (profile >= X86_CORE_BASE_CPU_PROFILE_80386) {
            x86_core_soft_test_cpu_span_prepare(&state, profile);
            state.tracked_first = 0x4fff0u; state.tracked_last = 0x50003u;
            state.chip.cpu.data.ax = 0x5678u;
            if (x86_core_soft_test_cpu_support_instruction_run(&state.chip, (const lib_u8[]){0x36u,0xa1u,0xffu,0xffu},
                4u, &after) != LIB_STATUS_OK || state.reads || state.writes ||
                state.chip.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_SS ||
                after.data.eip != 0x200u || after.data.ax != 0x5678u ||
                state.chip.execution.shutdown_requested) return 1;
        }
    }
    return 0;
}

static lib_i32 x86_core_soft_test_cpu_span_expand_down(void)
{
    static x86_core_soft_test_cpu_span_fixture state;
    static const lib_u32 limits[] = {0u,0xfffeu,0xffffu,0xfffffffeu,0xffffffffu};
    static const lib_u32 offsets[] = {0u,1u,0xfffcu,0xfffeu,0xffffu,
        0xfffffffcu,0xfffffffeu,0xffffffffu};
    x86_core_soft_cpu_registers after;
    for (x86_core_base_cpu_profile profile = X86_CORE_BASE_CPU_PROFILE_80286;
        profile <= X86_CORE_BASE_CPU_PROFILE_80486SX; ++profile) {
        for (lib_u8 stack = 0u; stack < 2u; ++stack) {
            for (lib_u8 big = 0u; big < 2u; ++big) {
                if (profile == X86_CORE_BASE_CPU_PROFILE_80286 && big) continue;
                for (lib_size l = 0u; l < sizeof(limits)/sizeof(limits[0]); ++l) {
                    if (profile == X86_CORE_BASE_CPU_PROFILE_80286 && l > 2u) continue;
                    for (lib_size o = 0u; o < sizeof(offsets)/sizeof(offsets[0]); ++o) {
                        if (profile == X86_CORE_BASE_CPU_PROFILE_80286 && o > 4u) continue;
                        for (lib_u8 width = 1u; width <= 4u; width *= 2u) {
                            if (profile == X86_CORE_BASE_CPU_PROFILE_80286 && width == 4u) continue;
                            lib_u8 code[9]; lib_u8 n = 0u;
                            const lib_u32 upper = big ? LIB_UINT32_MAX : 0xffffu;
                            const lib_bool valid = offsets[o] > limits[l] &&
                                offsets[o] <= upper && width - 1u <= upper - offsets[o];
                            x86_core_soft_test_cpu_span_prepare(&state, profile);
                            state.chip.cpu.data.cr0 |= X86_CORE_BASE_VCPU_CR0_PE;
                            state.chip.cpu.data.cs.selector = 0x08u;
                            state.chip.cpu.data.idtr.base = 0x600u;
                            state.chip.cpu.data.idtr.limit = 0x7fu;
                            x86_core_soft_cpu_data_sreg *segment = stack ? &state.chip.cpu.data.ss : &state.chip.cpu.data.ds;
                            segment->selector = stack ? 0x18u : 0x10u;
                            segment->seg.data.expdown = LIB_TRUE;
                            segment->seg.data.big = big ? LIB_TRUE : LIB_FALSE;
                            segment->limit = limits[l];
                            state.sparse_address = segment->base + offsets[o];
                            state.sparse_bytes = width;
                            lib_memory_set(state.sparse,0xa5u,width);
                            state.tracked_first = state.sparse_address;
                            state.tracked_last = state.sparse_address + width - 1u;
                            code[n++] = stack ? 0x36u : 0x3eu;
                            if (width == 4u) code[n++] = 0x66u;
                            if (profile >= X86_CORE_BASE_CPU_PROFILE_80386) code[n++] = 0x67u;
                            code[n++] = width == 1u ? 0xa0u : 0xa1u;
                            const lib_u8 address_bytes = profile >= X86_CORE_BASE_CPU_PROFILE_80386 ? 4u : 2u;
                            lib_memory_copy(code + n, &offsets[o],address_bytes); n += address_bytes;
                            (void)x86_core_soft_test_cpu_support_instruction_run(&state.chip, code, n, &after);
                            if (valid ? (state.bytes_read != width || after.data.al != 0xa5u ||
                                state.chip.execution.stop_requested) :
                                (state.reads != 0u || state.first_gate !=
                                0x600u + (stack ? 12u : 13u) * 8u)) return 1;
                        }
                    }
                }
            }
        }
    }
    return 0;
}

static lib_i32 x86_core_soft_test_cpu_span_bit_indices(x86_core_base_cpu_profile profile)
{
    static x86_core_soft_test_cpu_span_fixture state;
    static const lib_u8 opcodes[] = {0xa3u,0xabu,0xb3u,0xbbu};
    static const lib_i32 indices[] = {-1,-16,-32,0,15,16,31,32,(-2147483647 - 1)};
    x86_core_soft_cpu_registers after;
    for (lib_u8 size = 2u; size <= 4u; size += 2u) {
        for (lib_u8 address32 = 0u; address32 < 2u; ++address32) {
            for (lib_u8 form = 0u; form < 4u; ++form) {
                for (lib_size i = 0u; i < sizeof(indices)/sizeof(indices[0]); ++i) {
                    lib_u8 code[10]; lib_u8 n = 0u;
                    const lib_i64 index = size == 2u ? (lib_i16)indices[i] : indices[i];
                    const lib_i64 quotient = index >= 0 ? index / (size * 8u) :
                        (index - (size * 8u - 1u)) / (size * 8u);
                    lib_u32 offset = (lib_u32)(0x200u + quotient * size);
                    if (!address32) offset &= 0xffffu;
                    const lib_u32 bit = (lib_u32)index & (size * 8u - 1u);
                    const lib_u32 mask = 1u << bit;
                    const lib_u32 initial = size == 2u ? 0xffffu : LIB_UINT32_MAX;
                    const lib_u32 expected = form < 2u ? initial : initial & ~mask;
                    x86_core_soft_test_cpu_span_prepare(&state, profile);
                    state.chip.cpu.data.ds.limit = LIB_UINT32_MAX;
                    state.chip.cpu.data.ecx = (lib_u32)indices[i];
                    state.sparse_address = 0x10000u + offset;
                    state.sparse_bytes = size;
                    lib_memory_copy(state.sparse, &initial, size);
                    state.tracked_first = state.sparse_address; state.tracked_last = state.sparse_address;
                    if (size == 4u) code[n++] = 0x66u;
                    if (address32) code[n++] = 0x67u;
                    code[n++] = 0x0fu; code[n++] = opcodes[form];
                    code[n++] = address32 ? 0x0du : 0x0eu;
                    code[n++] = 0u; code[n++] = 2u;
                    if (address32) {code[n++] = 0u; code[n++] = 0u;}
                    lib_u32 observed = 0u;
                    if (x86_core_soft_test_cpu_support_instruction_run(&state.chip, code, n, &after) != LIB_STATUS_OK ||
                        state.reads != 1u || state.addresses[0] != state.sparse_address ||
                        !X86_CORE_SOFT_CPU_BIT_IS_SET(after.data.eflags,X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF)) return 1;
                    lib_memory_copy(&observed, state.sparse, size);
                    if (observed != expected) return 1;
                }
            }
        }
    }
    return 0;
}

static lib_i32 x86_core_soft_test_cpu_span_bit_immediates(x86_core_base_cpu_profile profile)
{
    static x86_core_soft_test_cpu_span_fixture state;
    static const lib_u8 immediates[] = {0u,15u,16u,31u,32u,33u,127u,128u,255u};
    x86_core_soft_cpu_registers after;
    for (lib_u8 size = 2u; size <= 4u; size += 2u) {
        for (lib_u8 form = 0u; form < 4u; ++form) {
            for (lib_size i = 0u; i < sizeof(immediates)/sizeof(immediates[0]); ++i) {
                lib_u8 code[8]; lib_u8 n = 0u;
                const lib_u32 bit = immediates[i] & (size * 8u - 1u);
                const lib_u32 initial = size == 2u ? 0xffffu : LIB_UINT32_MAX;
                const lib_u32 expected = form < 2u ? initial : initial & ~(1u << bit);
                lib_u32 observed = 0u;
                x86_core_soft_test_cpu_span_prepare(&state,profile);
                lib_memory_copy(state.chip.memory + 0x10200u,&initial,size);
                if (size == 4u) code[n++] = 0x66u;
                code[n++] = 0x0fu; code[n++] = 0xbau;
                code[n++] = 0x26u + form * 8u;
                code[n++] = 0u; code[n++] = 2u; code[n++] = immediates[i];
                if (x86_core_soft_test_cpu_support_instruction_run(&state.chip,code,n,&after) != LIB_STATUS_OK ||
                    state.reads != 1u || state.addresses[0] != 0x10200u ||
                    !X86_CORE_SOFT_CPU_BIT_IS_SET(after.data.eflags,X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF)) return 1;
                lib_memory_copy(&observed,state.chip.memory + 0x10200u,size);
                if (observed != expected) return 1;
            }
        }
    }
    return 0;
}


/* All fifteen paired-read callers retain their physical scalar phases.
 * Legal boundary/wrap and a rejected first/second provider are independent. */
static lib_i32 x86_core_soft_test_cpu_span_composite_phases(void)
{
    static x86_core_soft_test_cpu_span_fixture state;
    static const struct {
        lib_u8 opcode[2], count, reg, kind;
        x86_core_base_cpu_profile minimum;
    } forms[] = {
        {{0x62u,0u},1u,0u,0u,X86_CORE_BASE_CPU_PROFILE_80186},
        {{0xc4u,0u},1u,0u,1u,X86_CORE_BASE_CPU_PROFILE_8086},
        {{0xc5u,0u},1u,0u,1u,X86_CORE_BASE_CPU_PROFILE_8086},
        {{0xffu,0u},1u,3u,1u,X86_CORE_BASE_CPU_PROFILE_8086},
        {{0xffu,0u},1u,5u,1u,X86_CORE_BASE_CPU_PROFILE_8086},
        {{0x0fu,0xb2u},2u,0u,1u,X86_CORE_BASE_CPU_PROFILE_80386},
        {{0x0fu,0xb4u},2u,0u,1u,X86_CORE_BASE_CPU_PROFILE_80386},
        {{0x0fu,0xb5u},2u,0u,1u,X86_CORE_BASE_CPU_PROFILE_80386},
        {{0x0fu,0x01u},2u,2u,2u,X86_CORE_BASE_CPU_PROFILE_80286},
        {{0x0fu,0x01u},2u,3u,2u,X86_CORE_BASE_CPU_PROFILE_80286}
    };
    x86_core_soft_cpu_registers before, after;
    for (x86_core_base_cpu_profile profile = X86_CORE_BASE_CPU_PROFILE_8086;
        profile <= X86_CORE_BASE_CPU_PROFILE_80486SX; ++profile) {
        for (lib_size f = 0u; f < sizeof(forms)/sizeof(forms[0]); ++f) {
            if (profile < forms[f].minimum) continue;
            for (lib_u8 size = 2u; size <=
                (profile >= X86_CORE_BASE_CPU_PROFILE_80386 ? 4u : 2u); size += 2u) {
                const lib_u8 first = forms[f].kind == 2u ? 2u : size;
                const lib_u8 second = forms[f].kind == 2u ? 4u :
                    forms[f].kind == 0u ? size : 2u;
                for (lib_u8 address32 = 0u; address32 <
                    (profile >= X86_CORE_BASE_CPU_PROFILE_80386 ? 2u : 1u); ++address32) {
                    for (lib_u8 test = 0u; test < 8u; ++test) {
                        if (test == 7u && profile < X86_CORE_BASE_CPU_PROFILE_80286) continue;
                        lib_u8 code[10], image[8] = {0}; lib_u8 n = 0u;
                        lib_u32 start = test < 3u || test == 7u ? 0x200u :
                            test == 3u ? 0x10000u - first - second :
                            test == 4u ? 0x10001u - first - second :
                            test == 5u ? 0xfffeu : 0xffffu;
                        const lib_u32 low = forms[f].kind == 0u ? 0u : 0x200u;
                        const lib_u32 high = forms[f].kind == 0u ? 4u :
                            forms[f].kind == 2u ? 0x300u : 0x100u;
                        x86_core_soft_test_cpu_span_prepare(&state, profile);
                        if (test == 7u) {
                            state.chip.cpu.data.cr0 |= X86_CORE_BASE_VCPU_CR0_PE;
                            state.chip.cpu.data.cs.selector = 0x08u;
                            state.chip.cpu.data.ds.selector = 0x10u;
                            state.chip.cpu.data.ds.limit = start + first + second - 2u;
                            state.chip.cpu.data.idtr.base = 0x600u;
                            state.chip.cpu.data.idtr.limit = 0x7fu;
                        }
                        state.chip.cpu.data.ax = 2u;
                        lib_memory_copy(image, &low, first);
                        lib_memory_copy(image + first, &high, second);
                        for (lib_u8 b = 0u; b < first + second; ++b) {
                            lib_u32 position = start + b;
                            if (profile < X86_CORE_BASE_CPU_PROFILE_80286) position &= 0xffffu;
                            state.chip.memory[0x10000u + position] = image[b];
                        }
                        state.fail_read = test == 1u ? 1u : test == 2u ? 2u : 0u;
                        before = state.chip.cpu;
                        if (size == 4u) code[n++] = 0x66u;
                        if (address32) code[n++] = 0x67u;
                        for (lib_u8 b = 0u; b < forms[f].count; ++b) code[n++] = forms[f].opcode[b];
                        code[n++] = (address32 ? 0x05u : 0x06u) | (forms[f].reg << 3u);
                        code[n++] = (lib_u8)start; code[n++] = (lib_u8)(start >> 8u);
                        if (address32) {code[n++] = 0u; code[n++] = 0u;}
                        const lib_status status = x86_core_soft_test_cpu_support_instruction_run(&state.chip, code, n, &after);
                        if (state.fail_read) {
                            if (status != LIB_STATUS_INTERNAL_ERROR ||
                                state.reads != state.fail_read || state.writes ||
                                state.chip.fault.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_CE ||
                                state.chip.fault.exception_code != 0x10000u + start +
                                (state.fail_read == 2u ? first : 0u) ||
                                state.chip.fault.point.eip != before.data.eip ||
                                lib_memory_compare(&before,&after,sizeof(before))) return 1;
                        } else if (test == 7u) {
                            if (state.reads || state.writes || state.first_gate != 0x668u ||
                                after.data.eax != before.data.eax) return 1;
                        } else if (profile >= X86_CORE_BASE_CPU_PROFILE_80286 &&
                            (lib_u64)start + first + second > 0x10000u) {
                            if (status != LIB_STATUS_OK || state.reads || state.writes ||
                                state.chip.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_GP)
                                return 1;
                        } else {
                            if (status != LIB_STATUS_OK || state.chip.fault.valid ||
                                state.chip.delivered_exception.valid ||
                                state.bytes_read != first + second ||
                                state.addresses[0] != 0x10000u + start) return 1;
                            if ((f == 3u || f == 4u) &&
                                (after.data.cs.selector != 0x100u ||
                                 after.data.eip != 0x200u)) return 1;
                            if (test < 4u && (state.reads != 2u || state.widths[0] != first ||
                                state.widths[1] != second ||
                                state.addresses[1] != 0x10000u + start + first)) return 1;
                        }
                    }
                }
            }
        }
    }
    return 0;
}

static lib_i32 x86_core_soft_test_cpu_span_vm_and_cached_limits(x86_core_base_cpu_profile profile)
{
    static x86_core_soft_test_cpu_span_fixture state;
    x86_core_soft_cpu_registers after;
    for (lib_u8 vm = 0u; vm < 2u; ++vm) {
        for (lib_u8 wide = 0u; wide < 2u; ++wide) {
            /* VM86 entry creates 64K caches; an invented wider VM cache is
             * not a hardware eligibility oracle. PE-clear preserves caches. */
            if (vm && wide) continue;
            lib_u8 code[] = {0x67u,0xa0u,0u,0u,1u,0u};
            x86_core_soft_test_cpu_span_prepare(&state,profile);
            state.chip.cpu.data.ds.limit = wide ? 0x1ffffu : 0xffffu;
            state.chip.memory[0x20000u] = 0xa5u;
            if (vm) {
                state.chip.cpu.data.cr0 |= X86_CORE_BASE_VCPU_CR0_PE;
                state.chip.cpu.data.eflags |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM;
                state.chip.cpu.data.idtr.base = 0x600u;
                state.chip.cpu.data.idtr.limit = 0x7fu;
            }
            (void)x86_core_soft_test_cpu_support_instruction_run(&state.chip,code,sizeof(code),&after);
            if (wide) {
                if (state.reads != 1u || after.data.al != 0xa5u) return 1;
            } else if (state.reads || (vm ? state.first_gate != 0x668u :
                state.chip.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_GP)) return 1;
        }
    }
    return 0;
}

static lib_i32 x86_core_soft_test_cpu_span_sxlv_word_bus(void)
{
    static x86_core_soft_test_cpu_span_fixture state;
    static const lib_u8 data[] = {0x12u, 0x34u, 0x56u, 0x78u};
    static const struct {
        lib_u8 size, odd, widths[3], count;
    } cases[] = {
        {1u, 0u, {1u}, 1u}, {1u, 1u, {1u}, 1u},
        {2u, 0u, {2u}, 1u}, {2u, 1u, {1u, 1u}, 2u},
        {4u, 0u, {2u, 2u}, 2u}, {4u, 1u, {1u, 2u, 1u}, 3u}
    };
    for (lib_size i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        const lib_u32 address = 0x10100u + cases[i].odd;
        const lib_u8 size = cases[i].size;
        const lib_u8 count = cases[i].count;
        for (lib_u8 write = 0u; write <= 1u; ++write) {
            lib_u8 actual[sizeof(data)] = {0};
            x86_core_soft_test_cpu_span_prepare(&state, X86_CORE_BASE_CPU_PROFILE_AM386SXLV);
            if (write) {
                if (x86_core_soft_cpu_write_linear(&state.chip.execution, address,
                    data, size) ||
                    lib_memory_compare(state.chip.memory + address, data, size) != 0 ||
                    state.writes != count)
                    return 1;
            } else {
                lib_memory_copy(state.chip.memory + address, data, size);
                if (x86_core_soft_cpu_read_linear(&state.chip.execution, address,
                    actual, size) ||
                    lib_memory_compare(actual, data, size) != 0 ||
                    state.reads != count)
                    return 1;
            }
            lib_u32 next = address;
            for (lib_u8 part = 0u; part < count; ++part) {
                const lib_u8 width = cases[i].widths[part];
                if (state.addresses[part] != next || state.widths[part] != width)
                    return 1;
                next += width;
            }
        }
    }
    /* An odd prefetch near the page end takes one byte plus one word. */
    x86_core_soft_test_cpu_span_prepare(&state, X86_CORE_BASE_CPU_PROFILE_AM386SXLV);
    state.tracked_read = X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH;
    state.tracked_first = 0xffdu;
    state.tracked_last = 0xfffu;
    state.chip.cpu.data.eip = 0xffdu;
    state.chip.memory[0xffdu] = 0x90u;
    x86_core_soft_cpu_execution_refresh(&state.chip.execution);
    if (state.chip.execution.stop_requested || state.chip.cpu.data.eip != 0xffeu ||
        state.chip.execution.prefetch_count != 3u || state.reads != 2u ||
        state.addresses[0] != 0xffdu || state.widths[0] != 1u ||
        state.addresses[1] != 0xffeu || state.widths[1] != 2u)
        return 1;
    return 0;
}

lib_i32 main(void)
{
    static const struct {const char *name; lib_i32 (*run)(void);} cases[] = {
        {"xlat",x86_core_soft_test_cpu_span_xlat}, {"real-limits",x86_core_soft_test_cpu_span_real_limits},
        {"expand-down",x86_core_soft_test_cpu_span_expand_down}, {"composite-phases",x86_core_soft_test_cpu_span_composite_phases},
        {"sxlv-word-bus",x86_core_soft_test_cpu_span_sxlv_word_bus}
    };
    static const x86_core_base_cpu_profile modern[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    for (lib_size i = 0u; i < sizeof(cases)/sizeof(cases[0]); ++i) {
        if (cases[i].run()) {
            lib_c_printf("CPU-ADDRESS-SPAN:%s:FAILED\n",cases[i].name);
            return 1;
        }
    }
    for (lib_size profile = 0u; profile < sizeof(modern) / sizeof(modern[0]); ++profile) {
        if (x86_core_soft_test_cpu_span_bit_indices(modern[profile]) || x86_core_soft_test_cpu_span_bit_immediates(modern[profile]) ||
            x86_core_soft_test_cpu_span_vm_and_cached_limits(modern[profile])) {
            lib_c_printf("CPU-ADDRESS-SPAN:modern=%u:FAILED\n", modern[profile]);
            return 1;
        }
    }
    lib_c_printf("CPU-ADDRESS-SPAN:OK\n");
    return 0;
}
