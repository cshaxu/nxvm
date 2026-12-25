#include "debug_fixture.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-soft/machine/machine.h"

#define X86_CORE_SOFT_TEST_MACHINE_PAGING_GDT_POINTER 0x0100u
#define X86_CORE_SOFT_TEST_MACHINE_GDT_ADDRESS 0x0300u
#define X86_CORE_SOFT_TEST_MACHINE_PROTECTED_CODE 0x0040u
#define X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY 0x1000u
#define X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE 0x2000u
#define X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND 0x3000u
#define X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY_RELOAD 0x4000u
#define X86_CORE_SOFT_TEST_MACHINE_DATA_PHYSICAL 0x5000u
#define X86_CORE_SOFT_TEST_MACHINE_STACK_PHYSICAL 0x6000u
#define X86_CORE_SOFT_TEST_MACHINE_RELOAD_DATA_PHYSICAL 0xb000u
#define X86_CORE_SOFT_TEST_MACHINE_PERMISSION_CODE 0x7000u
#define X86_CORE_SOFT_TEST_MACHINE_CROSS_CODE_PHYSICAL 0x8000u
#define X86_CORE_SOFT_TEST_MACHINE_CROSS_DATA_FIRST 0x9000u
#define X86_CORE_SOFT_TEST_MACHINE_CROSS_DATA_SECOND 0xa000u
#define X86_CORE_SOFT_TEST_MACHINE_DATA_LINEAR 0x00403000u
#define X86_CORE_SOFT_TEST_MACHINE_CODE_SELECTOR 0x0008u
#define X86_CORE_SOFT_TEST_MACHINE_DATA_SELECTOR 0x0010u
#define X86_CORE_SOFT_TEST_MACHINE_USER_CODE_SELECTOR 0x001bu
#define X86_CORE_SOFT_TEST_MACHINE_USER_DATA_SELECTOR 0x0023u

#define X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT 0x00000001u
#define X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE 0x00000002u
#define X86_CORE_SOFT_TEST_MACHINE_PAGE_US 0x00000004u
#define X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED 0x00000020u
#define X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRTY 0x00000040u
#define X86_CORE_SOFT_TEST_MACHINE_80386_FORMER_WP_BIT 0x00010000u

typedef struct x86_core_soft_test_machine_paging_machine {
    x86_core_base_machine_context *machine;
    lib_status reset_status;
} x86_core_soft_test_machine_paging_machine;

typedef struct x86_core_soft_test_machine_paging_trace_probe {
    x86_core_base_machine_trace_event events[4096];
    lib_u32 count;
} x86_core_soft_test_machine_paging_trace_probe;

static void x86_core_soft_test_machine_paging_trace(void *opaque, const x86_core_base_machine_trace_event *event)
{
    x86_core_soft_test_machine_paging_trace_probe *probe = (x86_core_soft_test_machine_paging_trace_probe *)opaque;

    if (probe != LIB_NULL && event != LIB_NULL && probe->count < 4096u) {
        probe->events[probe->count++] = *event;
    }
}

static lib_i32 x86_core_soft_test_machine_paging_has_provenance_pair(const x86_core_soft_test_machine_paging_trace_probe *probe,
    x86_core_base_machine_transaction_kind kind,
    x86_core_base_cpu_memory_access_provenance provenance)
{
    lib_u32 index;

    if (probe == LIB_NULL) return 0;
    for (index = 0u; index + 1u < probe->count; ++index) {
        if (probe->events[index].type == X86_CORE_BASE_MACHINE_TRACE_TRANSACTION_BEGIN &&
            probe->events[index + 1u].type == X86_CORE_BASE_MACHINE_TRACE_TRANSACTION_COMMIT &&
            (probe->events[index].detail & 0xffu) ==
                X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_CPU &&
            ((probe->events[index].detail >> 8u) & 0xffu) == kind &&
            (probe->events[index].detail >> 16u) == provenance) return 1;
    }
    return 0;
}

static void x86_core_soft_test_machine_paging_reset(void *opaque)
{
    x86_core_soft_test_machine_paging_machine *state = (x86_core_soft_test_machine_paging_machine *)opaque;

    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP)
    };
    if (state != LIB_NULL) state->reset_status =
        x86_core_soft_cpu_debug_patch_registers(
            state->machine->executor_cpu_execution, &entry);
}

static const x86_core_base_machine_execution_provider x86_core_soft_test_machine_paging_provider = {
    x86_core_soft_test_machine_paging_reset,
    LIB_NULL
};

