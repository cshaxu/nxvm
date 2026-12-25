#ifndef X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_FIXTURE_H
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_FIXTURE_H

#include "lib/types/memory_interface.h"
#include "cpu_instruction_fixture.h"

/* A protected-mode CPU fixture owns only CPU state and its flat test memory.
 * Board routing, PIC delivery and public-machine lifecycle belong elsewhere. */
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_GDT_BASE 0x0300u
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_CODE_BASE 0x2000u
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_DATA_BASE 0x3000u
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_STACK_BASE 0x4000u
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_ES_BASE 0x5000u

static inline void x86_core_soft_test_cpu_support_protected_set_code(x86_core_soft_cpu_data_sreg *segment,
    lib_u16 selector, lib_u32 base, lib_u8 dpl, lib_bool conform)
{
    segment->selector = selector;
    segment->base = base;
    segment->limit = 0xffffu;
    segment->dpl = dpl;
    segment->flagValid = LIB_TRUE;
    segment->sregtype = X86_CORE_SOFT_CPU_SREG_CODE;
    segment->seg.executable = LIB_TRUE;
    segment->seg.exec.defsize = LIB_FALSE;
    segment->seg.exec.readable = LIB_TRUE;
    segment->seg.exec.conform = conform;
}

static inline void x86_core_soft_test_cpu_support_protected_set_data(x86_core_soft_cpu_data_sreg *segment,
    lib_u16 selector, lib_u32 base, lib_u8 dpl, lib_u8 type)
{
    segment->selector = selector;
    segment->base = base;
    segment->limit = 0xffffu;
    segment->dpl = dpl;
    segment->flagValid = LIB_TRUE;
    segment->sregtype = type;
    segment->seg.executable = LIB_FALSE;
    segment->seg.data.writable = LIB_TRUE;
    segment->seg.data.expdown = LIB_FALSE;
    segment->seg.data.big = LIB_FALSE;
}

static inline void x86_core_soft_test_cpu_support_protected_prepare_far(x86_core_soft_test_cpu_support_instruction_fixture *fixture,
    x86_core_base_cpu_profile profile)
{
    static const lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0,
        0xffu,0xffu,0,0x20u,0,0x9au,0,0,
        0xffu,0xffu,0,0x30u,0,0x92u,0,0,
        0xffu,0xffu,0,0x40u,0,0x9au,0,0,
        0xffu,0xffu,0,0x50u,0,0x9eu,0,0,
        0xffu,0xffu,0,0x60u,0,0xfau,0,0,
        0xffu,0xffu,0,0x70u,0,0x1au,0,0,
        0xffu,0xffu,0,0x80u,0,0x92u,0,0
    };

    x86_core_soft_test_cpu_support_instruction_prepare(fixture, profile);
    lib_memory_copy(fixture->memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_GDT_BASE, gdt, sizeof(gdt));
    fixture->cpu.data.cr0 |= X86_CORE_BASE_VCPU_CR0_PE;
    fixture->cpu.data.gdtr.flagValid = LIB_TRUE;
    fixture->cpu.data.gdtr.sregtype = X86_CORE_SOFT_CPU_SREG_GDTR;
    fixture->cpu.data.gdtr.base = X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_GDT_BASE;
    fixture->cpu.data.gdtr.limit = (lib_u16)(sizeof(gdt) - 1u);
    x86_core_soft_test_cpu_support_protected_set_code(&fixture->cpu.data.cs, 0x0008u,
        X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_CODE_BASE, 0u, LIB_FALSE);
    x86_core_soft_test_cpu_support_protected_set_data(&fixture->cpu.data.ds, 0x0010u,
        X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_DATA_BASE, 0u, X86_CORE_SOFT_CPU_SREG_DATA);
    fixture->cpu.data.es = fixture->cpu.data.ds;
    x86_core_soft_test_cpu_support_protected_set_data(&fixture->cpu.data.ss, 0x0010u,
        X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_DATA_BASE, 0u, X86_CORE_SOFT_CPU_SREG_STACK);
    fixture->cpu.data.esp = 0x8000u;
}

static inline void x86_core_soft_test_cpu_support_protected_prepare_data(x86_core_soft_test_cpu_support_instruction_fixture *fixture,
    x86_core_base_cpu_profile profile)
{
    static const lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0,
        0xffu,0xffu,0,0x20u,0,0x9au,0,0,
        0xffu,0xffu,0,0x30u,0,0x92u,0,0,
        0xffu,0xffu,0,0x40u,0,0x92u,0,0
    };

    x86_core_soft_test_cpu_support_instruction_prepare(fixture, profile);
    lib_memory_copy(fixture->memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_GDT_BASE, gdt, sizeof(gdt));
    fixture->cpu.data.cr0 |= X86_CORE_BASE_VCPU_CR0_PE;
    fixture->cpu.data.gdtr.flagValid = LIB_TRUE;
    fixture->cpu.data.gdtr.sregtype = X86_CORE_SOFT_CPU_SREG_GDTR;
    fixture->cpu.data.gdtr.base = X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_GDT_BASE;
    fixture->cpu.data.gdtr.limit = (lib_u16)(sizeof(gdt) - 1u);
    x86_core_soft_test_cpu_support_protected_set_code(&fixture->cpu.data.cs, 0x0008u,
        X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_CODE_BASE, 0u, LIB_FALSE);
    x86_core_soft_test_cpu_support_protected_set_data(&fixture->cpu.data.ds, 0x0010u,
        X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_DATA_BASE, 0u, X86_CORE_SOFT_CPU_SREG_DATA);
    x86_core_soft_test_cpu_support_protected_set_data(&fixture->cpu.data.es, 0x0010u,
        X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_ES_BASE, 0u, X86_CORE_SOFT_CPU_SREG_DATA);
    x86_core_soft_test_cpu_support_protected_set_data(&fixture->cpu.data.ss, 0x0018u,
        X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_STACK_BASE, 0u, X86_CORE_SOFT_CPU_SREG_STACK);
    fixture->cpu.data.esp = 0x8000u;
}

/* These fixtures deliberately provide no usable protected-mode exception
 * receiver. A delivery failure is therefore architectural shutdown, not a
 * host-visible replacement fault. The original instruction must not retire. */
static inline lib_bool x86_core_soft_test_cpu_support_protected_shutdown(x86_core_soft_test_cpu_support_instruction_fixture *fixture,
    const lib_u8 *code, lib_u8 bytes, const x86_core_soft_cpu_registers *before)
{
    x86_core_soft_cpu_registers after;

    fixture->cpu.data.idtr.limit = 0x17u;
    (void)x86_core_soft_test_cpu_support_instruction_protected_step(fixture, code, bytes, &after);
    return x86_core_soft_cpu_is_shutdown(&fixture->execution) &&
        !fixture->execution.stop_requested && !fixture->fault.valid &&
        fixture->delivered_exception.valid &&
        fixture->delivered_exception.exception_mask == X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN &&
        after.data.eip == before->data.eip && after.data.esp == before->data.esp &&
        after.data.eflags == before->data.eflags;
}

#endif
