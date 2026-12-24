#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
#include "pic_fixture.h"
#include "nxvm-hardware/board-base/machine_board_state.h"
#include "lib/types/memory_interface.h"

#include "nxvm-hardware/board-base/machine_board_interface.h"
#include "composition/debug_fixture.h"
#include "board_board_fixture_interface.h"

#define NXVM_HARDWARE_TEST_BOARD_BASE_IE_GDT_BASE 0x0300u
#define NXVM_HARDWARE_TEST_BOARD_BASE_IE_IDT_BASE 0x0400u
#define NXVM_HARDWARE_TEST_BOARD_BASE_IE_CODE_BASE 0x2000u
#define NXVM_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE 0x8000u
#define NXVM_HARDWARE_TEST_BOARD_BASE_IE_HANDLER_OFFSET 0x0100u
#define NXVM_HARDWARE_TEST_BOARD_BASE_IE_VECTOR 0x30u
#define NXVM_HARDWARE_TEST_BOARD_BASE_IE_INTGATE_32 0x0eu
#define NXVM_HARDWARE_TEST_BOARD_BASE_IE_TRAPGATE_32 0x0fu

typedef struct nxvm_hardware_test_board_base_interrupt_entry_machine {
    x86_core_base_machine_context *machine;
    nxvm_hardware_board_base_state *board;
} nxvm_hardware_test_board_base_interrupt_entry_machine;

typedef enum nxvm_hardware_test_board_base_interrupt_entry_negative {
    NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_NONE,
    NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_IDT_LIMIT,
    NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_GATE_TYPE,
    NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_GATE_DPL,
    NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_GATE_NOT_PRESENT,
    NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_CODE_TYPE,
    NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_CODE_NOT_PRESENT,
    NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_CODE_LIMIT,
    NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_STACK_LIMIT
} nxvm_hardware_test_board_base_interrupt_entry_negative;

typedef enum nxvm_hardware_test_board_base_interrupt_entry_delivery_failure {
    NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_DELIVERY_INVALID_GATE,
    NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_DELIVERY_NONPRESENT_GATE,
    NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_DELIVERY_TARGET_NOT_PRESENT,
    NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_DELIVERY_STACK_LIMIT
} nxvm_hardware_test_board_base_interrupt_entry_delivery_failure;

static lib_i32 nxvm_hardware_test_board_base_ie_prepare_user_code(nxvm_hardware_test_board_base_interrupt_entry_machine *state);

static lib_i32 nxvm_hardware_test_board_base_ie_write(nxvm_hardware_test_board_base_interrupt_entry_machine *state, lib_u32 address,
    const void *data, lib_size bytes)
{
    return state != LIB_NULL && state->machine != LIB_NULL &&
        x86_core_base_machine_memory_write(state->machine, address, data, bytes) ==
            LIB_STATUS_OK;
}

static lib_i32 nxvm_hardware_test_board_base_ie_read(nxvm_hardware_test_board_base_interrupt_entry_machine *state, lib_u32 address,
    void *data, lib_size bytes)
{
    return state != LIB_NULL && state->machine != LIB_NULL &&
        x86_core_base_machine_memory_inspect(state->machine,
            address, (void *)data, bytes) == LIB_STATUS_OK;
}

static lib_i32 nxvm_hardware_test_board_base_ie_install_gate(nxvm_hardware_test_board_base_interrupt_entry_machine *state, lib_u8 vector,
    lib_u16 selector, lib_u8 gate_type)
{
    lib_u8 gate[8] = {0};

    gate[0] = NXVM_HARDWARE_TEST_BOARD_BASE_IE_HANDLER_OFFSET & 0xffu;
    gate[1] = NXVM_HARDWARE_TEST_BOARD_BASE_IE_HANDLER_OFFSET >> 8u;
    gate[2] = selector & 0xffu;
    gate[3] = selector >> 8u;
    gate[5] = gate_type;
    return nxvm_hardware_test_board_base_ie_write(state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_IDT_BASE + (lib_u32)vector * 8u, gate,
        sizeof(gate));
}