static lib_i32 x86_core_soft_test_machine_paging_prepare(x86_core_soft_test_machine_paging_machine *state,
    x86_core_base_cpu_profile profile)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = profile,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };

    if (state == LIB_NULL) return 0;
    lib_memory_set(state, 0, sizeof(*state));
    if (x86_core_base_machine_neutral_create(&config, &state->machine) != LIB_STATUS_OK ||
        state->machine == LIB_NULL) return 0;
    if (x86_core_base_machine_bind_execution_provider(state->machine,
            &x86_core_soft_test_machine_paging_provider, state) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(state->machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(state->machine) != LIB_STATUS_OK ||
        state->reset_status != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(state->machine);
        state->machine = LIB_NULL;
        return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_machine_paging_read_u32(x86_core_base_machine_context *machine, lib_u32 address,
    lib_u32 *out_value)
{
    return x86_core_base_machine_memory_inspect(machine, address, out_value,
        sizeof(*out_value)) == LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_paging_install_gdt(x86_core_base_machine_context *machine)
{
    static const lib_u8 gdt_pointer[] = {
        0x27u, 0x00u, 0x00u, 0x03u, 0x00u, 0x00u
    };
    static const lib_u8 gdt[] = {
        0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u,
        0xffu, 0xffu, 0x00u, 0x00u, 0x00u, 0x9au, 0x00u, 0x00u,
        0xffu, 0xffu, 0x00u, 0x00u, 0x00u, 0x92u, 0x00u, 0x00u,
        0xffu, 0xffu, 0x00u, 0x00u, 0x00u, 0xfau, 0x8fu, 0x00u,
        0xffu, 0xffu, 0x00u, 0x00u, 0x00u, 0xf2u, 0x8fu, 0x00u
    };

    return x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_PAGING_GDT_POINTER, gdt_pointer,
        sizeof(gdt_pointer)) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_GDT_ADDRESS, gdt,
            sizeof(gdt)) == LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_paging_install_tables(x86_core_base_machine_context *machine, lib_u32 code_entry,
    lib_u32 data_entry, lib_u32 stack_entry)
{
    return x86_core_soft_test_machine_fixture_write_u32(machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY,
               X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE) &&
        x86_core_soft_test_machine_fixture_write_u32(machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE, code_entry) &&
        x86_core_soft_test_machine_fixture_write_u32(machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 3u * 4u, data_entry) &&
        x86_core_soft_test_machine_fixture_write_u32(machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 4u * 4u, stack_entry);
}

static lib_i32 x86_core_soft_test_machine_paging_write_bootstrap(x86_core_base_machine_context *machine,
    const lib_u8 *protected_code, lib_size protected_code_size)
{
    static const lib_u8 real_code[] = {
        0x0fu, 0x01u, 0x16u, 0x00u, 0x01u,
        0xb8u, 0x01u, 0x00u,
        0x0fu, 0x01u, 0xf0u,
        0xb8u, 0x10u, 0x00u,
        0x8eu, 0xd8u,
        0x8eu, 0xd0u,
        0xeau, 0x40u, 0x00u, 0x08u, 0x00u
    };
    return x86_core_soft_test_machine_paging_install_gdt(machine) &&
        x86_core_base_machine_memory_write(machine, 0u, real_code, sizeof(real_code)) ==
            LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_PROTECTED_CODE, protected_code,
            protected_code_size) == LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_paging_run(x86_core_base_machine_context *machine, lib_i32 expect_fault,
    x86_core_base_machine_run_result *out_result,
    x86_core_base_cpu_diagnostic *out_diagnostic)
{
    const x86_core_base_machine_run_budget budget = { 128u, 0u };

    return x86_core_base_machine_run(machine, budget, out_result) == LIB_STATUS_OK &&
        out_result->reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
        (!expect_fault || out_result->detail == X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN) &&
        x86_core_base_machine_get_cpu_diagnostic(machine, out_diagnostic) == LIB_STATUS_OK;
}

/* Re-enter a halted fixture through the CPU-owned prepared-entry boundary. */
static lib_i32 x86_core_soft_test_machine_paging_resume_at(x86_core_base_machine_context *machine, lib_u16 cs,
    lib_u16 ds, lib_u16 ss, lib_u16 ip, lib_u32 flags)
{
    x86_core_base_cpu_debug_cpu_snapshot cpu;
    x86_core_base_machine_cpu_prepared_entry *entry = LIB_NULL;
    x86_core_base_cpu_entry_plan_state state;

    if (x86_core_base_machine_debug_capture_cpu_snapshot(machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &cpu) != LIB_STATUS_OK) return 0;
    state = (x86_core_base_cpu_entry_plan_state) {
        .cs = cs, .ds = ds, .es = cpu.es.selector, .ss = ss,
        .ip = ip, .sp = (lib_u16)cpu.esp,
        .eax = cpu.eax, .ebx = cpu.ebx, .ecx = cpu.ecx, .edx = cpu.edx,
        .esi = cpu.esi, .edi = cpu.edi, .ebp = cpu.ebp, .eflags = flags
    };
    if (x86_core_soft_cpu_prepare_entry(machine->executor_cpu_execution,
            &state, &entry) != LIB_STATUS_OK || entry == LIB_NULL) return 0;
    x86_core_soft_cpu_finish_entry(entry, LIB_TRUE);
    return 1;
}

static lib_i32 x86_core_soft_test_machine_paging_test_delivered_page_fault(void)
{
    static const lib_u8 protected_code[] = {
        0x0fu, 0x01u, 0x1eu, 0x00u, 0x06u,
        0xbcu, 0x00u, 0x50u,
        0x66u, 0xb8u, 0x00u, 0x10u, 0x00u, 0x00u,
        0x0fu, 0x22u, 0xd8u,
        0x66u, 0xb8u, 0x01u, 0x00u, 0x00u, 0x80u,
        0x0fu, 0x22u, 0xc0u,
        0xf4u
    };
    static const lib_u8 faulting_code[] = { 0xa1u, 0x00u, 0x90u };
    static const lib_u8 hlt[] = { 0xf4u };
    static const lib_u8 idt_pointer[] = {
        0x77u, 0x00u, 0x00u, 0x05u, 0x00u, 0x00u
    };
    const lib_u8 gate[] = { 0x00u, 0x01u, 0x08u, 0x00u,
        0x00u, 0x8eu, 0x00u, 0x00u };
    const lib_u32 code_entry = X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    const lib_u32 data_entry = X86_CORE_SOFT_TEST_MACHINE_DATA_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    const lib_u32 stack_entry = X86_CORE_SOFT_TEST_MACHINE_STACK_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    x86_core_soft_test_machine_paging_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    x86_core_base_cpu_debug_cpu_snapshot before = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_u32 frame[4] = { 0u, 0u, 0u, 0u };
    lib_i32 failed = !x86_core_soft_test_machine_paging_prepare(&state, X86_CORE_BASE_CPU_PROFILE_80386);

    if (!failed) {
        if (!failed) failed |= !x86_core_soft_test_machine_paging_install_tables(state.machine, code_entry, data_entry,
            stack_entry) || !x86_core_soft_test_machine_paging_write_bootstrap(state.machine, protected_code,
            sizeof(protected_code));
        if (!failed) failed |= x86_core_base_machine_memory_write(state.machine, 0x0600u,
            idt_pointer, sizeof(idt_pointer)) != LIB_STATUS_OK;
        if (!failed) failed |= !x86_core_soft_test_machine_paging_run(state.machine, 0, &result, &diagnostic);
    }
    if (!failed) {
        if (!failed) failed |= x86_core_base_machine_memory_write(state.machine, 0x0500u + 14u * 8u,
            gate, sizeof(gate)) != LIB_STATUS_OK || x86_core_base_machine_memory_write(
            state.machine, 0x0080u, faulting_code, sizeof(faulting_code)) !=
            LIB_STATUS_OK || x86_core_base_machine_memory_write(state.machine, 0x0100u,
            hlt, sizeof(hlt)) != LIB_STATUS_OK;
        if (!failed) failed |= !x86_core_soft_test_machine_paging_resume_at(state.machine, X86_CORE_SOFT_TEST_MACHINE_CODE_SELECTOR,
            X86_CORE_SOFT_TEST_MACHINE_DATA_SELECTOR, X86_CORE_SOFT_TEST_MACHINE_DATA_SELECTOR, 0x0080u,
            X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF);
        if (!failed) failed |= x86_core_base_machine_debug_write_register(state.machine,
            X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF |
            X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF) != LIB_STATUS_OK;
        if (!failed) failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK;
        if (!failed) failed |= x86_core_base_machine_run(state.machine, (x86_core_base_machine_run_budget){ 1u, 0u },
            &result) != LIB_STATUS_OK || result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) !=
            LIB_STATUS_OK;
        if (!failed) failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK;
        if (!failed) failed |= diagnostic.first_fault.valid ||
            !diagnostic.last_delivered_exception.valid || !(((diagnostic.last_delivered_exception.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_PF)) != 0u) || diagnostic.last_delivered_exception.exception_code != 0u ||
            after.eip != 0x0100u || after.cr2 != 0x00009000u ||
            after.esp != 0x00004ff0u || x86_core_base_machine_debug_read_linear(
                state.machine, after.ss.base + after.esp,
                frame, sizeof(frame)) != LIB_STATUS_OK || frame[0] != 0u ||
            frame[1] != 0x0080u || frame[2] != X86_CORE_SOFT_TEST_MACHINE_CODE_SELECTOR ||
            frame[3] != (before.eflags | 0x00010000u) || after.eax != before.eax ||
            after.ebx != before.ebx || after.ecx != before.ecx ||
            after.edx != before.edx || after.ebp != before.ebp ||
            after.esi != before.esi || after.edi != before.edi;
    }
    if (!failed) {
        if (!failed) failed |= x86_core_base_machine_run(state.machine, (x86_core_base_machine_run_budget){ 1u, 0u },
            &result) != LIB_STATUS_OK || result.reason !=
            X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
        if (!failed) failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
            after.eip != 0x0101u;
    }
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_paging_test_valid_path(x86_core_base_cpu_profile profile)
{
    lib_u8 protected_code[] = {
        0xbcu, 0x00u, 0x50u,
        0x66u, 0xb8u, 0x00u, 0x10u, 0x00u, 0x00u,
        0x0fu, 0x22u, 0xd8u,
        0x66u, 0xb8u, 0x01u, 0x00u, 0x00u, 0x80u,
        0x0fu, 0x22u, 0xc0u,
        0x0fu, 0x20u, 0xc1u,
        0x0fu, 0x20u, 0xd2u,
        0xbbu, 0x00u, 0x30u,
        0xb8u, 0x34u, 0x12u,
        0x89u, 0x07u,
        0x50u,
        0x5eu,
        0xf4u
    };
    const lib_u32 upper = profile == X86_CORE_BASE_CPU_PROFILE_AM386SXLV ? 0x01000000u : 0u;
    const lib_u32 code_entry = upper | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    const lib_u32 data_entry = upper | X86_CORE_SOFT_TEST_MACHINE_DATA_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    const lib_u32 stack_entry = upper | X86_CORE_SOFT_TEST_MACHINE_STACK_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    x86_core_soft_test_machine_paging_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    lib_u16 data = 0u;
    lib_u32 pde = 0u;
    lib_u32 pte_code = 0u;
    lib_u32 pte_data = 0u;
    lib_u32 pte_stack = 0u;
    lib_u32 pre_cr0 = 0u;
    lib_u32 pre_cr2 = 0u;
    lib_u32 pre_cr3 = 0u;
    lib_u32 pre_ecx = 0u;
    lib_u32 pre_edx = 0u;
    x86_core_base_cpu_debug_cpu_snapshot cpu = {0};
    x86_core_soft_test_machine_paging_trace_probe trace = {{{0}}, 0u};
    const x86_core_base_machine_trace_provider trace_provider = { x86_core_soft_test_machine_paging_trace, &trace };
    lib_i32 ran = 0;
    lib_i32 registers = 0;
    lib_i32 data_ok = 0;
    lib_i32 entries_read = 0;
    lib_i32 entries_ok = 0;
    lib_i32 provenance_ok = 0;
    lib_i32 reset_ok = 0;
    lib_i32 failed = !x86_core_soft_test_machine_paging_prepare(&state, profile);
    protected_code[8] = (lib_u8)(upper >> 24u);

    if (!failed) {
        if (!failed) failed |= x86_core_base_machine_set_trace_provider(state.machine,
            &trace_provider) != LIB_STATUS_OK;
        if (!failed) failed |= !x86_core_soft_test_machine_paging_install_tables(state.machine, code_entry, data_entry,
            stack_entry);
        if (!failed) failed |= !x86_core_soft_test_machine_paging_write_bootstrap(state.machine, protected_code,
            sizeof(protected_code));
        if (!failed) {
            ran = x86_core_soft_test_machine_paging_run(state.machine, 0, &result, &diagnostic);
            failed |= !ran;
        }
        if (!failed) failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &cpu) != LIB_STATUS_OK;
        pre_cr0 = cpu.cr0;
        pre_cr2 = cpu.cr2;
        pre_cr3 = cpu.cr3;
        pre_ecx = cpu.ecx;
        pre_edx = cpu.edx;
        if (!failed) {
            registers = !diagnostic.first_fault.valid &&
                pre_cr0 == (X86_CORE_BASE_VCPU_CR0_PE | X86_CORE_BASE_VCPU_CR0_PG) && pre_cr2 == 0u &&
                pre_cr3 == (X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY | upper) && pre_ecx ==
                    (X86_CORE_BASE_VCPU_CR0_PE | X86_CORE_BASE_VCPU_CR0_PG) && pre_edx == 0u;
            failed |= !registers;
        }
        if (!failed) {
            data_ok = x86_core_base_machine_memory_read(state.machine, X86_CORE_SOFT_TEST_MACHINE_DATA_PHYSICAL,
                &data, sizeof(data)) == LIB_STATUS_OK && data == 0x1234u;
            failed |= !data_ok;
        }
        if (!failed) {
            entries_read = x86_core_soft_test_machine_paging_read_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY, &pde) &&
                x86_core_soft_test_machine_paging_read_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE, &pte_code) &&
                x86_core_soft_test_machine_paging_read_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 3u * 4u,
                    &pte_data) && x86_core_soft_test_machine_paging_read_u32(state.machine,
                    X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 4u * 4u, &pte_stack);
            failed |= !entries_read;
        }
        if (!failed) {
            entries_ok = (pde & X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED) != 0u &&
                (pte_code & X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED) != 0u &&
                (pte_data & (X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED | X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRTY)) ==
                    (X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED | X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRTY) &&
                (pte_stack & (X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED | X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRTY)) ==
                    (X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED | X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRTY);
            failed |= !entries_ok;
        }
        if (!failed) {
            provenance_ok = x86_core_soft_test_machine_paging_has_provenance_pair(&trace,
                    X86_CORE_BASE_MACHINE_TRANSACTION_CPU_MEMORY_READ,
                    X86_CORE_BASE_CPU_MEMORY_ACCESS_PAGE_TABLE_READ) &&
                x86_core_soft_test_machine_paging_has_provenance_pair(&trace,
                    X86_CORE_BASE_MACHINE_TRANSACTION_CPU_MEMORY_WRITE,
                    X86_CORE_BASE_CPU_MEMORY_ACCESS_PAGE_TABLE_WRITE);
            failed |= !provenance_ok;
        }
        if (!failed) {
            reset_ok = x86_core_base_machine_reset(state.machine) == LIB_STATUS_OK &&
                state.reset_status == LIB_STATUS_OK &&
                x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
                    X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &cpu) == LIB_STATUS_OK &&
                cpu.cr0 == 0u && cpu.cr2 == 0u && cpu.cr3 == 0u;
            failed |= !reset_ok;
        }
        if (!failed) failed |= !ran || !registers || !data_ok || !entries_read ||
            !entries_ok || !provenance_ok || !reset_ok;
        if (failed) {
            lib_c_fprintf(lib_c_stderr,
                "valid result=%llu/%d fault=%d/%08x cr0=%08x cr2=%08x cr3=%08x ecx=%08x edx=%08x data=%04x pde=%08x pte=%08x/%08x/%08x\n",
                result.executed, result.reason, diagnostic.first_fault.valid,
                diagnostic.first_fault.exception_mask, pre_cr0, pre_cr2,
                pre_cr3, pre_ecx, pre_edx, data, pde, pte_code, pte_data,
                pte_stack);
            lib_c_fprintf(lib_c_stderr,
                "valid checks ran=%d regs=%d data=%d reads=%d entries=%d provenance=%d reset=%d\n",
                ran, registers, data_ok, entries_read, entries_ok, provenance_ok,
                reset_ok);
        }
    }
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_paging_test_fault(lib_u32 code_entry, lib_u32 data_entry,
    lib_u32 stack_entry, const lib_u8 *protected_code,
    lib_size protected_code_size)
{
    x86_core_soft_test_machine_paging_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    x86_core_base_cpu_debug_cpu_snapshot cpu = {0};
    lib_i32 failed = !x86_core_soft_test_machine_paging_prepare(&state, X86_CORE_BASE_CPU_PROFILE_80386);

    if (!failed) {
        if (!failed) failed |= !x86_core_soft_test_machine_paging_install_tables(state.machine, code_entry, data_entry,
            stack_entry);
        if (!failed) failed |= !x86_core_soft_test_machine_paging_write_bootstrap(state.machine, protected_code,
            protected_code_size);
        if (!failed) failed |= !x86_core_soft_test_machine_paging_run(state.machine, 1, &result, &diagnostic);
        if (!failed) failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &cpu) != LIB_STATUS_OK;
        if (!failed) failed |= result.detail != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN;
        if (failed) {
            lib_c_fprintf(lib_c_stderr,
                "receiverless-fault result=%llu/%d diag=%d/%08x/%08x point=%04x:%08x cr2=%08x\n",
                result.executed, result.reason, diagnostic.first_fault.valid,
                diagnostic.first_fault.exception_mask,
                diagnostic.first_fault.exception_code,
                diagnostic.first_fault.point.cs,
                diagnostic.first_fault.point.linear_pc, cpu.cr2);
        }
    }
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_paging_test_page_faults(void)
{
    static const lib_u8 enable_only[] = {
        0x66u, 0xb8u, 0x00u, 0x10u, 0x00u, 0x00u,
        0x0fu, 0x22u, 0xd8u,
        0x66u, 0xb8u, 0x01u, 0x00u, 0x00u, 0x80u,
        0x0fu, 0x22u, 0xc0u
    };
    static const lib_u8 data_read[] = {
        0x66u, 0xb8u, 0x00u, 0x10u, 0x00u, 0x00u,
        0x0fu, 0x22u, 0xd8u,
        0x66u, 0xb8u, 0x01u, 0x00u, 0x00u, 0x80u,
        0x0fu, 0x22u, 0xc0u,
        0xbbu, 0x00u, 0x30u,
        0x8bu, 0x07u
    };
    static const lib_u8 stack_write[] = {
        0xbcu, 0x00u, 0x50u,
        0x66u, 0xb8u, 0x00u, 0x10u, 0x00u, 0x00u,
        0x0fu, 0x22u, 0xd8u,
        0x66u, 0xb8u, 0x01u, 0x00u, 0x00u, 0x80u,
        0x0fu, 0x22u, 0xc0u,
        0x50u
    };
    const lib_u32 code = X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    const lib_u32 data = X86_CORE_SOFT_TEST_MACHINE_DATA_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    const lib_u32 stack = X86_CORE_SOFT_TEST_MACHINE_STACK_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    lib_i32 failed = 0;

    if (!failed) failed |= x86_core_soft_test_machine_paging_test_fault(0u, data, stack, enable_only,
        sizeof(enable_only));
    if (!failed) failed |= x86_core_soft_test_machine_paging_test_fault(code, 0u, stack, data_read,
        sizeof(data_read));
    if (!failed) failed |= x86_core_soft_test_machine_paging_test_fault(code, data, 0u, stack_write,
        sizeof(stack_write));
    return failed;
}

