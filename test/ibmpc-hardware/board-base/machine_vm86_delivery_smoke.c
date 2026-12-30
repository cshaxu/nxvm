#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
#include "pic_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "lib/types/memory_interface.h"

#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "composition/debug_fixture.h"
#include "board_board_fixture_interface.h"

#define IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_GDT_BASE 0x0300u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_IDT_BASE 0x0400u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_TSS_BASE 0x0600u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_HANDLER_BASE 0x2100u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_STACK_TOP 0x9000u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_PAGE_DIRECTORY 0xa000u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_PAGE_TABLE 0xb000u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_PAGE_FLAGS 0x00000007u

typedef struct ibmpc_hardware_test_board_base_vm86_delivery_state { x86_core_base_machine_context *machine;
    ibmpc_hardware_board_base_state *board; } ibmpc_hardware_test_board_base_vm86_delivery_state;

static lib_i32 ibmpc_hardware_test_board_base_vm86_delivery_write_u32(x86_core_base_machine_context *machine,
    lib_u32 address, lib_u32 value)
{
    return x86_core_base_machine_memory_write(machine, address, &value, sizeof(value)) ==
        LIB_STATUS_OK;
}
static lib_i32 ibmpc_hardware_test_board_base_vm86_delivery_prepare(ibmpc_hardware_test_board_base_vm86_delivery_state *state, lib_u8 vector)
{
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = 0x100000u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
        .clock_plan.dma = { 1u, 1000000u, 0u },
        .clock_plan.pit = { 1u, 1000000u, 0u },
        .clock_plan.rtc = { 1u, 1000000u, 0u },
        .clock_plan.vadp = { 1u, 1000000u, 0u },
        .clock_plan.kbc = { 1u, 1000000u, 0u },
        .clock_plan.provider = { 1u, 1000000u, 0u }
    };
    static const lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0, 0xffu,0xffu,0,0x20u,0,0x9au,0x40u,0,
        0xffu,0xffu,0,0,0,0x92u,0xcfu,0, 0x67u,0,0,0x06u,0,0x89u,0,0
    };
    lib_u8 idt[0x108u] = {0u};
    lib_u8 tss[12u] = {0u};
    lib_u32 esp0 = IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_STACK_TOP;
    lib_u16 ss0 = 0x0010u;


    lib_memory_set(state, 0, sizeof(*state));
    idt[vector * 8u] = 0u; idt[vector * 8u + 1u] = 0x01u;
    idt[vector * 8u + 2u] = 0x08u; idt[vector * 8u + 5u] = 0x8eu;
    idt[8u] = 0u; idt[9u] = 0x01u; idt[10u] = 0x08u; idt[13u] = 0x8eu;
    lib_memory_copy(&tss[4u], &esp0, sizeof(esp0)); lib_memory_copy(&tss[8u], &ss0, sizeof(ss0));
    static const lib_u8 pointers[] = {0x1fu,0,0,3,0,0, 0x07u,1,0,4,0,0};
    static const lib_u8 setup[] = {
        0x0fu,0x01u,0x16u,0,1, 0x0fu,0x01u,0x1eu,6,1,
        0xb8u,1,0, 0x0fu,0x01u,0xf0u, 0xb8u,0x10u,0,
        0x8eu,0xd8u, 0x8eu,0xc0u, 0x8eu,0xd0u,
        0xbcu,0,0x80u, 0xeau,0,4,8,0
    };
    static const lib_u8 transfer[] = {0x66u,0xb8u,0x18u,0,0x0fu,0,0xd8u,0xcfu};
    const lib_u32 frame[] = {
        0u,0x200u,X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF,
        0x1234u,0x300u,0x500u,0x400u,0x600u,0x700u
    };
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP),
        .values = {[X86_CORE_BASE_CPU_DEBUG_EIP] = 0x700u}
    };
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_debug_cpu_snapshot snapshot;
    if (ibmpc_hardware_board_base_create(&config, &state->machine, &state->board) != LIB_STATUS_OK ||
        !ibmpc_hardware_test_board_base_machine_fixture_bind_freeze_reset(state->machine, LIB_NULL, LIB_NULL) ||
        x86_core_base_machine_memory_write(state->machine, IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_GDT_BASE, gdt, sizeof(gdt)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_IDT_BASE, idt, sizeof(idt)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_TSS_BASE, tss, sizeof(tss)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_HANDLER_BASE,
            (const lib_u8[]){0xf4u}, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, 0x100u, pointers, sizeof(pointers)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, 0x700u, setup, sizeof(setup)) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_patch_registers(state->machine, &entry) != LIB_STATUS_OK ||
        x86_core_base_machine_run(state->machine, (x86_core_base_machine_run_budget){10u,0u}, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 10u ||
        x86_core_base_machine_memory_write(state->machine, 0x2400u, transfer, sizeof(transfer)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, 0x8000u, frame, sizeof(frame)) != LIB_STATUS_OK ||
        x86_core_base_machine_run(state->machine, (x86_core_base_machine_run_budget){3u,0u}, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 3u) return 0;
    ibmpc_hardware_test_board_base_composition_machine_fixture_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF);
    snapshot = ibmpc_hardware_test_board_base_composition_capture_cpu(state->machine);
    return snapshot.eip == 0u && snapshot.cs.selector == 0x200u &&
        snapshot.ss.selector == 0x300u && snapshot.esp == 0x1234u &&
        (snapshot.eflags & X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM) != 0u &&
        snapshot.tr.selector == 0x18u && snapshot.tr.type == 0x0bu &&
        snapshot.tr.base == IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_TSS_BASE && snapshot.tr.limit == 0x67u;
}