static lib_i32 nxvm_hardware_test_board_base_ie_prepare(nxvm_hardware_test_board_base_interrupt_entry_machine *state,
    nxvm_hardware_test_board_base_interrupt_entry_negative negative, lib_u8 gate_type)
{
    const nxvm_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0,
        0xffu,0xffu,0,0x20u,0,0x9au,0x40u,0,
        0xffu,0xffu,0,0,0,0x92u,0xcfu,0,
        0,0,0,0,0,0,0,0
    };
    lib_u8 idt[0x188u] = {0};
    static const lib_u8 code[] = {0xcdu,NXVM_HARDWARE_TEST_BOARD_BASE_IE_VECTOR};
    static const lib_u8 handler[] = {0xf4u};
    lib_u8 setup[] = {
        0x0fu,0x01u,0x16u,0,1, 0x0fu,0x01u,0x1eu,6,1,
        0xb8u,1,0, 0x0fu,0x01u,0xf0u, 0xb8u,0x10u,0,
        0x8eu,0xd8u, 0x8eu,0xc0u, 0x8eu,0xd0u,
        0xbcu,0,0x80u, 0xeau,0,0,8,0
    };
    lib_u8 pointers[] = {0x1fu,0,0,3,0,0, 0x87u,1,0,4,0,0};
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS),
        .values = {[X86_CORE_BASE_CPU_DEBUG_EIP] = 0x0600u, [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = 2u}
    };
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_debug_cpu_snapshot after = {0};

    if (state == LIB_NULL) return 0;
    lib_memory_set(state, 0, sizeof(*state));
    idt[NXVM_HARDWARE_TEST_BOARD_BASE_IE_VECTOR * 8u] = NXVM_HARDWARE_TEST_BOARD_BASE_IE_HANDLER_OFFSET & 0xffu;
    idt[NXVM_HARDWARE_TEST_BOARD_BASE_IE_VECTOR * 8u + 1u] = NXVM_HARDWARE_TEST_BOARD_BASE_IE_HANDLER_OFFSET >> 8u;
    idt[NXVM_HARDWARE_TEST_BOARD_BASE_IE_VECTOR * 8u + 2u] = 0x08u;
    idt[NXVM_HARDWARE_TEST_BOARD_BASE_IE_VECTOR * 8u + 5u] = (lib_u8)(0xe0u | gate_type);
    if (negative == NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_GATE_TYPE)
        idt[NXVM_HARDWARE_TEST_BOARD_BASE_IE_VECTOR * 8u + 5u] = 0x80u;
    if (negative == NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_GATE_DPL) {
        idt[NXVM_HARDWARE_TEST_BOARD_BASE_IE_VECTOR * 8u + 2u] = 0x0bu;
        idt[NXVM_HARDWARE_TEST_BOARD_BASE_IE_VECTOR * 8u + 5u] = (lib_u8)(0x80u | gate_type);
    }
    if (negative == NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_GATE_NOT_PRESENT)
        idt[NXVM_HARDWARE_TEST_BOARD_BASE_IE_VECTOR * 8u + 5u] &= 0x7fu;
    if (negative == NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_CODE_LIMIT) {
        gdt[8] = 0u;
        gdt[9] = 0u;
    }
    if (negative == NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_STACK_LIMIT) {
        gdt[16] = 0x10u;
        gdt[17] = 0u;
        gdt[22] = 0x40u;
        setup[27] = 0u;
    }
    if (negative == NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_IDT_LIMIT) {
        pointers[6] = 7u;
        pointers[7] = 0u;
    }
    if (nxvm_hardware_board_base_create(&config, &state->machine, &state->board) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(state->machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(state->machine) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_patch_registers(state->machine, &entry) != LIB_STATUS_OK ||
        !nxvm_hardware_test_board_base_ie_write(state, 0x0100u, pointers, sizeof(pointers)) ||
        !nxvm_hardware_test_board_base_ie_write(state, 0x0600u, setup, sizeof(setup)) ||
        !nxvm_hardware_test_board_base_ie_write(state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_GDT_BASE, gdt, sizeof(gdt)) ||
        !nxvm_hardware_test_board_base_ie_write(state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_IDT_BASE, idt, sizeof(idt)) ||
        !nxvm_hardware_test_board_base_ie_write(state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_CODE_BASE, code, sizeof(code)) ||
        !nxvm_hardware_test_board_base_ie_write(state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_CODE_BASE + NXVM_HARDWARE_TEST_BOARD_BASE_IE_HANDLER_OFFSET, handler, sizeof(handler)))
        return 0;
    const lib_status setup_status = x86_core_base_machine_run(state->machine,
        (x86_core_base_machine_run_budget){10u,0u}, &result);
    if (setup_status != LIB_STATUS_OK || result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET)
        return 0;
    after = nxvm_hardware_test_board_base_composition_capture_cpu(state->machine);
    if (after.eip != 0u || after.cs.selector != 8u || after.cs.base != NXVM_HARDWARE_TEST_BOARD_BASE_IE_CODE_BASE ||
        after.ss.selector != 0x10u || after.ss.base != 0u ||
        after.esp != (negative == NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_STACK_LIMIT ? 0u : NXVM_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE) ||
        after.gdtr.base != NXVM_HARDWARE_TEST_BOARD_BASE_IE_GDT_BASE || after.idtr.base != NXVM_HARDWARE_TEST_BOARD_BASE_IE_IDT_BASE ||
        after.idtr.limit != (negative == NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_IDT_LIMIT ? 7u : sizeof(idt)-1u))
        return 0;
    /* Delivery reads the descriptor again; changing it does not change the
     * already loaded code cache, matching the original negative contract. */
    if (negative == NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_CODE_TYPE ||
        negative == NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_CODE_NOT_PRESENT) {
        const lib_u8 access = negative == NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_CODE_TYPE ? 0x92u : 0x1au;
        if (!nxvm_hardware_test_board_base_ie_write(state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_GDT_BASE + 13u, &access, sizeof(access))) return 0;
    }
    nxvm_hardware_test_board_base_composition_machine_fixture_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, 0x302u);
    /* Load the limited stack with an in-range pointer. The original negative
     * seeds an out-of-range stopped ESP for interrupt-frame rollback. */
    if (negative == NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_STACK_LIMIT)
        nxvm_hardware_test_board_base_composition_machine_fixture_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_ESP, NXVM_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE);
    return negative != NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_GATE_DPL || nxvm_hardware_test_board_base_ie_prepare_user_code(state);
}