static lib_i32 x86_core_soft_test_machine_paging_test_cr3_directory_reload(void)
{
    static const lib_u8 protected_code[] = {
        0xbcu, 0x00u, 0x50u,
        0x66u, 0xb8u, 0x00u, 0x10u, 0x00u, 0x00u,
        0x0fu, 0x22u, 0xd8u,
        0x66u, 0xb8u, 0x01u, 0x00u, 0x00u, 0x80u,
        0x0fu, 0x22u, 0xc0u,
        0xbbu, 0x00u, 0x30u,
        0x66u, 0x67u, 0x8bu, 0x03u,
        0x66u, 0xb9u, 0x00u, 0x40u, 0x00u, 0x00u,
        0x0fu, 0x22u, 0xd9u,
        0x66u, 0x67u, 0x8bu, 0x13u,
        0xf4u
    };
    const lib_u32 present_writable = X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    const lib_u32 first_value = 0x11223344u;
    const lib_u32 second_value = 0x55667788u;
    x86_core_soft_test_machine_paging_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    x86_core_base_cpu_debug_cpu_snapshot cpu = {0};
    lib_i32 failed = !x86_core_soft_test_machine_paging_prepare(&state, X86_CORE_BASE_CPU_PROFILE_80386);

    if (!failed) {
        if (!failed) failed |= !x86_core_soft_test_machine_fixture_write_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY,
                X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE | present_writable) ||
            !x86_core_soft_test_machine_fixture_write_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE,
                present_writable) ||
            !x86_core_soft_test_machine_fixture_write_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 3u * 4u,
                X86_CORE_SOFT_TEST_MACHINE_DATA_PHYSICAL | present_writable) ||
            !x86_core_soft_test_machine_fixture_write_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY_RELOAD,
                X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND | present_writable) ||
            !x86_core_soft_test_machine_fixture_write_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND,
                present_writable) ||
            !x86_core_soft_test_machine_fixture_write_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND + 3u * 4u,
                X86_CORE_SOFT_TEST_MACHINE_RELOAD_DATA_PHYSICAL | present_writable) ||
            x86_core_base_machine_memory_write(state.machine, X86_CORE_SOFT_TEST_MACHINE_DATA_PHYSICAL,
                &first_value, sizeof(first_value)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(state.machine, X86_CORE_SOFT_TEST_MACHINE_RELOAD_DATA_PHYSICAL,
                &second_value, sizeof(second_value)) != LIB_STATUS_OK ||
            !x86_core_soft_test_machine_paging_write_bootstrap(state.machine, protected_code,
                sizeof(protected_code));
    }
    if (!failed) {
        if (!failed) failed |= !x86_core_soft_test_machine_paging_run(state.machine, 0, &result, &diagnostic);
        if (!failed) failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &cpu) != LIB_STATUS_OK;
        if (!failed) failed |= diagnostic.first_fault.valid || cpu.cr0 !=
            (X86_CORE_BASE_VCPU_CR0_PE | X86_CORE_BASE_VCPU_CR0_PG) || cpu.cr3 !=
            X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY_RELOAD || cpu.eax != first_value ||
            cpu.ecx != X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY_RELOAD || cpu.edx !=
            second_value || cpu.ebx != 0x00003000u || cpu.eip !=
            X86_CORE_SOFT_TEST_MACHINE_PROTECTED_CODE + sizeof(protected_code) ||
            cpu.eflags != 0x00000002u ||
            cpu.esp != 0x00005000u || cpu.ebp != 0u ||
            cpu.esi != 0u || cpu.edi != 0u;
    }
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_paging_permission_read(x86_core_base_machine_context *machine,
    lib_u32 physical, void *out_data, lib_size bytes);
