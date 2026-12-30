#include "x86-core-whp/management.h"
#include "x86-core-base/machine/transaction_interface.h"
#include "lib/types/win32/scalar_interface.h"

/* Only the two management transitions sample the VP. There is no
 * secondary register file during ordinary execution. */
static const WHV_REGISTER_NAME x86_core_whp_registers[] = {
    WHvX64RegisterCr0, WHvX64RegisterRflags, WHvX64RegisterRip,
    WHvX64RegisterRdi, WHvX64RegisterRsi, WHvX64RegisterRbp, WHvX64RegisterRsp,
    WHvX64RegisterRbx, WHvX64RegisterRdx, WHvX64RegisterRcx, WHvX64RegisterRax,
    WHvX64RegisterDr6, WHvX64RegisterDr7,
    WHvX64RegisterTr, WHvX64RegisterLdtr, WHvX64RegisterGs, WHvX64RegisterFs,
    WHvX64RegisterDs, WHvX64RegisterSs, WHvX64RegisterCs, WHvX64RegisterEs,
    WHvX64RegisterIdtr, WHvX64RegisterGdtr, WHvX64RegisterCr2, WHvX64RegisterCr3,
    WHvX64RegisterDr0, WHvX64RegisterDr1, WHvX64RegisterDr2, WHvX64RegisterDr3,
    WHvX64RegisterCr4, WHvRegisterInterruptState, WHvRegisterPendingInterruption
};

_Static_assert(X86_CORE_WHP_REGISTER_COUNT == sizeof(x86_core_whp_registers) / sizeof(x86_core_whp_registers[0]), "VP register map");

