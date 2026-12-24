#ifndef X86_CORE_BASE_CPU_DECODE_INTERFACE_H
#define X86_CORE_BASE_CPU_DECODE_INTERFACE_H

#include "x86-core-base/cpu/address_interface.h"

/* Encoding order, independent of register layout and fetch policy. */
enum { X86_CORE_BASE_CPU_DECODE_NONE = 8 };

typedef struct x86_core_base_cpu_decode_ea {
    lib_u8 base, index, scale, displacement;
} x86_core_base_cpu_decode_ea;

static inline lib_u8 x86_core_base_cpu_decode_mod(lib_u8 value) { return value >> 6u; }
static inline lib_u8 x86_core_base_cpu_decode_reg(lib_u8 value) { return (value >> 3u) & 7u; }
static inline lib_u8 x86_core_base_cpu_decode_rm(lib_u8 value) { return value & 7u; }

static inline lib_bool x86_core_base_cpu_decode_sib(lib_u8 modrm, lib_u8 bytes)
{
    return bytes == 4u && x86_core_base_cpu_decode_mod(modrm) != 3u && x86_core_base_cpu_decode_rm(modrm) == 4u;
}

/* Memory forms only. A missing base selects a full absolute displacement. */
static inline x86_core_base_cpu_decode_ea x86_core_base_cpu_decode_address(lib_u8 modrm, lib_u8 sib, lib_u8 bytes)
{
    const lib_u8 mod = x86_core_base_cpu_decode_mod(modrm), rm = x86_core_base_cpu_decode_rm(modrm);
    x86_core_base_cpu_decode_ea ea = {rm, X86_CORE_BASE_CPU_DECODE_NONE, 0u, 0u};
    if (bytes == 2u) {
        static const lib_u8 bases[] = {3u, 3u, 5u, 5u, 6u, 7u, 5u, 3u};
        ea.base = !mod && rm == 6u ? X86_CORE_BASE_CPU_DECODE_NONE : bases[rm];
        if (rm < 4u) ea.index = 6u + (rm & 1u);
    } else {
        if (rm == 4u) {
            ea.base = x86_core_base_cpu_decode_rm(sib);
            ea.scale = x86_core_base_cpu_decode_mod(sib);
            if (x86_core_base_cpu_decode_reg(sib) != 4u) ea.index = x86_core_base_cpu_decode_reg(sib);
        }
        if (!mod && ea.base == 5u) ea.base = X86_CORE_BASE_CPU_DECODE_NONE;
    }
    if (mod == 1u) ea.displacement = 1u;
    if (mod == 2u || ea.base == X86_CORE_BASE_CPU_DECODE_NONE) ea.displacement = bytes;
    return ea;
}

static inline lib_u32 x86_core_base_cpu_decode_offset(x86_core_base_cpu_decode_ea ea, lib_u32 base,
    lib_u32 index, lib_u32 displacement, lib_u8 bytes)
{
    if (ea.displacement == 1u) displacement = (lib_u32)x86_core_base_cpu_data_signed(displacement, 8u);
    return x86_core_base_cpu_address_indexed(base, index, ea.scale, displacement) & x86_core_base_cpu_alu_mask(bytes * 8u);
}

/* Parse the addressing header only. A caller may need opcode validity
 * before it is permitted to consume displacement or immediate bytes. */
typedef struct x86_core_base_cpu_decode_operand {
    x86_core_base_cpu_decode_ea ea;
    lib_u8 modrm, length;
} x86_core_base_cpu_decode_operand;

static inline lib_bool x86_core_base_cpu_decode_operand_header(const lib_u8 *code, lib_u32 available,
    lib_u8 bytes, lib_bool register_only, x86_core_base_cpu_decode_operand *out)
{
    if (!available) return LIB_FALSE;
    out->modrm = code[0];
    out->length = 1u;
    out->ea = (x86_core_base_cpu_decode_ea){X86_CORE_BASE_CPU_DECODE_NONE, X86_CORE_BASE_CPU_DECODE_NONE, 0u, 0u};
    if (register_only || x86_core_base_cpu_decode_mod(code[0]) == 3u) return LIB_TRUE;
    lib_u8 sib = 0u;
    if (x86_core_base_cpu_decode_sib(code[0], bytes)) {
        if (available < 2u) return LIB_FALSE;
        sib = code[1];
        ++out->length;
    }
    out->ea = x86_core_base_cpu_decode_address(code[0], sib, bytes);
    return LIB_TRUE;
}



/* Intel 16/32-bit instruction structure. Profile-specific validity,
 * fetching and effects are separate from byte layout. */
typedef struct x86_core_base_cpu_decode_instruction {
    x86_core_base_cpu_decode_operand operand;
    lib_u8 opcode, wide, address, segment, repeat;
    lib_u8 length, components, immediate, immediate_at, displacement_at;
    lib_bool extended, locked, has_modrm;
} x86_core_base_cpu_decode_instruction;

static inline lib_bool x86_core_base_cpu_decode_prefix(lib_u8 op, lib_bool modern, lib_bool carry)
{
    if ((op & 0xe7u) == 0x26u || op == 0xf0u || (op & 0xfeu) == 0xf2u) return LIB_TRUE;
    return (op & 0xfcu) == 0x64u && (modern || (carry && op < 0x66u));
}