static lib_i32 x86_core_soft_test_machine_paging_permission_prepare(x86_core_soft_test_machine_paging_machine *state,
    const lib_u8 *program, lib_size program_size,
    lib_u32 pde_code, lib_u32 pde_data,
    lib_u32 pte_code, lib_u32 pte_data,
    lib_u32 pte_stack, lib_i32 user, lib_i32 set_reserved_cr0_bit,
    lib_u32 *out_program_eip);

static lib_i32 x86_core_soft_test_machine_paging_test_cached_translation(void)
{
    static const lib_u8 program[] = {
        0x66u, 0x67u, 0x8bu, 0x03u,
        0x66u, 0x67u, 0x8bu, 0x13u,
        0x0fu, 0x20u, 0xd9u, 0x0fu, 0x22u, 0xd9u,
        0x66u, 0x67u, 0x8bu, 0x13u
    };
    const lib_u32 entry = X86_CORE_SOFT_TEST_MACHINE_DATA_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    const lib_u32 replacement = X86_CORE_SOFT_TEST_MACHINE_RELOAD_DATA_PHYSICAL |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    const lib_u32 first_value = 0x10203040u;
    const lib_u32 second_value = 0x50607080u;
    x86_core_soft_test_machine_paging_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    x86_core_base_cpu_debug_cpu_snapshot cpu = {0};
    lib_u32 pte = 0u;
    lib_i32 failed = !x86_core_soft_test_machine_paging_permission_prepare(&state, program, sizeof(program),
        X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE,
        X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE,
        X86_CORE_SOFT_TEST_MACHINE_PERMISSION_CODE | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE,
        entry, X86_CORE_SOFT_TEST_MACHINE_STACK_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE,
        0, 0, LIB_NULL);

    if (!failed) {
        if (!failed) failed |= x86_core_base_machine_memory_write(state.machine, X86_CORE_SOFT_TEST_MACHINE_DATA_PHYSICAL,
                &first_value, sizeof(first_value)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(state.machine, X86_CORE_SOFT_TEST_MACHINE_RELOAD_DATA_PHYSICAL,
                &second_value, sizeof(second_value)) != LIB_STATUS_OK ||
            x86_core_base_machine_run(state.machine, (x86_core_base_machine_run_budget){ 1u, 0u },
                &result) != LIB_STATUS_OK || result.reason !=
                X86_CORE_BASE_MACHINE_STOP_BUDGET || x86_core_base_machine_get_cpu_diagnostic(
                state.machine, &diagnostic) != LIB_STATUS_OK;
        if (!failed) failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &cpu) != LIB_STATUS_OK;
        if (!failed) failed |= diagnostic.first_fault.valid || cpu.eax != first_value ||
            cpu.eip != 4u || cpu.edx != 0x00000300u || cpu.cr3 !=
            X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY || cpu.eflags != 0x00000002u;
    }
    if (!failed) {
        if (!failed) failed |= !x86_core_soft_test_machine_fixture_write_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND +
                3u * 4u, replacement) || x86_core_base_machine_run(state.machine,
                (x86_core_base_machine_run_budget){ 1u, 0u }, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) !=
                LIB_STATUS_OK;
        if (!failed) failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &cpu) != LIB_STATUS_OK;
        if (!failed) failed |= diagnostic.first_fault.valid || cpu.eax != first_value ||
            cpu.edx != first_value || cpu.eip != 8u ||
            cpu.cr3 != X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY || cpu.eflags !=
                0x00000002u || !x86_core_soft_test_machine_paging_permission_read(state.machine,
                X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND + 3u * 4u, &pte, sizeof(pte)) ||
            pte != replacement;
    }
    if (!failed) {
        /* Reloading the same CR3, not editing the PTE alone, publishes the
         * replacement translation to subsequent guest accesses. */
        failed |= x86_core_base_machine_run(state.machine,
            (x86_core_base_machine_run_budget){3u, 0u}, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &cpu) != LIB_STATUS_OK;
        if (!failed) failed |= cpu.edx != second_value || cpu.eip != sizeof(program) ||
            cpu.cr3 != X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY ||
            !x86_core_soft_test_machine_paging_permission_read(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND + 3u * 4u,
                &pte, sizeof(pte)) || pte != (replacement | X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED);
    }
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

typedef enum x86_core_soft_test_machine_paging_permission_access {
    X86_CORE_SOFT_TEST_MACHINE_PAGING_PERMISSION_FETCH,
    X86_CORE_SOFT_TEST_MACHINE_PAGING_PERMISSION_READ,
    X86_CORE_SOFT_TEST_MACHINE_PAGING_PERMISSION_WRITE,
    X86_CORE_SOFT_TEST_MACHINE_PAGING_PERMISSION_STACK
} x86_core_soft_test_machine_paging_permission_access;