static lib_i32 nxvm_hardware_test_board_base_ie_run(nxvm_hardware_test_board_base_interrupt_entry_machine *state, lib_i32 expect_shutdown,
    x86_core_base_cpu_debug_cpu_snapshot *out_cpu, x86_core_base_cpu_diagnostic *out_diagnostic)
{
    const x86_core_base_machine_run_budget budget = {32u, 0u};
    x86_core_base_machine_run_result result;
    lib_status status;

    status = nxvm_hardware_test_board_base_composition_machine_fixture_run_after_delivery(state->machine, budget, &result);
    if (x86_core_base_machine_get_cpu_diagnostic(state->machine, out_diagnostic) !=
        LIB_STATUS_OK) return 0;
    *out_cpu = nxvm_hardware_test_board_base_composition_capture_cpu(state->machine);
    return expect_shutdown ? nxvm_hardware_test_board_base_machine_fixture_shutdown_wait(status,
        &result) : status == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
}

static lib_i32 nxvm_hardware_test_board_base_ie_run_external(nxvm_hardware_test_board_base_interrupt_entry_machine *state, lib_i32 expect_shutdown,
    x86_core_base_cpu_debug_cpu_snapshot *out_cpu, x86_core_base_cpu_diagnostic *out_diagnostic)
{
    const x86_core_base_machine_run_budget budget = {32u, 0u};
    x86_core_base_machine_run_result result;
    lib_status status;

    status = nxvm_hardware_test_board_base_composition_machine_fixture_run_after_delivery(state->machine, budget, &result);
    if (x86_core_base_machine_get_cpu_diagnostic(state->machine, out_diagnostic) !=
        LIB_STATUS_OK) return 0;
    *out_cpu = nxvm_hardware_test_board_base_composition_capture_cpu(state->machine);
    return expect_shutdown ? nxvm_hardware_test_board_base_machine_fixture_shutdown_wait(status,
        &result) : status == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET;
}

static lib_i32 nxvm_hardware_test_board_base_ie_run_budget(nxvm_hardware_test_board_base_interrupt_entry_machine *state, lib_i32 expect_shutdown,
    x86_core_base_cpu_debug_cpu_snapshot *out_cpu, x86_core_base_cpu_diagnostic *out_diagnostic)
{
    return nxvm_hardware_test_board_base_ie_run_external(state, expect_shutdown, out_cpu, out_diagnostic);
}

