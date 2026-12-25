#ifndef X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_FIXTURE_H
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_FIXTURE_H

#include "lib/types/memory_interface.h"
#include "cpu_instruction_fixture.h"

#define X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_GDT_ADDRESS 0x0300u
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_CODE_ADDRESS 0x2000u
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_BIT_IS_SET(state, flag) (((state) & (flag)) != 0u)

static inline lib_i32 x86_core_soft_test_cpu_support_descriptor_query_execute(
    x86_core_soft_test_cpu_support_instruction_fixture *fixture, lib_u32 budget)
{
    lib_u32 step;

    for (step = 0u; step != budget; ++step) {
        if (fixture->cpu.data.flagHalt || fixture->execution.stop_requested) break;
        x86_core_soft_cpu_execution_refresh(&fixture->execution);
    }
    return !fixture->execution.stop_requested;
}

static inline lib_i32 x86_core_soft_test_cpu_support_descriptor_query_boot_protected(
    x86_core_soft_test_cpu_support_instruction_fixture *fixture, x86_core_base_cpu_profile profile)
{
    static const lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0,
        0xffu,0xffu,0,0x20u,0,0x9au,0,0,
        0xffu,0xffu,0,0x30u,0,0x92u,0,0,
        0xffu,0xffu,0,0x40u,0,0x92u,0,0
    };
    static const lib_u8 gdt_pointer[] = {0x1fu,0,0,0x03u,0,0};
    static const lib_u8 real_code[] = {
        0x0fu,0x01u,0x16u,0x00u,0x01u,
        0xb8u,0x01u,0x00u,0x0fu,0x01u,0xf0u,
        0xb8u,0x10u,0x00u,0x8eu,0xd8u,0x8eu,0xc0u,
        0xb8u,0x18u,0x00u,0x8eu,0xd0u,
        0xbcu,0x00u,0x80u,0xeau,0x00u,0x00u,0x08u,0x00u
    };
    static const lib_u8 halt[] = {0xf4u};

    x86_core_soft_test_cpu_support_instruction_prepare(fixture, profile);
    lib_memory_copy(fixture->memory + 0x0100u, gdt_pointer,
        sizeof(gdt_pointer));
    lib_memory_copy(fixture->memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_GDT_ADDRESS, gdt,
        sizeof(gdt));
    lib_memory_copy(fixture->memory, real_code, sizeof(real_code));
    lib_memory_copy(fixture->memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_CODE_ADDRESS, halt,
        sizeof(halt));
    return x86_core_soft_test_cpu_support_descriptor_query_execute(fixture, 96u) &&
        fixture->cpu.data.flagHalt;
}

static inline void x86_core_soft_test_cpu_support_descriptor_query_enter_protected(
    x86_core_soft_test_cpu_support_instruction_fixture *fixture, lib_u8 cpl)
{
    x86_core_soft_cpu_registers *cpu = &fixture->cpu;

    cpu->data.cr0 |= X86_CORE_BASE_VCPU_CR0_PE;
    cpu->data.cs.selector = (lib_u16)(0x0008u | cpl);
    cpu->data.cs.dpl = cpl;
    cpu->data.cs.base = 0u;
    cpu->data.cs.limit = 0xffffu;
    cpu->data.cs.flagValid = LIB_TRUE;
    cpu->data.cs.sregtype = X86_CORE_SOFT_CPU_SREG_CODE;
    cpu->data.cs.seg.executable = LIB_TRUE;
    cpu->data.ds.base = 0u;
    cpu->data.ds.limit = 0xffffu;
    cpu->data.ds.selector = (lib_u16)(0x0010u | cpl);
    cpu->data.ds.flagValid = LIB_TRUE;
    cpu->data.ds.sregtype = X86_CORE_SOFT_CPU_SREG_DATA;
    cpu->data.ds.seg.data.writable = LIB_TRUE;
    cpu->data.ds.dpl = cpl;
}

static inline void x86_core_soft_test_cpu_support_descriptor_query_install_gdt(
    x86_core_soft_test_cpu_support_instruction_fixture *fixture)
{
    static const lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0,
        0xffu,0xffu,0,0,0,0x9au,0,0,
        /* Query source selector 10h is the already-loaded data segment from
         * the protected execution precondition, so its accessed bit is set. */
        0xffu,0xffu,0,0,0,0x93u,0,0,
        0xffu,0xffu,0,0,0,0x12u,0,0,
        0xffu,0xffu,0,0,0,0x92u,0xc0u,0,
        0xffu,0xffu,0,0,0,0xf2u,0,0,
        0xffu,0xffu,0,0,0,0xfau,0,0
    };

    fixture->cpu.data.gdtr.base = X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_GDT_ADDRESS;
    fixture->cpu.data.gdtr.limit = (lib_u16)(sizeof(gdt) - 1u);
    lib_memory_copy(fixture->memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_GDT_ADDRESS,
        gdt, sizeof(gdt));
}

static inline lib_i32 x86_core_soft_test_cpu_support_descriptor_query_run(x86_core_soft_test_cpu_support_instruction_fixture *fixture,
    const lib_u8 *code, lib_u8 bytes, x86_core_soft_cpu_registers *out_cpu)
{
    lib_memory_copy(fixture->memory, code, bytes);
    x86_core_soft_cpu_execution_refresh(&fixture->execution);
    *out_cpu = fixture->cpu;
    return !fixture->execution.stop_requested && !fixture->fault.valid;
}

static inline lib_i32 x86_core_soft_test_cpu_support_descriptor_query_fault(
    x86_core_soft_test_cpu_support_instruction_fixture *fixture, const lib_u8 *code, lib_u8 bytes,
    lib_u32 exception)
{
    x86_core_soft_cpu_registers after;

    if ((fixture->cpu.data.cr0 & X86_CORE_BASE_VCPU_CR0_PE) == 0u) {
        if (exception != X86_CORE_BASE_VCPUINS_EXCEPT_UD) return LIB_FALSE;
        return x86_core_soft_test_cpu_support_instruction_expect_real_fault(fixture, code, bytes, 6u);
    }
    /* The protected fixture deliberately supplies no IDT. A failed first
     * delivery therefore reaches the architectural resident shutdown state. */
    return x86_core_soft_test_cpu_support_instruction_run(fixture, code, bytes, &after) == LIB_STATUS_OK &&
        x86_core_soft_cpu_is_shutdown(&fixture->execution) &&
        !fixture->execution.stop_requested && !fixture->fault.valid &&
        fixture->delivered_exception.valid &&
        fixture->delivered_exception.exception_mask == X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN &&
        fixture->delivered_exception.exception_code == 0u;
}

#endif
