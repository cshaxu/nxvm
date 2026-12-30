#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"
#include "pic_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "x86-core-base/machine/debug_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
/* REAL_UD_DELIVERY_CONTRACT: this owner installs and observes vector 6. */

typedef struct ibmpc_hardware_test_board_base_debug_board_context {
    x86_core_base_machine_context *machine;
    ibmpc_hardware_board_base_state *board;
} ibmpc_hardware_test_board_base_debug_board_context;

#define IBMPC_HARDWARE_TEST_BOARD_BASE_DEBUG_BOARD_GDT_POINTER 0x0100u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_DEBUG_BOARD_GDT 0x0300u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_DEBUG_BOARD_IDT_POINTER 0x0120u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_DEBUG_BOARD_IDT 0x0400u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_DEBUG_BOARD_CODE 0x2000u

static lib_i32 ibmpc_hardware_test_board_base_debug_board_create(x86_core_base_cpu_profile profile,
    ibmpc_hardware_test_board_base_debug_board_context *context, x86_core_base_machine_context **out_machine)
{
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = profile, .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };

    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP)
    };

    *out_machine = LIB_NULL;
    lib_memory_set(context, 0, sizeof(*context));
    return ibmpc_hardware_board_base_create(&config, &context->machine, &context->board) ==
            LIB_STATUS_OK &&
        x86_core_base_machine_freeze_execution_providers(context->machine) == LIB_STATUS_OK &&
        x86_core_base_machine_reset(context->machine) == LIB_STATUS_OK &&
        x86_core_base_machine_debug_patch_registers(context->machine, &entry) == LIB_STATUS_OK &&
        ((*out_machine = context->machine) != LIB_NULL);
}