static lib_i32 nxvm_hardware_test_board_base_ie_test_success(lib_u8 gate_type, lib_i32 expect_if)
{
    nxvm_hardware_test_board_base_interrupt_entry_machine state;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_u32 frame[3] = {0u, 0u, 0u};
    lib_u8 code_access = 0u;
    lib_i32 failed = !nxvm_hardware_test_board_base_ie_prepare(&state, NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_NONE, gate_type);

    if (!failed) {
        failed |= !nxvm_hardware_test_board_base_ie_run(&state, 0, &after, &diagnostic) ||
            diagnostic.first_fault.valid || after.cs.selector != 0x0008u ||
            after.eip != NXVM_HARDWARE_TEST_BOARD_BASE_IE_HANDLER_OFFSET + 1u ||
            after.esp != NXVM_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE - 12u ||
            (((after.eflags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF)) != 0u) ||
            ((((after.eflags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF)) != 0u) != expect_if) ||
            !nxvm_hardware_test_board_base_ie_read(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE - 12u, frame, sizeof(frame)) ||
            frame[0] != 2u || frame[1] != 0x0008u || frame[2] != 0x00000302u ||
            !nxvm_hardware_test_board_base_ie_read(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_GDT_BASE + 13u, &code_access,
                sizeof(code_access)) || code_access != 0x9bu;
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 nxvm_hardware_test_board_base_ie_test_prefix_keeps_gate_width(void)
{
    nxvm_hardware_test_board_base_interrupt_entry_machine state;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_u32 frame[3] = {0u, 0u, 0u};
    static const lib_u8 code[] = {0x66u,0xcdu,NXVM_HARDWARE_TEST_BOARD_BASE_IE_VECTOR};
    lib_i32 failed = !nxvm_hardware_test_board_base_ie_prepare(&state, NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_NONE,
        NXVM_HARDWARE_TEST_BOARD_BASE_IE_INTGATE_32);

    if (!failed) {
        failed |= !nxvm_hardware_test_board_base_ie_write(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_CODE_BASE, code, sizeof(code)) ||
            !nxvm_hardware_test_board_base_ie_run(&state, 0, &after, &diagnostic) ||
            after.esp != NXVM_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE - 12u ||
            !nxvm_hardware_test_board_base_ie_read(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE - 12u, frame, sizeof(frame)) ||
            frame[0] != 3u || frame[1] != 0x0008u || frame[2] != 0x00000302u;
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 nxvm_hardware_test_board_base_ie_test_failure(nxvm_hardware_test_board_base_interrupt_entry_negative negative)
{
    nxvm_hardware_test_board_base_interrupt_entry_machine state;
    x86_core_base_cpu_diagnostic diagnostic = {0};
    x86_core_base_cpu_debug_cpu_snapshot before = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_u8 access_before = 0u;
    lib_u8 access_after = 0u;
    lib_i32 failed = !nxvm_hardware_test_board_base_ie_prepare(&state, negative, NXVM_HARDWARE_TEST_BOARD_BASE_IE_INTGATE_32);

    if (!failed) {
        before = nxvm_hardware_test_board_base_composition_capture_cpu(state.machine);
        failed |= !nxvm_hardware_test_board_base_ie_read(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_GDT_BASE + 13u, &access_before,
            sizeof(access_before)) || !nxvm_hardware_test_board_base_ie_run(&state, 1, &after, &diagnostic) ||
            diagnostic.first_fault.valid || !diagnostic.last_delivered_exception.valid ||
            !(((diagnostic.last_delivered_exception.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN)) != 0u) ||
            !nxvm_hardware_test_board_base_ie_read(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_GDT_BASE + 13u, &access_after,
                sizeof(access_after)) || after.cs.selector != before.cs.selector ||
            after.cs.base != before.cs.base ||
            after.cs.limit != before.cs.limit ||
            after.esp != before.esp || after.eflags != before.eflags ||
            after.eip != before.eip || access_after != access_before;
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 nxvm_hardware_test_board_base_ie_prepare_user_code(nxvm_hardware_test_board_base_interrupt_entry_machine *state)
{
    const lib_u8 code_access = 0xfau, stack_access = 0xf2u;
    const lib_u8 selector[] = {0x0bu, 0u};
    const lib_u8 transfer[] = {0xcfu};
    const lib_u32 frame[] = {0u,0x0bu,2u,NXVM_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE,0x13u};
    const lib_u32 flags = nxvm_hardware_test_board_base_composition_capture_cpu(state->machine).eflags;
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_debug_cpu_snapshot after = {0};

    if (!nxvm_hardware_test_board_base_ie_write(state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_GDT_BASE + 13u, &code_access, sizeof(code_access)) ||
        !nxvm_hardware_test_board_base_ie_write(state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_GDT_BASE + 21u, &stack_access, sizeof(stack_access)) ||
        !nxvm_hardware_test_board_base_ie_write(state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_IDT_BASE + NXVM_HARDWARE_TEST_BOARD_BASE_IE_VECTOR * 8u + 2u, selector, sizeof(selector)) ||
        !nxvm_hardware_test_board_base_ie_write(state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_CODE_BASE + 0x0600u, transfer, sizeof(transfer)) ||
        !nxvm_hardware_test_board_base_ie_write(state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE, frame, sizeof(frame)))
        return 0;
    nxvm_hardware_test_board_base_composition_machine_fixture_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, 2u);
    nxvm_hardware_test_board_base_composition_machine_fixture_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_EIP, 0x0600u);
    if (x86_core_base_machine_run(state->machine, (x86_core_base_machine_run_budget){1u,0u},
            &result) != LIB_STATUS_OK || result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET) return 0;
    after = nxvm_hardware_test_board_base_composition_capture_cpu(state->machine);
    if (after.cs.selector != 0x0bu || after.cs.dpl != 3u || after.ss.selector != 0x13u ||
        after.ss.dpl != 3u || after.esp != NXVM_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE || after.eip != 0u) return 0;
    nxvm_hardware_test_board_base_composition_machine_fixture_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, flags);
    return 1;
}

static lib_i32 nxvm_hardware_test_board_base_ie_set_stack_limit(nxvm_hardware_test_board_base_interrupt_entry_machine *state, lib_u32 limit)
{
    const lib_u8 descriptor[] = {(lib_u8)limit,(lib_u8)(limit >> 8u),0,0,0,0xf2u,0x40u,0};
    const lib_u8 reload[] = {0x66u,0xb8u,0x13u,0,0x8eu,0xd0u};
    const lib_u32 flags = nxvm_hardware_test_board_base_composition_capture_cpu(state->machine).eflags;
    const lib_u32 esp = nxvm_hardware_test_board_base_composition_capture_cpu(state->machine).esp;
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_debug_cpu_snapshot after = {0};

    if (!nxvm_hardware_test_board_base_ie_write(state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_GDT_BASE + 16u, descriptor, sizeof(descriptor)) ||
        !nxvm_hardware_test_board_base_ie_write(state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_CODE_BASE + 0x0600u, reload, sizeof(reload))) return 0;
    nxvm_hardware_test_board_base_composition_machine_fixture_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, 2u);
    nxvm_hardware_test_board_base_composition_machine_fixture_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_ESP, 0u);
    nxvm_hardware_test_board_base_composition_machine_fixture_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_EIP, 0x0600u);
    const lib_status reload_status = x86_core_base_machine_run(state->machine,
        (x86_core_base_machine_run_budget){2u,0u}, &result);
    if (reload_status != LIB_STATUS_OK || result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET)
        return 0;
    after = nxvm_hardware_test_board_base_composition_capture_cpu(state->machine);
    if (after.ss.limit != limit || after.ss.selector != 0x13u || after.ss.dpl != 3u)
        return 0;
    nxvm_hardware_test_board_base_composition_machine_fixture_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_EIP, 0u);
    nxvm_hardware_test_board_base_composition_machine_fixture_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, flags);
    nxvm_hardware_test_board_base_composition_machine_fixture_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_ESP, esp);
    return 1;
}

