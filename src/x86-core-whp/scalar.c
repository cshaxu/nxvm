#include "lib/types/memory_interface.h"
#include "x86-core-whp/scalar.h"
#include "x86-core-base/cpu/control_interface.h"
#include "x86-core-base/cpu/shift_interface.h"
#include "x86-core-base/cpu/string_interface.h"
#include "x86-core-base/cpu/wide_interface.h"

lib_u32 x86_core_whp_scalar_field(lib_u32 value, lib_bool high, lib_u8 bytes)
{
    return x86_core_base_cpu_data_field(value, high ? 8u : 0u, bytes * 8u);
}

static lib_u32 x86_core_whp_read_reg(const WHV_REGISTER_VALUE *v, lib_u8 reg, lib_u8 bytes)
{
    const lib_bool high = bytes == 1u && reg >= 4u;
    return x86_core_whp_scalar_field(v[high ? reg - 4u : reg].Reg32, high, bytes);
}

void x86_core_whp_scalar_write(WHV_REGISTER_VALUE *v, lib_u8 reg, lib_u8 bytes, lib_u32 value)
{
    const lib_bool high = bytes == 1u && reg >= 4u;
    const lib_u8 index = high ? reg - 4u : reg;
    const lib_u32 mask = x86_core_base_cpu_alu_mask(bytes * 8u);
    const lib_u8 x86_core_whp_shift = high ? 8u : 0u;
    v[index].Reg64 = (v[index].Reg32 & ~(mask << x86_core_whp_shift)) | ((value & mask) << x86_core_whp_shift);
}

static lib_u32 x86_core_whp_component(const WHV_REGISTER_VALUE *v, lib_u8 code)
{
    return code == X86_CORE_BASE_CPU_DECODE_NONE ? 0u : v[code].Reg32;
}

static lib_u32 x86_core_whp_calculate(WHV_REGISTER_VALUE *v, lib_u8 operation,
    lib_u32 a, lib_u8 bytes, lib_u32 source)
{
    const lib_u8 bits = bytes * 8u;
    const lib_u32 carry = operation == 2u || operation == 3u ? v[X86_CORE_WHP_FLAGS].Reg32 & 1u : 0u;
    x86_core_base_cpu_alu_result result;
    switch (operation) {
    case 1u: result = x86_core_base_cpu_alu_or(a, source, bits); break;
    case 4u:
    case 8u: result = x86_core_base_cpu_alu_and(a, source, bits); break;
    case 6u: result = x86_core_base_cpu_alu_xor(a, source, bits); break;
    default: result = x86_core_base_cpu_alu_arithmetic(a, source, carry, bits, operation >= 3u); break;
    }
    v[X86_CORE_WHP_FLAGS].Reg64 = (v[X86_CORE_WHP_FLAGS].Reg32 & ~X86_CORE_BASE_CPU_ALU_ALL) | result.flags;
    return result.value;
}

static void x86_core_whp_arithmetic(WHV_REGISTER_VALUE *v, lib_u8 operation,
    lib_u8 reg, lib_u8 bytes, lib_u32 source)
{
    const lib_u32 value = x86_core_whp_calculate(v, operation, x86_core_whp_read_reg(v, reg, bytes), bytes, source);
    if (operation < 7u) x86_core_whp_scalar_write(v, reg, bytes, value);
}


static lib_u32 x86_core_whp_literal(const lib_u8 *code, lib_u8 size)
{
    lib_u32 value = 0u;
    if (size == 1u) return *code;
    if (size == 4u) lib_memory_copy(&value, code, 4u);
    else if (size == 2u) lib_memory_copy(&value, code, 2u);
    return value;
}

static void x86_core_whp_flags(WHV_REGISTER_VALUE *v, lib_u32 mask, lib_u32 value)
{
    v[X86_CORE_WHP_FLAGS].Reg64 = (v[X86_CORE_WHP_FLAGS].Reg32 & ~mask) | (value & mask);
}

static lib_bool x86_core_whp_wide_op(WHV_REGISTER_VALUE *v, lib_u8 field, lib_u8 bytes, lib_u32 source)
{
    const lib_u8 bits = bytes * 8u;
    const lib_u8 high = bytes == 1u ? 4u : 2u;
    const lib_u32 low = x86_core_whp_read_reg(v, 0u, bytes);
    const lib_bool sign = (field & 1u) != 0u;
    if (field < 6u) {
        const x86_core_base_cpu_alu_product product = x86_core_base_cpu_alu_multiply(low, source, bits, sign);
        x86_core_whp_flags(v, X86_CORE_BASE_CPU_ALU_CF | X86_CORE_BASE_CPU_ALU_OF, product.overflow ? X86_CORE_BASE_CPU_ALU_CF | X86_CORE_BASE_CPU_ALU_OF : 0u);
        x86_core_whp_scalar_write(v, 0u, bytes, (lib_u32)product.value);
        x86_core_whp_scalar_write(v, high, bytes, (lib_u32)(product.value >> bits));
    } else {
        const lib_u64 dividend = ((lib_u64)x86_core_whp_read_reg(v, high, bytes) << bits) | low;
        const x86_core_base_cpu_alu_division result = x86_core_base_cpu_alu_divide(dividend, source, bits, sign);
        if (!result.valid) return LIB_FALSE;
        x86_core_whp_scalar_write(v, 0u, bytes, result.quotient);
        x86_core_whp_scalar_write(v, high, bytes, result.remainder);
    }
    return LIB_TRUE;
}