static lib_i32 x86_core_soft_test_machine_paging_permission_install(x86_core_base_machine_context *machine,
    lib_u32 pde_code, lib_u32 pde_data, lib_u32 pte_code,
    lib_u32 pte_data, lib_u32 pte_stack)
{
    return x86_core_base_machine_memory_write_physical(machine->executor_memory,
               X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY, lib_pointer_to_uptr(&(pde_code)),
               sizeof(pde_code), LIB_TRUE) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write_physical(machine->executor_memory,
            X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY + 4u, lib_pointer_to_uptr(&(pde_data)),
            sizeof(pde_data), LIB_TRUE) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write_physical(machine->executor_memory,
            X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 7u * 4u, lib_pointer_to_uptr(&(pte_code)), sizeof(pte_code), LIB_TRUE) ==
                LIB_STATUS_OK &&
        x86_core_base_machine_memory_write_physical(machine->executor_memory,
            X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 4u * 4u, lib_pointer_to_uptr(&(pte_stack)),
            sizeof(pte_stack), LIB_TRUE) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write_physical(machine->executor_memory,
            X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND + 3u * 4u, lib_pointer_to_uptr(&(pte_data)),
            sizeof(pte_data), LIB_TRUE) == LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_paging_permission_read(x86_core_base_machine_context *machine, lib_u32 physical,
    void *out_data, lib_size bytes)
{
    return machine != LIB_NULL && x86_core_base_machine_memory_inspect(machine, physical, out_data,
        bytes) == LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_paging_permission_prepare(x86_core_soft_test_machine_paging_machine *state,
    const lib_u8 *program, lib_size program_size, lib_u32 pde_code,
    lib_u32 pde_data, lib_u32 pte_code, lib_u32 pte_data,
    lib_u32 pte_stack, lib_i32 user, lib_i32 set_reserved_cr0_bit,
    lib_u32 *out_program_eip)
{
    static const lib_u8 enable_paging[] = {
        0xbcu, 0x00u, 0x50u,
        0x66u, 0xb8u, 0x00u, 0x10u, 0x00u, 0x00u,
        0x0fu, 0x22u, 0xd8u,
        0x66u, 0xb8u, 0x01u, 0x00u, 0x00u, 0x80u,
        0x0fu, 0x22u, 0xc0u,
        0xf4u
    };
    lib_u8 protected_code[64u] = {0};
    lib_u16 data = 0x1234u;
    lib_u16 stack = 0xaaaau;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    lib_u32 initial_pde = X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    lib_u32 initial_pte = X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    x86_core_base_cpu_debug_cpu_snapshot prepared = {0};
    lib_i32 failed;

    if (state == LIB_NULL) return 0;
    lib_memory_set(state, 0, sizeof(*state));
    failed = program_size > sizeof(protected_code) -
        sizeof(enable_paging) || !x86_core_soft_test_machine_paging_prepare(state,
        X86_CORE_BASE_CPU_PROFILE_80386);

    if (!failed) {
        lib_memory_copy(protected_code, enable_paging, sizeof(enable_paging));
        lib_memory_copy(protected_code + sizeof(enable_paging), program, program_size);
        if (!failed) failed |= !x86_core_soft_test_machine_paging_permission_install(state->machine, initial_pde,
            X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE,
            initial_pte, X86_CORE_SOFT_TEST_MACHINE_DATA_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
            X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE, X86_CORE_SOFT_TEST_MACHINE_STACK_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
            X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE);
        if (!failed) failed |= !x86_core_soft_test_machine_fixture_write_u32(state->machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE, initial_pte);
        if (!failed) failed |= !x86_core_soft_test_machine_paging_write_bootstrap(state->machine, protected_code,
            sizeof(enable_paging) + program_size);
        if (!failed) failed |= x86_core_base_machine_memory_write(state->machine, X86_CORE_SOFT_TEST_MACHINE_PERMISSION_CODE,
            program, program_size) != LIB_STATUS_OK;
        if (!failed) failed |= x86_core_base_machine_memory_write(state->machine, X86_CORE_SOFT_TEST_MACHINE_DATA_PHYSICAL,
            &data, sizeof(data)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(state->machine, X86_CORE_SOFT_TEST_MACHINE_STACK_PHYSICAL +
                0xffeu, &stack, sizeof(stack)) != LIB_STATUS_OK;
        if (!failed) failed |= !x86_core_soft_test_machine_paging_run(state->machine, 0, &result, &diagnostic);
        /* Load the intended caches from real descriptors before installing the
         * restrictive page permissions whose effects are under test. */
        const lib_u8 code_descriptor[] = {
            0xffu, 0xffu, 0x00u, 0x70u, 0x00u,
            user ? 0xfau : 0x9au, 0x00u, 0x00u
        };
        const lib_u8 data_descriptor[] = {
            0xffu, 0xffu, 0x00u, 0x00u, 0x00u,
            user ? 0xf2u : 0x92u, 0x8fu, 0x00u
        };
        if (!failed) failed |= x86_core_base_machine_debug_write_register(state->machine,
            X86_CORE_BASE_CPU_DEBUG_CR0, X86_CORE_BASE_VCPU_CR0_PE) != LIB_STATUS_OK;
        if (!failed) failed |= x86_core_base_machine_memory_write(state->machine, X86_CORE_SOFT_TEST_MACHINE_GDT_ADDRESS +
            (user ? 24u : 8u), code_descriptor, sizeof(code_descriptor)) !=
            LIB_STATUS_OK || x86_core_base_machine_memory_write(state->machine,
            X86_CORE_SOFT_TEST_MACHINE_GDT_ADDRESS + (user ? 32u : 16u), data_descriptor,
            sizeof(data_descriptor)) != LIB_STATUS_OK;
        if (!failed) failed |= x86_core_base_machine_debug_write_register(state->machine,
            X86_CORE_BASE_CPU_DEBUG_EAX, 0xfacebeefu) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_write_register(state->machine,
            X86_CORE_BASE_CPU_DEBUG_EBX, X86_CORE_SOFT_TEST_MACHINE_DATA_LINEAR) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_write_register(state->machine,
            X86_CORE_BASE_CPU_DEBUG_ESP, 0x00005000u) != LIB_STATUS_OK;
        if (!failed) failed |= !x86_core_soft_test_machine_paging_resume_at(state->machine,
            user ? X86_CORE_SOFT_TEST_MACHINE_USER_CODE_SELECTOR : X86_CORE_SOFT_TEST_MACHINE_CODE_SELECTOR,
            user ? X86_CORE_SOFT_TEST_MACHINE_USER_DATA_SELECTOR : X86_CORE_SOFT_TEST_MACHINE_DATA_SELECTOR,
            user ? X86_CORE_SOFT_TEST_MACHINE_USER_DATA_SELECTOR : X86_CORE_SOFT_TEST_MACHINE_DATA_SELECTOR, 0u, 0u);
        if (!failed) failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state->machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &prepared) != LIB_STATUS_OK ||
            prepared.cs.base != X86_CORE_SOFT_TEST_MACHINE_PERMISSION_CODE ||
            prepared.cs.limit != 0xffffu || prepared.cs.dpl != (user ? 3u : 0u) ||
            prepared.ds.limit != 0xffffffffu || prepared.ss.limit != 0xffffffffu ||
            prepared.eip != 0u;
        if (!failed) failed |= !x86_core_soft_test_machine_paging_permission_install(state->machine, pde_code, pde_data,
            pte_code, pte_data, pte_stack);
        if (!failed) failed |= x86_core_base_machine_debug_write_register(state->machine,
            X86_CORE_BASE_CPU_DEBUG_CR0, X86_CORE_BASE_VCPU_CR0_PE | X86_CORE_BASE_VCPU_CR0_PG |
            (set_reserved_cr0_bit ? X86_CORE_SOFT_TEST_MACHINE_80386_FORMER_WP_BIT : 0u)) != LIB_STATUS_OK;
        if (!failed && out_program_eip != LIB_NULL) *out_program_eip =
            0u;
    }
    return !failed;
}

static lib_i32 x86_core_soft_test_machine_paging_permission_expect_fault(x86_core_soft_test_machine_paging_machine *state,
    lib_u32 program_eip, lib_u32 pde_address, lib_u32 pde_initial,
    lib_u32 pte_address,
    lib_u32 pte_initial, x86_core_soft_test_machine_paging_permission_access access)
{
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    x86_core_base_cpu_debug_cpu_snapshot cpu = {0};
    lib_u32 pde = 0u;
    lib_u32 pte = 0u;
    const lib_u32 expected_pde = pde_initial | X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED;
    lib_u16 data = 0u;
    const x86_core_base_machine_run_budget budget = { 32u, 0u };
    lib_i32 failed = x86_core_base_machine_run(state->machine, budget, &result) !=
        LIB_STATUS_OK || result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
        x86_core_base_machine_get_cpu_diagnostic(state->machine, &diagnostic) !=
            LIB_STATUS_OK;

    /* These receiverless probes must terminate through shutdown.  The
     * delivered-page-fault case above owns exact frame/code/CR2 coverage. */
    if (!failed) failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state->machine,
        X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &cpu) != LIB_STATUS_OK;
    if (!failed) failed |= result.detail != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN ||
        cpu.eip != program_eip ||
        cpu.ebx != X86_CORE_SOFT_TEST_MACHINE_DATA_LINEAR || cpu.esp != 0x00005000u ||
        cpu.eflags != 0x00000002u;
    if (access == X86_CORE_SOFT_TEST_MACHINE_PAGING_PERMISSION_READ) failed |= cpu.eax != 0xfacebeefu;
    if (!failed) failed |= !x86_core_soft_test_machine_paging_permission_read(state->machine, pde_address, &pde,
        sizeof(pde)) || !x86_core_soft_test_machine_paging_permission_read(state->machine, pte_address,
            &pte, sizeof(pte)) ||
        pde != expected_pde || pte != pte_initial;
    if (access == X86_CORE_SOFT_TEST_MACHINE_PAGING_PERMISSION_WRITE) {
        if (!failed) failed |= !x86_core_soft_test_machine_paging_permission_read(state->machine, X86_CORE_SOFT_TEST_MACHINE_DATA_PHYSICAL,
            &data, sizeof(data)) || data != 0x1234u;
    } else if (access == X86_CORE_SOFT_TEST_MACHINE_PAGING_PERMISSION_STACK) {
        if (!failed) failed |= !x86_core_soft_test_machine_paging_permission_read(state->machine, X86_CORE_SOFT_TEST_MACHINE_STACK_PHYSICAL +
            0xffeu, &data, sizeof(data)) || data != 0xaaaau;
    }
    if (failed) {
        lib_c_fprintf(lib_c_stderr,
            "fault access=%u result=%u/%u diag=%x/%x eip=%x cr2=%x eax=%x ebx=%x esp=%x flags=%x pde=%x/%x pte=%x/%x\n",
            (unsigned)access, (unsigned)result.executed, (unsigned)result.reason,
            diagnostic.first_fault.exception_mask,
            diagnostic.first_fault.exception_code, cpu.eip, cpu.cr2,
            cpu.eax, cpu.ebx, cpu.esp, cpu.eflags, pde,
            expected_pde, pte, pte_initial);
    }
    return !failed;
}

static lib_i32 x86_core_soft_test_machine_paging_permission_expect_success(x86_core_soft_test_machine_paging_machine *state,
    x86_core_soft_test_machine_paging_permission_access access, lib_u32 pde_address, lib_u32 pte_address)
{
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    x86_core_base_cpu_debug_cpu_snapshot cpu = {0};
    lib_u32 pde = 0u;
    lib_u32 pte = 0u;
    lib_u16 data = 0u;
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    lib_i32 failed = x86_core_base_machine_run(state->machine, budget, &result) !=
        LIB_STATUS_OK || result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        x86_core_base_machine_get_cpu_diagnostic(state->machine, &diagnostic) !=
            LIB_STATUS_OK;

    if (!failed) failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state->machine,
        X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &cpu) != LIB_STATUS_OK;
    if (!failed) failed |= diagnostic.first_fault.valid || !x86_core_soft_test_machine_paging_permission_read(
        state->machine, pde_address, &pde, sizeof(pde)) ||
        !x86_core_soft_test_machine_paging_permission_read(state->machine, pte_address, &pte,
            sizeof(pte)) || (pde & X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED) == 0u ||
        (pte & X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED) == 0u;
    if (access == X86_CORE_SOFT_TEST_MACHINE_PAGING_PERMISSION_READ) {
        if (!failed) failed |= cpu.eax != 0xface1234u ||
            (pte & X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRTY) != 0u;
    } else if (access == X86_CORE_SOFT_TEST_MACHINE_PAGING_PERMISSION_WRITE) {
        if (!failed) failed |= !x86_core_soft_test_machine_paging_permission_read(state->machine, X86_CORE_SOFT_TEST_MACHINE_DATA_PHYSICAL,
            &data, sizeof(data)) || data != 0xbeefu ||
            (pte & X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRTY) == 0u;
    } else if (access == X86_CORE_SOFT_TEST_MACHINE_PAGING_PERMISSION_STACK) {
        if (!failed) failed |= cpu.esp != 0x00004ffeu ||
            !x86_core_soft_test_machine_paging_permission_read(state->machine, X86_CORE_SOFT_TEST_MACHINE_STACK_PHYSICAL +
                0xffeu, &data, sizeof(data)) ||
            data != 0xbeefu || (pte & X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRTY) == 0u;
    }
    if (failed) {
        lib_c_fprintf(lib_c_stderr,
            "success access=%u result=%u/%u fault=%d eax=%x esp=%x pde=%x pte=%x\n",
            (unsigned)access, (unsigned)result.executed, (unsigned)result.reason,
            diagnostic.first_fault.valid, cpu.eax, cpu.esp, pde, pte);
    }
    return !failed;
}