lib_status x86_core_whp_management_setup(x86_core_whp_management *state, WHV_PARTITION_HANDLE partition,
    x86_core_base_smi_input *input)
{
    if (input == LIB_NULL) return LIB_STATUS_OK;
    const x86_core_base_machine_attachment *bus = input->attachment;
    if (input->transaction == LIB_NULL || bus == LIB_NULL ||
        bus->system_management_active == LIB_NULL ||
        (input->physical == LIB_NULL && (bus->read_smm_memory == LIB_NULL ||
            bus->write_smm_memory == LIB_NULL || bus->smm_window == LIB_NULL)))
        return LIB_STATUS_UNSUPPORTED;
    WHV_EXTENDED_VM_EXITS exits = {0};
    exits.ExceptionExit = 1u;
    if (FAILED(WHvSetPartitionProperty(partition, WHvPartitionPropertyCodeExtendedVmExits,
            &exits, sizeof(exits)))) return LIB_STATUS_UNSUPPORTED;
    state->input = input;
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_intercept_invalid_opcode(WHV_PARTITION_HANDLE partition, lib_bool active)
{
    const lib_u64 bits = active ? 1u << 6u : 0u;
    return FAILED(WHvSetPartitionProperty(partition, WHvPartitionPropertyCodeExceptionExitBitmap,
        &bits, sizeof(bits))) ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}

void x86_core_whp_management_release(x86_core_whp_management *state)
{
    if (!state->active) return;
    const x86_core_base_machine_attachment *bus = state->input->attachment;
    state->active = LIB_FALSE;
    state->window = (x86_core_base_region){0};
    bus->system_management_active(bus->context, LIB_FALSE);
}

lib_status x86_core_whp_management_window(x86_core_whp_management *state, lib_bool *changed)
{
    const x86_core_base_machine_attachment *bus = state->input->attachment;
    lib_u8 *data = LIB_NULL;
    lib_size bytes = 0u;
    lib_status status = bus->smm_window(bus->context, X86_CORE_BASE_SXLV_SAVE_BASE, &data, &bytes);
    if (status != LIB_STATUS_OK) return status;
    const x86_core_base_region region = {X86_CORE_BASE_SXLV_SAVE_BASE, bytes,
        lib_pointer_to_uptr(data), LIB_TRUE, LIB_NULL, LIB_FALSE};
    if (data == LIB_NULL || !x86_core_base_region_valid(&region)) return LIB_STATUS_UNSUPPORTED;
    *changed = state->window.backing != region.backing || state->window.bytes != bytes;
    state->window = region;
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_transfer_image(const x86_core_base_smi_input *input, lib_u32 base,
    lib_u32 *image, lib_bool restore)
{
    const x86_core_base_machine_attachment *bus = input->attachment;
    const x86_core_base_machine_transaction_kind kind = restore ?
        X86_CORE_BASE_MACHINE_TRANSACTION_CPU_MEMORY_READ : X86_CORE_BASE_MACHINE_TRANSACTION_CPU_MEMORY_WRITE;
    /* The management route differs from ordinary memory. The CPU still
     * owns each word through the Board callback, including failure. */
    for (lib_u16 i = 0u; i < X86_CORE_BASE_SXLV_BYTES; i = x86_core_base_sxlv_next_word(i)) {
        lib_u8 *word = (lib_u8 *)image + i;
        lib_status status = x86_core_base_machine_transaction_begin(input->transaction,
            X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_CPU, kind, base + i, 2u,
            X86_CORE_BASE_CPU_MEMORY_ACCESS_SMM);
        if (status != LIB_STATUS_OK) return status;
        status = restore ?
            bus->read_smm_memory(bus->context, base + i, word, 2u, LIB_FALSE) :
            bus->write_smm_memory(bus->context, base + i, word, 2u);
        if (status != LIB_STATUS_OK) {
            x86_core_base_machine_transaction_cancel(input->transaction);
            return status == X86_CORE_BASE_MACHINE_SMM_ROUTE_ORDINARY ? LIB_STATUS_UNSUPPORTED : status;
        }
        x86_core_base_machine_transaction_commit(input->transaction);
    }
    return LIB_STATUS_OK;
}

static void x86_core_whp_save_image(x86_core_whp_management *state, const WHV_REGISTER_VALUE *v,
    lib_u32 *image, lib_bool halted)
{
    for (lib_u8 i = 0; i < X86_CORE_WHP_FIRST_SEGMENT; ++i) image[i] = v[i].Reg32;
    for (lib_u8 i = 0; i < 8u; ++i) {
        const WHV_X64_SEGMENT_REGISTER *segment = &v[X86_CORE_WHP_FIRST_SEGMENT + i].Segment;
        lib_u32 *descriptor = x86_core_base_sxlv_descriptor(image, i);
        image[X86_CORE_BASE_SXLV_SELECTORS + i] = segment->Selector;
        state->attributes[i] = segment->Attributes & ~0x40ffu;
        descriptor[0] = (segment->Attributes & 0x40ffu) << 8u;
        descriptor[1] = (lib_u32)segment->Base;
        descriptor[2] = segment->Limit;
    }
    for (lib_u8 i = 0; i < 2u; ++i) {
        lib_u32 *table = image + (i ? X86_CORE_BASE_SXLV_GDTR : X86_CORE_BASE_SXLV_IDTR);
        table[0] = (lib_u32)v[X86_CORE_WHP_FIRST_TABLE + i].Table.Base;
        table[1] = v[X86_CORE_WHP_FIRST_TABLE + i].Table.Limit;
    }
    for (lib_u8 i = 0; i < 6u; ++i)
        image[X86_CORE_BASE_SXLV_EXTENDED + i] = v[X86_CORE_WHP_FIRST_EXTENDED + i].Reg32;
    state->cr4 = v[X86_CORE_WHP_CONTROL_4].Reg64;
    image[X86_CORE_BASE_SXLV_PENDING] = (halted ? 0x400u : 0u) |
        (v[X86_CORE_WHP_INTERRUPT_STATE].InterruptState.NmiMasked ? 0x100u : 0u);
}

lib_status x86_core_whp_management_enter(x86_core_whp_management *state, WHV_PARTITION_HANDLE partition,
    lib_bool halted)
{
    const x86_core_base_machine_attachment *bus = state->input->attachment;
    WHV_REGISTER_VALUE v[X86_CORE_WHP_REGISTER_COUNT];
    lib_u32 image[X86_CORE_BASE_SXLV_DWORDS] = {0};
    if (FAILED(WHvGetVirtualProcessorRegisters(partition, 0u, x86_core_whp_registers, X86_CORE_WHP_REGISTER_COUNT, v)))
        return LIB_STATUS_IO_ERROR;
    /* Never overwrite an injection already accepted by the VP. */
    if (v[X86_CORE_WHP_PENDING].PendingInterruption.InterruptionPending ||
        v[X86_CORE_WHP_INTERRUPT_STATE].InterruptState.InterruptShadow) return LIB_STATUS_OK;
    if (v[0].Reg64 >> 32u || v[2].Reg64 >> 32u || v[X86_CORE_WHP_CONTROL_4].Reg64 & 0x20u)
        return LIB_STATUS_UNSUPPORTED;
    const lib_bool sx = state->input->physical != LIB_NULL;
    if (sx && (v[X86_CORE_WHP_CONTROL_4].Reg64 & ~(lib_u64)1u)) return LIB_STATUS_UNSUPPORTED;
    if (!sx) x86_core_whp_save_image(state, v, image, halted);
    lib_status status = x86_core_whp_intercept_invalid_opcode(partition, LIB_TRUE);
    if (status != LIB_STATUS_OK) return status;
    state->input->pending = LIB_FALSE;
    state->active = LIB_TRUE;
    bus->system_management_active(bus->context, LIB_TRUE);
    status = sx ? x86_core_whp_sx_save(state, v, halted) :
        x86_core_whp_transfer_image(state->input, X86_CORE_BASE_SXLV_SAVE_BASE, image, LIB_FALSE);
    if (status != LIB_STATUS_OK) return status;
    v[0].Reg64 &= ~(lib_u64)0x8000000du;
    v[1].Reg64 = 2u;
    v[2].Reg64 = sx ? X86_CORE_BASE_SX_ENTRY : 0xfff0u;
    v[11].Reg64 = 0xffff0ff0u;
    v[12].Reg64 = 0x400u;
    for (lib_u8 i = X86_CORE_WHP_FIRST_SEGMENT + 2u; i < X86_CORE_WHP_FIRST_TABLE; ++i) {
        const lib_bool code = x86_core_whp_registers[i] == WHvX64RegisterCs;
        v[i].Segment.Selector = code ? (sx ? 0x3000u : 0xf000u) : 0u;
        v[i].Segment.Base = code ? (sx ? state->smbase : 0xff0000u) : 0u;
        v[i].Segment.Limit = sx ? LIB_UINT32_MAX : 0xffffu;
        v[i].Segment.Attributes = (code ? 0x9bu : 0x93u) | (sx ? 0x8000u : 0u);
    }
    v[X86_CORE_WHP_CONTROL_4].Reg64 = 0u;
    v[X86_CORE_WHP_INTERRUPT_STATE].Reg64 = 0u;
    v[X86_CORE_WHP_INTERRUPT_STATE].InterruptState.NmiMasked = 1u;
    return FAILED(WHvSetVirtualProcessorRegisters(partition, 0u, x86_core_whp_registers, X86_CORE_WHP_PENDING, v)) ?
        LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}

static lib_status x86_core_whp_restore_sxlv(x86_core_whp_management *state, WHV_REGISTER_VALUE *v, x86_core_base_exit *reason)
{
    const lib_u64 base = v[X86_CORE_WHP_FIRST_TABLE - 1u].Segment.Base + v[3].Reg32;
    if (base < state->window.address || base + X86_CORE_BASE_SXLV_BYTES >
            state->window.address + state->window.bytes || (base & 1u) ||
        (base & 0xffffu) > 0x10000u - X86_CORE_BASE_SXLV_BYTES)
        return LIB_STATUS_UNSUPPORTED;
    lib_u32 image[X86_CORE_BASE_SXLV_DWORDS] = {0};
    lib_status status = x86_core_whp_transfer_image(state->input, (lib_u32)base, image, LIB_TRUE);
    if (status != LIB_STATUS_OK) return status;
    const lib_u32 pending = image[X86_CORE_BASE_SXLV_PENDING];
    if ((image[0] & 0x80000001u) == 0x80000000u || (pending & ~0x500u) ||
        image[X86_CORE_BASE_SXLV_DEBUG] || image[X86_CORE_BASE_SXLV_RESTART])
        return LIB_STATUS_UNSUPPORTED;
    for (lib_u8 i = 0; i < X86_CORE_WHP_FIRST_SEGMENT; ++i) v[i].Reg64 = image[i];
    for (lib_u8 i = 0; i < 8u; ++i) {
        WHV_X64_SEGMENT_REGISTER *segment = &v[X86_CORE_WHP_FIRST_SEGMENT + i].Segment;
        const lib_u32 *descriptor = x86_core_base_sxlv_descriptor(image, i);
        segment->Selector = (lib_u16)image[X86_CORE_BASE_SXLV_SELECTORS + i];
        segment->Attributes = state->attributes[i] | ((descriptor[0] >> 8u) & 0x40ffu);
        segment->Base = descriptor[1];
        segment->Limit = descriptor[2];
    }
    for (lib_u8 i = 0; i < 2u; ++i) {
        const lib_u32 *table = image + (i ? X86_CORE_BASE_SXLV_GDTR : X86_CORE_BASE_SXLV_IDTR);
        v[X86_CORE_WHP_FIRST_TABLE + i].Table.Base = table[0];
        v[X86_CORE_WHP_FIRST_TABLE + i].Table.Limit = (lib_u16)table[1];
    }
    for (lib_u8 i = 0; i < 6u; ++i)
        v[X86_CORE_WHP_FIRST_EXTENDED + i].Reg64 = image[X86_CORE_BASE_SXLV_EXTENDED + i];
    v[X86_CORE_WHP_CONTROL_4].Reg64 = state->cr4;
    v[X86_CORE_WHP_INTERRUPT_STATE].Reg64 = 0u;
    v[X86_CORE_WHP_INTERRUPT_STATE].InterruptState.NmiMasked = (pending & 0x100u) != 0u;
    *reason = !(pending & 0x400u) ? X86_CORE_BASE_EXIT_TRANSFER :
        (image[1] & 0x200u) ? X86_CORE_BASE_EXIT_HALT : X86_CORE_BASE_EXIT_HALT_MASKED;
    return LIB_STATUS_OK;
}

/* SX firmware saves the test registers across power transitions. Limit
 * this #UD service to unprefixed register transfers in real-mode SMM.
 * Only invalid tags are representable. A lookup or valid insertion
 * requires the processor TLB and must fail before advancing RIP. */
static lib_status x86_core_whp_sx_test_register(x86_core_whp_management *state, WHV_PARTITION_HANDLE partition,
    const WHV_RUN_VP_EXIT_CONTEXT *event, x86_core_base_exit *reason)
{
    const lib_u8 *bytes = event->VpException.InstructionBytes;
    const WHV_VP_EXIT_CONTEXT *vp = &event->VpContext;
    if (event->VpException.InstructionByteCount < 3u || bytes[2] < 0xf0u ||
        vp->ExecutionState.Cr0Pe || vp->ExecutionState.Cpl || vp->Rip > 0xfffcu)
        return LIB_STATUS_UNSUPPORTED;
    const WHV_REGISTER_NAME names[] = {WHvX64RegisterRip, x86_core_whp_registers[10u - (bytes[2] & 7u)]};
    WHV_REGISTER_VALUE values[2] = {0};
    values[0].Reg64 = vp->Rip + 3u;
    const lib_bool data = (bytes[2] & 8u) != 0u;
    lib_u32 *latch = data ? &state->tr7 : &state->tr6;
    const lib_bool write = bytes[1] == 0x26u;
    if (write) {
        if (FAILED(WHvGetVirtualProcessorRegisters(partition, 0u, names + 1u, 1u, values + 1u)))
            return LIB_STATUS_IO_ERROR;
        if (!data && (values[1].Reg32 & 0x801u)) return LIB_STATUS_UNSUPPORTED;
    } else {
        values[1].Reg64 = *latch;
    }
    if (FAILED(WHvSetVirtualProcessorRegisters(partition, 0u, names, write ? 1u : 2u, values)))
        return LIB_STATUS_IO_ERROR;
    if (write) *latch = values[1].Reg32 & (data ? 0xfffffc1cu : 0xffffffe1u);
    *reason = X86_CORE_BASE_EXIT_TRANSFER;
    return LIB_STATUS_OK;
}

lib_status x86_core_whp_management_return(x86_core_whp_management *state, WHV_PARTITION_HANDLE partition,
    const WHV_RUN_VP_EXIT_CONTEXT *event, x86_core_base_exit *reason)
{
    const WHV_VP_EXCEPTION_CONTEXT *fault = &event->VpException;
    if (!state->active) return LIB_STATUS_UNSUPPORTED;
    const lib_bool sx = state->input->physical != LIB_NULL;
    if (fault->ExceptionType != 6u || fault->InstructionByteCount < 2u ||
        fault->InstructionBytes[0] != 0x0fu) return LIB_STATUS_UNSUPPORTED;
    const lib_u8 opcode = fault->InstructionBytes[1];
    if (sx && (opcode == 0x24u || opcode == 0x26u))
        return x86_core_whp_sx_test_register(state, partition, event, reason);
    if (opcode != (sx ? 0xaau : 0x07u)) return LIB_STATUS_UNSUPPORTED;
    WHV_REGISTER_VALUE v[X86_CORE_WHP_REGISTER_COUNT] = {0};
    if (FAILED(WHvGetVirtualProcessorRegisters(partition, 0u, x86_core_whp_registers, X86_CORE_WHP_REGISTER_COUNT, v)))
        return LIB_STATUS_IO_ERROR;
    lib_status status = sx ? x86_core_whp_sx_restore(state, v) : x86_core_whp_restore_sxlv(state, v, reason);
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_whp_intercept_invalid_opcode(partition, LIB_FALSE);
    if (status != LIB_STATUS_OK) return status;
    if (FAILED(WHvSetVirtualProcessorRegisters(partition, 0u, x86_core_whp_registers, X86_CORE_WHP_PENDING, v)))
        return LIB_STATUS_IO_ERROR;
    if (state->input->asserted) state->input->pending = LIB_TRUE;
    x86_core_whp_management_release(state);
    if (sx) *reason = X86_CORE_BASE_EXIT_TRANSFER;
    return LIB_STATUS_OK;
}