static lib_i32 ibmpc_hardware_test_board_base_vm86_delivery_fault(lib_u8 vector, const lib_u8 *code,
    lib_size bytes, lib_i32 error_frame)
{
    ibmpc_hardware_test_board_base_vm86_delivery_state state; x86_core_base_machine_run_result result; x86_core_base_cpu_diagnostic diagnostic;
    lib_u32 frame[10u] = {0u}; lib_i32 failed = !ibmpc_hardware_test_board_base_vm86_delivery_prepare(&state, vector);
    if (!failed && vector == 7u) ibmpc_hardware_test_board_base_composition_machine_fixture_write_register(state.machine,
        X86_CORE_BASE_CPU_DEBUG_CR0, ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).cr0 | 4u);
    if (!failed) failed |= x86_core_base_machine_memory_write(state.machine, 0x2000u, code, bytes) != LIB_STATUS_OK ||
        ibmpc_hardware_test_board_base_composition_machine_fixture_run_after_delivery(state.machine, (x86_core_base_machine_run_budget){8u,0u}, &result) != LIB_STATUS_OK ||
        x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) != LIB_STATUS_OK ||
        diagnostic.last_delivered_exception.exception_mask != (1u << vector) ||
        (((ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).eflags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM)) != 0u) ||
        (((ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).eflags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF)) != 0u) ||
        (((ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).eflags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF)) != 0u) ||
        ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).cs.selector != 0x0008u ||
        ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).ss.selector != 0x0010u ||
        ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).eip != 0x101u ||
        ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).esp != IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_STACK_TOP - (error_frame ? 40u : 36u) ||
        x86_core_base_machine_memory_read(state.machine, IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_STACK_TOP - (error_frame ? 40u : 36u),
            (void *)frame, sizeof(frame)) != LIB_STATUS_OK || frame[0] != 0u ||
        frame[error_frame ? 1u : 0u] != 0u || frame[error_frame ? 2u : 1u] != 0x0200u ||
        frame[error_frame ? 3u : 2u] != (X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF |
            0x00010000u) ||
        frame[error_frame ? 4u : 3u] != 0x1234u || frame[error_frame ? 5u : 4u] != 0x0300u ||
        frame[error_frame ? 6u : 5u] != 0x0500u || frame[error_frame ? 7u : 6u] != 0x0400u ||
        frame[error_frame ? 8u : 7u] != 0x0600u || frame[error_frame ? 9u : 8u] != 0x0700u;
    x86_core_base_machine_destroy(state.machine); return !failed;
}
static lib_i32 ibmpc_hardware_test_board_base_vm86_delivery_debug_tf(void)
{
    ibmpc_hardware_test_board_base_vm86_delivery_state state; x86_core_base_machine_run_result result; x86_core_base_cpu_diagnostic diagnostic;
    lib_u32 frame[9u] = {0u}; lib_i32 failed = !ibmpc_hardware_test_board_base_vm86_delivery_prepare(&state, 1u);
    if (!failed) {
        ibmpc_hardware_test_board_base_composition_machine_fixture_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
            ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).eflags | X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF);
        failed |= x86_core_base_machine_memory_write(state.machine, 0x2000u,
            (const lib_u8[]){0x90u}, 1u) != LIB_STATUS_OK ||
            ibmpc_hardware_test_board_base_composition_machine_fixture_run_after_delivery(state.machine, (x86_core_base_machine_run_budget){4u,0u}, &result) != LIB_STATUS_OK ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) != LIB_STATUS_OK ||
            (((ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).eflags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM)) != 0u) ||
            (((ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).eflags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF)) != 0u) ||
            (((ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).eflags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF)) != 0u) ||
            ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).eip != 0x101u ||
            x86_core_base_machine_memory_read(state.machine, IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_STACK_TOP - 36u,
                (void *)frame, sizeof(frame)) != LIB_STATUS_OK || frame[0] != 1u ||
            frame[2u] != (X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF);
    }
    x86_core_base_machine_destroy(state.machine); return !failed;
}
static lib_i32 ibmpc_hardware_test_board_base_vm86_delivery_irq0(void)
{
    ibmpc_hardware_test_board_base_vm86_delivery_state state; ibmpc_hardware_board_base_pic_irq_source *irq = LIB_NULL; x86_core_base_machine_run_result result;
    x86_core_base_cpu_diagnostic diagnostic; lib_u32 frame[9u] = {0u}; lib_i32 failed = !ibmpc_hardware_test_board_base_vm86_delivery_prepare(&state, 0x20u);
    if (!failed) {
        failed |= x86_core_base_machine_memory_write(state.machine, 0x2000u,
            (const lib_u8[]){0x90u,0xf4u}, 2u) != LIB_STATUS_OK;
        lib_memory_set(&irq, 0, sizeof(irq)); ibmpc_hardware_test_board_base_pic_program_vector(state.board->shared_pic_master, 0x20u);
        ibmpc_hardware_test_board_base_pic_bind_source(&irq, state.board->shared_pic_master,
            state.board->shared_pic_slave, 0u); ibmpc_hardware_board_base_pic_irq_source_assert(irq);
        failed |= ibmpc_hardware_test_board_base_composition_machine_fixture_run_after_delivery(state.machine, (x86_core_base_machine_run_budget){4u,0u}, &result) != LIB_STATUS_OK ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) != LIB_STATUS_OK || diagnostic.first_fault.valid ||
            ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).eip != 0x101u ||
            ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).esp != IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_STACK_TOP - 36u ||
            (((ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).eflags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM)) != 0u) ||
            (((ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).eflags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF)) != 0u) ||
            (((ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).eflags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF)) != 0u) ||
            ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).cs.selector != 0x0008u ||
            ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).ss.selector != 0x0010u ||
            !(((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0bu)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u))) != 0u) ||
            (((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0au)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(0u))) != 0u) ||
            x86_core_base_machine_memory_read(state.machine, IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_STACK_TOP - 36u,
                (void *)frame, sizeof(frame)) != LIB_STATUS_OK || frame[0] != 1u ||
            frame[1u] != 0x0200u || frame[2u] != (X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF) ||
            frame[3u] != 0x1234u || frame[4u] != 0x0300u || frame[5u] != 0x0500u ||
            frame[6u] != 0x0400u || frame[7u] != 0x0600u || frame[8u] != 0x0700u;
        ibmpc_hardware_board_base_pic_irq_source_deassert(irq);
    }
    x86_core_base_machine_destroy(state.machine); return !failed;
}
static lib_i32 ibmpc_hardware_test_board_base_vm86_delivery_irq0_iret_round_trip(void)
{
    ibmpc_hardware_test_board_base_vm86_delivery_state state;
    ibmpc_hardware_board_base_pic_irq_source *irq = LIB_NULL;
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_diagnostic diagnostic;
    lib_i32 failed = !ibmpc_hardware_test_board_base_vm86_delivery_prepare(&state, 0x20u);

    if (!failed) {
        failed |= x86_core_base_machine_memory_write(state.machine, 0x2000u,
            (const lib_u8[]){ 0x90u, 0x90u }, 2u) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(state.machine, IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_HANDLER_BASE,
                (const lib_u8[]){ 0xcfu }, 1u) != LIB_STATUS_OK;
        lib_memory_set(&irq, 0, sizeof(irq));
        ibmpc_hardware_test_board_base_pic_program_vector(state.board->shared_pic_master, 0x20u);
        ibmpc_hardware_test_board_base_pic_bind_source(&irq, state.board->shared_pic_master,
            state.board->shared_pic_slave, 0u);
        ibmpc_hardware_board_base_pic_irq_source_assert(irq);
        failed |= ibmpc_hardware_test_board_base_composition_machine_fixture_run_after_delivery(state.machine,
            (x86_core_base_machine_run_budget){ 3u, 0u }, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) != LIB_STATUS_OK ||
            diagnostic.first_fault.valid ||
            (ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).eflags & X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM) == 0u ||
            ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).eip != 2u ||
            ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).cs.selector != 0x0200u ||
            ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).ss.selector != 0x0300u ||
            ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).esp != 0x00001234u ||
            !(((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0bu)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u))) != 0u) ||
            (((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0au)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(0u))) != 0u);
        ibmpc_hardware_board_base_pic_irq_source_deassert(irq);
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_vm86_delivery_enable_paging(ibmpc_hardware_test_board_base_vm86_delivery_state *state,
    lib_u8 source_page_present)
{
    const lib_u32 page_entry = IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_PAGE_FLAGS;

    if (!(ibmpc_hardware_test_board_base_vm86_delivery_write_u32(state->machine, IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_PAGE_DIRECTORY,
            IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_PAGE_TABLE | IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_PAGE_FLAGS) &&
        ibmpc_hardware_test_board_base_vm86_delivery_write_u32(state->machine, IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_PAGE_TABLE,
            page_entry) &&
        ibmpc_hardware_test_board_base_vm86_delivery_write_u32(state->machine, IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_PAGE_TABLE + 2u * 4u,
            0x2000u | IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_PAGE_FLAGS) &&
        ibmpc_hardware_test_board_base_vm86_delivery_write_u32(state->machine, IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_PAGE_TABLE + 4u * 4u,
            source_page_present ? 0x4000u | IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_PAGE_FLAGS : 0u) &&
        ibmpc_hardware_test_board_base_vm86_delivery_write_u32(state->machine, IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_PAGE_TABLE + 8u * 4u,
            0x8000u | IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_PAGE_FLAGS) &&
        ibmpc_hardware_test_board_base_vm86_delivery_write_u32(state->machine, IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_PAGE_TABLE + 9u * 4u,
            0x9000u | IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_PAGE_FLAGS))) return 0;
    ibmpc_hardware_test_board_base_composition_machine_fixture_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_CR3, IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_PAGE_DIRECTORY);
    ibmpc_hardware_test_board_base_composition_machine_fixture_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_CR0,
        ibmpc_hardware_test_board_base_composition_capture_cpu(state->machine).cr0 | 0x80000000u);
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_vm86_delivery_paging_composition(void)
{
    static const lib_u8 ud[] = { 0x0fu, 0x0bu };
    static const lib_u8 nop[] = { 0x90u };
    ibmpc_hardware_test_board_base_vm86_delivery_state state;
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_diagnostic diagnostic;
    lib_u32 frame[10u] = { 0u };
    lib_i32 failed = !ibmpc_hardware_test_board_base_vm86_delivery_prepare(&state, 6u);

    if (!failed) {
        failed |= x86_core_base_machine_memory_write(state.machine, 0x2000u, ud,
                sizeof(ud)) != LIB_STATUS_OK ||
            !ibmpc_hardware_test_board_base_vm86_delivery_enable_paging(&state, LIB_TRUE) ||
            ibmpc_hardware_test_board_base_composition_machine_fixture_run_after_delivery(state.machine, (x86_core_base_machine_run_budget){ 8u, 0u },
                &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) !=
                LIB_STATUS_OK || diagnostic.first_fault.valid ||
            !diagnostic.last_delivered_exception.valid ||
            (diagnostic.last_delivered_exception.exception_mask & X86_CORE_BASE_VCPUINS_EXCEPT_UD) == 0u ||
            ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).eip != 0x101u ||
            ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).cr3 != IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_PAGE_DIRECTORY ||
            ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).esp != IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_STACK_TOP - 36u ||
            x86_core_base_machine_memory_read(state.machine, IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_STACK_TOP - 36u,
                (void *)frame, sizeof(frame)) != LIB_STATUS_OK ||
            frame[0] != 0u || frame[1] != 0x0200u || frame[2] !=
                (X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | 0x00010000u);
    }
    x86_core_base_machine_destroy(state.machine);
    if (failed) return 0;

    failed = !ibmpc_hardware_test_board_base_vm86_delivery_prepare(&state, 14u);
    if (!failed) {
        ibmpc_hardware_test_board_base_composition_machine_fixture_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_CS, 0x400u);
        failed |= x86_core_base_machine_memory_write(state.machine, 0x4000u, nop,
                sizeof(nop)) != LIB_STATUS_OK ||
            !ibmpc_hardware_test_board_base_vm86_delivery_enable_paging(&state, LIB_FALSE) ||
            ibmpc_hardware_test_board_base_composition_machine_fixture_run_after_delivery(state.machine, (x86_core_base_machine_run_budget){ 8u, 0u },
                &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) !=
                LIB_STATUS_OK || diagnostic.first_fault.valid ||
            !diagnostic.last_delivered_exception.valid || !(((diagnostic.last_delivered_exception.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_PF)) != 0u) || diagnostic.last_delivered_exception.
                exception_code != 4u || ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).cr2 !=
                0x4000u || ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).eip != 0x101u ||
            ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).esp != IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_STACK_TOP - 40u ||
            ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).cs.selector != 0x0008u ||
            ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).ss.selector != 0x0010u ||
            x86_core_base_machine_memory_read(state.machine,
                IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_STACK_TOP - 40u, (void *)frame,
                sizeof(frame)) != LIB_STATUS_OK || frame[0] != 4u ||
            frame[1] != 0u || frame[2] != 0x0400u || frame[3] !=
                (X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | 0x00010000u) || frame[4] != 0x1234u ||
            frame[5] != 0x0300u;
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}
lib_i32 main(void)
{
    static const lib_u8 ud[] = {0x0fu,0x0bu};
    static const lib_u8 gp[] = {0xfau};
    static const lib_u8 nm[] = {0xd8u,0xc0u};
    if (!ibmpc_hardware_test_board_base_vm86_delivery_fault(6u, ud, sizeof(ud), 0) ||
        !ibmpc_hardware_test_board_base_vm86_delivery_fault(13u, gp, sizeof(gp), 1) ||
        !ibmpc_hardware_test_board_base_vm86_delivery_fault(7u, nm, sizeof(nm), 0) || !ibmpc_hardware_test_board_base_vm86_delivery_debug_tf() ||
        !ibmpc_hardware_test_board_base_vm86_delivery_irq0() || !ibmpc_hardware_test_board_base_vm86_delivery_irq0_iret_round_trip() ||
        !ibmpc_hardware_test_board_base_vm86_delivery_paging_composition()) return 1;
    lib_c_printf("VM86-DELIVERY:OK\n");
    lib_c_printf("VM86:OK\n"); return 0;
}
