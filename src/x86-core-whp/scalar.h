#ifndef X86_CORE_WHP_SCALAR_H
#define X86_CORE_WHP_SCALAR_H

#include "x86-core-whp/store.h"

enum { X86_CORE_WHP_IP = X86_CORE_WHP_STORE_IP, X86_CORE_WHP_FLAGS = X86_CORE_WHP_STORE_FLAGS, X86_CORE_WHP_DS, X86_CORE_WHP_SS, X86_CORE_WHP_DEBUG, X86_CORE_WHP_SCALAR_PENDING, X86_CORE_WHP_INTERRUPT, X86_CORE_WHP_CR0, X86_CORE_WHP_CR3, X86_CORE_WHP_CR4, X86_CORE_WHP_ES, X86_CORE_WHP_REAL_CS };

typedef struct x86_core_whp_operand {
    lib_u32 address, value, mask, start;
    lib_u8 repeat;
    enum { X86_CORE_WHP_OPERAND_MOV, X86_CORE_WHP_OPERAND_IMMEDIATE_PORT, X86_CORE_WHP_OPERAND_STEP, X86_CORE_WHP_OPERAND_ALU, X86_CORE_WHP_OPERAND_BIT, X86_CORE_WHP_OPERAND_COMPARE,
        X86_CORE_WHP_OPERAND_BRANCH, X86_CORE_WHP_OPERAND_CALL, X86_CORE_WHP_OPERAND_LOCK_OR, X86_CORE_WHP_OPERAND_REG_ALU, X86_CORE_WHP_OPERAND_CMP_IMM, X86_CORE_WHP_OPERAND_TEST_IMM,
        X86_CORE_WHP_OPERAND_WIDE, X86_CORE_WHP_OPERAND_IMUL, X86_CORE_WHP_OPERAND_INPUT_WORDS,
        X86_CORE_WHP_OPERAND_ZERO_EXTEND, X86_CORE_WHP_OPERAND_SIGN_EXTEND, X86_CORE_WHP_OPERAND_CHECK_FLAGS, X86_CORE_WHP_OPERAND_LOAD_SEGMENT, X86_CORE_WHP_OPERAND_PUSH, X86_CORE_WHP_OPERAND_XADD } action;
    lib_u8 bytes, reg, result_bytes;
    lib_bool write, stack, port, from_ram, to_ram;
} x86_core_whp_operand;

typedef struct x86_core_whp_string {
    enum { X86_CORE_WHP_STRING_MOVS, X86_CORE_WHP_STRING_STOS, X86_CORE_WHP_STRING_INS, X86_CORE_WHP_STRING_OUTS } kind;
    lib_u32 source, target, count, step, value;
    WHV_REGISTER_NAME ids[4];
    WHV_REGISTER_VALUE values[4];
    lib_u8 width, used;
    lib_bool batch_input;
} x86_core_whp_string;

lib_bool x86_core_whp_string_prepare(x86_core_whp_store *store, WHV_PARTITION_HANDLE partition,
    const WHV_RUN_VP_EXIT_CONTEXT *event, x86_core_whp_string *plan);

lib_bool x86_core_whp_store_move(x86_core_whp_store *s, WHV_PARTITION_HANDLE partition,
    const WHV_RUN_VP_EXIT_CONTEXT *event, x86_core_whp_operand *op);

/* Probe only the encoding at a page boundary, before touching registers. */
static inline lib_bool x86_core_whp_scalar_decode(x86_core_base_cpu_decode_instruction *d, const lib_u8 *code,
    lib_u32 available, lib_bool real)
{
    return x86_core_base_cpu_decode_head(d, code, available, !real, LIB_TRUE, LIB_FALSE, LIB_TRUE) &&
        x86_core_base_cpu_decode_body(d, code, available, LIB_FALSE, LIB_FALSE, LIB_FALSE, 0u);
}

/* Decode one instruction against uncommitted VP register values.
 * A nonzero width requests a transfer before any further decoding. */
lib_bool x86_core_whp_scalar_step(x86_core_whp_store *s, const lib_u8 *code,
    lib_u32 available, x86_core_whp_operand *operand);
lib_bool x86_core_whp_scalar_result(WHV_REGISTER_VALUE *v, x86_core_whp_operand *op, lib_u32 value);
lib_u32 x86_core_whp_scalar_modify(WHV_REGISTER_VALUE *v, const x86_core_whp_operand *op, lib_u32 value);
lib_u32 x86_core_whp_scalar_field(lib_u32 value, lib_bool high, lib_u8 bytes);
void x86_core_whp_scalar_write(WHV_REGISTER_VALUE *v, lib_u8 reg, lib_u8 bytes, lib_u32 value);

#endif