static lib_i32 x86_core_soft_test_machine_paging_test_permissions(void)
{
    static const lib_u8 fetch[] = { 0x90u };
    static const lib_u8 read[] = { 0x67u, 0x8bu, 0x03u };
    static const lib_u8 write[] = { 0x67u, 0x89u, 0x03u };
    static const lib_u8 stack[] = { 0x50u };
    const lib_u32 code_user = X86_CORE_SOFT_TEST_MACHINE_PERMISSION_CODE | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE | X86_CORE_SOFT_TEST_MACHINE_PAGE_US;
    const lib_u32 data_user = X86_CORE_SOFT_TEST_MACHINE_DATA_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE | X86_CORE_SOFT_TEST_MACHINE_PAGE_US;
    const lib_u32 stack_user = X86_CORE_SOFT_TEST_MACHINE_STACK_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE | X86_CORE_SOFT_TEST_MACHINE_PAGE_US;
    const lib_u32 pde_code = X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE | X86_CORE_SOFT_TEST_MACHINE_PAGE_US;
    const lib_u32 pde_data = X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE | X86_CORE_SOFT_TEST_MACHINE_PAGE_US;
    x86_core_soft_test_machine_paging_machine state;
    lib_u32 eip = 0u;
    lib_i32 failed = 0;

    if (!x86_core_soft_test_machine_paging_permission_prepare(&state, fetch, sizeof(fetch), pde_code,
            pde_data, X86_CORE_SOFT_TEST_MACHINE_PERMISSION_CODE | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
            X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE, data_user,
            stack_user, 1, 0, &eip) || !x86_core_soft_test_machine_paging_permission_expect_fault(&state,
            eip, X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY,
            pde_code | X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED,
            X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 7u * 4u, X86_CORE_SOFT_TEST_MACHINE_PERMISSION_CODE |
            X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE, X86_CORE_SOFT_TEST_MACHINE_PAGING_PERMISSION_FETCH))
        failed = 1;
    x86_core_base_machine_destroy(state.machine);
    if (failed) return 1;

    if (!x86_core_soft_test_machine_paging_permission_prepare(&state, read, sizeof(read), pde_code,
            X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE,
            code_user, data_user, stack_user, 1, 0, &eip) ||
        !x86_core_soft_test_machine_paging_permission_expect_fault(&state, eip, X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY + 4u,
            X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
            X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND + 3u * 4u, data_user,
            X86_CORE_SOFT_TEST_MACHINE_PAGING_PERMISSION_READ)) failed = 1;
    x86_core_base_machine_destroy(state.machine);
    if (failed) return 1;

    if (!x86_core_soft_test_machine_paging_permission_prepare(&state, read, sizeof(read), pde_code,
            pde_data, code_user, X86_CORE_SOFT_TEST_MACHINE_DATA_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
            X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE, stack_user, 1, 0, &eip) ||
        !x86_core_soft_test_machine_paging_permission_expect_fault(&state, eip, X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY + 4u,
            pde_data, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND + 3u * 4u,
            X86_CORE_SOFT_TEST_MACHINE_DATA_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE,
            X86_CORE_SOFT_TEST_MACHINE_PAGING_PERMISSION_READ)) failed = 1;
    x86_core_base_machine_destroy(state.machine);
    if (failed) return 1;

    if (!x86_core_soft_test_machine_paging_permission_prepare(&state, write, sizeof(write), pde_code,
            X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_US, code_user,
            data_user, stack_user, 1, 0, &eip) ||
        !x86_core_soft_test_machine_paging_permission_expect_fault(&state, eip, X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY + 4u,
            X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
            X86_CORE_SOFT_TEST_MACHINE_PAGE_US, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND + 3u * 4u, data_user,
            X86_CORE_SOFT_TEST_MACHINE_PAGING_PERMISSION_WRITE)) failed = 1;
    x86_core_base_machine_destroy(state.machine);
    if (failed) return 1;

    if (!x86_core_soft_test_machine_paging_permission_prepare(&state, write, sizeof(write), pde_code,
            pde_data, code_user, X86_CORE_SOFT_TEST_MACHINE_DATA_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
            X86_CORE_SOFT_TEST_MACHINE_PAGE_US, stack_user, 1, 0, &eip) ||
        !x86_core_soft_test_machine_paging_permission_expect_fault(&state, eip, X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY + 4u,
            pde_data, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND + 3u * 4u,
            X86_CORE_SOFT_TEST_MACHINE_DATA_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_US,
            X86_CORE_SOFT_TEST_MACHINE_PAGING_PERMISSION_WRITE)) failed = 1;
    x86_core_base_machine_destroy(state.machine);
    if (failed) return 1;

    if (!x86_core_soft_test_machine_paging_permission_prepare(&state, stack, sizeof(stack), pde_code,
            pde_data, code_user, data_user, X86_CORE_SOFT_TEST_MACHINE_STACK_PHYSICAL |
            X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_US, 1, 0, &eip) ||
        !x86_core_soft_test_machine_paging_permission_expect_fault(&state, eip, X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY,
            pde_code | X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED,
            X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 4u * 4u, X86_CORE_SOFT_TEST_MACHINE_STACK_PHYSICAL |
            X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_US, X86_CORE_SOFT_TEST_MACHINE_PAGING_PERMISSION_STACK)) failed = 1;
    x86_core_base_machine_destroy(state.machine);
    if (failed) return 1;

    if (!x86_core_soft_test_machine_paging_permission_prepare(&state, read, sizeof(read), pde_code,
            pde_data, code_user, data_user, stack_user, 1, 0, &eip) ||
        !x86_core_soft_test_machine_paging_permission_expect_success(&state, X86_CORE_SOFT_TEST_MACHINE_PAGING_PERMISSION_READ,
            X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY + 4u, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND + 3u * 4u)) failed = 1;
    x86_core_base_machine_destroy(state.machine);
    if (failed) return 1;

    if (!x86_core_soft_test_machine_paging_permission_prepare(&state, write, sizeof(write), pde_code,
            pde_data, code_user, data_user, stack_user, 1, 0, &eip) ||
        !x86_core_soft_test_machine_paging_permission_expect_success(&state, X86_CORE_SOFT_TEST_MACHINE_PAGING_PERMISSION_WRITE,
            X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY + 4u, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND + 3u * 4u)) failed = 1;
    x86_core_base_machine_destroy(state.machine);
    if (failed) return 1;

    if (!x86_core_soft_test_machine_paging_permission_prepare(&state, write, sizeof(write), pde_code,
            X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_US, code_user,
            data_user, stack_user, 0, 0, &eip) ||
        !x86_core_soft_test_machine_paging_permission_expect_success(&state, X86_CORE_SOFT_TEST_MACHINE_PAGING_PERMISSION_WRITE,
            X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY + 4u, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND + 3u * 4u)) failed = 1;
    x86_core_base_machine_destroy(state.machine);
    if (failed) return 1;

    if (!x86_core_soft_test_machine_paging_permission_prepare(&state, write, sizeof(write), pde_code,
            X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_US, code_user,
            data_user, stack_user, 0, 1, &eip) ||
        !x86_core_soft_test_machine_paging_permission_expect_success(&state, X86_CORE_SOFT_TEST_MACHINE_PAGING_PERMISSION_WRITE,
            X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY + 4u, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND + 3u * 4u))
        failed = 1;
    x86_core_base_machine_destroy(state.machine);
    if (failed) return 1;

    if (!x86_core_soft_test_machine_paging_permission_prepare(&state, write, sizeof(write), pde_code,
            pde_data, code_user, X86_CORE_SOFT_TEST_MACHINE_DATA_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
            X86_CORE_SOFT_TEST_MACHINE_PAGE_US, stack_user, 0, 1, &eip) ||
        !x86_core_soft_test_machine_paging_permission_expect_success(&state, X86_CORE_SOFT_TEST_MACHINE_PAGING_PERMISSION_WRITE,
            X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY + 4u, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND + 3u * 4u))
        failed = 1;
    x86_core_base_machine_destroy(state.machine);
    if (failed) return 1;
    return failed;
}

