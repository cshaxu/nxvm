#ifndef X86_CORE_WHP_SCALAR_H
#define X86_CORE_WHP_SCALAR_H

#include "x86-core-whp/store.h"

enum { IP = STORE_IP, FLAGS = STORE_FLAGS, DS, SS, DEBUG, SCALAR_PENDING, INTERRUPT, CR0, CR3, CR4, ES, REAL_CS };

typedef struct whp_operand {
    lib_u32 address, value, mask, start;
    lib_u8 repeat;
    enum { OPERAND_MOV, OPERAND_IMMEDIATE_PORT, OPERAND_STEP, OPERAND_ALU, OPERAND_BIT, OPERAND_COMPARE,
        OPERAND_BRANCH, OPERAND_CALL, OPERAND_LOCK_OR, OPERAND_REG_ALU, OPERAND_CMP_IMM, OPERAND_TEST_IMM,
        OPERAND_WIDE, OPERAND_IMUL, OPERAND_INPUT_WORDS,
        OPERAND_ZERO_EXTEND, OPERAND_SIGN_EXTEND, OPERAND_LOAD_SEGMENT, OPERAND_PUSH, OPERAND_XADD } action;
    lib_u8 bytes, reg, result_bytes;
    lib_bool write, stack, port, from_ram, to_ram;
} whp_operand;

typedef struct whp_string {
    enum { STRING_MOVS, STRING_STOS, STRING_INS, STRING_OUTS } kind;
    lib_u32 source, target, count, step, value;
    WHV_REGISTER_NAME ids[4];
    WHV_REGISTER_VALUE values[4];
    lib_u8 width, used;
    lib_bool batch_input;
} whp_string;

lib_bool whp_string_prepare(whp_store *store, WHV_PARTITION_HANDLE partition,
    const WHV_RUN_VP_EXIT_CONTEXT *event, whp_string *plan);

lib_bool whp_store_move(whp_store *s, WHV_PARTITION_HANDLE partition,
    const WHV_RUN_VP_EXIT_CONTEXT *event, whp_operand *op);

/* Decode one instruction against uncommitted VP register values.
 * A nonzero width requests a transfer before any further decoding. */
lib_bool whp_scalar_step(WHV_REGISTER_VALUE *v, const lib_u8 *code,
    lib_u32 available, whp_operand *operand);
lib_bool whp_scalar_result(WHV_REGISTER_VALUE *v, whp_operand *op, lib_u32 value);
lib_u32 whp_scalar_modify(WHV_REGISTER_VALUE *v, const whp_operand *op, lib_u32 value);
lib_u32 whp_scalar_field(lib_u32 value, lib_bool high, lib_u8 bytes);
void whp_scalar_write(WHV_REGISTER_VALUE *v, lib_u8 reg, lib_u8 bytes, lib_u32 value);

#endif
