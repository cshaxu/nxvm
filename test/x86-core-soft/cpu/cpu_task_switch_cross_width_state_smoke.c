#include "lib/types/memory_interface.h"
#include "support/cpu_instruction_fixture.h"
#include "x86-core-soft/cpu/cpu_timing.h"
#include "lib/types/file_interface.h"

#define X86_CORE_SOFT_TEST_CPU_GDT_POINTER 0x0100u
#define X86_CORE_SOFT_TEST_CPU_GDT_BASE 0x0300u
#define X86_CORE_SOFT_TEST_CPU_IDT_BASE 0x0400u
#define X86_CORE_SOFT_TEST_CPU_TASK_A_BASE 0x0600u
#define X86_CORE_SOFT_TEST_CPU_TASK_B_BASE 0x0700u
#define X86_CORE_SOFT_TEST_CPU_KERNEL_BASE 0x2000u

typedef x86_core_soft_test_cpu_support_instruction_fixture x86_core_soft_test_cpu_task_switch_fixture;

typedef enum x86_core_soft_test_cpu_task_switch_case {
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_SUCCESS = 0,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_INVALID_SELECTOR,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_NOT_PRESENT,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_BUSY,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_SHORT_TSS,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_STACK_LIMIT,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_INDIRECT_SUCCESS,
    /* 80386 timing includer still uses these construction recipes. */
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_OPERAND32_SUCCESS,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_INDIRECT_OPERAND32_SUCCESS,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_INDIRECT_ADDRESS32_SUCCESS,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_INDIRECT_OPERAND_ADDRESS32_SUCCESS,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_IRQ_SUCCESS,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_LOCK_REJECT,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_CALL_SUCCESS,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_TASK_GATE_SUCCESS,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_IDT_TASK_GATE,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_NESTED_RETURN,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_LDT_SUCCESS,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_LDT_NOT_PRESENT
} x86_core_soft_test_cpu_task_switch_case;

static lib_i32 x86_core_soft_test_cpu_write_bytes(x86_core_soft_test_cpu_task_switch_fixture *fixture, lib_u32 address,
    const lib_u8 *bytes, lib_size count)
{
    if (address > sizeof(fixture->memory) || count > sizeof(fixture->memory) - address)
        return 0;
    lib_memory_copy(fixture->memory + address, bytes, count);
    return 1;
}

static lib_status x86_core_soft_test_cpu_task_switch_write(x86_core_soft_test_cpu_task_switch_fixture *fixture, lib_u32 address,
    const void *source, lib_size count)
{
    return x86_core_soft_test_cpu_write_bytes(fixture, address, source, count) ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}

