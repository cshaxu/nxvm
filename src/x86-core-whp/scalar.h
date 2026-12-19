#ifndef X86_CORE_WHP_SCALAR_H
#define X86_CORE_WHP_SCALAR_H

#include "x86-core-whp/store.h"

enum { IP = 8, FLAGS, DS, SS, DEBUG, PENDING, INTERRUPT, CR0, CR3, CR4, ES };

typedef struct whp_operand {
    lib_u32 address, value;
    lib_u8 bytes, reg;
    lib_bool write, port, from_ram, to_ram;
} whp_operand;

/* Decode one instruction against uncommitted VP register values.
 * A nonzero width requests a transfer before any further decoding. */
lib_bool whp_scalar_step(WHV_REGISTER_VALUE *v, const lib_u8 *code,
    lib_u32 available, whp_operand *operand);
void whp_scalar_write(WHV_REGISTER_VALUE *v, lib_u8 reg, lib_u8 bytes, lib_u32 value);

#endif
