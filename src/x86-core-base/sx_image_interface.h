#ifndef X86_CORE_BASE_SX_IMAGE_INTERFACE_H
#define X86_CORE_BASE_SX_IMAGE_INTERFACE_H

#include "lib/types/scalar_interface.h"

/* L2 embedded 486SX state map. Offsets are relative to the SMM entry
 * point. Transfer 128 dwords from the high end of the image down.
 * Descriptors descend TR, IDTR, GDTR, LDTR, GS, FS, DS, SS, CS, ES.
 * Selectors ascend ES through TR, omitting the two tables. */
enum {
    X86_CORE_BASE_SX_RESET_BASE = 0x30000u,
    X86_CORE_BASE_SX_ENTRY = 0x8000u,
    X86_CORE_BASE_SX_IMAGE_OFFSET = 0x7e00u,
    X86_CORE_BASE_SX_IMAGE_BYTES = 512u,
    X86_CORE_BASE_SX_REVISION_ID = 0x30000u,
    X86_CORE_BASE_SX_DEBUG_CAUSE = 0x7ee8u,
    X86_CORE_BASE_SX_PENDING = 0x7eecu,
    X86_CORE_BASE_SX_CR1 = 0x7ef0u,
    X86_CORE_BASE_SX_CR2 = 0x7ef4u,
    X86_CORE_BASE_SX_SMBASE = 0x7ef8u,
    X86_CORE_BASE_SX_REVISION = 0x7efcu,
    X86_CORE_BASE_SX_RESTART = 0x7f00u,
    X86_CORE_BASE_SX_IO_EDI = 0x7f04u,
    X86_CORE_BASE_SX_IO_ECX = 0x7f08u,
    X86_CORE_BASE_SX_IO_ESI = 0x7f0cu,
    X86_CORE_BASE_SX_IO_EIP = 0x7f10u,
    X86_CORE_BASE_SX_CR4 = 0x7f28u,
    X86_CORE_BASE_SX_DESCRIPTOR = 0x7fa4u,
    X86_CORE_BASE_SX_SELECTOR = 0x7fa8u,
    X86_CORE_BASE_SX_DR7 = 0x7fc8u,
    X86_CORE_BASE_SX_DR6 = 0x7fccu,
    X86_CORE_BASE_SX_GPR = 0x7fd0u,
    X86_CORE_BASE_SX_EIP = 0x7ff0u,
    X86_CORE_BASE_SX_EFLAGS = 0x7ff4u,
    X86_CORE_BASE_SX_CR3 = 0x7ff8u,
    X86_CORE_BASE_SX_CR0 = 0x7ffcu
};

static inline lib_bool x86_core_base_sx_valid_control(lib_u32 smbase, lib_u32 cr0, lib_u32 cr4)
{
    /* Aligned SMBASE, VME only, PG requires PE and NW requires CD. */
    return !(smbase & 0x7fffu) && !(cr4 & ~1u) &&
        (cr0 & 0x80000001u) != 0x80000000u && (cr0 & 0x60000000u) != 0x20000000u;
}

static inline void x86_core_base_sx_put(lib_u8 *image, lib_u16 offset, lib_u32 value)
{
    for (lib_u8 byte = 0u; byte < 4u; ++byte)
        image[offset - X86_CORE_BASE_SX_IMAGE_OFFSET + byte] = (lib_u8)(value >> (byte * 8u));
}

static inline lib_u32 x86_core_base_sx_get(const lib_u8 *image, lib_u16 offset)
{
    lib_u32 value = 0u;

    for (lib_u8 byte = 0u; byte < 4u; ++byte)
        value |= (lib_u32)image[offset - X86_CORE_BASE_SX_IMAGE_OFFSET + byte] << (byte * 8u);
    return value;
}

#endif