static lib_status x86_core_soft_test_cpu_task_switch_read(x86_core_soft_test_cpu_task_switch_fixture *fixture, lib_u32 address,
    void *destination, lib_size count)
{
    if (address > sizeof(fixture->memory) || count > sizeof(fixture->memory) - address)
        return LIB_STATUS_IO_ERROR;
    lib_memory_copy(destination, fixture->memory + address, count);
    return LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_cpu_task_switch_prepare(x86_core_soft_test_cpu_task_switch_fixture *fixture,
    x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_prepare(fixture, profile);
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_task_switch_run(x86_core_soft_test_cpu_task_switch_fixture *fixture,
    const lib_u16 *task_clocks, lib_size task_count)
{
    lib_u32 instruction;
    lib_size task_index = 0u;

    for (instruction = 0u; instruction != 128u && !fixture->cpu.data.flagHalt &&
            !fixture->execution.stop_requested; ++instruction) {
        x86_core_soft_cpu_execution_refresh(&fixture->execution);
        if (fixture->execution.cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
            fixture->execution.instruction_task_switched) {
            lib_u64 ticks = 0u;

            if (task_index >= task_count ||
                !x86_core_soft_cpu_80486_nominal_instruction_cost(&fixture->execution, &ticks,
                    x86_core_soft_test_cpu_support_instruction_fixture_prefixes(&fixture->execution)) ||
                ticks != task_clocks[task_index]) {
                lib_c_printf("Task timing: transition=%u expected=%u actual=%llu\n",
                    (lib_u32)task_index, task_index < task_count ? task_clocks[task_index] : 0u,
                    ticks);
                return 0;
            }
            if (!fixture->execution.instruction_fault_delivered && fixture->instructions.data.except == 0u) {
                lib_bool modeled = LIB_FALSE;

                if (!x86_core_soft_cpu_80486_memory_penalty(&fixture->execution, &ticks, &modeled,
                    x86_core_soft_test_cpu_support_instruction_fixture_prefixes(&fixture->execution)) ||
                    ticks == 0u || !modeled) return 0;
            }
            ++task_index;
        }
    }
    return fixture->cpu.data.flagHalt && !fixture->execution.stop_requested &&
        (fixture->execution.cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX ||
            task_index == task_count);
}

static lib_i32 x86_core_soft_test_cpu_task_switch_install(x86_core_soft_test_cpu_task_switch_fixture *fixture,
    x86_core_soft_test_cpu_task_switch_case test_case)
{
    static const lib_u8 gdt_pointer[] = { 0x47u,0,0x00u,0x03u,0,0 };
    lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0,
        0xff,0xff,0,0x20,0,0x9a,0,0,
        0xff,0xff,0,0x30,0,0x92,0,0,
        0,0,0,0x30,0,0x92,0,0,
        0,0,0,0,0,0,0,0,
        0x2b,0,0,0x06,0,0x81,0,0,
        0x2b,0,0,0x07,0,0x81,0,0,
        0,0,0x30u,0,0,0x85u,0,0
    };
    static const lib_u8 real_code[] = {
        0x0f,0x01,0x16,0x00,0x01,
        0xb8,0x01,0x00,0x0f,0x01,0xf0,
        0xb8,0x28,0x00,0x0f,0x00,0xd8,
        0xb8,0x10,0x00,0x8e,0xd0,0xbc,0x00,0x80,
        0xea,0x00,0x00,0x08,0x00
    };
    static const lib_u8 real_code_with_ds[] = {
        0x0f,0x01,0x16,0x00,0x01,
        0xb8,0x01,0x00,0x0f,0x01,0xf0,
        0xb8,0x28,0x00,0x0f,0x00,0xd8,
        0xb8,0x10,0x00,0x8e,0xd0,0x8e,0xd8,0x8e,0xc0,0xbc,0x00,0x80,
        0xea,0x00,0x00,0x08,0x00
    };
    const lib_u8 *bootstrap_code = real_code;
    lib_size bootstrap_bytes = sizeof(real_code);
    lib_u8 kernel_code[] = {
        0xb8,0x11,0x11,0xea,0x00,0x00,0x30,0x00,0,0,0,0
    };
    static const lib_u8 indirect_pointer[] = { 0,0,0x30,0 };
    static const lib_u8 indirect_pointer32[] = { 0,0,0,0,0x30,0 };
    lib_u8 ldt[] = {
        0,0,0,0,0,0,0,0,
        0xff,0xff,0,0x20,0,0x9a,0,0,
        0xff,0xff,0,0x30,0,0x92,0,0
    };
    lib_u8 ldt_descriptor[] = {
        0x17u,0,0,0x09u,0,0x82u,0,0
    };
    lib_u8 task_b_state[] = {
        0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0,
        0x00,0x01, 0x02,0x00, 0x22,0x22, 0,0, 0,0, 0,0,
        0x00,0x80, 0,0, 0,0, 0,0,
        0x10,0x00, 0x08,0x00, 0x10,0x00, 0x10,0x00, 0,0
    };
    lib_u8 task_b_code[] = {
        0xb8,0x22,0x22,0xa3,0x00,0x00,0xf4
    };

    switch (test_case) {
    case X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_LOCK_REJECT:
        kernel_code[3] = 0xf0u;
        kernel_code[4] = 0xeau;
        kernel_code[5] = 0u;
        kernel_code[6] = 0u;
        kernel_code[7] = 0x30u;
        break;
    case X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_IRQ_SUCCESS:
        task_b_state[16] = 0x02u;
        task_b_state[17] = 0x02u;
        break;
    case X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_CALL_SUCCESS:
        kernel_code[3] = 0x9au;
        kernel_code[4] = 0u;
        kernel_code[5] = 0u;
        kernel_code[6] = 0x30u;
        kernel_code[7] = 0u;
        break;
    case X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_TASK_GATE_SUCCESS:
        kernel_code[3] = 0x9au;
        kernel_code[4] = 0u;
        kernel_code[5] = 0u;
        kernel_code[6] = 0x38u;
        kernel_code[7] = 0u;
        break;
    case X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_NESTED_RETURN:
        bootstrap_code = real_code_with_ds;
        bootstrap_bytes = sizeof(real_code_with_ds);
        kernel_code[3] = 0x9au;
        kernel_code[4] = 0u;
        kernel_code[5] = 0u;
        kernel_code[6] = 0x30u;
        kernel_code[7] = 0u;
        break;
    case X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_IDT_TASK_GATE:
        kernel_code[3] = 0xccu;
        break;
    case X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_LDT_SUCCESS:
    case X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_LDT_NOT_PRESENT:
        task_b_state[34] = 0x14u;
        task_b_state[36] = 0x0cu;
        task_b_state[38] = 0x14u;
        task_b_state[40] = 0x14u;
        task_b_state[42] = 0x40u;
        if (test_case == X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_LDT_NOT_PRESENT) {
            ldt_descriptor[5] = 0x02u;
        }
        break;
    case X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_INDIRECT_OPERAND_ADDRESS32_SUCCESS:
        bootstrap_code = real_code_with_ds;
        bootstrap_bytes = sizeof(real_code_with_ds);
        kernel_code[3] = 0x66u;
        kernel_code[4] = 0x67u;
        kernel_code[5] = 0xffu;
        kernel_code[6] = 0x2du;
        kernel_code[7] = 0x00u;
        kernel_code[8] = 0x22u;
        kernel_code[9] = 0u;
        kernel_code[10] = 0u;
        break;
    case X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_INDIRECT_ADDRESS32_SUCCESS:
        bootstrap_code = real_code_with_ds;
        bootstrap_bytes = sizeof(real_code_with_ds);
        kernel_code[3] = 0x67u;
        kernel_code[4] = 0xffu;
        kernel_code[5] = 0x2du;
        kernel_code[6] = 0x00u;
        kernel_code[7] = 0x22u;
        kernel_code[8] = 0u;
        kernel_code[9] = 0u;
        break;
    case X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_INDIRECT_OPERAND32_SUCCESS:
        bootstrap_code = real_code_with_ds;
        bootstrap_bytes = sizeof(real_code_with_ds);
        kernel_code[3] = 0x66u;
        kernel_code[4] = 0xffu;
        kernel_code[5] = 0x2eu;
        kernel_code[6] = 0x00u;
        kernel_code[7] = 0x22u;
        break;
    case X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_OPERAND32_SUCCESS:
        kernel_code[3] = 0x66u;
        kernel_code[4] = 0xeau;
        kernel_code[5] = 0u;
        kernel_code[6] = 0u;
        kernel_code[7] = 0u;
        kernel_code[8] = 0u;
        kernel_code[9] = 0x30u;
        kernel_code[10] = 0u;
        break;
    case X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_INDIRECT_SUCCESS:
        bootstrap_code = real_code_with_ds;
        bootstrap_bytes = sizeof(real_code_with_ds);
        kernel_code[3] = 0xffu;
        kernel_code[4] = 0x2eu;
        kernel_code[5] = 0x00u;
        kernel_code[6] = 0x22u;
        kernel_code[7] = 0x90u;
        break;
    case X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_INVALID_SELECTOR:
        kernel_code[6] = 0x40u;
        break;
    case X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_NOT_PRESENT:
        gdt[53] = 0x01u;
        break;
    case X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_BUSY:
        gdt[53] = 0x83u;
        break;
    case X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_SHORT_TSS:
        gdt[48] = 0x2au;
        break;
    case X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_STACK_LIMIT:
        task_b_state[26] = 0u;
        task_b_state[27] = 0u;
        task_b_state[34] = 0x18u;
        task_b_state[38] = 0x18u;
        task_b_state[40] = 0x18u;
        task_b_code[0] = 0x58u;
        task_b_code[1] = 0xf4u;
        break;
    default:
        break;
    }

    return x86_core_soft_test_cpu_write_bytes(fixture, X86_CORE_SOFT_TEST_CPU_GDT_POINTER, gdt_pointer,
            sizeof(gdt_pointer)) &&
        x86_core_soft_test_cpu_write_bytes(fixture, X86_CORE_SOFT_TEST_CPU_GDT_BASE, gdt, sizeof(gdt)) &&
        x86_core_soft_test_cpu_write_bytes(fixture, X86_CORE_SOFT_TEST_CPU_TASK_A_BASE, (const lib_u8[44]){0}, 44u) &&
        x86_core_soft_test_cpu_write_bytes(fixture, X86_CORE_SOFT_TEST_CPU_TASK_B_BASE, task_b_state,
            sizeof(task_b_state)) &&
        ((test_case != X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_LDT_SUCCESS &&
            test_case != X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_LDT_NOT_PRESENT) ||
            (x86_core_soft_test_cpu_write_bytes(fixture, X86_CORE_SOFT_TEST_CPU_GDT_BASE + 0x40u, ldt_descriptor,
                sizeof(ldt_descriptor)) && x86_core_soft_test_cpu_write_bytes(fixture,
                0x0900u, ldt, sizeof(ldt)))) &&
        x86_core_soft_test_cpu_write_bytes(fixture, 0u, bootstrap_code, bootstrap_bytes) &&
        x86_core_soft_test_cpu_write_bytes(fixture, X86_CORE_SOFT_TEST_CPU_KERNEL_BASE, kernel_code,
            sizeof(kernel_code)) &&
        (test_case != X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_INDIRECT_SUCCESS ||
            x86_core_soft_test_cpu_write_bytes(fixture, 0x5200u,
                indirect_pointer, sizeof(indirect_pointer))) &&
        (test_case != X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_INDIRECT_ADDRESS32_SUCCESS ||
            x86_core_soft_test_cpu_write_bytes(fixture, 0x5200u,
                indirect_pointer, sizeof(indirect_pointer))) &&
        (test_case != X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_INDIRECT_OPERAND32_SUCCESS ||
            x86_core_soft_test_cpu_write_bytes(fixture, 0x5200u,
                indirect_pointer32, sizeof(indirect_pointer32))) &&
        (test_case != X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_INDIRECT_OPERAND_ADDRESS32_SUCCESS ||
            x86_core_soft_test_cpu_write_bytes(fixture, 0x5200u,
                indirect_pointer32, sizeof(indirect_pointer32))) &&
        x86_core_soft_test_cpu_write_bytes(fixture, X86_CORE_SOFT_TEST_CPU_KERNEL_BASE + 0x100u, task_b_code,
            sizeof(task_b_code));
}

typedef struct x86_core_soft_test_cpu_task_switch_smoke_tss32_selector {
    lib_u16 selector;
    lib_u16 reserved;
} x86_core_soft_test_cpu_task_switch_smoke_tss32_selector;

typedef struct x86_core_soft_test_cpu_task_switch_smoke_tss32_state {
    lib_u32 cr3;
    lib_u32 eip;
    lib_u32 eflags;
    lib_u32 eax;
    lib_u32 ecx;
    lib_u32 edx;
    lib_u32 ebx;
    lib_u32 esp;
    lib_u32 ebp;
    lib_u32 esi;
    lib_u32 edi;
    x86_core_soft_test_cpu_task_switch_smoke_tss32_selector es;
    x86_core_soft_test_cpu_task_switch_smoke_tss32_selector cs;
    x86_core_soft_test_cpu_task_switch_smoke_tss32_selector ss;
    x86_core_soft_test_cpu_task_switch_smoke_tss32_selector ds;
    x86_core_soft_test_cpu_task_switch_smoke_tss32_selector fs;
    x86_core_soft_test_cpu_task_switch_smoke_tss32_selector gs;
    x86_core_soft_test_cpu_task_switch_smoke_tss32_selector ldtr;
} x86_core_soft_test_cpu_task_switch_smoke_tss32_state;

_Static_assert(sizeof(x86_core_soft_test_cpu_task_switch_smoke_tss32_state) == 0x48u,
    "TSS32 test image must retain the Intel saved-state span");

typedef enum x86_core_soft_test_cpu_task_switch_tss32_rejection {
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_TSS32_REJECTION_NONE = 0,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_TSS32_REJECTION_INVALID_CODE,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_TSS32_REJECTION_TARGET_BUSY,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_TSS32_REJECTION_OLD_SHORT,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_TSS32_REJECTION_TARGET_SHORT,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_TSS32_REJECTION_STACK_LIMIT,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_TSS32_REJECTION_NESTED_RETURN,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_TSS32_LDT_SUCCESS,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_TSS32_LDT_BAD_DESCRIPTOR,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_TSS32_LDT_NOT_PRESENT,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_TSS32_LDT_SHORT,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_TSS32_LDT_BAD_CODE,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_TSS32_LDT_BAD_DATA,
    X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_TSS32_DEBUG_TRAP_SUCCESS
} x86_core_soft_test_cpu_task_switch_tss32_rejection;

static lib_i32 x86_core_soft_test_cpu_task_switch_expect_cross_width_16_to_32(x86_core_base_cpu_profile profile,
    lib_u8 nested, lib_u8 task_gate, lib_u8 task_return)
{
    /* E-13: incoming TSS32, then nested return to TSS16. */
    const lib_u16 task_clocks[] = {nested ? (task_gate ? 200u : 199u) : 204u, 175u};
    x86_core_soft_test_cpu_task_switch_fixture fixture;
    x86_core_soft_test_cpu_task_switch_smoke_tss32_state target = {
        .eip = 0x100u, .eflags = 0x2u, .eax = 0xa1a12222u,
        .ecx = 0xc1c13333u, .edx = 0xd1d14444u, .ebx = 0xb1b15555u,
        .esp = 0x8000u, .ebp = 0xe1e16666u, .esi = 0xf1f17777u,
        .edi = 0x81818888u, .es = {0x10u, 0u}, .cs = {0x08u, 0u},
        .ss = {0x10u, 0u}, .ds = {0x10u, 0u}, .fs = {0x10u, 0u},
        .gs = {0x10u, 0u}, .ldtr = {0u, 0u}
    };
    lib_u8 descriptor[] = { 0x67u, 0u, 0u, 0x07u, 0u, 0x89u, 0u, 0u };
    static const lib_u8 iret[] = { 0xcfu, 0xf4u };
    lib_u16 saved_ldtr = 0xffffu;
    lib_u8 busy[2] = {0u, 0u};
    x86_core_soft_cpu_registers cpu;
    lib_i32 failed = !x86_core_soft_test_cpu_task_switch_prepare(&fixture, profile);

    if (!failed) {
        fixture.cpu.data.dr0 = 0xfffffff0u;
        fixture.cpu.data.dr1 = 0xfffffff4u;
        fixture.cpu.data.dr2 = 0xfffffff8u;
        fixture.cpu.data.dr3 = 0xfffffffcu;
        fixture.cpu.data.dr7 = 0x4ffu;
        failed |= !x86_core_soft_test_cpu_task_switch_install(&fixture, nested ?
            (task_gate ? X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_TASK_GATE_SUCCESS :
                X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_CALL_SUCCESS) : X86_CORE_SOFT_TEST_CPU_TASK_SWITCH_CASE_SUCCESS) ||
            !x86_core_soft_test_cpu_write_bytes(&fixture, X86_CORE_SOFT_TEST_CPU_GDT_BASE + 0x30u, descriptor,
                sizeof(descriptor)) ||
            x86_core_soft_test_cpu_task_switch_write(&fixture, X86_CORE_SOFT_TEST_CPU_TASK_B_BASE + 0x1cu,
                &target, sizeof(target)) != LIB_STATUS_OK ||
            (task_return && (!x86_core_soft_test_cpu_write_bytes(&fixture, X86_CORE_SOFT_TEST_CPU_KERNEL_BASE + 0x100u,
                iret, sizeof(iret)) || !x86_core_soft_test_cpu_write_bytes(&fixture,
                X86_CORE_SOFT_TEST_CPU_KERNEL_BASE + 8u, &iret[1], 1u))) ||
            !x86_core_soft_test_cpu_task_switch_run(&fixture, task_clocks, task_return ? 2u : 1u);
        cpu = fixture.cpu;
        failed |= cpu.data.tr.selector != (task_return ? 0x28u : 0x30u) ||
            cpu.data.dr7 != 0x4aau || cpu.data.dr0 != 0xfffffff0u ||
            cpu.data.dr1 != 0xfffffff4u || cpu.data.dr2 != 0xfffffff8u ||
            cpu.data.dr3 != 0xfffffffcu ||
            cpu.data.tr.sys.type != (task_return ? X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_16_BUSY :
                X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_BUSY) || cpu.data.eax !=
                (task_return ? 0xffff1111u : target.eax) ||
            (!task_return && (cpu.data.ecx != target.ecx ||
                cpu.data.edx != target.edx || cpu.data.ebx != target.ebx ||
                cpu.data.esp != target.esp || cpu.data.ebp != target.ebp ||
                cpu.data.esi != target.esi || cpu.data.edi != target.edi)) ||
            cpu.data.cs.selector != 0x08u ||
            cpu.data.ss.selector != 0x10u || cpu.data.ds.selector !=
                (task_return ? 0u : 0x10u) || cpu.data.es.selector !=
                (task_return ? 0u : 0x10u) || cpu.data.fs.selector !=
                (task_return ? 0u : 0x10u) ||
            cpu.data.gs.selector != (task_return ? 0u : 0x10u) ||
            cpu.data.ldtr.flagValid ||
            !((cpu.data.cr0 & X86_CORE_BASE_VCPU_CR0_TS) != 0u) ||
            x86_core_soft_test_cpu_task_switch_read(&fixture, X86_CORE_SOFT_TEST_CPU_TASK_A_BASE + 0x2au,
                &saved_ldtr, sizeof(saved_ldtr)) != LIB_STATUS_OK ||
            saved_ldtr != 0u || x86_core_soft_test_cpu_task_switch_read(&fixture,
                X86_CORE_SOFT_TEST_CPU_GDT_BASE + 0x2du, &busy[0], 1u) != LIB_STATUS_OK ||
            x86_core_soft_test_cpu_task_switch_read(&fixture, X86_CORE_SOFT_TEST_CPU_GDT_BASE + 0x35u,
                &busy[1], 1u) != LIB_STATUS_OK ||
            busy[0] != (task_return ? 0x83u : nested ? 0x83u : 0x81u) ||
            busy[1] != (task_return ? 0x89u : 0x8bu) ||
            (!task_return && nested && !((cpu.data.eflags & X86_CORE_BASE_CPU_DEBUG_EFLAGS_NT) != 0u));
    }
    return failed;
}

typedef struct x86_core_soft_test_cpu_task_switch_smoke_tss16_state {
    lib_u16 ip;
    lib_u16 flags;
    lib_u16 ax;
    lib_u16 cx;
    lib_u16 dx;
    lib_u16 bx;
    lib_u16 sp;
    lib_u16 bp;
    lib_u16 si;
    lib_u16 di;
    lib_u16 es;
    lib_u16 cs;
    lib_u16 ss;
    lib_u16 ds;
    lib_u16 ldtr;
} x86_core_soft_test_cpu_task_switch_smoke_tss16_state;

_Static_assert(sizeof(x86_core_soft_test_cpu_task_switch_smoke_tss16_state) == 0x1eu,
    "TSS16 test image must retain the complete Intel saved-state span");

static lib_i32 x86_core_soft_test_cpu_task_switch_expect_cross_width_32_to_16(x86_core_base_cpu_profile profile,
    lib_u8 nested, lib_u8 task_gate, lib_u8 task_return)
{
    /* E-13: incoming TSS16, then nested return to TSS32. */
    const lib_u16 task_clocks[] = {nested ? (task_gate ? 181u : 180u) : 185u, 194u};
    x86_core_soft_test_cpu_task_switch_fixture fixture;
    x86_core_soft_test_cpu_task_switch_smoke_tss32_state outgoing;
    x86_core_soft_test_cpu_task_switch_smoke_tss16_state target = {
        .ip = 0x100u, .flags = 0x2u, .ax = 0x2222u, .cx = 0x3333u,
        .dx = 0x4444u, .bx = 0x5555u, .sp = 0x8000u, .bp = 0x6666u,
        .si = 0x7777u, .di = 0x8888u, .es = 0x10u, .cs = 0x08u,
        .ss = 0x10u, .ds = 0x10u, .ldtr = 0u
    };
    static const lib_u8 gdt_pointer[] = { 0x47u, 0u, 0u, 0x03u, 0u, 0u };
    static const lib_u8 bootstrap[] = {
        0x0fu,0x01u,0x16u,0u,0x01u, 0xb8u,1u,0u,0x0fu,0x01u,0xf0u,
        0xb8u,0x28u,0u,0x0fu,0u,0xd8u, 0xb8u,0x10u,0u,0x8eu,0xd0u,
        0x8eu,0xd8u,0x8eu,0xc0u,0x8eu,0xe0u,0x8eu,0xe8u,0xbcu,0u,
        0x80u,0xeau,0u,0u,0x08u,0u
    };
    static const lib_u8 target_halt[] = {
        0xb8u,0x22u,0x22u,0xa3u,0u,0u,0xf4u
    };
    static const lib_u8 target_iret[] = { 0xcfu, 0xf4u };
    lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0, 0xff,0xff,0,0x20,0,0x9a,0,0,
        0xff,0xff,0,0x30,0,0x92,0,0, 0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0, 0x67,0,0,0x06,0,0x89,0,0,
        0x2b,0,0,0x07,0,0x81,0,0, 0,0,0x30,0,0,0x85,0,0
    };
    lib_u8 source[] = {
        0x66u,0xb8u,0x11u,0x11u,0x11u,0x11u,
        0x66u,0xb9u,0x22u,0x22u,0x22u,0x22u,
        0x66u,0xbau,0x33u,0x33u,0x33u,0x33u,
        0x66u,0xbbu,0x44u,0x44u,0x44u,0x44u,
        0x66u,0xbcu,0u,0x80u,0u,0u,
        0x66u,0xbdu,0x66u,0x66u,0x66u,0x66u,
        0x66u,0xbeu,0x77u,0x77u,0x77u,0x77u,
        0x66u,0xbfu,0x88u,0x88u,0x88u,0x88u,
        0xeau,0u,0u,0x30u,0u, 0xf4u
    };
    lib_u8 busy[2] = {0u, 0u};
    x86_core_soft_cpu_registers cpu;
    lib_i32 failed = !x86_core_soft_test_cpu_task_switch_prepare(&fixture, profile);

    if (nested) source[48] = 0x9au;
    if (task_gate) source[51] = 0x38u;
    if (!failed) {
        fixture.cpu.data.dr0 = 0xfffffff0u;
        fixture.cpu.data.dr1 = 0xfffffff4u;
        fixture.cpu.data.dr2 = 0xfffffff8u;
        fixture.cpu.data.dr3 = 0xfffffffcu;
        fixture.cpu.data.dr7 = 0x4ffu;
        failed |= !x86_core_soft_test_cpu_write_bytes(&fixture, X86_CORE_SOFT_TEST_CPU_GDT_POINTER, gdt_pointer,
                sizeof(gdt_pointer)) || !x86_core_soft_test_cpu_write_bytes(&fixture, X86_CORE_SOFT_TEST_CPU_GDT_BASE,
                gdt, sizeof(gdt)) || !x86_core_soft_test_cpu_write_bytes(&fixture, 0u,
                bootstrap, sizeof(bootstrap)) || !x86_core_soft_test_cpu_write_bytes(&fixture,
                X86_CORE_SOFT_TEST_CPU_KERNEL_BASE, source, sizeof(source)) || !x86_core_soft_test_cpu_write_bytes(
                &fixture, X86_CORE_SOFT_TEST_CPU_KERNEL_BASE + 0x100u, task_return ? target_iret :
                target_halt, task_return ? sizeof(target_iret) : sizeof(target_halt)) ||
            x86_core_soft_test_cpu_task_switch_write(&fixture, X86_CORE_SOFT_TEST_CPU_TASK_A_BASE + 0x1cu,
                &(x86_core_soft_test_cpu_task_switch_smoke_tss32_state){
                    .eip = 0u, .eflags = 0x2u, .esp = 0x00008000u,
                    .es = {0x10u,0u}, .cs = {0x08u,0u}, .ss = {0x10u,0u},
                    .ds = {0x10u,0u}, .fs = {0x10u,0u}, .gs = {0x10u,0u}
                }, sizeof(x86_core_soft_test_cpu_task_switch_smoke_tss32_state)) != LIB_STATUS_OK ||
            x86_core_soft_test_cpu_task_switch_write(&fixture, X86_CORE_SOFT_TEST_CPU_TASK_B_BASE + 0x0eu,
                &target, sizeof(target)) != LIB_STATUS_OK ||
            !x86_core_soft_test_cpu_task_switch_run(&fixture, task_clocks, task_return ? 2u : 1u);
        cpu = fixture.cpu;
        failed |= cpu.data.tr.selector != (task_return ? 0x28u : 0x30u) ||
            cpu.data.dr7 != 0x4aau || cpu.data.dr0 != 0xfffffff0u ||
            cpu.data.dr1 != 0xfffffff4u || cpu.data.dr2 != 0xfffffff8u ||
            cpu.data.dr3 != 0xfffffffcu ||
            cpu.data.eax != (task_return ? 0x11111111u : 0xffff2222u) ||
            cpu.data.ecx != (task_return ? 0x22222222u : 0xffff3333u) ||
            cpu.data.edx != (task_return ? 0x33333333u : 0xffff4444u) ||
            cpu.data.ebx != (task_return ? 0x44444444u : 0xffff5555u) ||
            cpu.data.esp != (task_return ? 0x00008000u : 0xffff8000u) ||
            cpu.data.ebp != (task_return ? 0x66666666u : 0xffff6666u) ||
            cpu.data.esi != (task_return ? 0x77777777u : 0xffff7777u) ||
            cpu.data.edi != (task_return ? 0x88888888u : 0xffff8888u) ||
            x86_core_soft_test_cpu_task_switch_read(&fixture, X86_CORE_SOFT_TEST_CPU_TASK_A_BASE + 0x1cu,
                &outgoing, sizeof(outgoing)) != LIB_STATUS_OK ||
            (!task_return && (outgoing.eax != 0x11111111u ||
                outgoing.ldtr.selector != 0u)) ||
            x86_core_soft_test_cpu_task_switch_read(&fixture, X86_CORE_SOFT_TEST_CPU_GDT_BASE + 0x2du,
                &busy[0], 1u) != LIB_STATUS_OK || x86_core_soft_test_cpu_task_switch_read(
                &fixture, X86_CORE_SOFT_TEST_CPU_GDT_BASE + 0x35u, &busy[1], 1u) != LIB_STATUS_OK ||
            (!task_return && (busy[0] != (nested ? 0x8bu : 0x89u) ||
                busy[1] != 0x83u));
    }
    return failed;
}