static lib_bool x86_core_whp_shift(WHV_REGISTER_VALUE *v, lib_u8 field, lib_u8 reg, lib_u8 bytes, lib_u8 count)
{
    const lib_u8 bits = bytes * 8u;
    const lib_u32 value = x86_core_whp_read_reg(v, reg, bytes);
    count &= 31u;
    if (field == 6u) return LIB_FALSE;
    if (!count || (field >= 2u && field <= 3u && count % (bits + 1u) == 0u)) return LIB_TRUE;
    if (count >= bits && field >= 4u && !(v[X86_CORE_WHP_CR0].Reg32 & 1u)) return LIB_FALSE;
    /* Counts at or above the width use the shared deterministic
     * policy for architecturally undefined carry and overflow. */
    const x86_core_base_cpu_alu_direction direction = field == 4u ? X86_CORE_BASE_CPU_ALU_LEFT :
        field == 5u ? X86_CORE_BASE_CPU_ALU_RIGHT : X86_CORE_BASE_CPU_ALU_ARITHMETIC;
    const x86_core_base_cpu_alu_result out = field < 4u ?
        x86_core_base_cpu_alu_rotate(value, bits, count, field & 1u, field >= 2u, v[X86_CORE_WHP_FLAGS].Reg32 & 1u) :
        x86_core_base_cpu_alu_shift(value, bits, count, direction);
    x86_core_whp_flags(v, field < 4u ? X86_CORE_BASE_CPU_ALU_CF | X86_CORE_BASE_CPU_ALU_OF : X86_CORE_BASE_CPU_ALU_ALL, out.flags);
    x86_core_whp_scalar_write(v, reg, bytes, out.value);
    return LIB_TRUE;
}

static lib_bool x86_core_whp_reg_op(WHV_REGISTER_VALUE *v, lib_u8 op, lib_u8 field,
    lib_u8 rm, lib_u8 bytes, lib_u32 imm)
{
    const lib_u32 value = x86_core_whp_read_reg(v, rm, bytes);
    const lib_u8 bits = bytes * 8u;
    switch (op) {
    case 0xd0u: case 0xd1u: return x86_core_whp_shift(v, field, rm, bytes, 1u);
    case 0xd2u: case 0xd3u: return x86_core_whp_shift(v, field, rm, bytes, v[1].Reg8);
    case 0xc0u: case 0xc1u: return x86_core_whp_shift(v, field, rm, bytes, (lib_u8)imm);
    case 0x84u: case 0x85u:
        x86_core_whp_arithmetic(v, 8u, rm, bytes, x86_core_whp_read_reg(v, field, bytes));
        return LIB_TRUE;
    case 0xf6u: case 0xf7u:
        if (field >= 4u) return x86_core_whp_wide_op(v, field, bytes, value);
        if (field == 2u) x86_core_whp_scalar_write(v, rm, bytes, x86_core_base_cpu_alu_not(value, bits));
        else if (!field) x86_core_whp_arithmetic(v, 8u, rm, bytes, imm);
        else if (field == 3u) {
            const x86_core_base_cpu_alu_result neg = x86_core_base_cpu_alu_arithmetic(0u, value, 0u, bits, LIB_TRUE);
            x86_core_whp_flags(v, X86_CORE_BASE_CPU_ALU_ALL, neg.flags);
            x86_core_whp_scalar_write(v, rm, bytes, neg.value);
        } else return LIB_FALSE;
        return LIB_TRUE;
    default:
        if (op >= 0x40u || (op & 7u) > 3u) return LIB_FALSE;
        x86_core_whp_arithmetic(v, x86_core_base_cpu_decode_reg(op), op & 2u ? field : rm, bytes,
            x86_core_whp_read_reg(v, op & 2u ? rm : field, bytes));
        return LIB_TRUE;
    }
}

static void x86_core_whp_signed_product(WHV_REGISTER_VALUE *v, lib_u8 reg, lib_u8 bytes,
    lib_u32 left, lib_u32 right)
{
    const x86_core_base_cpu_alu_product product = x86_core_base_cpu_alu_multiply(left, right, bytes * 8u, LIB_TRUE);
    x86_core_whp_flags(v, X86_CORE_BASE_CPU_ALU_CF | X86_CORE_BASE_CPU_ALU_OF, product.overflow ? X86_CORE_BASE_CPU_ALU_CF | X86_CORE_BASE_CPU_ALU_OF : 0u);
    x86_core_whp_scalar_write(v, reg, bytes, (lib_u32)product.value);
}