static lib_i32 x86_core_soft_test_machine_paging_cross_prepare(x86_core_soft_test_machine_paging_machine *state, const lib_u8 *program,
    lib_size program_size, lib_u32 second_entry,
    lib_i32 set_reserved_cr0_bit)
{
    const lib_u32 code_entry = X86_CORE_SOFT_TEST_MACHINE_PERMISSION_CODE | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    const lib_u32 data_entry = X86_CORE_SOFT_TEST_MACHINE_CROSS_DATA_FIRST | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    const lib_u32 stack_entry = X86_CORE_SOFT_TEST_MACHINE_STACK_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    const lib_u32 pde_code = X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    const lib_u32 pde_data = X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;

    return x86_core_soft_test_machine_paging_permission_prepare(state, program, program_size, pde_code,
        pde_data, code_entry, data_entry, stack_entry, 0, set_reserved_cr0_bit,
        LIB_NULL) && x86_core_soft_test_machine_fixture_write_u32(state->machine,
        X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND + 4u * 4u, second_entry);
}

static lib_i32 x86_core_soft_test_machine_paging_cross_entries(x86_core_base_machine_context *machine, lib_u32 pde_address,
    lib_u32 first_address, lib_u32 second_address, lib_u32 expected_pde,
    lib_u32 expected_first, lib_u32 expected_second)
{
    lib_u32 pde = 0u;
    lib_u32 first = 0u;
    lib_u32 second = 0u;

    return x86_core_soft_test_machine_paging_permission_read(machine, pde_address, &pde, sizeof(pde)) &&
        x86_core_soft_test_machine_paging_permission_read(machine, first_address, &first, sizeof(first)) &&
        x86_core_soft_test_machine_paging_permission_read(machine, second_address, &second, sizeof(second)) &&
        pde == expected_pde && first == expected_first && second == expected_second;
}

static lib_i32 x86_core_soft_test_machine_paging_cross_run(x86_core_soft_test_machine_paging_machine *state, lib_i32 expect_fault,
    x86_core_base_machine_run_result *out_result,
    x86_core_base_cpu_diagnostic *out_diagnostic)
{
    const x86_core_base_machine_run_budget budget = { 1u, 0u };

    return x86_core_base_machine_run(state->machine, budget, out_result) == LIB_STATUS_OK &&
        out_result->reason == (expect_fault ? X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT :
            X86_CORE_BASE_MACHINE_STOP_BUDGET) &&
        (!expect_fault || out_result->detail == X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN) &&
        x86_core_base_machine_get_cpu_diagnostic(state->machine, out_diagnostic) == LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_paging_test_cross_data(void)
{
    static const lib_u8 read[] = { 0x67u, 0x8bu, 0x03u };
    static const lib_u8 write[] = { 0x66u, 0x67u, 0x89u, 0x03u };
    const lib_u32 pde = X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    const lib_u32 first = X86_CORE_SOFT_TEST_MACHINE_CROSS_DATA_FIRST | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    const lib_u32 second = X86_CORE_SOFT_TEST_MACHINE_CROSS_DATA_SECOND | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    x86_core_soft_test_machine_paging_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    x86_core_base_cpu_debug_cpu_snapshot cpu = {0};
    lib_u16 word = 0u;
    lib_u8 byte = 0u;
    lib_i32 failed = 0;

    if (!x86_core_soft_test_machine_paging_cross_prepare(&state, read, sizeof(read), second, 0)) {
        x86_core_base_machine_destroy(state.machine);
        return 1;
    }
    word = 0x3412u;
    if (!failed) failed |= x86_core_base_machine_memory_write(state.machine, X86_CORE_SOFT_TEST_MACHINE_CROSS_DATA_FIRST +
        0xfffu, &word, sizeof(word)) != LIB_STATUS_OK;
    if (!failed) failed |= x86_core_base_machine_debug_write_register(state.machine,
        X86_CORE_BASE_CPU_DEBUG_EBX, X86_CORE_SOFT_TEST_MACHINE_DATA_LINEAR + 0xfffu) != LIB_STATUS_OK;
    if (!failed) failed |= !x86_core_soft_test_machine_paging_cross_run(&state, 0, &result, &diagnostic);
    if (!failed) failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
        X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &cpu) != LIB_STATUS_OK;
    if (!failed) failed |= diagnostic.first_fault.valid || cpu.eax != 0xface3412u ||
        !x86_core_soft_test_machine_paging_cross_entries(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY + 4u,
            X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND + 3u * 4u, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND + 4u * 4u,
            pde | X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED, first | X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED,
            second | X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED);
    x86_core_base_machine_destroy(state.machine);
    if (failed) return 1;

    if (!x86_core_soft_test_machine_paging_cross_prepare(&state, write, sizeof(write), second, 0)) {
        x86_core_base_machine_destroy(state.machine);
        return 1;
    }
    if (!failed) failed |= x86_core_base_machine_debug_write_register(state.machine,
        X86_CORE_BASE_CPU_DEBUG_EBX, X86_CORE_SOFT_TEST_MACHINE_DATA_LINEAR + 0xfffu) != LIB_STATUS_OK;
    if (!failed) failed |= !x86_core_soft_test_machine_paging_cross_run(&state, 0, &result, &diagnostic);
    if (!failed) failed |= diagnostic.first_fault.valid || !x86_core_soft_test_machine_paging_cross_entries(state.machine,
        X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY + 4u, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND + 3u * 4u,
        X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE_SECOND + 4u * 4u, pde | X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED,
        first | X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED | X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRTY, second |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED | X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRTY) || !x86_core_soft_test_machine_paging_permission_read(
        state.machine, X86_CORE_SOFT_TEST_MACHINE_CROSS_DATA_FIRST + 0xfffu, &byte, sizeof(byte)) ||
        byte != 0xefu || !x86_core_soft_test_machine_paging_permission_read(state.machine,
        X86_CORE_SOFT_TEST_MACHINE_CROSS_DATA_SECOND, &word, sizeof(word)) || word != 0xcebeu;
    x86_core_base_machine_destroy(state.machine);
    if (failed) return 1;

    return failed;
}

