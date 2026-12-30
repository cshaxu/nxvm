#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"
#include "pic_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "board_board_fixture_interface.h"
#include "support/instruction_fixture.h"

static lib_i32 ibmpc_hardware_test_board_base_sreg_mov_patch(ibmpc_hardware_test_board_base_support_instruction *state,
    x86_core_base_cpu_debug_register register_id, lib_u32 value)
{
    x86_core_base_cpu_debug_register_patch patch = {0};
    patch.mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(register_id);
    patch.values[register_id] = value;
    return x86_core_base_machine_debug_patch_registers(state->machine, &patch) == LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_sreg_mov_capture(ibmpc_hardware_test_board_base_support_instruction *state,
    x86_core_base_cpu_debug_cpu_snapshot *snapshot)
{
    return x86_core_base_machine_debug_capture_cpu_snapshot(state->machine,
        X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, snapshot) == LIB_STATUS_OK;
}

static const x86_core_base_cpu_debug_segment_snapshot *ibmpc_hardware_test_board_base_sreg_mov_sreg(
    const x86_core_base_cpu_debug_cpu_snapshot *cpu, lib_u8 index)
{
    switch (index) {
    case 0u: return &cpu->es;
    case 2u: return &cpu->ss;
    case 3u: return &cpu->ds;
    case 4u: return &cpu->fs;
    default: return &cpu->gs;
    }
}

static lib_i32 ibmpc_hardware_test_board_base_sreg_mov_boot_protected(ibmpc_hardware_test_board_base_support_instruction *state)
{
    static const lib_u8 pointer[] = {0x3fu, 0, 0, 0x03u, 0, 0};
    static const lib_u8 gdt[] = {
        0, 0, 0, 0, 0, 0, 0, 0,
        0xffu, 0xffu, 0, 0x20u, 0, 0x9au, 0, 0,
        0xffu, 0xffu, 0, 0x30u, 0, 0x92u, 0, 0,
        0xffu, 0xffu, 0, 0x30u, 0, 0x12u, 0, 0,
        0xffu, 0xffu, 0, 0x30u, 0, 0x98u, 0, 0,
        0xffu, 0xffu, 0, 0x50u, 0, 0x92u, 0, 0,
        0xffu, 0xffu, 0, 0x50u, 0, 0x92u, 0, 0,
        0x0fu, 0, 0, 0x50u, 0, 0x92u, 0, 0
    };
    static const lib_u8 boot[] = {
        0x0fu, 0x01u, 0x16u, 0, 1u,
        0xb8u, 1u, 0, 0x0fu, 0x01u, 0xf0u,
        0xb8u, 0x10u, 0, 0x8eu, 0xd8u, 0x8eu, 0xc0u,
        0x8eu, 0xd0u, 0xbcu, 0, 0x80u,
        0xeau, 0, 0, 8u, 0
    };
    x86_core_base_machine_run_result result;

    return x86_core_base_machine_memory_write(state->machine, 0x100u, pointer,
            sizeof(pointer)) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(state->machine, 0x300u, gdt,
            sizeof(gdt)) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(state->machine, 0, boot,
            sizeof(boot)) == LIB_STATUS_OK &&
        x86_core_base_machine_run(state->machine, (x86_core_base_machine_run_budget){9u, 0u},
            &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET && result.executed == 9u;
}

static lib_i32 ibmpc_hardware_test_board_base_sreg_mov_expect_fault(ibmpc_hardware_test_board_base_support_instruction *state,
    const lib_u8 *code, lib_size size)
{
    x86_core_base_cpu_debug_cpu_snapshot before = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    x86_core_base_machine_run_result result;

    if (!ibmpc_hardware_test_board_base_sreg_mov_capture(state, &before) ||
        !ibmpc_hardware_test_board_base_sreg_mov_patch(state, X86_CORE_BASE_CPU_DEBUG_EIP, 0u) ||
        x86_core_base_machine_memory_write(state->machine, 0x2000u, code, size) !=
            LIB_STATUS_OK ||
        !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(x86_core_base_machine_run(state->machine,
            (x86_core_base_machine_run_budget){1u,0u}, &result), &result) ||
        !ibmpc_hardware_test_board_base_sreg_mov_capture(state, &after)) return 0;

    return after.eip == 0u && before.esp == after.esp &&
        before.eflags == after.eflags &&
        lib_memory_compare(&before.es, &after.es, sizeof(before.es)) == 0 &&
        lib_memory_compare(&before.ds, &after.ds, sizeof(before.ds)) == 0 &&
        lib_memory_compare(&before.ss, &after.ss, sizeof(before.ss)) == 0 &&
        lib_memory_compare(&before.fs, &after.fs, sizeof(before.fs)) == 0 &&
        lib_memory_compare(&before.gs, &after.gs, sizeof(before.gs)) == 0;
}

static lib_i32 ibmpc_hardware_test_board_base_sreg_mov_test_protected_faults(void)
{
    static const lib_u16 selectors[] = {0u, 0x18u, 0x20u, 0x2bu};
    static const lib_u8 load_limit[] = {0x8eu, 0x1eu, 0x10u, 0};
    static const lib_u8 store_limit[] = {0x8cu, 0x06u, 0x10u, 0};
    lib_u8 form;

    for (form = 0u; form != 6u; ++form) {
        ibmpc_hardware_test_board_base_support_instruction state;
        lib_u16 image = 0xbe5au;
        x86_core_base_machine_run_result result;
        lib_i32 passed = ibmpc_hardware_test_board_base_support_instruction_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state) &&
            ibmpc_hardware_test_board_base_sreg_mov_boot_protected(&state);
        if (passed && form < 4u) {
            const lib_u8 code[] = {0x8eu, form == 0u ? 0xd0u : 0xd8u};
            passed = ibmpc_hardware_test_board_base_sreg_mov_patch(&state, X86_CORE_BASE_CPU_DEBUG_EAX,
                0xaabb0000u | selectors[form]) &&
                x86_core_base_machine_memory_write(state.machine, 0x3010u, &image,
                    sizeof(image)) == LIB_STATUS_OK &&
                ibmpc_hardware_test_board_base_sreg_mov_expect_fault(&state, code, sizeof(code));
        } else if (passed) {
            const lib_u8 *code = form == 4u ? load_limit : store_limit;
            const x86_core_base_cpu_debug_register_patch registers = {
                .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EAX) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP),
                .values = {[X86_CORE_BASE_CPU_DEBUG_EAX] = 0xaabb0038u}
            };
            passed = x86_core_base_machine_debug_patch_registers(state.machine,
                &registers) == LIB_STATUS_OK &&
                x86_core_base_machine_memory_write(state.machine, 0x2000u,
                    (const lib_u8[]){0x8eu,0xd8u}, 2u) == LIB_STATUS_OK &&
                x86_core_base_machine_run(state.machine,
                    (x86_core_base_machine_run_budget){1u,0u}, &result) == LIB_STATUS_OK &&
                result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET &&
                x86_core_base_machine_memory_write(state.machine, 0x5010u, &image,
                    sizeof(image)) == LIB_STATUS_OK &&
                ibmpc_hardware_test_board_base_sreg_mov_expect_fault(&state, code, 4u);
        }
        x86_core_base_machine_destroy(state.machine);
        if (!passed) {
            lib_c_fprintf(lib_c_stderr, "SREG-MOV protected fault form=%u\n",
                (unsigned)form);
            return 0;
        }
    }
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_sreg_mov_test_irq_shadow(void)
{
    static const lib_u8 modrms[] = {0xd0u, 0xd8u, 0xe0u};
    static const lib_u8 hlt = 0xf4u;
    lib_u8 form;

    for (form = 0u; form != sizeof(modrms); ++form) {
        ibmpc_hardware_test_board_base_support_instruction state;
        ibmpc_hardware_board_base_pic_irq_source *source = LIB_NULL;
        x86_core_base_machine_run_result result;
        x86_core_base_cpu_debug_cpu_snapshot after = {0};
        lib_u16 offset = 0x0100u;
        lib_u16 segment = 0u;
        lib_u16 frame_ip = 0u;
        lib_u8 code[] = {0x8eu, modrms[form], 0x90u};
        lib_u16 expected_ip = form == 0u ? 3u : 2u;
        lib_u8 target = form == 0u ? 2u : form == 1u ? 3u : 4u;
        lib_i32 failed = !ibmpc_hardware_test_board_base_support_instruction_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

        if (!failed) {
            failed |= x86_core_base_machine_memory_write(state.machine,
                0u, code, sizeof(code)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(state.machine, 0x80u, &offset,
                    sizeof(offset)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(state.machine, 0x82u, &segment,
                    sizeof(segment)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(state.machine, 0x100u, &hlt,
                    sizeof(hlt)) != LIB_STATUS_OK;
        }
        if (!failed) {
            const x86_core_base_cpu_debug_register_patch registers = {
                .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EAX) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ECX) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDX) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EBX) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EBP) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESI) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDI) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_FS) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_GS),
                .values = {
                    [X86_CORE_BASE_CPU_DEBUG_EAX] = 0xaabb2000u,
                    [X86_CORE_BASE_CPU_DEBUG_ECX] = 0x11225566u,
                    [X86_CORE_BASE_CPU_DEBUG_EDX] = 0x778899aau,
                    [X86_CORE_BASE_CPU_DEBUG_EBX] = 0xbbccddeeu,
                    [X86_CORE_BASE_CPU_DEBUG_ESP] = 0x8000u,
                    [X86_CORE_BASE_CPU_DEBUG_EBP] = 0x120u,
                    [X86_CORE_BASE_CPU_DEBUG_ESI] = 0x10u,
                    [X86_CORE_BASE_CPU_DEBUG_EDI] = 0x20u,
                    [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = 0x241u,
                    [X86_CORE_BASE_CPU_DEBUG_ES] = 0x1111u,
                    [X86_CORE_BASE_CPU_DEBUG_SS] = 0x2222u,
                    [X86_CORE_BASE_CPU_DEBUG_DS] = 0x3333u,
                    [X86_CORE_BASE_CPU_DEBUG_FS] = 0x4444u,
                    [X86_CORE_BASE_CPU_DEBUG_GS] = 0x5555u
                }
            };
            failed |= x86_core_base_machine_debug_patch_registers(state.machine,
                &registers) != LIB_STATUS_OK;
        }
        if (!failed) {
            lib_memory_set(&source, 0, sizeof(source));
            ibmpc_hardware_test_board_base_pic_program_vector(state.board->shared_pic_master, 0x20u);
            ibmpc_hardware_test_board_base_pic_bind_source(&source,
                state.board->shared_pic_master,
                state.board->shared_pic_slave, 0u);
            ibmpc_hardware_board_base_pic_irq_source_assert(source);
            failed |= x86_core_base_machine_run(state.machine,
                (x86_core_base_machine_run_budget){form == 0u ? 3u : 2u, 0u},
                &result) != LIB_STATUS_OK ||
                result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
                !ibmpc_hardware_test_board_base_sreg_mov_capture(&state, &after) ||
                x86_core_base_machine_memory_read(state.machine,
                after.ss.base + (lib_u16)after.esp, &frame_ip,
                sizeof(frame_ip)) != LIB_STATUS_OK ||
                after.eip != 0x101u || frame_ip != expected_ip ||
                !(((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0bu)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u))) != 0u) ||
                (((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0au)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(0u))) != 0u) ||
                ibmpc_hardware_test_board_base_sreg_mov_sreg(&after, target)->selector != 0x2000u;
            ibmpc_hardware_board_base_pic_irq_source_deassert(source);
        }
        x86_core_base_machine_destroy(state.machine);
        if (failed) return 0;
    }
    return 1;
}

lib_i32 main(void)
{
    if (!ibmpc_hardware_test_board_base_sreg_mov_test_protected_faults()) return 1;
    if (!ibmpc_hardware_test_board_base_sreg_mov_test_irq_shadow()) return 1;
    lib_c_printf("SREG-MOV-BOARD:OK\n");
    return 0;
}