static lib_bool x86_core_whp_extended_reg(WHV_REGISTER_VALUE *v, const x86_core_base_cpu_decode_instruction *d, lib_u32 imm)
{
    const lib_u8 op = d->opcode, bytes = d->wide, bits = bytes * 8u;
    const lib_u8 rm = x86_core_base_cpu_decode_rm(d->operand.modrm), reg = x86_core_base_cpu_decode_reg(d->operand.modrm);
    const lib_u32 value = x86_core_whp_read_reg(v, rm, bytes);
    if ((op & 0xf0u) == 0x90u) {
        x86_core_whp_scalar_write(v, rm, 1u, x86_core_base_cpu_control_condition(v[X86_CORE_WHP_FLAGS].Reg32, op));
    } else if (op >= 0xc8u && op <= 0xcfu && bytes == 4u) {
        v[op & 7u].Reg64 = x86_core_base_cpu_data_swap32(v[op & 7u].Reg32);
    } else if (op == 0xbcu || op == 0xbdu) {
        x86_core_whp_flags(v, X86_CORE_BASE_CPU_ALU_ZF, value ? 0u : X86_CORE_BASE_CPU_ALU_ZF);
        if (value) x86_core_whp_scalar_write(v, reg, bytes, x86_core_base_cpu_alu_scan(value, op == 0xbcu));
    } else if ((op & 0xf6u) == 0xa4u) {
        const lib_u8 count = (op & 1u ? v[1].Reg8 : imm) & 31u;
        if (!count) return LIB_TRUE;
        if (count >= bits) return LIB_FALSE;
        const x86_core_base_cpu_alu_result out = x86_core_base_cpu_alu_double_shift(value, x86_core_whp_read_reg(v, reg, bytes),
            bits, count, (op & 8u) != 0u);
        x86_core_whp_flags(v, X86_CORE_BASE_CPU_ALU_ALL, out.flags);
        x86_core_whp_scalar_write(v, rm, bytes, out.value);
    } else if (op == 0xafu) {
        x86_core_whp_signed_product(v, reg, bytes, x86_core_whp_read_reg(v, reg, bytes), value);
    } else return LIB_FALSE;
    return LIB_TRUE;
}