static lib_i32 x86_core_soft_test_machine_paging_test_cross_stack(void)
{
    static const lib_u8 push[] = { 0x50u };
    static const lib_u8 pop[] = { 0x58u };
    const lib_u32 pde = X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    const lib_u32 first = X86_CORE_SOFT_TEST_MACHINE_CROSS_DATA_FIRST | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    const lib_u32 second = X86_CORE_SOFT_TEST_MACHINE_STACK_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    x86_core_soft_test_machine_paging_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    x86_core_base_cpu_debug_cpu_snapshot cpu = {0};
    lib_u8 low = 0u;
    lib_u8 high = 0u;
    lib_i32 failed;

    if (!x86_core_soft_test_machine_paging_cross_prepare(&state, push, sizeof(push),
            X86_CORE_SOFT_TEST_MACHINE_CROSS_DATA_SECOND | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE, 0)) {
        x86_core_base_machine_destroy(state.machine);
        return 1;
    }
    failed = !x86_core_soft_test_machine_fixture_write_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 3u * 4u, first) ||
        !x86_core_soft_test_machine_fixture_write_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 4u * 4u, second);
    if (!failed) failed |= x86_core_base_machine_debug_write_register(state.machine,
        X86_CORE_BASE_CPU_DEBUG_ESP, 0x00004001u) != LIB_STATUS_OK;
    if (!failed) failed |= !x86_core_soft_test_machine_paging_cross_run(&state, 0, &result, &diagnostic);
    if (!failed) failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
        X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &cpu) != LIB_STATUS_OK;
    if (!failed) failed |= diagnostic.first_fault.valid || cpu.esp != 0x00003fffu ||
        !x86_core_soft_test_machine_paging_cross_entries(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY,
            X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 3u * 4u, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 4u * 4u,
            pde | X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED, first | X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED |
            X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRTY, second | X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED | X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRTY) ||
        !x86_core_soft_test_machine_paging_permission_read(state.machine, X86_CORE_SOFT_TEST_MACHINE_CROSS_DATA_FIRST + 0xfffu,
            &low, sizeof(low)) || !x86_core_soft_test_machine_paging_permission_read(state.machine,
            X86_CORE_SOFT_TEST_MACHINE_STACK_PHYSICAL, &high, sizeof(high)) || low != 0xefu ||
        high != 0xbeu;
    x86_core_base_machine_destroy(state.machine);
    if (failed) return 1;

    if (!x86_core_soft_test_machine_paging_cross_prepare(&state, pop, sizeof(pop),
            X86_CORE_SOFT_TEST_MACHINE_CROSS_DATA_SECOND | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE, 0)) {
        x86_core_base_machine_destroy(state.machine);
        return 1;
    }
    if (!failed) failed |= !x86_core_soft_test_machine_fixture_write_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 3u * 4u, first) ||
        !x86_core_soft_test_machine_fixture_write_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 4u * 4u, second) ||
        x86_core_base_machine_memory_write(state.machine, X86_CORE_SOFT_TEST_MACHINE_CROSS_DATA_FIRST + 0xfffu,
            &(lib_u8){ 0x12u }, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state.machine, X86_CORE_SOFT_TEST_MACHINE_STACK_PHYSICAL,
            &(lib_u8){ 0x34u }, 1u) != LIB_STATUS_OK;
    if (!failed) failed |= x86_core_base_machine_debug_write_register(state.machine,
        X86_CORE_BASE_CPU_DEBUG_ESP, 0x00003fffu) != LIB_STATUS_OK;
    if (!failed) failed |= !x86_core_soft_test_machine_paging_cross_run(&state, 0, &result, &diagnostic);
    if (!failed) failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
        X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &cpu) != LIB_STATUS_OK;
    if (!failed) failed |= diagnostic.first_fault.valid || cpu.esp != 0x00004001u ||
        cpu.eax != 0xface3412u || !x86_core_soft_test_machine_paging_cross_entries(state.machine,
        X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 3u * 4u,
        X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 4u * 4u, pde | X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED,
        first | X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED, second | X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED);
    x86_core_base_machine_destroy(state.machine);
    if (failed) return 1;

    if (!x86_core_soft_test_machine_paging_cross_prepare(&state, push, sizeof(push),
            X86_CORE_SOFT_TEST_MACHINE_CROSS_DATA_SECOND | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE, 0)) {
        x86_core_base_machine_destroy(state.machine);
        return 1;
    }
    if (!failed) failed |= !x86_core_soft_test_machine_fixture_write_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 3u * 4u, first) ||
        !x86_core_soft_test_machine_fixture_write_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 4u * 4u,
            X86_CORE_SOFT_TEST_MACHINE_STACK_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE);
    if (!failed) failed |= x86_core_base_machine_debug_write_register(state.machine,
        X86_CORE_BASE_CPU_DEBUG_ESP, 0x00004001u) != LIB_STATUS_OK;
    if (!failed) failed |= !x86_core_soft_test_machine_paging_cross_run(&state, 1, &result, &diagnostic);
    if (!failed) failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
        X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &cpu) != LIB_STATUS_OK;
    if (!failed) failed |= cpu.esp != 0x00004001u || cpu.eax != 0xfacebeefu ||
        cpu.eflags != 0x02u || !x86_core_soft_test_machine_paging_cross_entries(state.machine,
        X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 3u * 4u,
        X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 4u * 4u, pde | X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED, first,
        X86_CORE_SOFT_TEST_MACHINE_STACK_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE);
    x86_core_base_machine_destroy(state.machine);
    if (failed) return 1;
    return failed;
}

static lib_i32 x86_core_soft_test_machine_paging_test_cross_fetch(void)
{
    static const lib_u8 first[] = { 0x66u };
    static const lib_u8 second[] = { 0xb8u, 0x34u, 0x12u, 0x00u, 0x00u };
    const lib_u32 pde = X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    const lib_u32 code_first = X86_CORE_SOFT_TEST_MACHINE_PERMISSION_CODE | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    const lib_u32 code_second = X86_CORE_SOFT_TEST_MACHINE_CROSS_CODE_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT |
        X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE;
    x86_core_soft_test_machine_paging_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    x86_core_base_cpu_debug_cpu_snapshot cpu = {0};
    lib_i32 failed;

    if (!x86_core_soft_test_machine_paging_cross_prepare(&state, first, sizeof(first),
            X86_CORE_SOFT_TEST_MACHINE_CROSS_DATA_SECOND | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE, 0)) {
        x86_core_base_machine_destroy(state.machine);
        return 1;
    }
    failed = !x86_core_soft_test_machine_fixture_write_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 8u * 4u,
        code_second) || x86_core_base_machine_memory_write(state.machine,
        X86_CORE_SOFT_TEST_MACHINE_PERMISSION_CODE + 0xfffu, first, sizeof(first)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state.machine, X86_CORE_SOFT_TEST_MACHINE_CROSS_CODE_PHYSICAL,
            second, sizeof(second)) != LIB_STATUS_OK;
    if (!failed) failed |= x86_core_base_machine_debug_write_register(state.machine,
        X86_CORE_BASE_CPU_DEBUG_EIP, 0x0fffu) != LIB_STATUS_OK;
    if (!failed) failed |= !x86_core_soft_test_machine_paging_cross_run(&state, 0, &result, &diagnostic);
    if (!failed) failed |= diagnostic.first_fault.valid || !x86_core_soft_test_machine_paging_cross_entries(state.machine,
        X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 7u * 4u,
        X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 8u * 4u, pde | X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED,
        code_first | X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED, code_second | X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED);
    x86_core_base_machine_destroy(state.machine);
    if (failed) return 1;

    if (!x86_core_soft_test_machine_paging_cross_prepare(&state, first, sizeof(first),
            X86_CORE_SOFT_TEST_MACHINE_CROSS_DATA_SECOND | X86_CORE_SOFT_TEST_MACHINE_PAGE_PRESENT | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE, 0)) {
        x86_core_base_machine_destroy(state.machine);
        return 1;
    }
    if (!failed) failed |= !x86_core_soft_test_machine_fixture_write_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 8u * 4u,
        X86_CORE_SOFT_TEST_MACHINE_CROSS_CODE_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE) ||
        x86_core_base_machine_memory_write(state.machine, X86_CORE_SOFT_TEST_MACHINE_PERMISSION_CODE + 0xfffu,
            first, sizeof(first)) != LIB_STATUS_OK;
    if (!failed) failed |= x86_core_base_machine_debug_write_register(state.machine,
        X86_CORE_BASE_CPU_DEBUG_EIP, 0x0fffu) != LIB_STATUS_OK;
    if (!failed) failed |= !x86_core_soft_test_machine_paging_cross_run(&state, 1, &result, &diagnostic);
    if (!failed) failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
        X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &cpu) != LIB_STATUS_OK;
    if (!failed) failed |= cpu.eip != 0x0fffu ||
        !x86_core_soft_test_machine_paging_cross_entries(state.machine, X86_CORE_SOFT_TEST_MACHINE_PAGE_DIRECTORY,
            X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 7u * 4u, X86_CORE_SOFT_TEST_MACHINE_PAGE_TABLE + 8u * 4u,
            pde | X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED,
            code_first | X86_CORE_SOFT_TEST_MACHINE_PAGE_ACCESSED, X86_CORE_SOFT_TEST_MACHINE_CROSS_CODE_PHYSICAL | X86_CORE_SOFT_TEST_MACHINE_PAGE_WRITABLE);
    x86_core_base_machine_destroy(state.machine);
    if (failed) return 1;
    return failed;
}

static lib_i32 x86_core_soft_test_machine_paging_test_cross_page(void)
{
    return x86_core_soft_test_machine_paging_test_cross_data() || x86_core_soft_test_machine_paging_test_cross_stack() ||
        x86_core_soft_test_machine_paging_test_cross_fetch();
}

lib_i32 main(void)
{
    const lib_i32 valid = x86_core_soft_test_machine_paging_test_valid_path(X86_CORE_BASE_CPU_PROFILE_80386);
    const lib_i32 sxlv = x86_core_soft_test_machine_paging_test_valid_path(X86_CORE_BASE_CPU_PROFILE_AM386SXLV);
    const lib_i32 delivered = x86_core_soft_test_machine_paging_test_delivered_page_fault();
    const lib_i32 faults = x86_core_soft_test_machine_paging_test_page_faults();
    const lib_i32 cr3_reload = x86_core_soft_test_machine_paging_test_cr3_directory_reload();
    const lib_i32 cached_translation = x86_core_soft_test_machine_paging_test_cached_translation();
    const lib_i32 permissions = x86_core_soft_test_machine_paging_test_permissions();
    const lib_i32 cross_page = x86_core_soft_test_machine_paging_test_cross_page();

    if (valid || sxlv || delivered || faults ||
        cr3_reload || cached_translation || permissions || cross_page) {
        lib_c_fprintf(lib_c_stderr,
            "I386-PAGING:FAIL valid=%d sxlv=%d delivered=%d faults=%d cr3=%d stale=%d permissions=%d cross=%d\n",
            valid, sxlv, delivered, faults,
            cr3_reload, cached_translation, permissions, cross_page);
        return 1;
    }
    lib_c_printf("I386-PAGING:OK\n");
    lib_c_printf("I386-PAGING:CORPUS:OK\n");
    lib_c_printf("PAGING-PERMISSIONS:OK\n");
    lib_c_printf("CROSS-PAGE:OK\n");
    lib_c_printf("CR0-PAGING-CONTROL:OK\n");
    lib_c_printf("CR2-CR3-TRANSLATION:OK\n");
    lib_c_printf("PAGING-CLOSURE:OK\n");
    return 0;
}