static lib_i32 nxvm_hardware_test_board_base_ie_test_software_frontends(void)
{
    static const lib_u8 int3[] = {0xccu};
    static const lib_u8 into[] = {0xceu};
    static const lib_u8 into_clear[] = {0xceu,0xf4u};
    const lib_u8 *programs[] = {int3, into};
    const lib_u8 vectors[] = {0x03u, 0x04u};
    const lib_u32 returns[] = {1u, 1u};
    lib_size index;

    for (index = 0u; index < sizeof(programs) / sizeof(programs[0]); ++index) {
        nxvm_hardware_test_board_base_interrupt_entry_machine state;
        x86_core_base_cpu_diagnostic diagnostic;
        x86_core_base_cpu_debug_cpu_snapshot after = {0};
        lib_u32 frame[3] = {0u, 0u, 0u};
        lib_u32 flags = 0x00000302u;
        lib_i32 failed = !nxvm_hardware_test_board_base_ie_prepare(&state, NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_NONE,
            NXVM_HARDWARE_TEST_BOARD_BASE_IE_TRAPGATE_32);

        if (!failed) {
            if (vectors[index] == 0x04u) flags |= X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF;
            nxvm_hardware_test_board_base_composition_machine_fixture_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, flags);
            failed |= !nxvm_hardware_test_board_base_ie_install_gate(&state, vectors[index], 0x0008u,
                    (lib_u8)(0xe0u | NXVM_HARDWARE_TEST_BOARD_BASE_IE_TRAPGATE_32)) ||
                !nxvm_hardware_test_board_base_ie_write(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_CODE_BASE, programs[index],
                    index == 0u ? sizeof(int3) : sizeof(into)) ||
                !nxvm_hardware_test_board_base_ie_run(&state, 0, &after, &diagnostic) ||
                diagnostic.first_fault.valid || after.esp != NXVM_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE - 12u ||
                (((after.eflags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF)) != 0u) ||
                !(((after.eflags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF)) != 0u) ||
                !nxvm_hardware_test_board_base_ie_read(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE - 12u, frame, sizeof(frame)) ||
                frame[0] != returns[index] || frame[1] != 0x0008u ||
                frame[2] != flags;
        }
        x86_core_base_machine_destroy(state.machine);
        if (failed) return 0;
    }
    {
        nxvm_hardware_test_board_base_interrupt_entry_machine state;
        x86_core_base_cpu_diagnostic diagnostic;
        x86_core_base_cpu_debug_cpu_snapshot after = {0};
        lib_i32 failed = !nxvm_hardware_test_board_base_ie_prepare(&state, NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_NONE,
            NXVM_HARDWARE_TEST_BOARD_BASE_IE_INTGATE_32);

        if (!failed) {
            nxvm_hardware_test_board_base_composition_machine_fixture_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, 0x00000202u);
            failed |= !nxvm_hardware_test_board_base_ie_install_gate(&state, 0x04u, 0x0008u,
                    (lib_u8)(0xe0u | NXVM_HARDWARE_TEST_BOARD_BASE_IE_INTGATE_32)) ||
                !nxvm_hardware_test_board_base_ie_write(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_CODE_BASE, into_clear, sizeof(into_clear)) ||
                !nxvm_hardware_test_board_base_ie_run(&state, 0, &after, &diagnostic) ||
                diagnostic.first_fault.valid || after.eip != sizeof(into_clear) ||
                after.esp != NXVM_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE || after.eflags != 0x00000202u;
        }
        x86_core_base_machine_destroy(state.machine);
        if (failed) return 0;
    }
    return 1;
}