static inline lib_bool x86_core_base_cpu_decode_head(x86_core_base_cpu_decode_instruction *d, const lib_u8 *code,
    lib_u32 available, lib_bool code32, lib_bool modern, lib_bool carry, lib_bool escape)
{
    const lib_u8 normal = code32 ? 4u : 2u;
    const lib_u8 override = code32 ? 2u : 4u;
    *d = (x86_core_base_cpu_decode_instruction){.wide = normal, .address = normal};
    while (d->length < available && d->length < 15u) {
        const lib_u8 op = code[d->length++];
        if (!x86_core_base_cpu_decode_prefix(op, modern, carry)) {
            d->extended = escape && op == 0x0fu;
            if (d->extended && (d->length >= available || d->length == 15u)) return LIB_FALSE;
            d->opcode = d->extended ? code[d->length++] : op;
            d->components = d->length;
            return LIB_TRUE;
        }
        if (op == 0x66u) d->wide = override;
        else if (op == 0x67u) d->address = override;
        else if (op == 0xf0u) d->locked = LIB_TRUE;
        else if (op >= 0xf2u || (carry && (op & 0xfeu) == 0x64u)) d->repeat = op;
        else d->segment = op;
    }
    return LIB_FALSE;
}

static inline lib_bool x86_core_base_cpu_decode_modrm_present(lib_u8 opcode, lib_bool extended)
{
    if (extended) {
        return opcode <= 0x03u ||
            (opcode >= 0x10u && opcode <= 0x13u) ||
            (opcode >= 0x20u && opcode <= 0x24u) || opcode == 0x26u ||
            (opcode >= 0x90u && opcode <= 0x9fu) || opcode == 0xa3u ||
            (opcode >= 0xa4u && opcode <= 0xa5u) || opcode == 0xabu ||
            (opcode >= 0xacu && opcode <= 0xadu) || opcode == 0xafu ||
            (opcode >= 0xb0u && opcode <= 0xbfu) ||
            opcode == 0xc0u || opcode == 0xc1u;
    }
    /* The first four encodings in each primary ALU group carry ModR/M. */
    return (opcode < 0x40u && (opcode & 7u) < 4u) || opcode == 0x62u ||
        opcode == 0x63u || opcode == 0x69u || opcode == 0x6bu ||
        (opcode >= 0x80u && opcode <= 0x8fu) || opcode == 0xc0u ||
        opcode == 0xc1u || (opcode >= 0xc4u && opcode <= 0xc7u) ||
        (opcode >= 0xd0u && opcode <= 0xd3u) ||
        (opcode >= 0xd8u && opcode <= 0xdfu) || opcode == 0xf6u ||
        opcode == 0xf7u || opcode == 0xfeu || opcode == 0xffu;
}

static inline lib_u8 x86_core_base_cpu_decode_immediate_bytes(
    lib_u8 opcode, lib_u8 extended, lib_u8 modrm,
    lib_u8 operand_bytes, lib_u8 address_bytes)
{
    if (extended) {
        if (opcode >= 0x80u && opcode <= 0x8fu) return operand_bytes;
        if (opcode == 0xa4u || opcode == 0xacu) return 1u;
        if (opcode == 0xbau) return 1u;
        return 0u;
    }
    if ((opcode & 0xc7u) == 0x04u || opcode == 0x6au || opcode == 0x6bu ||
        (opcode >= 0x70u && opcode <= 0x7fu) || opcode == 0x80u ||
        opcode == 0x82u || opcode == 0x83u || opcode == 0xa8u ||
        (opcode >= 0xb0u && opcode <= 0xb7u) || opcode == 0xc0u || opcode == 0xc6u ||
        opcode == 0xc1u || opcode == 0xcdu || opcode == 0xd4u ||
        opcode == 0xd5u || (opcode >= 0xe0u && opcode <= 0xe3u) ||
        (opcode >= 0xe4u && opcode <= 0xe7u) || opcode == 0xebu ||
        (opcode == 0xf6u && ((modrm >> 3u) & 7u) <= 1u)) return 1u;
    if ((opcode & 0xc7u) == 0x05u || opcode == 0x68u || opcode == 0x69u ||
        opcode == 0x81u || opcode == 0xa9u ||
        (opcode >= 0xb8u && opcode <= 0xbfu) || opcode == 0xc7u ||
        opcode == 0xe8u || opcode == 0xe9u ||
        (opcode == 0xf7u && ((modrm >> 3u) & 7u) <= 1u)) return operand_bytes;
    if (opcode >= 0xa0u && opcode <= 0xa3u) return address_bytes;
    if (opcode == 0x9au || opcode == 0xeau) return operand_bytes + 2u;
    if (opcode == 0xc2u || opcode == 0xcau) return 2u;
    if (opcode == 0xc8u) return 3u;
    return 0u;
}

/* The caller can supply an alternate encoding for legacy extensions. */
static inline lib_bool x86_core_base_cpu_decode_body(x86_core_base_cpu_decode_instruction *d, const lib_u8 *code,
    lib_u32 available, lib_bool register_only, lib_bool custom, lib_bool modrm, lib_u8 literal)
{
    const lib_u32 limit = available < 15u ? available : 15u;
    d->has_modrm = custom ? modrm : x86_core_base_cpu_decode_modrm_present(d->opcode, d->extended);
    if (d->has_modrm) {
        if (!x86_core_base_cpu_decode_operand_header(code + d->length, limit - d->length,
                d->address, register_only, &d->operand)) return LIB_FALSE;
        d->length += d->operand.length;
        d->components += d->operand.length;
    }
    d->displacement_at = d->length;
    d->length += d->operand.ea.displacement;
    if (d->operand.ea.displacement) ++d->components;
    d->immediate_at = d->length;
    d->immediate = custom ? literal : x86_core_base_cpu_decode_immediate_bytes(d->opcode,
        d->extended, d->operand.modrm, d->wide, d->address);
    if (d->immediate) ++d->components;
    d->length += d->immediate;
    return d->length <= limit;
}

#endif
