#ifndef X86_CORE_BASE_CPU_DECODE_INTERFACE_H
#define X86_CORE_BASE_CPU_DECODE_INTERFACE_H

#include "x86-core-base/cpu/address_interface.h"

/* Encoding order, independent of register layout and fetch policy. */
enum { X86_DECODE_NONE = 8 };

typedef struct x86_decode_ea {
    lib_u8 base, index, scale, displacement;
} x86_decode_ea;

static inline lib_u8 x86_decode_mod(lib_u8 value) { return value >> 6u; }
static inline lib_u8 x86_decode_reg(lib_u8 value) { return (value >> 3u) & 7u; }
static inline lib_u8 x86_decode_rm(lib_u8 value) { return value & 7u; }

static inline lib_bool x86_decode_sib(lib_u8 modrm, lib_u8 bytes)
{
    return bytes == 4u && x86_decode_mod(modrm) != 3u && x86_decode_rm(modrm) == 4u;
}

/* Memory forms only. A missing base selects a full absolute displacement. */
static inline x86_decode_ea x86_decode_address(lib_u8 modrm, lib_u8 sib, lib_u8 bytes)
{
    const lib_u8 mod = x86_decode_mod(modrm), rm = x86_decode_rm(modrm);
    x86_decode_ea ea = {rm, X86_DECODE_NONE, 0u, 0u};
    if (bytes == 2u) {
        static const lib_u8 bases[] = {3u, 3u, 5u, 5u, 6u, 7u, 5u, 3u};
        ea.base = !mod && rm == 6u ? X86_DECODE_NONE : bases[rm];
        if (rm < 4u) ea.index = 6u + (rm & 1u);
    } else {
        if (rm == 4u) {
            ea.base = x86_decode_rm(sib);
            ea.scale = x86_decode_mod(sib);
            if (x86_decode_reg(sib) != 4u) ea.index = x86_decode_reg(sib);
        }
        if (!mod && ea.base == 5u) ea.base = X86_DECODE_NONE;
    }
    if (mod == 1u) ea.displacement = 1u;
    if (mod == 2u || ea.base == X86_DECODE_NONE) ea.displacement = bytes;
    return ea;
}

static inline lib_u32 x86_decode_offset(x86_decode_ea ea, lib_u32 base,
    lib_u32 index, lib_u32 displacement, lib_u8 bytes)
{
    if (ea.displacement == 1u) displacement = (lib_u32)x86_data_signed(displacement, 8u);
    return x86_address_indexed(base, index, ea.scale, displacement) & x86_alu_mask(bytes * 8u);
}

/* Parse the addressing header only. A caller may need opcode validity
 * before it is permitted to consume displacement or immediate bytes. */
typedef struct x86_decode_operand {
    x86_decode_ea ea;
    lib_u8 modrm, length;
} x86_decode_operand;

static inline lib_bool x86_decode_operand_header(const lib_u8 *code, lib_u32 available,
    lib_u8 bytes, lib_bool register_only, x86_decode_operand *out)
{
    if (!available) return LIB_FALSE;
    out->modrm = code[0];
    out->length = 1u;
    out->ea = (x86_decode_ea){X86_DECODE_NONE, X86_DECODE_NONE, 0u, 0u};
    if (register_only || x86_decode_mod(code[0]) == 3u) return LIB_TRUE;
    lib_u8 sib = 0u;
    if (x86_decode_sib(code[0], bytes)) {
        if (available < 2u) return LIB_FALSE;
        sib = code[1];
        ++out->length;
    }
    out->ea = x86_decode_address(code[0], sib, bytes);
    return LIB_TRUE;
}

#endif