static lib_i32 nxvm_hardware_test_board_base_ie_test_external_origin(lib_i32 nmi, lib_i32 reject)
{
    nxvm_hardware_test_board_base_interrupt_entry_machine state;
    x86_core_base_cpu_diagnostic diagnostic;
    nxvm_hardware_board_base_pic_irq_source *source = LIB_NULL;
    x86_core_base_cpu_debug_cpu_snapshot before = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    static const lib_u8 code[] = {0x90u};
    static const lib_u8 handler[] = {0xebu,0xfeu};
    lib_u8 vector = nmi ? 0x02u : NXVM_HARDWARE_TEST_BOARD_BASE_IE_VECTOR;
    lib_i32 failed = !nxvm_hardware_test_board_base_ie_prepare(&state, NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_NONE,
        NXVM_HARDWARE_TEST_BOARD_BASE_IE_INTGATE_32);

    if (!failed) {
        nxvm_hardware_test_board_base_composition_machine_fixture_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, 0x00000202u);
        failed |= !nxvm_hardware_test_board_base_ie_prepare_user_code(&state) ||
            !nxvm_hardware_test_board_base_ie_install_gate(&state, vector, 0x000bu,
                reject ? 0x80u : (lib_u8)(0x80u | NXVM_HARDWARE_TEST_BOARD_BASE_IE_INTGATE_32)) ||
            !nxvm_hardware_test_board_base_ie_write(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_CODE_BASE, code, sizeof(code)) ||
            !nxvm_hardware_test_board_base_ie_write(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_CODE_BASE + NXVM_HARDWARE_TEST_BOARD_BASE_IE_HANDLER_OFFSET, handler,
                sizeof(handler));
        if (!failed && !nmi) {
            lib_memory_set(&source, 0, sizeof(source));
            nxvm_hardware_test_board_base_pic_program_vector(state.board->shared_pic_master, NXVM_HARDWARE_TEST_BOARD_BASE_IE_VECTOR);
            nxvm_hardware_test_board_base_pic_bind_source(&source,
                state.board->shared_pic_master, state.board->shared_pic_slave, 0u);
            nxvm_hardware_board_base_pic_irq_source_assert(source);
        } else if (!failed) {
            failed |= !x86_core_base_machine_signal_nmi(state.machine);
        }
        if (!failed) {
            before = nxvm_hardware_test_board_base_composition_capture_cpu(state.machine);
            failed |= !nxvm_hardware_test_board_base_ie_run_external(&state, reject, &after, &diagnostic);
        }
        if (!nmi && source != LIB_NULL)
            nxvm_hardware_board_base_pic_irq_source_deassert(source);
        if (!failed && !reject) {
            failed |= after.cs.selector != 0x000bu ||
                after.esp != NXVM_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE - 12u ||
                (!(((nxvm_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0bu)) & (1u)) != 0u) && !nmi) ||
                (((nxvm_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0au)) & (1u)) != 0u);
            /* CPU-local tests retain the private pending-bit assertions.
             * A second quantum proves that successful delivery is not replayed. */
            if (!failed && nmi) {
                x86_core_base_cpu_debug_cpu_snapshot again;
                failed |= !nxvm_hardware_test_board_base_ie_run_external(&state, 0, &again, &diagnostic) ||
                    again.esp != after.esp;
            }
        } else if (!failed) {
            failed |= after.cs.selector != before.cs.selector ||
                after.esp != before.esp || after.eflags != before.eflags ||
                (nmi ? 0 :
                    (!(((nxvm_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0bu)) & (1u)) != 0u) ||
                     (((nxvm_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0au)) & (1u)) != 0u)));
        }
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 nxvm_hardware_test_board_base_ie_delivered_is(const x86_core_base_cpu_diagnostic *diagnostic,
    lib_u32 mask, lib_u32 code)
{
    return !diagnostic->first_fault.valid &&
        diagnostic->last_delivered_exception.valid &&
        diagnostic->delivered_exception_count == 1u && (((diagnostic->last_delivered_exception.exception_mask) & (mask)) != 0u) &&
        diagnostic->last_delivered_exception.exception_code == code;
}

static lib_i32 nxvm_hardware_test_board_base_ie_delivery_state_equal(const x86_core_base_cpu_debug_cpu_snapshot *before, const x86_core_base_cpu_debug_cpu_snapshot *after)
{
    return before->eip == after->eip &&
        before->esp == after->esp &&
        before->eflags == after->eflags &&
        lib_memory_compare(&before->cs, &after->cs,
            sizeof(before->cs)) == 0 &&
        lib_memory_compare(&before->ss, &after->ss,
            sizeof(before->ss)) == 0;
}