static lib_i32 ibmpc_hardware_test_board_base_debug_board_patch(x86_core_base_machine_context *machine, lib_u32 mask,
    const lib_u32 *values)
{
    x86_core_base_cpu_debug_register_patch patch = {.mask = mask};

    lib_memory_copy(patch.values, values, sizeof(patch.values));
    return x86_core_base_machine_debug_patch_registers(machine, &patch) == LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_debug_board_snapshot(x86_core_base_machine_context *machine,
    x86_core_base_cpu_debug_cpu_snapshot *out_snapshot)
{
    return x86_core_base_machine_debug_capture_cpu_snapshot(machine,
        X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, out_snapshot) == LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_debug_board_install_real_vector(x86_core_base_machine_context *machine,
    lib_u8 vector, lib_u16 offset)
{
    const lib_u8 handler = 0xf4u;
    const lib_u8 entry[] = {(lib_u8)offset, (lib_u8)(offset >> 8u), 0u, 0u};

    return x86_core_base_machine_memory_write(machine, (lib_u32)vector * 4u, entry,
        sizeof(entry)) == LIB_STATUS_OK && x86_core_base_machine_memory_write(machine,
        offset, &handler, sizeof(handler)) == LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_debug_board_read_real_frame(x86_core_base_machine_context *machine,
    const x86_core_base_cpu_debug_cpu_snapshot *after, lib_u16 *out_words)
{
    return x86_core_base_machine_debug_read_memory(machine, after->ss.base +
        (lib_u16)after->esp, out_words, 3u * sizeof(*out_words)) == LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_debug_board_run_at(x86_core_base_machine_context *machine, lib_u32 address,
    const lib_u8 *code, lib_size bytes, x86_core_base_machine_run_budget budget,
    x86_core_base_machine_run_result *out_result,
    x86_core_base_cpu_debug_cpu_snapshot *out_after,
    x86_core_base_cpu_diagnostic *out_diagnostic)
{
    return x86_core_base_machine_memory_write(machine, address, code, bytes) == LIB_STATUS_OK &&
        x86_core_base_machine_run(machine, budget, out_result) ==
            LIB_STATUS_OK && x86_core_base_machine_get_cpu_diagnostic(machine,
            out_diagnostic) == LIB_STATUS_OK && ibmpc_hardware_test_board_base_debug_board_snapshot(machine,
            out_after);
}

static lib_i32 ibmpc_hardware_test_board_base_debug_board_run(x86_core_base_machine_context *machine, const lib_u8 *code,
    lib_size bytes, x86_core_base_machine_run_result *out_result,
    x86_core_base_cpu_debug_cpu_snapshot *out_after,
    x86_core_base_cpu_diagnostic *out_diagnostic)
{
    return ibmpc_hardware_test_board_base_debug_board_run_at(machine, 0u, code, bytes,
        (x86_core_base_machine_run_budget){32u,0u}, out_result, out_after,
        out_diagnostic);
}

static lib_i32 ibmpc_hardware_test_board_base_debug_board_boot_protected(x86_core_base_machine_context *machine)
{
    static const lib_u8 gdt_pointer[] = {0x17u,0x00u,0x00u,0x03u,0u,0u};
    static const lib_u8 gdt[] = {
        0u,0u,0u,0u,0u,0u,0u,0u,
        0xffu,0xffu,0u,0x20u,0u,0x9au,0u,0u,
        0xffu,0xffu,0u,0u,0u,0x92u,0u,0u
    };
    static const lib_u8 code[] = {
        0x0fu,0x01u,0x16u,0x00u,0x01u,
        0xb8u,0x01u,0x00u,0x0fu,0x01u,0xf0u,
        0xb8u,0x10u,0x00u,0x8eu,0xd8u,0x8eu,0xc0u,
        0x8eu,0xd0u,0xbcu,0x00u,0x80u,
        0xeau,0x00u,0x00u,0x08u,0x00u
    };
    x86_core_base_machine_run_result result = {0};
    lib_status status;
    lib_i32 ready;

    ready = x86_core_base_machine_memory_write(machine, IBMPC_HARDWARE_TEST_BOARD_BASE_DEBUG_BOARD_GDT_POINTER,
        gdt_pointer, sizeof(gdt_pointer)) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(machine, IBMPC_HARDWARE_TEST_BOARD_BASE_DEBUG_BOARD_GDT, gdt, sizeof(gdt)) ==
            LIB_STATUS_OK && x86_core_base_machine_memory_write(machine, 0u, code,
            sizeof(code)) == LIB_STATUS_OK;
    status = ready ? x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){9u,0u},
        &result) : LIB_STATUS_INVALID_STATE;
    return ready && status == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET;
}

static lib_i32 ibmpc_hardware_test_board_base_debug_board_install_protected_vector(x86_core_base_machine_context *machine)
{
    static const lib_u8 idt_pointer[] = {0x0fu,0x00u,0x00u,0x04u,0u,0u};
    static const lib_u8 lidt[] = {0x0fu,0x01u,0x1eu,0x20u,0x01u};
    static const lib_u8 handler = 0xf4u;
    const lib_u8 gate[] = {0x00u,0x01u,0x08u,0x00u,0u,0x8eu,0u,0u};
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    lib_i32 ready;

    ready = x86_core_base_machine_memory_write(machine, IBMPC_HARDWARE_TEST_BOARD_BASE_DEBUG_BOARD_IDT_POINTER,
        idt_pointer, sizeof(idt_pointer)) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(machine, IBMPC_HARDWARE_TEST_BOARD_BASE_DEBUG_BOARD_IDT + 8u, gate,
            sizeof(gate)) == LIB_STATUS_OK && x86_core_base_machine_memory_write(machine,
            IBMPC_HARDWARE_TEST_BOARD_BASE_DEBUG_BOARD_CODE + 0x100u, &handler, sizeof(handler)) == LIB_STATUS_OK &&
        ibmpc_hardware_test_board_base_debug_board_run_at(machine, IBMPC_HARDWARE_TEST_BOARD_BASE_DEBUG_BOARD_CODE, lidt, sizeof(lidt),
            (x86_core_base_machine_run_budget){1u,0u}, &result, &after, &diagnostic) &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET && after.eip == sizeof(lidt);
    return ready;
}

static lib_i32 ibmpc_hardware_test_board_base_debug_board_test_real_delivery(void)
{
    static const lib_u8 mov_dr[] = {0x0fu,0x21u,0xc0u};
    static const lib_u8 nop[] = {0x90u};
    ibmpc_hardware_test_board_base_debug_board_context context;
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    lib_u16 frame[3u] = {0};
    const lib_u32 values[X86_CORE_BASE_CPU_DEBUG_REGISTER_COUNT] = {
        [X86_CORE_BASE_CPU_DEBUG_ESP] = 0x8000u,
        [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF |
            X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF
    };
    lib_i32 failed = !ibmpc_hardware_test_board_base_debug_board_create(X86_CORE_BASE_CPU_PROFILE_80186,
        &context, &machine);

    if (!failed) failed = !ibmpc_hardware_test_board_base_debug_board_install_real_vector(machine, 6u, 0x0100u) ||
        !ibmpc_hardware_test_board_base_debug_board_install_real_vector(machine, 1u, 0x0110u) ||
        !ibmpc_hardware_test_board_base_debug_board_patch(machine,
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS), values) ||
        !ibmpc_hardware_test_board_base_debug_board_run(machine, mov_dr, sizeof(mov_dr), &result, &after,
            &diagnostic) || result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        !diagnostic.last_delivered_exception.valid ||
        diagnostic.last_delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_UD ||
        after.eip != 0x0100u || !ibmpc_hardware_test_board_base_debug_board_read_real_frame(machine, &after,
            frame) || frame[0] != 0u || frame[1] != 0u;
    x86_core_base_machine_destroy(machine);
    if (failed) return 0;

    failed = !ibmpc_hardware_test_board_base_debug_board_create(X86_CORE_BASE_CPU_PROFILE_80286, &context,
        &machine);
    if (!failed) failed = !ibmpc_hardware_test_board_base_debug_board_install_real_vector(machine, 6u, 0x0100u) ||
        !ibmpc_hardware_test_board_base_debug_board_patch(machine,
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS), values) ||
        !ibmpc_hardware_test_board_base_debug_board_run(machine, mov_dr, sizeof(mov_dr), &result, &after,
            &diagnostic) || result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        !diagnostic.last_delivered_exception.valid ||
        diagnostic.last_delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_UD ||
        after.eip != 0x0100u || !ibmpc_hardware_test_board_base_debug_board_read_real_frame(machine, &after,
            frame) || frame[0] != 0u || frame[1] != 0u;
    x86_core_base_machine_destroy(machine);
    if (failed) return 0;

    failed = !ibmpc_hardware_test_board_base_debug_board_create(X86_CORE_BASE_CPU_PROFILE_80386, &context,
        &machine);
    if (!failed) failed = !ibmpc_hardware_test_board_base_debug_board_install_real_vector(machine, 1u, 0x0100u) ||
        !ibmpc_hardware_test_board_base_debug_board_patch(machine,
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS), values) ||
        !ibmpc_hardware_test_board_base_debug_board_run(machine, nop, sizeof(nop), &result, &after,
            &diagnostic) || result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
        !diagnostic.last_delivered_exception.valid ||
        diagnostic.last_delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_DB ||
        after.eip != 0x0101u || !ibmpc_hardware_test_board_base_debug_board_read_real_frame(machine, &after,
            frame) || frame[0] != 1u || frame[1] != 0u;
    x86_core_base_machine_destroy(machine);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_debug_board_test_pic_order(void)
{
    static const lib_u8 mov_dr_nop[] = {0x0fu,0x23u,0xc1u,0x90u};
    ibmpc_hardware_test_board_base_debug_board_context context;
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_pic_irq_source *source = LIB_NULL;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    const lib_u32 values[X86_CORE_BASE_CPU_DEBUG_REGISTER_COUNT] = {
        [X86_CORE_BASE_CPU_DEBUG_ECX] = 0x11223344u,
        [X86_CORE_BASE_CPU_DEBUG_ESP] = 0x8000u,
        [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF
    };
    lib_i32 failed = !ibmpc_hardware_test_board_base_debug_board_create(X86_CORE_BASE_CPU_PROFILE_80386,
        &context, &machine);

    if (!failed) failed = !ibmpc_hardware_test_board_base_debug_board_install_real_vector(machine, 0x20u,
        0x0100u) || !ibmpc_hardware_test_board_base_debug_board_patch(machine,
        X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ECX) |
        X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
        X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS), values);
    if (!failed) {
        ibmpc_hardware_test_board_base_pic_program_vector(context.board->shared_pic_master, 0x20u);
        ibmpc_hardware_test_board_base_pic_bind_source(&source, context.board->shared_pic_master,
            context.board->shared_pic_slave, 0u);
        ibmpc_hardware_board_base_pic_irq_source_assert(source);
        failed = !ibmpc_hardware_test_board_base_debug_board_run(machine, mov_dr_nop, sizeof(mov_dr_nop),
            &result, &after, &diagnostic) || result.reason !=
                X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT || diagnostic.first_fault.valid ||
            after.eip != 0x0101u ||
            (ibmpc_hardware_test_board_base_pic_read(context.board->shared_pic_master, 0x0bu) & IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u)) == 0u;
        ibmpc_hardware_board_base_pic_irq_source_deassert(source);
    }
    x86_core_base_machine_destroy(machine);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_debug_board_test_protected_trap(void)
{
    static const lib_u8 prefixes[][2] = {
        {0u,0u}, {0x66u,0u}, {0x67u,0u}, {0x66u,0x67u}
    };
    const lib_u32 values[X86_CORE_BASE_CPU_DEBUG_REGISTER_COUNT] = {
        [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF |
            X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF
    };
    lib_size index;

    for (index = 0u; index != sizeof(prefixes) / sizeof(prefixes[0]); ++index) {
        ibmpc_hardware_test_board_base_debug_board_context context;
        x86_core_base_machine_context *machine = LIB_NULL;
        x86_core_base_machine_run_result result = {0};
        x86_core_base_cpu_debug_cpu_snapshot after = {0};
        x86_core_base_cpu_diagnostic diagnostic = {0};
        lib_u8 code[3u] = {0x90u,0u,0u};
        const lib_size bytes = prefixes[index][0] == 0u ? 1u :
            prefixes[index][1] == 0u ? 2u : 3u;
        lib_i32 failed = !ibmpc_hardware_test_board_base_debug_board_create(X86_CORE_BASE_CPU_PROFILE_80386,
            &context, &machine);

        if (prefixes[index][0] != 0u) code[0] = prefixes[index][0];
        if (prefixes[index][1] != 0u) code[1] = prefixes[index][1];
        code[bytes - 1u] = 0x90u;
        if (!failed) failed = !ibmpc_hardware_test_board_base_debug_board_boot_protected(machine) ||
            !ibmpc_hardware_test_board_base_debug_board_install_protected_vector(machine) ||
            !ibmpc_hardware_test_board_base_debug_board_patch(machine,
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS), values) ||
            !ibmpc_hardware_test_board_base_debug_board_run_at(machine, IBMPC_HARDWARE_TEST_BOARD_BASE_DEBUG_BOARD_CODE + 5u, code, bytes,
                (x86_core_base_machine_run_budget){32u,0u}, &result, &after, &diagnostic) ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            !diagnostic.last_delivered_exception.valid ||
            diagnostic.last_delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_DB ||
            after.eip != 0x0101u;
        x86_core_base_machine_destroy(machine);
        if (failed) return 0;
    }
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_debug_board_expect_real_ud(x86_core_base_cpu_profile profile,
    const lib_u8 *code, lib_size bytes)
{
    ibmpc_hardware_test_board_base_debug_board_context context;
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    lib_u16 frame[3u] = {0};
    const lib_u32 values[X86_CORE_BASE_CPU_DEBUG_REGISTER_COUNT] = {
        [X86_CORE_BASE_CPU_DEBUG_ESP] = 0x8000u,
        [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF |
            X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF
    };
    lib_i32 passed = ibmpc_hardware_test_board_base_debug_board_create(profile, &context, &machine) &&
        ibmpc_hardware_test_board_base_debug_board_install_real_vector(machine, 1u, 0x0110u) &&
        ibmpc_hardware_test_board_base_debug_board_install_real_vector(machine, 6u, 0x0100u) &&
        ibmpc_hardware_test_board_base_debug_board_patch(machine,
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS), values);
    if (profile == X86_CORE_BASE_CPU_PROFILE_8086) {
        const lib_status status = passed && x86_core_base_machine_memory_write(machine,
            0u, code, bytes) == LIB_STATUS_OK ? x86_core_base_machine_run(machine,
            (x86_core_base_machine_run_budget){32u,0u}, &result) : LIB_STATUS_INVALID_STATE;

        passed = status == LIB_STATUS_INTERNAL_ERROR &&
            result.reason == X86_CORE_BASE_MACHINE_STOP_FAULT &&
            x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic) == LIB_STATUS_OK &&
            ibmpc_hardware_test_board_base_debug_board_snapshot(machine, &after) && diagnostic.first_fault.valid &&
            diagnostic.first_fault.exception_mask == X86_CORE_BASE_VCPUINS_EXCEPT_UD &&
            !diagnostic.last_delivered_exception.valid && after.eip == 0u &&
            after.esp == 0x8000u;
    } else {
        passed = passed && ibmpc_hardware_test_board_base_debug_board_run(machine, code, bytes, &result, &after,
            &diagnostic) && result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET &&
            diagnostic.last_delivered_exception.valid &&
            diagnostic.last_delivered_exception.exception_mask == X86_CORE_BASE_VCPUINS_EXCEPT_UD &&
            after.eip == 0x0100u && ibmpc_hardware_test_board_base_debug_board_read_real_frame(machine, &after,
            frame) && frame[0] == 0u && frame[1] == 0u;
    }

    x86_core_base_machine_destroy(machine);
    return passed;
}

