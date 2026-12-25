#include "x86-core-whp/management.h"

/* The board switches physical decode before the first dword. Preserve
 * the Machine CPU transaction and any observers on every transfer. */
static lib_status x86_core_whp_sx_transfer(x86_core_whp_management *state, lib_u8 *image, lib_bool write)
{
    const x86_core_base_smi_input *input = state->input;
    const lib_u32 base = state->smbase + X86_CORE_BASE_SX_ENTRY + X86_CORE_BASE_SX_IMAGE_OFFSET;
    for (lib_u16 end = X86_CORE_BASE_SX_IMAGE_BYTES; end; end -= 4u) {
        lib_status status = input->physical(input->owner, base + end - 4u,
            4u, write, image + (end - 4u));
        if (status != LIB_STATUS_OK) return status;
    }
    return LIB_STATUS_OK;
}

/* Same order as the SX descriptor map. The VP stores tables separately. */
static const lib_u8 x86_core_whp_descriptors[] = {
    X86_CORE_WHP_FIRST_SEGMENT, X86_CORE_WHP_FIRST_TABLE, X86_CORE_WHP_FIRST_TABLE + 1u, X86_CORE_WHP_FIRST_SEGMENT + 1u,
    X86_CORE_WHP_FIRST_SEGMENT + 2u, X86_CORE_WHP_FIRST_SEGMENT + 3u, X86_CORE_WHP_FIRST_SEGMENT + 4u,
    X86_CORE_WHP_FIRST_SEGMENT + 5u, X86_CORE_WHP_FIRST_SEGMENT + 6u, X86_CORE_WHP_FIRST_SEGMENT + 7u
};

lib_status x86_core_whp_sx_save(x86_core_whp_management *state, const WHV_REGISTER_VALUE *v, lib_bool halted)
{
    lib_u8 image[X86_CORE_BASE_SX_IMAGE_BYTES] = {0};
    for (lib_u8 i = 0; i < 8u; ++i) {
        x86_core_base_sx_put(image, X86_CORE_BASE_SX_GPR + i * 4u, v[10u - i].Reg32);
        x86_core_base_sx_put(image, X86_CORE_BASE_SX_SELECTOR + i * 4u,
            v[X86_CORE_WHP_FIRST_TABLE - 1u - i].Segment.Selector);
    }
    for (lib_u8 i = 0; i < 10u; ++i) {
        const lib_u16 offset = X86_CORE_BASE_SX_DESCRIPTOR - i * 12u;
        const lib_u8 index = x86_core_whp_descriptors[i];
        if (index >= X86_CORE_WHP_FIRST_TABLE) {
            x86_core_base_sx_put(image, offset - 4u, (lib_u32)v[index].Table.Base);
            x86_core_base_sx_put(image, offset - 8u, v[index].Table.Limit);
        } else {
            const WHV_X64_SEGMENT_REGISTER *segment = &v[index].Segment;
            state->attributes[index - X86_CORE_WHP_FIRST_SEGMENT] = segment->Attributes & ~0x40ffu;
            x86_core_base_sx_put(image, offset, segment->Attributes & 0x40ffu);
            x86_core_base_sx_put(image, offset - 4u, (lib_u32)segment->Base);
            x86_core_base_sx_put(image, offset - 8u, segment->Limit);
        }
    }
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_CR0, v[0].Reg32);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_CR3, v[X86_CORE_WHP_FIRST_EXTENDED + 1u].Reg32);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_EFLAGS, v[1].Reg32);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_EIP, v[2].Reg32);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_DR6, v[11].Reg32);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_DR7, v[12].Reg32);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_CR4, v[X86_CORE_WHP_CONTROL_4].Reg32);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_CR2, v[X86_CORE_WHP_FIRST_EXTENDED].Reg32);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_RESTART, halted ? 0x10000u : 0u);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_REVISION, X86_CORE_BASE_SX_REVISION_ID);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_SMBASE, state->smbase);
    if (state->io_valid) {
        x86_core_base_sx_put(image, X86_CORE_BASE_SX_IO_EIP, state->io_eip);
        x86_core_base_sx_put(image, X86_CORE_BASE_SX_IO_ESI, state->io_esi);
        x86_core_base_sx_put(image, X86_CORE_BASE_SX_IO_ECX, state->io_ecx);
        x86_core_base_sx_put(image, X86_CORE_BASE_SX_IO_EDI, state->io_edi);
    }
    return x86_core_whp_sx_transfer(state, image, LIB_TRUE);
}

