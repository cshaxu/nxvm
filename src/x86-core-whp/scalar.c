#include "x86-core-whp/scalar.h"
#include "x86-core-base/cpu/control_interface.h"
#include "x86-core-base/cpu/decode_interface.h"
#include "x86-core-base/cpu/shift_interface.h"
#include "x86-core-base/cpu/string_interface.h"

static lib_u32 read_reg(const WHV_REGISTER_VALUE *v, lib_u8 reg, lib_u8 bytes)
{
    if (bytes == 1u && reg >= 4u) return x86_data_field(v[reg - 4u].Reg32, 8u, 8u);
    return x86_data_field(v[reg].Reg32, 0u, bytes * 8u);
}

void whp_scalar_write(WHV_REGISTER_VALUE *v, lib_u8 reg, lib_u8 bytes, lib_u32 value)
{
    const lib_bool high = bytes == 1u && reg >= 4u;
    const lib_u8 index = high ? reg - 4u : reg;
    const lib_u32 mask = x86_alu_mask(bytes * 8u);
    const lib_u8 shift = high ? 8u : 0u;
    v[index].Reg64 = (v[index].Reg32 & ~(mask << shift)) | ((value & mask) << shift);
}

static lib_u32 component(const WHV_REGISTER_VALUE *v, lib_u8 code)
{
    return code == X86_DECODE_NONE ? 0u : v[code].Reg32;
}

static lib_bool immediate(WHV_REGISTER_VALUE *v, const lib_u8 *code,
    lib_u32 available, lib_u8 bytes, lib_u32 *result)
{
    if (available < bytes) return LIB_FALSE;
    *result = 0u;
    lib_memory_copy(result, code, bytes);
    v[IP].Reg32 += bytes;
    return LIB_TRUE;
}

static lib_bool branch(WHV_REGISTER_VALUE *v, lib_u8 op, lib_u8 delta)
{
    lib_bool taken;
    if (op >= 0xe0u && op <= 0xe3u) {
        const x86_control_loop_result loop = x86_control_loop(v[1].Reg32, 32u, v[FLAGS].Reg32, op);
        v[1].Reg64 = loop.count;
        taken = loop.taken;
    } else {
        taken = op == 0xebu || x86_control_condition(v[FLAGS].Reg32, op);
    }
    ++v[IP].Reg32;
    if (taken) v[IP].Reg64 = x86_control_relative(v[IP].Reg32, delta, 8u, 32u);
    return LIB_TRUE;
}

static void arithmetic(WHV_REGISTER_VALUE *v, lib_u8 operation,
    lib_u8 reg, lib_u8 bytes, lib_u32 source)
{
    const lib_u8 bits = bytes * 8u;
    const lib_u32 a = read_reg(v, reg, bytes);
    const lib_u32 carry = operation == 2u || operation == 3u ? v[FLAGS].Reg32 & 1u : 0u;
    x86_alu_result result;
    switch (operation) {
    case 1u: result = x86_alu_or(a, source, bits); break;
    case 4u:
    case 8u: result = x86_alu_and(a, source, bits); break;
    case 6u: result = x86_alu_xor(a, source, bits); break;
    default: result = x86_alu_arithmetic(a, source, carry, bits, operation >= 3u); break;
    }
    v[FLAGS].Reg64 = (v[FLAGS].Reg32 & ~X86_ALU_ALL) | result.flags;
    if (operation < 7u) whp_scalar_write(v, reg, bytes, result.value);
}

static lib_bool register_op(WHV_REGISTER_VALUE *v, lib_u8 op, lib_u8 field,
    lib_u8 rm, lib_u8 bytes, const lib_u8 *code, lib_u32 left)
{
    if (op == 0xd0u || op == 0xd1u) {
        if (field != 4u && field != 5u && field != 7u) return LIB_FALSE;
        const x86_alu_direction direction = field == 4u ? X86_ALU_LEFT :
            field == 5u ? X86_ALU_RIGHT : X86_ALU_ARITHMETIC;
        const x86_alu_result result = x86_alu_shift(read_reg(v, rm, bytes), bytes * 8u, 1u, direction);
        v[FLAGS].Reg64 = (v[FLAGS].Reg32 & ~X86_ALU_ALL) | result.flags;
        whp_scalar_write(v, rm, bytes, result.value);
    } else if (op == 0x80u || op == 0x81u || op == 0x83u) {
        lib_u32 source;
        if (!immediate(v, code, left, op == 0x83u ? 1u : bytes, &source)) return LIB_FALSE;
        if (op == 0x83u) source = (lib_u32)x86_data_signed(source, 8u) & x86_alu_mask(bytes * 8u);
        arithmetic(v, field, rm, bytes, source);
    } else if (op == 0x84u || op == 0x85u) {
        arithmetic(v, 8u, rm, bytes, read_reg(v, field, bytes));
    } else {
        if (op >= 0x40u || (op & 7u) > 3u) return LIB_FALSE;
        arithmetic(v, x86_decode_reg(op), op & 2u ? field : rm, bytes,
            read_reg(v, op & 2u ? rm : field, bytes));
    }
    return LIB_TRUE;
}