static lib_i32 ibmpc_hardware_test_board_base_debug_board_test_rejected_traps(void)
{
    static const x86_core_base_cpu_profile legacy[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286
    };
    static const lib_u8 legacy_forms[][3u] = {
        {0x66u,0x90u,0u}, {0x67u,0x90u,0u}, {0x66u,0x67u,0x90u}
    };
    static const lib_u8 lock_forms[][4u] = {
        {0xf0u,0x90u,0u,0u}, {0xf0u,0x66u,0x90u,0u},
        {0xf0u,0x67u,0x90u,0u}, {0xf0u,0x66u,0x67u,0x90u}
    };
    lib_size profile, form;

    for (profile = 0u; profile != sizeof(legacy) / sizeof(legacy[0]); ++profile)
        for (form = 0u; form != sizeof(legacy_forms) / sizeof(legacy_forms[0]);
            ++form)
            if (!ibmpc_hardware_test_board_base_debug_board_expect_real_ud(legacy[profile], legacy_forms[form],
                    legacy_forms[form][2] == 0u ? 2u : 3u)) return 0;
    for (form = 0u; form != sizeof(lock_forms) / sizeof(lock_forms[0]); ++form)
        if (!ibmpc_hardware_test_board_base_debug_board_expect_real_ud(X86_CORE_BASE_CPU_PROFILE_80386,
                lock_forms[form], lock_forms[form][3] == 0u ?
                (lock_forms[form][2] == 0u ? 2u : 3u) : 4u)) return 0;
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_debug_board_test_protected_breakpoint(void)
{
    static const lib_u8 code[60u] = {
        0x66u,0xb8u,0x40u,0x20u,0x00u,0x00u,
        0x66u,0x0fu,0x23u,0xc0u,
        0x66u,0xb8u,0x01u,0x00u,0x00u,0x00u,
        0x66u,0x0fu,0x23u,0xf8u,
        0xe9u,0x24u,0x00u,
        [59u] = 0x90u
    };
    ibmpc_hardware_test_board_base_debug_board_context context;
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    lib_i32 failed = !ibmpc_hardware_test_board_base_debug_board_create(X86_CORE_BASE_CPU_PROFILE_80386,
        &context, &machine);

    if (!failed) failed = !ibmpc_hardware_test_board_base_debug_board_boot_protected(machine) ||
        !ibmpc_hardware_test_board_base_debug_board_install_protected_vector(machine) ||
        !ibmpc_hardware_test_board_base_debug_board_run_at(machine, IBMPC_HARDWARE_TEST_BOARD_BASE_DEBUG_BOARD_CODE + 5u, code, sizeof(code),
            (x86_core_base_machine_run_budget){32u,0u}, &result, &after, &diagnostic) ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        !diagnostic.last_delivered_exception.valid ||
        diagnostic.last_delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_DB ||
        after.eip != 0x0100u;
    x86_core_base_machine_destroy(machine);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_debug_board_test_trap_priority(void)
{
    static const lib_u8 nop[] = {0x90u};
    ibmpc_hardware_test_board_base_debug_board_context context;
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_pic_irq_source *source = LIB_NULL;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    const lib_u32 values[X86_CORE_BASE_CPU_DEBUG_REGISTER_COUNT] = {
        [X86_CORE_BASE_CPU_DEBUG_ESP] = 0x8000u,
        [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF
    };
    lib_i32 failed = !ibmpc_hardware_test_board_base_debug_board_create(X86_CORE_BASE_CPU_PROFILE_80386,
        &context, &machine);

    if (!failed) failed = !ibmpc_hardware_test_board_base_debug_board_install_real_vector(machine, 1u, 0x0100u) ||
        !ibmpc_hardware_test_board_base_debug_board_install_real_vector(machine, 0x20u, 0x0110u) ||
        !ibmpc_hardware_test_board_base_debug_board_patch(machine,
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS), values);
    if (!failed) {
        ibmpc_hardware_test_board_base_pic_program_vector(context.board->shared_pic_master, 0x20u);
        ibmpc_hardware_test_board_base_pic_bind_source(&source, context.board->shared_pic_master,
            context.board->shared_pic_slave, 0u);
        ibmpc_hardware_board_base_pic_irq_source_assert(source);
        failed = !ibmpc_hardware_test_board_base_debug_board_run(machine, nop, sizeof(nop), &result, &after,
            &diagnostic) || result.reason !=
                X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            !diagnostic.last_delivered_exception.valid ||
            diagnostic.last_delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_DB ||
            after.eip != 0x0101u ||
            (ibmpc_hardware_test_board_base_pic_read(context.board->shared_pic_master, 0x0bu) & IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u)) != 0u ||
            (ibmpc_hardware_test_board_base_pic_read(context.board->shared_pic_master, 0x0au) & IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(0u)) == 0u;
        ibmpc_hardware_board_base_pic_irq_source_deassert(source);
    }
    x86_core_base_machine_destroy(machine);
    return !failed;
}

int main(void)
{
    if (!ibmpc_hardware_test_board_base_debug_board_test_real_delivery()) {
        lib_c_printf("debug-state-board stage=real-delivery\n");
        return 1;
    }
    if (!ibmpc_hardware_test_board_base_debug_board_test_pic_order()) {
        lib_c_printf("debug-state-board stage=pic-order\n");
        return 1;
    }
    if (!ibmpc_hardware_test_board_base_debug_board_test_protected_trap()) {
        lib_c_printf("debug-state-board stage=protected-trap\n");
        return 1;
    }
    if (!ibmpc_hardware_test_board_base_debug_board_test_rejected_traps()) {
        lib_c_printf("debug-state-board stage=rejected-traps\n");
        return 1;
    }
    if (!ibmpc_hardware_test_board_base_debug_board_test_trap_priority()) {
        lib_c_printf("debug-state-board stage=trap-priority\n");
        return 1;
    }
    if (!ibmpc_hardware_test_board_base_debug_board_test_protected_breakpoint()) {
        lib_c_printf("debug-state-board stage=protected-breakpoint\n");
        return 1;
    }
    lib_c_printf("DEBUG-STATE-BOARD:OK\n");
    return 0;
}
