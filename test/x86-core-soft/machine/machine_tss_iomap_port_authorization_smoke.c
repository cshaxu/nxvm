#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-soft/cpu/cpu_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "debug_fixture.h"
#include "x86-core-base/machine/memory_interface.h"
#include "x86-core-base/machine/port_interface.h"

#define X86_CORE_SOFT_TEST_MACHINE_GDT_PTR 0x0100u
#define X86_CORE_SOFT_TEST_MACHINE_IDT_PTR 0x0110u
#define X86_CORE_SOFT_TEST_MACHINE_GDT_BASE 0x0300u
#define X86_CORE_SOFT_TEST_MACHINE_IDT_BASE 0x0400u
#define X86_CORE_SOFT_TEST_MACHINE_TSS_BASE 0x0600u
#define X86_CORE_SOFT_TEST_MACHINE_KERNEL_BASE 0x2000u
#define X86_CORE_SOFT_TEST_MACHINE_USER_CODE_BASE 0x4000u
#define X86_CORE_SOFT_TEST_MACHINE_USER_DATA_BASE 0x5000u

typedef enum x86_core_soft_test_machine_iomap_case {
    X86_CORE_SOFT_TEST_MACHINE_IOMAP_CASE_ALLOW = 0,
    X86_CORE_SOFT_TEST_MACHINE_IOMAP_CASE_DENY_IN,
    X86_CORE_SOFT_TEST_MACHINE_IOMAP_CASE_DENY_OUT,
    X86_CORE_SOFT_TEST_MACHINE_IOMAP_CASE_TRUNCATED_WORD,
    X86_CORE_SOFT_TEST_MACHINE_IOMAP_CASE_IOPL_BYPASS
} x86_core_soft_test_machine_iomap_case;

typedef struct x86_core_soft_test_machine_iomap_port_state {
    lib_u32 reads;
    lib_u32 writes;
    lib_u32 last_write;
} x86_core_soft_test_machine_iomap_port_state;

typedef struct x86_core_soft_test_machine_iomap_machine {
    x86_core_base_machine_context *machine;
    x86_core_soft_test_machine_iomap_port_state port;
} x86_core_soft_test_machine_iomap_machine;