static lib_bool modrm_op(WHV_REGISTER_VALUE *v, lib_u8 op, lib_u8 bytes,
    const lib_u8 *code, lib_u32 left, whp_operand *out)
{
    x86_decode_operand operand;
    if (!x86_decode_operand_header(code, left, 4u, LIB_FALSE, &operand)) return LIB_FALSE;
    const lib_u8 field = x86_decode_reg(operand.modrm), rm = x86_decode_rm(operand.modrm);
    const lib_bool memory = x86_decode_mod(operand.modrm) != 3u;
    const x86_decode_ea ea = operand.ea;
    code += operand.length;
    left -= operand.length;
    v[IP].Reg32 += operand.length;
    if (memory) {
        lib_u32 delta;
        if (!immediate(v, code, left, ea.displacement, &delta)) return LIB_FALSE;
        out->address = x86_decode_offset(ea, component(v, ea.base), component(v, ea.index), delta, 4u);
        code += ea.displacement;
        left -= ea.displacement;
    }
    if (op == 0x8du && memory) {
        whp_scalar_write(v, field, bytes, out->address);
        return LIB_TRUE;
    }
    if (op == 0xc6u || op == 0xc7u) {
        if (field || !immediate(v, code, left, bytes, &out->value)) return LIB_FALSE;
        out->write = LIB_TRUE;
    } else if (op >= 0x88u && op <= 0x8bu) {
        out->write = !(op & 2u);
        out->reg = field;
        if (out->write) out->value = read_reg(v, field, bytes);
    } else {
        return !memory && register_op(v, op, field, rm, bytes, code, left);
    }
    if (memory) out->bytes = bytes;
    else if (out->write) whp_scalar_write(v, rm, bytes, out->value);
    else whp_scalar_write(v, field, bytes, read_reg(v, rm, bytes));
    return LIB_TRUE;
}

static lib_bool string_op(WHV_REGISTER_VALUE *v, lib_u8 op, lib_u8 bytes,
    lib_bool repeat, lib_u32 start, whp_operand *out)
{
    const lib_bool backward = (v[FLAGS].Reg32 & 0x400u) != 0u;
    const lib_u8 kind = op & 0xfeu;
    const lib_bool source = kind == 0xa4u || kind == 0xacu || kind == 0x6eu;
    const lib_bool target = kind == 0xa4u || kind == 0xaau || kind == 0x6cu;
    if (!source && !target) return LIB_FALSE;
    if (repeat) {
        if (!v[1].Reg32) return LIB_FALSE;
        v[1].Reg64 = x86_string_remaining(v[1].Reg32, 32u);
        if (x86_string_repeat(v[1].Reg32, LIB_TRUE)) v[IP].Reg64 = start;
    }
    out->port = op < 0x70u;
    out->write = out->port ? source : target;
    out->from_ram = source && out->write;
    out->to_ram = out->port && target;
    out->address = target ? v[7].Reg32 : v[6].Reg32;
    out->value = out->from_ram ? v[6].Reg32 : read_reg(v, 0u, bytes);
    out->bytes = bytes;
    if (source) v[6].Reg64 = x86_string_index(v[6].Reg32, bytes, 32u, backward);
    if (target) v[7].Reg64 = x86_string_index(v[7].Reg32, bytes, 32u, backward);
    return LIB_TRUE;
}

lib_bool whp_scalar_step(WHV_REGISTER_VALUE *v, const lib_u8 *code,
    lib_u32 available, whp_operand *out)
{
    const lib_u32 start = v[IP].Reg32;
    lib_bool repeat = LIB_FALSE, word = LIB_FALSE;
    lib_u8 op;
    do {
        if (!available) return LIB_FALSE;
        op = *code++;
        --available;
        ++v[IP].Reg32;
        if (op == 0x66u && !word) word = LIB_TRUE;
        else if (op == 0xf3u && !repeat) repeat = LIB_TRUE;
        else break;
    } while (LIB_TRUE);
    const lib_u8 wide = word ? 2u : 4u;
    const lib_u8 bytes = op & 1u ? wide : 1u;
    if (repeat || (op >= 0xa4u && op <= 0xadu) || (op >= 0x6cu && op <= 0x6fu))
        return string_op(v, op, bytes, repeat, start, out);
    if (op >= 0xecu && op <= 0xefu) {
        out->port = LIB_TRUE;
        out->bytes = bytes;
        out->write = (op & 2u) != 0u;
        out->value = read_reg(v, 0u, bytes);
        return LIB_TRUE;
    }
    if (op >= 0x40u && op <= 0x4fu) {
        const lib_u8 reg = op & 7u;
        const x86_alu_result step = x86_alu_step(read_reg(v, reg, wide), wide * 8u, op >= 0x48u);
        whp_scalar_write(v, reg, wide, step.value);
        v[FLAGS].Reg64 = (v[FLAGS].Reg32 & ~X86_ALU_STEP) | step.flags;
        return LIB_TRUE;
    }
    if ((op >= 0x70u && op < 0x80u) || (op >= 0xe0u && op <= 0xe3u) || op == 0xebu)
        return !word && available && branch(v, op, *code);
    if (op >= 0xb0u && op <= 0xbfu) {
        lib_u32 value;
        const lib_u8 size = op >= 0xb8u ? wide : 1u;
        if (!immediate(v, code, available, size, &value)) return LIB_FALSE;
        whp_scalar_write(v, op & 7u, size, value);
        return LIB_TRUE;
    }
    return modrm_op(v, op, bytes, code, available, out);
}