lib_status x86_core_whp_sx_restore(x86_core_whp_management *state, WHV_REGISTER_VALUE *v)
{
    lib_u8 image[X86_CORE_BASE_SX_IMAGE_BYTES];
    lib_status status = x86_core_whp_sx_transfer(state, image, LIB_FALSE);
    if (status != LIB_STATUS_OK) return status;
    const lib_u32 base = x86_core_base_sx_get(image, X86_CORE_BASE_SX_SMBASE);
    const lib_u32 cr0 = x86_core_base_sx_get(image, X86_CORE_BASE_SX_CR0);
    const lib_u32 cr4 = x86_core_base_sx_get(image, X86_CORE_BASE_SX_CR4);
    const lib_u32 restart = x86_core_base_sx_get(image, X86_CORE_BASE_SX_RESTART);
    const lib_bool retry = (restart & 0xffffu) == 0xffu;
    if (!x86_core_base_sx_valid_control(base, cr0, cr4) || (restart & ~0x100ffu) ||
        ((restart & 0xffu) && (!retry || !state->io_valid)) ||
        x86_core_base_sx_get(image, X86_CORE_BASE_SX_PENDING) ||
        x86_core_base_sx_get(image, X86_CORE_BASE_SX_DEBUG_CAUSE) ||
        x86_core_base_sx_get(image, X86_CORE_BASE_SX_CR1)) return LIB_STATUS_UNSUPPORTED;

    for (lib_u8 i = 0; i < 8u; ++i) {
        v[10u - i].Reg64 = x86_core_base_sx_get(image, X86_CORE_BASE_SX_GPR + i * 4u);
        v[X86_CORE_WHP_FIRST_TABLE - 1u - i].Segment.Selector =
            (lib_u16)x86_core_base_sx_get(image, X86_CORE_BASE_SX_SELECTOR + i * 4u);
    }
    for (lib_u8 i = 0; i < 10u; ++i) {
        const lib_u16 offset = X86_CORE_BASE_SX_DESCRIPTOR - i * 12u;
        const lib_u8 index = x86_core_whp_descriptors[i];
        const lib_u32 address = x86_core_base_sx_get(image, offset - 4u);
        const lib_u32 limit = x86_core_base_sx_get(image, offset - 8u);
        if (index >= X86_CORE_WHP_FIRST_TABLE) {
            if (limit > 0xffffu) return LIB_STATUS_UNSUPPORTED;
            v[index].Table.Base = address;
            v[index].Table.Limit = (lib_u16)limit;
        } else {
            WHV_X64_SEGMENT_REGISTER *segment = &v[index].Segment;
            segment->Attributes = state->attributes[index - X86_CORE_WHP_FIRST_SEGMENT] |
                (x86_core_base_sx_get(image, offset) & 0x40ffu);
            segment->Base = address;
            segment->Limit = limit;
        }
    }
    v[0].Reg64 = cr0;
    v[1].Reg64 = x86_core_base_sx_get(image, X86_CORE_BASE_SX_EFLAGS);
    v[2].Reg64 = x86_core_base_sx_get(image, X86_CORE_BASE_SX_EIP);
    v[11].Reg64 = x86_core_base_sx_get(image, X86_CORE_BASE_SX_DR6);
    v[12].Reg64 = x86_core_base_sx_get(image, X86_CORE_BASE_SX_DR7);
    v[X86_CORE_WHP_FIRST_EXTENDED].Reg64 = x86_core_base_sx_get(image, X86_CORE_BASE_SX_CR2);
    v[X86_CORE_WHP_FIRST_EXTENDED + 1u].Reg64 = x86_core_base_sx_get(image, X86_CORE_BASE_SX_CR3);
    v[X86_CORE_WHP_CONTROL_4].Reg64 = cr4;
    v[X86_CORE_WHP_INTERRUPT_STATE].Reg64 = 0u;
    if (retry) {
        v[2].Reg64 = x86_core_base_sx_get(image, X86_CORE_BASE_SX_IO_EIP);
        v[3].Reg64 = x86_core_base_sx_get(image, X86_CORE_BASE_SX_IO_EDI);
        v[4].Reg64 = x86_core_base_sx_get(image, X86_CORE_BASE_SX_IO_ESI);
        v[9].Reg64 = x86_core_base_sx_get(image, X86_CORE_BASE_SX_IO_ECX);
    }
    if (restart & 0x10000u) v[2].Reg64 = v[2].Reg32 - 1u;
    state->smbase = base;
    state->io_valid = LIB_FALSE;
    return LIB_STATUS_OK;
}