static lib_bool x86_core_whp_implicit(WHV_REGISTER_VALUE *v, lib_u8 op, lib_u8 wide)
{
    switch (op) {
    case 0x90u: break;
    /* Grants require CPL 0 outside VM86. STI needs an IRQ shadow. */
    case 0xfau: v[X86_CORE_WHP_FLAGS].Reg64 &= ~0x200ull; break;
    case 0x98u:
        x86_core_whp_scalar_write(v, 0u, wide, (lib_u32)x86_core_base_cpu_data_signed(v[0].Reg32, wide * 4u));
        break;
    case 0x99u:
        x86_core_whp_scalar_write(v, 2u, wide, x86_core_base_cpu_data_high_sign(v[0].Reg32, wide * 8u));
        break;
    case 0x9eu: v[X86_CORE_WHP_FLAGS].Reg64 = x86_core_base_cpu_data_sahf(v[X86_CORE_WHP_FLAGS].Reg32, (lib_u8)x86_core_whp_read_reg(v, 4u, 1u)); break;
    case 0x9fu: x86_core_whp_scalar_write(v, 4u, 1u, x86_core_base_cpu_data_lahf(v[X86_CORE_WHP_FLAGS].Reg32)); break;
    case 0xd6u: v[0].Reg8 = x86_core_base_cpu_data_salc(v[X86_CORE_WHP_FLAGS].Reg32); break;
    default: return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool x86_core_whp_linear(const WHV_REGISTER_VALUE *v, lib_u8 prefix, lib_bool stack,
    lib_u32 offset, lib_u8 bytes, lib_u32 *result)
{
    lib_u8 index;
    switch (prefix) {
    case 0u: index = stack ? X86_CORE_WHP_SS : X86_CORE_WHP_DS; break;
    case 0x2eu:
        if (v[X86_CORE_WHP_CR0].Reg32 & 1u) return LIB_FALSE;
        index = X86_CORE_WHP_REAL_CS;
        break;
    case 0x26u: index = X86_CORE_WHP_ES; break;
    case 0x36u: index = X86_CORE_WHP_SS; break;
    case 0x3eu: index = X86_CORE_WHP_DS; break;
    default: return LIB_FALSE;
    }
    const WHV_X64_SEGMENT_REGISTER *segment = &v[index].Segment;
    if (offset > segment->Limit || segment->Limit - offset < (lib_u32)bytes - 1u ||
        segment->Base > LIB_UINT32_MAX - offset)
        return LIB_FALSE;
    *result = (lib_u32)segment->Base + offset;
    return LIB_TRUE;
}

lib_u32 x86_core_whp_scalar_modify(WHV_REGISTER_VALUE *v, const x86_core_whp_operand *op, lib_u32 value)
{
    if (op->action == X86_CORE_WHP_OPERAND_XADD) {
        x86_core_whp_scalar_write(v, op->reg, op->bytes, value);
        return x86_core_whp_calculate(v, 0u, value, op->bytes, op->value);
    }
    if (op->action == X86_CORE_WHP_OPERAND_ALU || op->action == X86_CORE_WHP_OPERAND_LOCK_OR)
        return x86_core_whp_calculate(v, op->reg, value, op->bytes, op->value);
    if (op->action == X86_CORE_WHP_OPERAND_STEP) {
        const x86_core_base_cpu_alu_result step = x86_core_base_cpu_alu_step(value, op->bytes * 8u, op->value != 0u);
        x86_core_whp_flags(v, X86_CORE_BASE_CPU_ALU_STEP, step.flags);
        return step.value;
    }
    const x86_core_base_cpu_alu_result bit = x86_core_base_cpu_alu_bit(value, op->mask, (x86_core_base_cpu_alu_bit_action)op->value);
    x86_core_whp_flags(v, X86_CORE_BASE_CPU_ALU_CF, bit.flags);
    return bit.value;
}

lib_bool x86_core_whp_scalar_result(WHV_REGISTER_VALUE *v, x86_core_whp_operand *op, lib_u32 value)
{
    /* Leave any actual change of interrupt, trace or arithmetic flags to WHP. */
    if (op->action == X86_CORE_WHP_OPERAND_CHECK_FLAGS) return value == v[X86_CORE_WHP_FLAGS].Reg16;
    if (op->action == X86_CORE_WHP_OPERAND_WIDE) return x86_core_whp_wide_op(v, op->reg, op->bytes, value);
    if (op->action == X86_CORE_WHP_OPERAND_IMUL)
        x86_core_whp_signed_product(v, op->reg, op->bytes, x86_core_whp_read_reg(v, op->reg, op->bytes), value);
    else if (op->action == X86_CORE_WHP_OPERAND_CALL || op->action == X86_CORE_WHP_OPERAND_PUSH) {
        if (op->action == X86_CORE_WHP_OPERAND_CALL) {
            const lib_u32 target = value;
            value = v[X86_CORE_WHP_IP].Reg32;
            v[X86_CORE_WHP_IP].Reg64 = target;
        }
        v[4].Reg64 = v[4].Reg32 - 4u;
        *op = (x86_core_whp_operand){.stack = LIB_TRUE, .write = LIB_TRUE, .bytes = 4u,
            .value = value, .address = v[4].Reg32};
    } else if (op->action == X86_CORE_WHP_OPERAND_LOAD_SEGMENT) {
        v[op->reg].Segment.Selector = (lib_u16)value;
        v[op->reg].Segment.Base = (lib_u16)value * 16u;
    } else if (op->action == X86_CORE_WHP_OPERAND_ZERO_EXTEND || op->action == X86_CORE_WHP_OPERAND_SIGN_EXTEND) {
        if (op->action == X86_CORE_WHP_OPERAND_SIGN_EXTEND)
            value = (lib_u32)x86_core_base_cpu_data_signed(value, op->bytes * 8u);
        x86_core_whp_scalar_write(v, op->reg, op->result_bytes, value);
    } else if (op->action == X86_CORE_WHP_OPERAND_BRANCH) v[X86_CORE_WHP_IP].Reg64 = value;
    else if (op->action == X86_CORE_WHP_OPERAND_REG_ALU)
        x86_core_whp_arithmetic(v, (lib_u8)op->value, op->reg, op->bytes, value);
    else if (op->action == X86_CORE_WHP_OPERAND_TEST_IMM)
        (void)x86_core_whp_calculate(v, 8u, value, op->bytes, op->value);
    else if (op->action == X86_CORE_WHP_OPERAND_CMP_IMM)
        (void)x86_core_whp_calculate(v, 7u, value, op->bytes, op->value);
    else if (op->action == X86_CORE_WHP_OPERAND_COMPARE) {
        const x86_core_base_cpu_alu_result out = x86_core_base_cpu_alu_arithmetic(op->mask, value, 0u, op->bytes * 8u, LIB_TRUE);
        x86_core_whp_flags(v, X86_CORE_BASE_CPU_ALU_ALL, out.flags);
        if (op->repeat && x86_core_base_cpu_string_match(out.flags, op->repeat == 0xf3u))
            v[X86_CORE_WHP_IP].Reg64 = op->start;
    } else if (op->action == X86_CORE_WHP_OPERAND_BIT) {
        (void)x86_core_whp_scalar_modify(v, op, value);
    } else x86_core_whp_scalar_write(v, op->reg, op->bytes, value);
    return LIB_TRUE;
}

static lib_bool x86_core_whp_bit_op(WHV_REGISTER_VALUE *v, const x86_core_base_cpu_decode_instruction *d,
    lib_u32 imm, lib_u32 *offset, x86_core_whp_operand *out)
{
    const lib_u8 reg = x86_core_base_cpu_decode_reg(d->operand.modrm);
    const lib_bool constant = d->opcode == 0xbau;
    if (constant && reg < 4u) return LIB_FALSE;
    const lib_u32 index = constant ? imm : x86_core_whp_read_reg(v, reg, d->wide);
    const lib_u8 action = constant ? reg & 3u : (d->opcode >> 3u) & 3u;
    static const x86_core_base_cpu_alu_bit_action actions[] = {
        X86_CORE_BASE_CPU_ALU_TEST_BIT, X86_CORE_BASE_CPU_ALU_SET_BIT, X86_CORE_BASE_CPU_ALU_RESET_BIT, X86_CORE_BASE_CPU_ALU_COMPLEMENT_BIT
    };
    out->action = X86_CORE_WHP_OPERAND_BIT;
    out->value = actions[action];
    out->mask = x86_core_base_cpu_address_bit_mask(index, d->wide * 8u);
    out->write = action != 0u;
    if (!constant) *offset = x86_core_base_cpu_address_add(*offset,
        x86_core_base_cpu_address_bit_delta(index, d->wide * 8u), d->address * 8u);
    return LIB_TRUE;
}

static lib_bool x86_core_whp_operand_op(WHV_REGISTER_VALUE *v, const x86_core_base_cpu_decode_instruction *d, const lib_u8 *code,
    lib_u32 imm, x86_core_whp_operand *out)
{
    const lib_u8 op = d->opcode, m = d->operand.modrm;
    const lib_u8 field = x86_core_base_cpu_decode_reg(m), rm = x86_core_base_cpu_decode_rm(m);
    const lib_bool memory = x86_core_base_cpu_decode_mod(m) != 3u;
    const lib_bool exchange_add = d->extended && (op & 0xfeu) == 0xc0u;
    const lib_u8 width = (d->extended && !exchange_add) || (op & 1u) ? d->wide : 1u;
    const x86_core_base_cpu_decode_ea ea = d->operand.ea;
    lib_u32 offset = 0u;
    if (memory)
        offset = x86_core_base_cpu_decode_offset(ea, x86_core_whp_component(v, ea.base), x86_core_whp_component(v, ea.index),
            x86_core_whp_literal(code + d->displacement_at, ea.displacement), d->address);
    if (!d->extended && (op & 0xfcu) == 0x88u) {
        const lib_bool load = (op & 2u) != 0u;
        if (!memory) {
            x86_core_whp_scalar_write(v, load ? field : rm, width, x86_core_whp_read_reg(v, load ? rm : field, width));
            return LIB_TRUE;
        }
        out->write = !load;
        out->reg = field;
        if (!load) out->value = x86_core_whp_read_reg(v, field, width);
        out->bytes = width;
    } else if (!d->extended && (op == 0x8eu || op == 0x8cu)) {
        /* Conventional real data segments only. SS also inhibits IRQs. */
        if ((field != 0u && field != 3u) || (v[X86_CORE_WHP_CR0].Reg32 & 1u)) return LIB_FALSE;
        const lib_u8 index = field ? X86_CORE_WHP_DS : X86_CORE_WHP_ES;
        if (op == 0x8cu) {
            if (memory) return LIB_FALSE;
            x86_core_whp_scalar_write(v, rm, d->wide, v[index].Segment.Selector);
            return LIB_TRUE;
        }
        /* WHP retains the cached limit and granularity on real MOV Sreg.
         * Accept the two firmware data shapes, never expand their limit. */
        const WHV_X64_SEGMENT_REGISTER *segment = &v[index].Segment;
        if (!(segment->Limit == 65535u && segment->Attributes == 0x93u) &&
            !(segment->Limit == LIB_UINT32_MAX && segment->Attributes == 0x8093u))
            return LIB_FALSE;
        out->reg = index;
        out->action = X86_CORE_WHP_OPERAND_LOAD_SEGMENT;
        out->bytes = 2u;
    } else if (d->extended && (op & 0xf6u) == 0xb6u) {
        out->action = op & 8u ? X86_CORE_WHP_OPERAND_SIGN_EXTEND : X86_CORE_WHP_OPERAND_ZERO_EXTEND;
        out->reg = field;
        out->result_bytes = width;
        out->bytes = 1u + (op & 1u);
    } else if (!d->extended && op == 0xffu && field == 4u) {
        out->action = X86_CORE_WHP_OPERAND_BRANCH;
        out->bytes = width;
    } else if (memory && d->extended && op == 0xafu) {
        out->action = X86_CORE_WHP_OPERAND_IMUL;
        out->bytes = width;
        out->reg = field;
    }
    if (out->bytes) {
        if (memory) return x86_core_whp_linear(v, d->segment, ea.base == 4u || ea.base == 5u,
            offset, out->bytes, &out->address);
        x86_core_whp_scalar_result(v, out, x86_core_whp_read_reg(v, rm, out->bytes));
        *out = (x86_core_whp_operand){0};
        return LIB_TRUE;
    }
    if (exchange_add) {
        out->action = X86_CORE_WHP_OPERAND_XADD;
        out->write = LIB_TRUE;
        out->reg = field;
        out->value = x86_core_whp_read_reg(v, field, width);
    } else if (d->extended) {
        if ((op & 0xe7u) != 0xa3u && op != 0xbau)
            return !memory && x86_core_whp_extended_reg(v, d, imm);
        if (!x86_core_whp_bit_op(v, d, imm, &offset, out)) return LIB_FALSE;
    } else if (op == 0xffu && (field == 6u || field == 2u) &&
        width == 4u && (v[X86_CORE_WHP_CR0].Reg32 & 1u)) {
        out->action = field == 2u ? X86_CORE_WHP_OPERAND_CALL : X86_CORE_WHP_OPERAND_PUSH;
        if (!memory) {
            x86_core_whp_scalar_result(v, out, v[rm].Reg32);
            return LIB_TRUE;
        }
    } else if (op == 0x80u || op == 0x81u || op == 0x83u) {
        if (op == 0x83u) imm = (lib_u32)x86_core_base_cpu_data_signed(imm, 8u) & x86_core_base_cpu_alu_mask(width * 8u);
        if (!memory) {
            x86_core_whp_arithmetic(v, field, rm, width, imm);
            return LIB_TRUE;
        }
        out->action = field == 7u ? X86_CORE_WHP_OPERAND_CMP_IMM : X86_CORE_WHP_OPERAND_ALU;
        out->reg = field;
        out->write = field != 7u;
        out->value = imm;
    } else if (memory && (op & 0xfeu) == 0xf6u && (!field || field >= 4u)) {
        out->action = field ? X86_CORE_WHP_OPERAND_WIDE : X86_CORE_WHP_OPERAND_TEST_IMM;
        out->reg = field;
        out->value = imm;
    } else if (memory && (op & 0xfeu) == 0x84u) {
        out->reg = field;
        out->action = X86_CORE_WHP_OPERAND_REG_ALU;
        out->value = 8u;
    } else if (memory && op < 0x40u && (op & 6u) == 0u) {
        out->reg = x86_core_base_cpu_decode_reg(op);
        out->write = out->reg != 7u;
        out->action = out->write ? X86_CORE_WHP_OPERAND_ALU : X86_CORE_WHP_OPERAND_CMP_IMM;
        out->value = x86_core_whp_read_reg(v, field, width);
    } else if (memory && op < 0x40u && (op & 6u) == 2u) {
        out->action = X86_CORE_WHP_OPERAND_REG_ALU;
        out->reg = field;
        out->value = x86_core_base_cpu_decode_reg(op);
    } else if (!memory && (op == 0x69u || op == 0x6bu)) {
        x86_core_whp_signed_product(v, field, width, x86_core_whp_read_reg(v, rm, width),
            op == 0x6bu ? (lib_u32)x86_core_base_cpu_data_signed(imm, 8u) : imm);
        return LIB_TRUE;
    } else if (op == 0x8du && memory) {
        x86_core_whp_scalar_write(v, field, width, offset);
        return LIB_TRUE;
    } else if ((op & 0xfeu) == 0xfeu && field < 2u) {
        out->action = X86_CORE_WHP_OPERAND_STEP;
        out->value = field;
        out->write = LIB_TRUE;
    } else if ((op & 0xfeu) == 0xc6u && field == 0u) {
        out->value = imm;
        out->write = LIB_TRUE;
    } else return !memory && x86_core_whp_reg_op(v, op, field, rm, width, imm);
    out->bytes = width;
    if (memory) return x86_core_whp_linear(v, d->segment, ea.base == 4u || ea.base == 5u,
        offset, width, &out->address);
    if (out->action != X86_CORE_WHP_OPERAND_MOV)
        out->value = x86_core_whp_scalar_modify(v, out, x86_core_whp_read_reg(v, rm, width));
    if (out->write) x86_core_whp_scalar_write(v, rm, width, out->value);
    *out = (x86_core_whp_operand){0};
    return LIB_TRUE;
}

static lib_bool x86_core_whp_string_op(WHV_REGISTER_VALUE *v, const x86_core_base_cpu_decode_instruction *d, lib_u32 start,
    lib_u8 bytes, x86_core_whp_operand *out)
{
    const lib_u8 kind = d->opcode & 0xfeu;
    const lib_bool backward = (v[X86_CORE_WHP_FLAGS].Reg32 & 0x400u) != 0u;
    const lib_bool source = kind == 0xa4u || kind == 0xa6u || kind == 0xacu || kind == 0x6eu;
    const lib_bool target = kind != 0xacu && kind != 0x6eu;
    const lib_bool compare = kind == 0xaeu || kind == 0xa6u;
    /* Forward real REP INSW with a full EDI. Keep ECX and EDI intact
     * until the same all-or-nothing bus used at native exit accepts it. */
    if (kind == 0x6cu && d->repeat && d->address == 4u && bytes == 2u &&
        !backward && !(v[X86_CORE_WHP_CR0].Reg32 & 1u)) {
        const lib_u32 index = v[7].Reg32, count = v[1].Reg32;
        if (!count || count > 2048u || !x86_core_whp_linear(v, 0x26u, LIB_FALSE, index, bytes, &out->address) ||
            out->address >= 0x100000u || count * 2u > 4096u - (out->address & 4095u) ||
            count * 2u - 1u > v[X86_CORE_WHP_ES].Segment.Limit - index) return LIB_FALSE;
        out->action = X86_CORE_WHP_OPERAND_INPUT_WORDS;
        out->start = start;
        out->port = LIB_TRUE;
        out->bytes = bytes;
        return LIB_TRUE;
    }
    lib_u32 from = 0u;
    if (source) {
        const lib_u32 index = x86_core_whp_read_reg(v, 6u, d->address);
        if (!x86_core_whp_linear(v, d->segment, LIB_FALSE, index, bytes, &from)) return LIB_FALSE;
        x86_core_whp_scalar_write(v, 6u, d->address, x86_core_base_cpu_string_index(index, bytes, d->address * 8u, backward));
    }
    if (target) {
        const lib_u32 index = x86_core_whp_read_reg(v, 7u, d->address);
        if (!x86_core_whp_linear(v, 0x26u, LIB_FALSE, index, bytes, &out->address)) return LIB_FALSE;
        x86_core_whp_scalar_write(v, 7u, d->address, x86_core_base_cpu_string_index(index, bytes, d->address * 8u, backward));
    } else out->address = from;
    if (d->repeat) {
        const lib_u32 count = x86_core_whp_read_reg(v, 1u, d->address);
        if (!count) return LIB_FALSE;
        const lib_u32 left = x86_core_base_cpu_string_remaining(count, d->address * 8u);
        x86_core_whp_scalar_write(v, 1u, d->address, left);
        if (x86_core_base_cpu_string_repeat(left, LIB_TRUE)) {
            if (compare) out->repeat = d->repeat;
            else v[X86_CORE_WHP_IP].Reg64 = start;
        }
    }
    out->start = start;
    out->port = kind < 0x70u;
    out->write = out->port ? source : target && !compare;
    out->from_ram = source && kind != 0xacu;
    out->to_ram = out->port && target;
    out->value = out->from_ram ? from : x86_core_whp_read_reg(v, 0u, bytes);
    out->bytes = bytes;
    if (compare) out->action = X86_CORE_WHP_OPERAND_COMPARE;
    return LIB_TRUE;
}

static lib_bool x86_core_whp_branch(WHV_REGISTER_VALUE *v, const x86_core_base_cpu_decode_instruction *d, lib_u32 delta, lib_bool real)
{
    const lib_u8 op = d->opcode;
    if (d->wide != (real ? 2u : 4u)) return LIB_FALSE;
    lib_bool take;
    if (!d->extended && op >= 0xe0u && op <= 0xe3u) {
        const x86_core_base_cpu_control_loop_result loop = x86_core_base_cpu_control_loop(v[1].Reg32,
            d->address * 8u, v[X86_CORE_WHP_FLAGS].Reg32, op);
        x86_core_whp_scalar_write(v, 1u, d->address, loop.count);
        take = loop.taken;
    } else take = op == 0xebu || op == 0xe9u || x86_core_base_cpu_control_condition(v[X86_CORE_WHP_FLAGS].Reg32, op);
    if (take) v[X86_CORE_WHP_IP].Reg64 = x86_core_base_cpu_control_relative(v[X86_CORE_WHP_IP].Reg32, delta,
        d->immediate * 8u, d->wide * 8u);
    return LIB_TRUE;
}

/* Flat supervisor or real-mode stack. Operands must resolve to plain
 * RAM. A failed continuation discards the tentative SP and branch. */
static lib_bool x86_core_whp_stack_op(WHV_REGISTER_VALUE *v, lib_u8 op, lib_u32 imm,
    lib_u8 width, x86_core_whp_operand *out)
{
    const lib_bool returning = op == 0xc2u || op == 0xc3u;
    const lib_bool pop_flags = op == 0x9du && width == 2u;
    const lib_bool pop = (op & 0xf8u) == 0x58u || pop_flags;
    if (!returning && !pop && (op & 0xf8u) != 0x50u && op != 0x6au &&
        op != 0x68u && op != 0xe8u && op != 0xc9u && op != 0x9cu) return LIB_FALSE;
    const lib_bool real = !(v[X86_CORE_WHP_CR0].Reg32 & 1u);
    if (!real && width != 4u && op != 0x9cu && !pop_flags) return LIB_FALSE;
    if (real && pop_flags) return LIB_FALSE;
    if (real && (op == 0xc9u || op == 0x5cu)) return LIB_FALSE;
    out->stack = LIB_TRUE;
    out->bytes = width;
    if (returning || pop || op == 0xc9u) {
        out->address = op == 0xc9u ? v[5].Reg32 : v[4].Reg32;
        const lib_u32 next = out->address + width + (op == 0xc2u ? imm : 0u);
        if (real) v[4].Reg16 = (lib_u16)next;
        else v[4].Reg64 = next;
        out->reg = op == 0xc9u ? 5u : op & 7u;
        if (returning) out->action = X86_CORE_WHP_OPERAND_BRANCH;
        if (pop_flags) out->action = X86_CORE_WHP_OPERAND_CHECK_FLAGS;
    } else {
        out->write = LIB_TRUE;
        if (op == 0xe8u) {
            out->value = v[X86_CORE_WHP_IP].Reg32;
            v[X86_CORE_WHP_IP].Reg64 = x86_core_base_cpu_control_relative(out->value, imm, width * 8u, width * 8u);
        } else if (op == 0x9cu) out->value = v[X86_CORE_WHP_FLAGS].Reg32 & ~0x30000u;
        else if (op == 0x6au) out->value = (lib_u32)x86_core_base_cpu_data_signed(imm, 8u);
        else out->value = op == 0x68u ? imm : v[op & 7u].Reg32;
        out->address = v[4].Reg32 - width;
        if (real) v[4].Reg16 = (lib_u16)out->address;
        else v[4].Reg64 = out->address;
    }
    if (real) {
        if ((lib_u16)out->address > 65536u - width) return LIB_FALSE;
        out->address = (lib_u32)v[X86_CORE_WHP_SS].Segment.Base + (lib_u16)out->address;
    }
    return LIB_TRUE;
}

static lib_bool x86_core_whp_primary(WHV_REGISTER_VALUE *v, const x86_core_base_cpu_decode_instruction *d, lib_u32 imm,
    lib_u32 start, x86_core_whp_operand *out)
{
    const lib_u8 op = d->opcode, wide = d->wide;
    const lib_u8 bytes = op & 1u ? wide : 1u;
    if ((op >= 0xa4u && op <= 0xafu && (op & 0xfeu) != 0xa8u) ||
        (op >= 0x6cu && op <= 0x6fu)) return x86_core_whp_string_op(v, d, start, bytes, out);
    if ((op & 0xf4u) == 0xe4u || (op & 0xfcu) == 0xa0u) {
        out->port = op >= 0xe4u;
        if ((op & 0xfcu) == 0xe4u) {
            out->action = X86_CORE_WHP_OPERAND_IMMEDIATE_PORT;
            out->address = imm;
        }
        out->bytes = bytes;
        out->write = (op & 2u) != 0u;
        if (out->write) out->value = x86_core_whp_read_reg(v, 0u, bytes);
        return out->port || x86_core_whp_linear(v, d->segment, LIB_FALSE, imm, bytes, &out->address);
    }
    if ((op & 0xf0u) == 0x40u) {
        const lib_u8 reg = op & 7u;
        const x86_core_base_cpu_alu_result result = x86_core_base_cpu_alu_step(x86_core_whp_read_reg(v, reg, wide), wide * 8u, op >= 0x48u);
        x86_core_whp_scalar_write(v, reg, wide, result.value);
        x86_core_whp_flags(v, X86_CORE_BASE_CPU_ALU_STEP, result.flags);
    } else if ((op & 0xf0u) == 0xb0u)
        x86_core_whp_scalar_write(v, op & 7u, op >= 0xb8u ? wide : 1u, imm);
    else if ((op & 0xc6u) == 4u || (op & 0xfeu) == 0xa8u)
        x86_core_whp_arithmetic(v, op >= 0xa8u ? 8u : x86_core_base_cpu_decode_reg(op), 0u, bytes, imm);
    else if (x86_core_whp_stack_op(v, op, imm, wide, out))
        return LIB_TRUE;
    else return x86_core_whp_implicit(v, op, wide);
    return LIB_TRUE;
}

/* The window has already passed instruction fetch and alias checks.
 * Compare all eight bytes before reusing a short instruction. A mode
 * change, short fetch or larger encoding uses the ordinary Base decoder. */
static const x86_core_base_cpu_decode_instruction *x86_core_whp_decode_layout(x86_core_whp_store *s, const lib_u8 *code, lib_u32 available,
    lib_bool real, x86_core_base_cpu_decode_instruction *d)
{
    const lib_u32 ip = s->registers[X86_CORE_WHP_IP].Reg32;
    const lib_u32 key = ((ip ^ (ip >> 16u)) * 2654435761u) >> 24u;
    x86_core_whp_layout *pair = s->layouts[key].slot;
    lib_u8 *recent = &s->layouts[key].recent;
    lib_u64 bytes = 0u;
    if (available >= sizeof(bytes)) {
        lib_memory_copy(&bytes, code, sizeof(bytes));
        for (lib_u8 i = 0; i < 2u; ++i) {
            const x86_core_whp_layout *slot = &pair[*recent ^ i];
            if (slot->bytes == bytes && slot->real == real && slot->shape.length) {
                if (i) *recent ^= 1u;
                return &slot->shape;
            }
        }
    }
    if (!x86_core_whp_scalar_decode(d, code, available, real)) return LIB_NULL;
    if (available >= sizeof(bytes) && d->length <= sizeof(bytes)) {
        *recent ^= 1u;
        pair[*recent] = (x86_core_whp_layout){bytes, *d, real};
    }
    return d;
}

lib_bool x86_core_whp_scalar_step(x86_core_whp_store *s, const lib_u8 *code,
    lib_u32 available, x86_core_whp_operand *out)
{
    WHV_REGISTER_VALUE *v = s->registers;
    x86_core_base_cpu_decode_instruction decoded;
    const lib_bool real = !(v[X86_CORE_WHP_CR0].Reg32 & 1u);
    const lib_u32 start = v[X86_CORE_WHP_IP].Reg32;
    const x86_core_base_cpu_decode_instruction *d = x86_core_whp_decode_layout(s, code, available, real, &decoded);
    if (!d) return LIB_FALSE;
    const lib_u8 op = d->opcode;
    if (d->locked) {
        /* Only LOCK OR dword ptr [ESP+disp8], r32 on a flat supervisor stack. */
        if (real || d->length != 5u || code[0] != 0xf0u || code[1] != 0x09u ||
            (code[2] & 0xc7u) != 0x44u || code[3] != 0x24u) return LIB_FALSE;
        if (!x86_core_whp_operand_op(v, d, code, 0u, out) || (out->address & 3u)) return LIB_FALSE;
        out->action = X86_CORE_WHP_OPERAND_LOCK_OR;
        out->stack = LIB_TRUE;
        v[X86_CORE_WHP_IP].Reg32 += d->length;
        return LIB_TRUE;
    }
    if (d->repeat && (d->extended || !((op >= 0x6cu && op <= 0x6fu) ||
            (op >= 0xa4u && op <= 0xafu && (op & 0xfeu) != 0xa8u)))) return LIB_FALSE;
    const lib_u32 imm = d->immediate ? x86_core_whp_literal(code + d->immediate_at, d->immediate) : 0u;
    v[X86_CORE_WHP_IP].Reg32 += d->length;
    if (d->has_modrm) return x86_core_whp_operand_op(v, d, code, imm, out);
    if (d->extended && (op & 0xf0u) != 0x80u) return x86_core_whp_extended_reg(v, d, imm);
    if (d->extended || (op & 0xf0u) == 0x70u || (op & 0xfcu) == 0xe0u ||
        op == 0xe9u || op == 0xebu) return x86_core_whp_branch(v, d, imm, real);
    return x86_core_whp_primary(v, d, imm, start, out);
}
