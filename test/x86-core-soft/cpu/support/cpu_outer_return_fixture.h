#ifndef X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_RETURN_FIXTURE_H
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_RETURN_FIXTURE_H

#include "lib/types/memory_interface.h"
#include "cpu_instruction_fixture.h"

#define X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_GDT_BASE 0x0300u
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_IDT_BASE 0x0400u
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_BASE 0x2000u
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_STACK_BASE 0x3000u
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_USER_CODE_BASE 0x4000u
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_USER_STACK_BASE 0x5000u
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_TSS_BASE 0x0600u

/* CPU-only protected layout for outer RETF/IRET and their fault handlers. */
static inline void x86_core_soft_test_cpu_support_outer_return_configure(x86_core_soft_test_cpu_support_instruction_fixture *fixture)
{
    static const lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0,
        0xffu,0xffu,0,0x20u,0,0x9au,0,0,
        0xffu,0xffu,0,0x30u,0,0x92u,0,0,
        0xffu,0xffu,0,0x40u,0,0xfau,0,0,
        0xffu,0xffu,0,0x50u,0,0xf2u,0,0,
        0xffu,0xffu,0,0x40u,0,0x7au,0,0,
        0xffu,0xffu,0,0x50u,0,0x72u,0,0,
        0xffu,0xffu,0,0x60u,0,0xf2u,0,0,
        0xffu,0xffu,0,0x70u,0,0xfeu,0,0,
        0x67u,0x00u,0x00u,0x06u,0x00u,0x8bu,0x00u,0x00u
    };
    lib_u8 idt[0x70u] = {0};
    lib_u8 tss[10] = {0};
    lib_u8 handlers[0x21u] = {0};
    const lib_u32 esp0 = 0x00009000u;
    const lib_u16 ss0 = 0x0010u;
    x86_core_soft_cpu_registers *const cpu = &fixture->cpu;

    x86_core_soft_test_cpu_support_instruction_set_interrupt_gate(idt, 11u, 0x0110u);
    x86_core_soft_test_cpu_support_instruction_set_interrupt_gate(idt, 12u, 0x0120u);
    x86_core_soft_test_cpu_support_instruction_set_interrupt_gate(idt, 13u, 0x0100u);
    handlers[0u] = handlers[0x10u] = handlers[0x20u] = 0xf4u;
    lib_memory_copy(tss + 4u, &esp0, sizeof(esp0));
    lib_memory_copy(tss + 8u, &ss0, sizeof(ss0));
    lib_memory_copy(fixture->memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_GDT_BASE, gdt, sizeof(gdt));
    lib_memory_copy(fixture->memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_IDT_BASE, idt, sizeof(idt));
    lib_memory_copy(fixture->memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_TSS_BASE, tss, sizeof(tss));
    lib_memory_copy(fixture->memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_BASE + 0x100u, handlers,
        sizeof(handlers));
    cpu->data.cr0 |= X86_CORE_BASE_VCPU_CR0_PE;
    cpu->data.gdtr.flagValid = LIB_TRUE;
    cpu->data.gdtr.sregtype = X86_CORE_SOFT_CPU_SREG_GDTR;
    cpu->data.gdtr.base = X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_GDT_BASE;
    cpu->data.gdtr.limit = (lib_u16)(sizeof(gdt) - 1u);
    cpu->data.idtr.flagValid = LIB_TRUE;
    cpu->data.idtr.sregtype = X86_CORE_SOFT_CPU_SREG_IDTR;
    cpu->data.idtr.base = X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_IDT_BASE;
    cpu->data.idtr.limit = (lib_u16)(sizeof(idt) - 1u);
    cpu->data.cs.flagValid = LIB_TRUE;
    cpu->data.cs.selector = 0x0008u;
    cpu->data.cs.sregtype = X86_CORE_SOFT_CPU_SREG_CODE;
    cpu->data.cs.base = X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_BASE;
    cpu->data.cs.limit = 0xffffu;
    cpu->data.cs.dpl = 0u;
    cpu->data.cs.seg.executable = LIB_TRUE;
    cpu->data.cs.seg.exec.readable = LIB_TRUE;
    cpu->data.ss.flagValid = LIB_TRUE;
    cpu->data.ss.selector = 0x0010u;
    cpu->data.ss.sregtype = X86_CORE_SOFT_CPU_SREG_STACK;
    cpu->data.ss.base = X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_STACK_BASE;
    cpu->data.ss.limit = 0xffffu;
    cpu->data.ss.dpl = 0u;
    cpu->data.ss.seg.data.writable = LIB_TRUE;
    cpu->data.tr.flagValid = LIB_TRUE;
    cpu->data.tr.selector = 0x0048u;
    cpu->data.tr.sregtype = X86_CORE_SOFT_CPU_SREG_TR;
    cpu->data.tr.base = X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_TSS_BASE;
    cpu->data.tr.limit = 0x0067u;
    cpu->data.tr.dpl = 0u;
    cpu->data.tr.sys.type = X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_BUSY;
    cpu->data.esp = 0x8000u;
    cpu->data.eflags = 0x00000002u;
}

static inline void x86_core_soft_test_cpu_support_outer_return_prepare(x86_core_soft_test_cpu_support_instruction_fixture *fixture,
    x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_prepare(fixture, profile);
    x86_core_soft_test_cpu_support_outer_return_configure(fixture);
}

#endif