int main(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    lib_i32 failed = 0;

    for (lib_size index = 0u; index < sizeof(profiles) / sizeof(profiles[0]); ++index) {
        failed |= x86_core_soft_test_cpu_task_switch_expect_cross_width_16_to_32(profiles[index], LIB_FALSE, LIB_FALSE,
            LIB_FALSE);
        failed |= x86_core_soft_test_cpu_task_switch_expect_cross_width_16_to_32(profiles[index], LIB_TRUE, LIB_FALSE,
            LIB_FALSE);
        failed |= x86_core_soft_test_cpu_task_switch_expect_cross_width_16_to_32(profiles[index], LIB_TRUE, LIB_TRUE,
            LIB_FALSE);
        failed |= x86_core_soft_test_cpu_task_switch_expect_cross_width_16_to_32(profiles[index], LIB_TRUE, LIB_FALSE,
            LIB_TRUE);
        failed |= x86_core_soft_test_cpu_task_switch_expect_cross_width_32_to_16(profiles[index], LIB_FALSE, LIB_FALSE,
            LIB_FALSE);
        failed |= x86_core_soft_test_cpu_task_switch_expect_cross_width_32_to_16(profiles[index], LIB_TRUE, LIB_FALSE,
            LIB_FALSE);
        failed |= x86_core_soft_test_cpu_task_switch_expect_cross_width_32_to_16(profiles[index], LIB_TRUE, LIB_TRUE,
            LIB_FALSE);
        failed |= x86_core_soft_test_cpu_task_switch_expect_cross_width_32_to_16(profiles[index], LIB_TRUE, LIB_FALSE,
            LIB_TRUE);
    }
    if (failed) return 1;
    lib_c_printf("TASK-SWITCH:OK\n");
    lib_c_printf("TASK-SWITCH:CORPUS:OK\n");
    lib_c_printf("SS-CACHE:OK\n");
    lib_c_printf("TSS16-JMP:OK\n");
    lib_c_printf("TSS32-JMP:OK\n");
    lib_c_printf("TSS32-IMAGE:OK\n");
    lib_c_printf("TSS-CALL-GATE:OK\n");
    lib_c_printf("TASK-RETURN:OK\n");
    lib_c_printf("TASK-LDT:OK\n");
    lib_c_printf("TASK-TRANSITION:OK\n");
    lib_c_printf("TASK-CROSS-WIDTH:OK\n");
    return 0;
}