static lib_i32 nxvm_hardware_test_board_base_ie_test_fault_delivery(lib_u32 mask, lib_u8 vector,
    lib_u32 code, lib_i32 user_source)
{
    nxvm_hardware_test_board_base_interrupt_entry_machine state;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_u32 frame[4] = {0u, 0u, 0u, 0u};
    lib_u8 access_before = 0u;
    lib_u8 access_after = 0u;
    static const lib_u8 gp_code[] = {0x0fu,0x01u,0xf0u};
    static const lib_u8 np_code[] = {0xb8u,0x18u,0,0,0,0x8eu,0xd8u};
    static const lib_u8 ss_code[] = {0xb8u,0x18u,0,0,0,0x8eu,0xd0u};
    static const lib_u8 loop[] = {0xebu,0xfeu};
    static const lib_u8 halt[] = {0xf4u};
    lib_u8 ss_descriptor[] = {0xffu,0xffu,0,0,0,0x12u,0xcfu,0};
    const lib_u8 *program = mask == X86_CORE_BASE_VCPUINS_EXCEPT_GP ? gp_code :
        (mask == X86_CORE_BASE_VCPUINS_EXCEPT_NP ? np_code : ss_code);
    lib_size bytes = mask == X86_CORE_BASE_VCPUINS_EXCEPT_GP ? sizeof(gp_code) :
        (mask == X86_CORE_BASE_VCPUINS_EXCEPT_NP ? sizeof(np_code) : sizeof(ss_code));
    lib_u16 selector = user_source ? 0x000bu : 0x0008u;
    lib_i32 failed = !nxvm_hardware_test_board_base_ie_prepare(&state, NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_NONE,
        NXVM_HARDWARE_TEST_BOARD_BASE_IE_INTGATE_32);

    if (!failed) {
        if (user_source) failed |= !nxvm_hardware_test_board_base_ie_prepare_user_code(&state);
        if (!user_source) nxvm_hardware_test_board_base_composition_machine_fixture_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, 0x00000202u);
        if (mask == X86_CORE_BASE_VCPUINS_EXCEPT_SS || mask == X86_CORE_BASE_VCPUINS_EXCEPT_NP) {
            /* GDT already covers selector 18h. */
            failed |= !nxvm_hardware_test_board_base_ie_write(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_GDT_BASE + 24u, ss_descriptor,
                sizeof(ss_descriptor));
        }
    }
    if (!failed) {
        failed |= !nxvm_hardware_test_board_base_ie_install_gate(&state, vector, selector,
                (lib_u8)(0x80u | NXVM_HARDWARE_TEST_BOARD_BASE_IE_INTGATE_32)) ||
            !nxvm_hardware_test_board_base_ie_write(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_CODE_BASE, program, bytes) ||
            !nxvm_hardware_test_board_base_ie_write(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_CODE_BASE + NXVM_HARDWARE_TEST_BOARD_BASE_IE_HANDLER_OFFSET,
                user_source ? loop : halt, user_source ? sizeof(loop) :
                sizeof(halt)) || !nxvm_hardware_test_board_base_ie_read(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_GDT_BASE + 13u,
                &access_before, sizeof(access_before)) || !(user_source ?
                nxvm_hardware_test_board_base_ie_run_budget(&state, 0, &after, &diagnostic) : nxvm_hardware_test_board_base_ie_run(&state,
                0, &after, &diagnostic)) || !nxvm_hardware_test_board_base_ie_delivered_is(&diagnostic, mask,
                code) || after.cs.selector != selector ||
            after.esp != NXVM_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE - 16u ||
            !nxvm_hardware_test_board_base_ie_read(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE - 16u, frame, sizeof(frame)) ||
            frame[0] != code || frame[1] != diagnostic.last_delivered_exception.point.eip ||
            frame[2] != selector || frame[3] != (user_source ? 0x00010302u :
                0x00010202u) ||
            !nxvm_hardware_test_board_base_ie_read(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_GDT_BASE + 13u, &access_after,
                sizeof(access_after)) || access_after != (lib_u8)(access_before | 1u);
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 nxvm_hardware_test_board_base_ie_test_software_gate_dpl_fault_delivery(void)
{
    nxvm_hardware_test_board_base_interrupt_entry_machine state;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_u32 frame[4] = {0u,0u,0u,0u};
    static const lib_u8 code[] = {0xcdu,NXVM_HARDWARE_TEST_BOARD_BASE_IE_VECTOR};
    lib_i32 failed = !nxvm_hardware_test_board_base_ie_prepare(&state, NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_NONE,
        NXVM_HARDWARE_TEST_BOARD_BASE_IE_INTGATE_32);

    if (!failed) {
        nxvm_hardware_test_board_base_composition_machine_fixture_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, 0x00000202u);
        failed |= !nxvm_hardware_test_board_base_ie_install_gate(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_VECTOR, 0x0008u, 0x80u) ||
            !nxvm_hardware_test_board_base_ie_install_gate(&state, 0x0du, 0x0008u,
                (lib_u8)(0x80u | NXVM_HARDWARE_TEST_BOARD_BASE_IE_INTGATE_32)) ||
            !nxvm_hardware_test_board_base_ie_write(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_CODE_BASE, code, sizeof(code)) ||
            !nxvm_hardware_test_board_base_ie_write(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_CODE_BASE + NXVM_HARDWARE_TEST_BOARD_BASE_IE_HANDLER_OFFSET,
                (const lib_u8[]){0xf4u}, 1u) || !nxvm_hardware_test_board_base_ie_run(&state, 0, &after,
                &diagnostic) || !nxvm_hardware_test_board_base_ie_delivered_is(&diagnostic,
                X86_CORE_BASE_VCPUINS_EXCEPT_GP, NXVM_HARDWARE_TEST_BOARD_BASE_IE_VECTOR * 8u + 2u) ||
            after.cs.selector != 0x0008u ||
            after.esp != NXVM_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE - 16u ||
            !nxvm_hardware_test_board_base_ie_read(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE - 16u, frame, sizeof(frame)) ||
            frame[0] != NXVM_HARDWARE_TEST_BOARD_BASE_IE_VECTOR * 8u + 2u || frame[1] != 0u ||
            frame[2] != 0x0008u || frame[3] != 0x00010202u;
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 nxvm_hardware_test_board_base_ie_test_fault_delivery_failure(
    nxvm_hardware_test_board_base_interrupt_entry_delivery_failure failure)
{
    nxvm_hardware_test_board_base_interrupt_entry_machine state;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_cpu_debug_cpu_snapshot before = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_u8 access_before = 0u;
    lib_u8 access_after = 0u;
    lib_u32 stack_before[4] = {0u,0u,0u,0u};
    lib_u32 stack_after[4] = {0u,0u,0u,0u};
    lib_u8 not_present_access = 0x7au;
    static const lib_u8 code[] = {0x0fu,0x01u,0xf0u};
    lib_u8 gate_access = (lib_u8)(0x80u | NXVM_HARDWARE_TEST_BOARD_BASE_IE_INTGATE_32);
    lib_i32 failed = !nxvm_hardware_test_board_base_ie_prepare(&state, NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_NONE,
        NXVM_HARDWARE_TEST_BOARD_BASE_IE_INTGATE_32);

    if (!failed) {
        if (failure == NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_DELIVERY_INVALID_GATE) gate_access = 0x80u;
        if (failure == NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_DELIVERY_NONPRESENT_GATE)
            gate_access = NXVM_HARDWARE_TEST_BOARD_BASE_IE_INTGATE_32;
        failed |= !nxvm_hardware_test_board_base_ie_prepare_user_code(&state) ||
            !nxvm_hardware_test_board_base_ie_install_gate(&state, 0x0du, 0x000bu, gate_access) ||
            !nxvm_hardware_test_board_base_ie_write(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_CODE_BASE, code, sizeof(code));
        if (!failed && failure == NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_DELIVERY_TARGET_NOT_PRESENT) {
            failed |= !nxvm_hardware_test_board_base_ie_write(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_GDT_BASE + 13u, &not_present_access,
                sizeof(not_present_access));
        }
        if (!failed && failure == NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_DELIVERY_STACK_LIMIT)
            failed |= !nxvm_hardware_test_board_base_ie_set_stack_limit(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE - 2u);
    }
    if (!failed) {
        before = nxvm_hardware_test_board_base_composition_capture_cpu(state.machine);
        failed |= !nxvm_hardware_test_board_base_ie_read(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_GDT_BASE + 13u, &access_before,
            sizeof(access_before)) || !nxvm_hardware_test_board_base_ie_read(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE - 16u,
            stack_before, sizeof(stack_before)) || !nxvm_hardware_test_board_base_ie_run_budget(&state, 1, &after,
            &diagnostic) || diagnostic.first_fault.valid ||
            !diagnostic.last_delivered_exception.valid ||
            !(((diagnostic.last_delivered_exception.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN)) != 0u) ||
            !nxvm_hardware_test_board_base_ie_read(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_GDT_BASE + 13u, &access_after,
                sizeof(access_after)) || !nxvm_hardware_test_board_base_ie_read(&state, NXVM_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE - 16u,
                stack_after, sizeof(stack_after)) ||
            !nxvm_hardware_test_board_base_ie_delivery_state_equal(&before, &after) ||
            access_after != access_before || lib_memory_compare(stack_before, stack_after,
                sizeof(stack_before)) != 0;
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

int main(void)
{
    lib_i32 failed = !nxvm_hardware_test_board_base_ie_test_success(NXVM_HARDWARE_TEST_BOARD_BASE_IE_INTGATE_32, 0) ||
        !nxvm_hardware_test_board_base_ie_test_success(NXVM_HARDWARE_TEST_BOARD_BASE_IE_TRAPGATE_32, 1) ||
        !nxvm_hardware_test_board_base_ie_test_prefix_keeps_gate_width() ||
        !nxvm_hardware_test_board_base_ie_test_failure(NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_IDT_LIMIT) ||
        !nxvm_hardware_test_board_base_ie_test_failure(NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_GATE_TYPE) ||
        !nxvm_hardware_test_board_base_ie_test_failure(NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_GATE_DPL) ||
        !nxvm_hardware_test_board_base_ie_test_failure(NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_GATE_NOT_PRESENT) ||
        !nxvm_hardware_test_board_base_ie_test_failure(NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_CODE_TYPE) ||
        !nxvm_hardware_test_board_base_ie_test_failure(NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_CODE_NOT_PRESENT) ||
        !nxvm_hardware_test_board_base_ie_test_failure(NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_CODE_LIMIT) ||
        !nxvm_hardware_test_board_base_ie_test_failure(NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_STACK_LIMIT) ||
        !nxvm_hardware_test_board_base_ie_test_software_frontends() ||
        !nxvm_hardware_test_board_base_ie_test_external_origin(0, 0) || !nxvm_hardware_test_board_base_ie_test_external_origin(1, 0) ||
        !nxvm_hardware_test_board_base_ie_test_external_origin(0, 1) || !nxvm_hardware_test_board_base_ie_test_external_origin(1, 1);

    failed |= !nxvm_hardware_test_board_base_ie_test_fault_delivery(X86_CORE_BASE_VCPUINS_EXCEPT_GP, 0x0du, 0u, 1);
    failed |= !nxvm_hardware_test_board_base_ie_test_fault_delivery(X86_CORE_BASE_VCPUINS_EXCEPT_NP, 0x0bu, 0x0018u, 0);
    failed |= !nxvm_hardware_test_board_base_ie_test_fault_delivery(X86_CORE_BASE_VCPUINS_EXCEPT_SS, 0x0cu, 0x0018u, 0);
    failed |= !nxvm_hardware_test_board_base_ie_test_software_gate_dpl_fault_delivery();
    failed |= !nxvm_hardware_test_board_base_ie_test_fault_delivery_failure(
        NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_DELIVERY_INVALID_GATE);
    failed |= !nxvm_hardware_test_board_base_ie_test_fault_delivery_failure(
        NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_DELIVERY_NONPRESENT_GATE);
    failed |= !nxvm_hardware_test_board_base_ie_test_fault_delivery_failure(
        NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_DELIVERY_TARGET_NOT_PRESENT);
    failed |= !nxvm_hardware_test_board_base_ie_test_fault_delivery_failure(
        NXVM_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_DELIVERY_STACK_LIMIT);

    if (failed) return 1;
    lib_c_printf("M5::INTERRUPT-ENTRY:OK\n");
    lib_c_printf("SAME-CPL-ERROR-DELIVERY:OK\n");
    lib_c_printf("INT-ENTRY:OK\n");
    return 0;
}