static lib_status x86_core_soft_test_machine_iomap_port_read(void *opaque, lib_u16 port, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)tick;
    x86_core_soft_test_machine_iomap_port_state *state = (x86_core_soft_test_machine_iomap_port_state *)opaque;

    if (state == LIB_NULL || out_value == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    ++state->reads;
    *out_value = port == 0x00e0u ? 0x7cu : 0x5du;
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_iomap_port_write(void *opaque, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    x86_core_soft_test_machine_iomap_port_state *state = (x86_core_soft_test_machine_iomap_port_state *)opaque;

    (void)access_bytes;
    if (state == LIB_NULL || (port != 0x00e0u && port != 0x00e1u)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    ++state->writes;
    state->last_write = value;
    return LIB_STATUS_OK;
}

static const x86_core_base_machine_port_provider x86_core_soft_test_machine_iomap_port_provider = {
    x86_core_soft_test_machine_iomap_port_read, x86_core_soft_test_machine_iomap_port_write
};

static lib_i32 x86_core_soft_test_machine_iomap_prepare(x86_core_soft_test_machine_iomap_machine *state, x86_core_base_cpu_profile profile)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = profile,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };

    if (state == LIB_NULL) return 0;
    lib_memory_set(state, 0, sizeof(*state));
    if (x86_core_base_machine_neutral_create(&config, &state->machine) != LIB_STATUS_OK) return 0;
    if (x86_core_base_machine_install_port_provider(state->machine, 0x00e0u, 0x00e1u,
            &x86_core_soft_test_machine_iomap_port_provider, &state->port) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(state->machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(state->machine) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_patch_registers(state->machine,
            &(x86_core_base_cpu_debug_register_patch){
                .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP)
            }) != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(state->machine);
        state->machine = LIB_NULL;
        return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_machine_iomap_install(x86_core_soft_test_machine_iomap_machine *state, x86_core_base_cpu_profile profile,
    x86_core_soft_test_machine_iomap_case test_case)
{
    static const lib_u8 gdt_pointer[] = { 0x2fu,0,0,3,0,0 };
    static const lib_u8 idt_pointer[] = { 0x97u,0x01u,0,4,0,0 };
    lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0,
        0xff,0xff,0,0x20,0,0x9a,0,0,
        0xff,0xff,0,0x30,0,0x92,0,0,
        0xff,0xff,0,0x40,0,0xfa,0,0,
        0xff,0xff,0,0x50,0,0xf2,0,0,
        0xff,0,0,0x06,0,0x89,0,0
    };
    static const lib_u8 real_code[] = {
        0x0f,0x01,0x16,0x00,0x01,
        0x0f,0x01,0x1e,0x10,0x01,
        0xb8,0x01,0x00,0x0f,0x01,0xf0,
        0xb8,0x28,0x00,0x0f,0x00,0xd8,
        0xb8,0x10,0x00,0x8e,0xd0,0xbc,0x00,0x80,
        0xea,0x00,0x00,0x08,0x00
    };
    lib_u8 kernel_entry[] = {
        0xb8,0x10,0x00,0x8e,0xd8,
        0xb8,0x23,0x00,0x50,
        0xb8,0x00,0xa0,0x50,
        0xb8,0x02,0x02,0x50,
        0xb8,0x1b,0x00,0x50,
        0xb8,0x00,0x00,0x50,
        0xb8,0x23,0x00,0x8e,0xd8,
        0xcf
    };
    static const lib_u8 kernel_stop[] = { 0xf4 };
    static const lib_u8 kernel_fault[] = {
        0xb8,0x33,0x33,0xa3,0x04,0x00,0xf4
    };
    static const lib_u8 user_allow[] = {
        0xe4,0xe0,0xa2,0x00,0x00,0xb0,0x5a,0xe6,0xe0,0xcd,0x31
    };
    static const lib_u8 user_deny_in[] = { 0xe4,0xe0 };
    static const lib_u8 user_deny_out[] = { 0xb0,0x5a,0xe6,0xe0 };
    static const lib_u8 user_truncated_word[] = { 0xe5,0xe1 };
    lib_u8 idt[0x198u] = {0};
    lib_u8 iomap_byte = 0u;
    lib_u16 iomap_base = 0x0080u;
    lib_u16 ss0 = 0x0010u;
    lib_u32 esp0 = 0x00009000u;
    lib_u32 tss_limit = 0x00ffu;
    const lib_u8 *user_code = user_allow;
    lib_size user_code_bytes = sizeof(user_allow);

    idt[0x68u] = 0x20u;
    idt[0x69u] = 0x01u;
    idt[0x6au] = 0x08u;
    idt[0x6du] = 0x86u;
    idt[0x188u] = 0x10u;
    idt[0x189u] = 0x01u;
    idt[0x18au] = 0x08u;
    idt[0x18du] = 0xe6u;

    switch (test_case) {
    case X86_CORE_SOFT_TEST_MACHINE_IOMAP_CASE_DENY_IN:
        iomap_byte = 0x01u;
        user_code = user_deny_in;
        user_code_bytes = sizeof(user_deny_in);
        break;
    case X86_CORE_SOFT_TEST_MACHINE_IOMAP_CASE_DENY_OUT:
        iomap_byte = 0x01u;
        user_code = user_deny_out;
        user_code_bytes = sizeof(user_deny_out);
        break;
    case X86_CORE_SOFT_TEST_MACHINE_IOMAP_CASE_TRUNCATED_WORD:
        iomap_base = 0x0080u;
        tss_limit = 0x0080u;
        user_code = user_truncated_word;
        user_code_bytes = sizeof(user_truncated_word);
        break;
    case X86_CORE_SOFT_TEST_MACHINE_IOMAP_CASE_IOPL_BYPASS:
        iomap_byte = 0x01u;
        kernel_entry[14] = 0x02u;
        kernel_entry[15] = 0x32u;
        break;
    default:
        break;
    }
    if (profile == X86_CORE_BASE_CPU_PROFILE_80286) {
        lib_u16 sp0 = 0x9000u;

        gdt[45] = 0x81u;
        if (!x86_core_soft_test_machine_fixture_write_bytes(state->machine, X86_CORE_SOFT_TEST_MACHINE_TSS_BASE + 2u,
                (const lib_u8 *)&sp0, sizeof(sp0)) ||
            !x86_core_soft_test_machine_fixture_write_bytes(state->machine, X86_CORE_SOFT_TEST_MACHINE_TSS_BASE + 4u,
                (const lib_u8 *)&ss0, sizeof(ss0))) return 0;
    } else if (!x86_core_soft_test_machine_fixture_write_bytes(state->machine, X86_CORE_SOFT_TEST_MACHINE_TSS_BASE + 4u,
            (const lib_u8 *)&esp0, sizeof(esp0)) ||
        !x86_core_soft_test_machine_fixture_write_bytes(state->machine, X86_CORE_SOFT_TEST_MACHINE_TSS_BASE + 8u,
            (const lib_u8 *)&ss0, sizeof(ss0))) {
        return 0;
    }
    gdt[40] = (lib_u8)tss_limit;
    gdt[41] = (lib_u8)(tss_limit >> 8u);
    return x86_core_soft_test_machine_fixture_write_bytes(state->machine, X86_CORE_SOFT_TEST_MACHINE_GDT_PTR, gdt_pointer, sizeof(gdt_pointer)) &&
        x86_core_soft_test_machine_fixture_write_bytes(state->machine, X86_CORE_SOFT_TEST_MACHINE_IDT_PTR, idt_pointer, sizeof(idt_pointer)) &&
        x86_core_soft_test_machine_fixture_write_bytes(state->machine, X86_CORE_SOFT_TEST_MACHINE_GDT_BASE, gdt, sizeof(gdt)) &&
        x86_core_soft_test_machine_fixture_write_bytes(state->machine, X86_CORE_SOFT_TEST_MACHINE_IDT_BASE, idt, sizeof(idt)) &&
        x86_core_soft_test_machine_fixture_write_bytes(state->machine, X86_CORE_SOFT_TEST_MACHINE_TSS_BASE + 0x66u,
            (const lib_u8 *)&iomap_base, sizeof(iomap_base)) &&
        x86_core_soft_test_machine_fixture_write_bytes(state->machine, X86_CORE_SOFT_TEST_MACHINE_TSS_BASE + iomap_base + 0x1cu,
            &iomap_byte, sizeof(iomap_byte)) &&
        x86_core_soft_test_machine_fixture_write_bytes(state->machine, 0u, real_code, sizeof(real_code)) &&
        x86_core_soft_test_machine_fixture_write_bytes(state->machine, X86_CORE_SOFT_TEST_MACHINE_KERNEL_BASE, kernel_entry, sizeof(kernel_entry)) &&
        x86_core_soft_test_machine_fixture_write_bytes(state->machine, X86_CORE_SOFT_TEST_MACHINE_KERNEL_BASE + 0x110u, kernel_stop,
            sizeof(kernel_stop)) &&
        x86_core_soft_test_machine_fixture_write_bytes(state->machine, X86_CORE_SOFT_TEST_MACHINE_KERNEL_BASE + 0x120u, kernel_fault,
            sizeof(kernel_fault)) &&
        x86_core_soft_test_machine_fixture_write_bytes(state->machine, X86_CORE_SOFT_TEST_MACHINE_USER_CODE_BASE, user_code, user_code_bytes);
}

static lib_i32 x86_core_soft_test_machine_iomap_run_case(x86_core_base_cpu_profile profile, x86_core_soft_test_machine_iomap_case test_case)
{
    x86_core_soft_test_machine_iomap_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    lib_u16 marker[3] = {0u, 0u, 0u};
    const x86_core_base_machine_run_budget budget = { 1024u, 0u };
    lib_i32 failed = !x86_core_soft_test_machine_iomap_prepare(&state, profile);
    lib_i32 denied = test_case == X86_CORE_SOFT_TEST_MACHINE_IOMAP_CASE_DENY_IN ||
        test_case == X86_CORE_SOFT_TEST_MACHINE_IOMAP_CASE_DENY_OUT ||
        test_case == X86_CORE_SOFT_TEST_MACHINE_IOMAP_CASE_TRUNCATED_WORD;

    if (!failed) {
        failed |= !x86_core_soft_test_machine_iomap_install(&state, profile, test_case) ||
            x86_core_soft_test_machine_fixture_run_after_delivery(state.machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            x86_core_base_machine_memory_read(state.machine, X86_CORE_SOFT_TEST_MACHINE_USER_DATA_BASE, marker,
                sizeof(marker)) != LIB_STATUS_OK ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) !=
                LIB_STATUS_OK;
        if (!failed && denied) {
            failed |= state.port.reads != 0u || state.port.writes != 0u ||
                marker[2] != 0x3333u || diagnostic.first_fault.valid ||
                !diagnostic.last_delivered_exception.valid ||
                !(((diagnostic.last_delivered_exception.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_GP)) != 0u) ||
                diagnostic.last_delivered_exception.exception_code != 0u;
        } else if (!failed) {
            failed |= state.port.reads != 1u || state.port.writes != 1u ||
                state.port.last_write != 0x5au || marker[0] != 0x007cu ||
                diagnostic.first_fault.valid ||
                diagnostic.last_delivered_exception.valid;
        }
        if (failed) {
            lib_c_fprintf(lib_c_stderr,
                "case=%u result=%u reads=%u writes=%u marker=%04x/%04x/%04x delivered=%d/%u code=%04x\n",
                (unsigned)test_case, (unsigned)result.reason,
                (unsigned)state.port.reads, (unsigned)state.port.writes,
                marker[0], marker[1], marker[2],
                diagnostic.last_delivered_exception.valid,
                diagnostic.last_delivered_exception.exception_mask,
                diagnostic.last_delivered_exception.exception_code);
        }
    }
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

int main(void)
{
    lib_i32 failed = 0;

    failed |= x86_core_soft_test_machine_iomap_run_case(X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_SOFT_TEST_MACHINE_IOMAP_CASE_ALLOW);
    failed |= x86_core_soft_test_machine_iomap_run_case(X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_SOFT_TEST_MACHINE_IOMAP_CASE_DENY_IN);
    failed |= x86_core_soft_test_machine_iomap_run_case(X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_SOFT_TEST_MACHINE_IOMAP_CASE_DENY_OUT);
    failed |= x86_core_soft_test_machine_iomap_run_case(X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_SOFT_TEST_MACHINE_IOMAP_CASE_TRUNCATED_WORD);
    failed |= x86_core_soft_test_machine_iomap_run_case(X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_SOFT_TEST_MACHINE_IOMAP_CASE_IOPL_BYPASS);
    failed |= x86_core_soft_test_machine_iomap_run_case(X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_SOFT_TEST_MACHINE_IOMAP_CASE_IOPL_BYPASS);
    failed |= x86_core_soft_test_machine_iomap_run_case(X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_SOFT_TEST_MACHINE_IOMAP_CASE_DENY_IN);
    if (failed) return 1;
    lib_c_printf("TSS-IOMAP:CORPUS:OK\n");
    lib_c_printf("TSS-IOMAP:OK\n");
    return 0;
}
