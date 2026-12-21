#ifndef X86_CORE_WHP_SCALAR_H
#define X86_CORE_WHP_SCALAR_H

#include "x86-core-whp/store.h"

enum { IP = STORE_IP, FLAGS = STORE_FLAGS, DS, SS, DEBUG, SCALAR_PENDING, INTERRUPT, CR0, CR3, CR4, ES, REAL_CS };

typedef struct whp_operand {
    lib_u32 address, value, mask, start;
    lib_u8 repeat;
    enum { OPERAND_MOV, OPERAND_FILL, OPERAND_IMMEDIATE_PORT, OPERAND_STEP, OPERAND_ALU, OPERAND_BIT, OPERAND_COMPARE,
        OPERAND_RETURN, OPERAND_CALL, OPERAND_LOCK_OR, OPERAND_REG_ALU, OPERAND_CMP_IMM, OPERAND_ZERO_EXTEND, OPERAND_PUSH } action;
    lib_u8 bytes, reg;
    lib_bool write, stack, port, from_ram, to_ram;
} whp_operand;

lib_bool whp_store_move(whp_store *s, WHV_PARTITION_HANDLE partition,
    const WHV_RUN_VP_EXIT_CONTEXT *event, whp_operand *op);

/* Decode one instruction against uncommitted VP register values.
 * A nonzero width requests a transfer before any further decoding. */
lib_bool whp_scalar_step(WHV_REGISTER_VALUE *v, const lib_u8 *code,
    lib_u32 available, whp_operand *operand);
void whp_scalar_result(WHV_REGISTER_VALUE *v, whp_operand *op, lib_u32 value);
lib_u32 whp_scalar_modify(WHV_REGISTER_VALUE *v, const whp_operand *op, lib_u32 value);
lib_u32 whp_scalar_field(lib_u32 value, lib_bool high, lib_u8 bytes);
void whp_scalar_write(WHV_REGISTER_VALUE *v, lib_u8 reg, lib_u8 bytes, lib_u32 value);

#endif
