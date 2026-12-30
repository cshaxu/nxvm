#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"

#include "../board_board_fixture_interface.h"

#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_GDT_POINTER 0x0100u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_GDT_ADDRESS 0x0300u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_CODE_ADDRESS 0x2000u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_DATA_ADDRESS 0x3000u

typedef struct ibmpc_hardware_test_board_base_composition_segment_machine {
    x86_core_base_machine_context *machine;
} ibmpc_hardware_test_board_base_composition_segment_machine;


static lib_i32 ibmpc_hardware_test_board_base_composition_segment_prepare(ibmpc_hardware_test_board_base_composition_segment_machine *state,
    x86_core_base_cpu_profile profile)
{
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = profile,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };

    if (state == LIB_NULL) return 0;
    lib_memory_set(state, 0, sizeof(*state));
    if (ibmpc_hardware_board_base_create(&config, &state->machine, LIB_NULL) != LIB_STATUS_OK) return 0;
    if (x86_core_base_machine_freeze_execution_providers(state->machine) != LIB_STATUS_OK ||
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

static lib_i32 ibmpc_hardware_test_board_base_composition_segment_write(ibmpc_hardware_test_board_base_composition_segment_machine *state, lib_u32 address,
    const void *bytes, lib_size byte_count)
{
    return state != LIB_NULL && state->machine != LIB_NULL &&
        x86_core_base_machine_memory_write(state->machine, address, bytes, byte_count) ==
            LIB_STATUS_OK;
}


static lib_i32 ibmpc_hardware_test_board_base_composition_segment_capture(ibmpc_hardware_test_board_base_composition_segment_machine *state,
    x86_core_base_cpu_debug_cpu_snapshot *snapshot)
{
    return x86_core_base_machine_debug_capture_cpu_snapshot(state->machine,
        X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, snapshot) == LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_segment_patch(ibmpc_hardware_test_board_base_composition_segment_machine *state,
    x86_core_base_cpu_debug_register register_id, lib_u32 value)
{
    x86_core_base_cpu_debug_register_patch patch = {0};
    patch.mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(register_id);
    patch.values[register_id] = value;
    return x86_core_base_machine_debug_patch_registers(state->machine, &patch) == LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_segment_run_exception(ibmpc_hardware_test_board_base_composition_segment_machine *state, const lib_u8 *code,
    lib_size code_size, lib_u32 address,
    x86_core_base_cpu_debug_cpu_snapshot *out_cpu)
{
    const x86_core_base_machine_run_budget budget = { 16u, 0u };
    x86_core_base_machine_run_result result;

    if (state == LIB_NULL || state->machine == LIB_NULL || code == LIB_NULL ||
        out_cpu == LIB_NULL || !ibmpc_hardware_test_board_base_composition_segment_write(state, address, code, code_size))
        return 0;
    if (!ibmpc_hardware_test_board_base_composition_segment_patch(state, X86_CORE_BASE_CPU_DEBUG_EIP,
            address == 0u ? 0u : address - IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_CODE_ADDRESS)) return 0;
    if (!ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(
            x86_core_base_machine_run(state->machine, budget, &result), &result)) return 0;
    return ibmpc_hardware_test_board_base_composition_segment_capture(state, out_cpu);
}

static lib_i32 ibmpc_hardware_test_board_base_composition_segment_boot_protected(ibmpc_hardware_test_board_base_composition_segment_machine *state)
{
    static const lib_u8 gdt_pointer[] = {
        0x37u, 0x00u, 0x00u, 0x03u, 0x00u, 0x00u
    };
    static const lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0,
        0xff,0xff,0,0x20,0,0x9a,0x40,0,
        0xff,0xff,0,0x30,0,0x92,0x40,0,
        0xff,0xff,0,0x30,0,0x12,0x40,0,
        0xff,0xff,0,0x30,0,0x98,0x40,0,
        0,0,0,0,0,0x80,0,0,
        0xff,0xff,0,0x00,0,0x89,0x40,0
    };
    static const lib_u8 real_code[] = {
        0x0fu,0x01u,0x16u,0x00u,0x01u,
        0xb8u,0x01u,0x00u,0x0fu,0x01u,0xf0u,
        0xb8u,0x10u,0x00u,0x8eu,0xd8u,0x8eu,0xc0u,0x8eu,0xd0u,
        0xbcu,0x00u,0x80u,0xeau,0x00u,0x00u,0x08u,0x00u
    };
    const x86_core_base_machine_run_budget budget = { 9u, 0u };
    x86_core_base_machine_run_result result = {0};
    lib_status run_status;

    if (!ibmpc_hardware_test_board_base_composition_segment_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_GDT_POINTER, gdt_pointer,
            sizeof(gdt_pointer)) ||
        !ibmpc_hardware_test_board_base_composition_segment_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_GDT_ADDRESS, gdt, sizeof(gdt)) ||
        !ibmpc_hardware_test_board_base_composition_segment_write(state, 0u, real_code, sizeof(real_code))) {
        lib_c_fprintf(lib_c_stderr,
            "M5::SEGMENT-SELECTOR bootstrap-install-failed\n");
        return 0;
    }
    run_status = x86_core_base_machine_run(state->machine, budget, &result);
    if (run_status != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 9u) {
        lib_c_fprintf(lib_c_stderr,
            "M5::SEGMENT-SELECTOR bootstrap status=%d reason=%d detail=%08x\n",
            run_status, result.reason, result.detail);
        return 0;
    }
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_segment_boot_protected_286(ibmpc_hardware_test_board_base_composition_segment_machine *state)
{
    static const lib_u8 gdt_pointer[] = {
        0x37u, 0x00u, 0x00u, 0x03u, 0x00u, 0x00u
    };
    static const lib_u8 idt_pointer[] = {
        0x6fu, 0x00u, 0x00u, 0x04u, 0x00u, 0x00u
    };
    static const lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0,
        0xff,0xff,0,0x20,0,0x9a,0,0,
        0xff,0xff,0,0x30,0,0x92,0,0,
        0xff,0xff,0,0x30,0,0x12,0,0,
        0xff,0xff,0,0x30,0,0x98,0,0,
        0x0fu,0,0,0x50u,0,0x82u,0,0,
        0xff,0xff,0,0x00,0,0x89,0,0
    };
    static const lib_u8 real_code[] = {
        0x0fu,0x01u,0x16u,0x00u,0x01u,
        0x0fu,0x01u,0x1eu,0x10u,0x01u,
        0xb8u,0x01u,0x00u,0x0fu,0x01u,0xf0u,
        0xb8u,0x10u,0x00u,0x8eu,0xd8u,0x8eu,0xc0u,0x8eu,0xd0u,
        0xbcu,0x00u,0x80u,0xeau,0x00u,0x00u,0x08u,0x00u
    };
    const x86_core_base_machine_run_budget budget = { 10u, 0u };
    x86_core_base_machine_run_result result;
    lib_u8 idt[0x70u] = { 0u };

    idt[11u * 8u + 1u] = 0x01u;
    idt[11u * 8u + 2u] = 0x08u;
    idt[11u * 8u + 5u] = 0x86u;
    idt[12u * 8u + 1u] = 0x01u;
    idt[12u * 8u + 2u] = 0x08u;
    idt[12u * 8u + 5u] = 0x86u;
    idt[13u * 8u + 1u] = 0x01u;
    idt[13u * 8u + 2u] = 0x08u;
    idt[13u * 8u + 5u] = 0x86u;

    if (!ibmpc_hardware_test_board_base_composition_segment_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_GDT_POINTER, gdt_pointer,
            sizeof(gdt_pointer)) || !ibmpc_hardware_test_board_base_composition_segment_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_GDT_ADDRESS, gdt,
            sizeof(gdt)) || !ibmpc_hardware_test_board_base_composition_segment_write(state, 0x0110u, idt_pointer,
            sizeof(idt_pointer)) || !ibmpc_hardware_test_board_base_composition_segment_write(state, 0x0400u, idt,
            sizeof(idt)) || !ibmpc_hardware_test_board_base_composition_segment_write(state, 0u, real_code,
            sizeof(real_code)) || !ibmpc_hardware_test_board_base_composition_segment_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_CODE_ADDRESS + 0x100u,
            &(const lib_u8){0xf4u}, 1u)) return 0;
    return x86_core_base_machine_run(state->machine, budget, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET && result.executed == 10u;
}

static const x86_core_base_cpu_debug_segment_snapshot *ibmpc_hardware_test_board_base_composition_segment_sreg(const x86_core_base_cpu_debug_cpu_snapshot *cpu, lib_u8 target)
{
    if (cpu == LIB_NULL) return LIB_NULL;
    switch (target) {
    case 0u: return &cpu->es;
    case 1u: return &cpu->ds;
    case 2u: return &cpu->ss;
    case 3u: return &cpu->fs;
    case 4u: return &cpu->gs;
    default: return LIB_NULL;
    }
}

static lib_i32 ibmpc_hardware_test_board_base_composition_segment_test_80286_protected_cache_rejections(void)
{
    static const lib_u8 nonpresent_ds[] = {
        0xb8u,0x18u,0x00u,0x8eu,0xd8u
    };
    static const lib_u8 execute_only_ds[] = {
        0xb8u,0x20u,0x00u,0x8eu,0xd8u
    };
    static const lib_u8 null_ds[] = {
        0xb8u,0x00u,0x00u,0x8eu,0xd8u,0xf4u
    };
    static const lib_u8 null_ss[] = {
        0xb8u,0x00u,0x00u,0x8eu,0xd0u
    };
    const lib_u8 *codes[] = {
        nonpresent_ds, execute_only_ds, null_ds, null_ss
    };
    const lib_size sizes[] = {
        sizeof(nonpresent_ds), sizeof(execute_only_ds), sizeof(null_ds),
        sizeof(null_ss)
    };
    const lib_u32 exceptions[] = {
        X86_CORE_BASE_VCPUINS_EXCEPT_NP, X86_CORE_BASE_VCPUINS_EXCEPT_GP, 0u, X86_CORE_BASE_VCPUINS_EXCEPT_GP
    };
    lib_u8 form;

    for (form = 0u; form != sizeof(codes) / sizeof(codes[0]); ++form) {
        ibmpc_hardware_test_board_base_composition_segment_machine state;
        x86_core_base_machine_run_result result = {0};
        x86_core_base_cpu_diagnostic diagnostic;
        x86_core_base_cpu_debug_cpu_snapshot before = {0};
        x86_core_base_cpu_debug_cpu_snapshot after = {0};
        lib_i32 failed = !ibmpc_hardware_test_board_base_composition_segment_prepare(&state, X86_CORE_BASE_CPU_PROFILE_80286) ||
            !ibmpc_hardware_test_board_base_composition_segment_boot_protected_286(&state);

        if (!failed) {
            failed |= !ibmpc_hardware_test_board_base_composition_segment_capture(&state, &before) ||
                !ibmpc_hardware_test_board_base_composition_segment_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_CODE_ADDRESS, codes[form], sizes[form]) ||
                !ibmpc_hardware_test_board_base_composition_segment_patch(&state, X86_CORE_BASE_CPU_DEBUG_EIP, 0u) ||
                x86_core_base_machine_run(state.machine,
                (x86_core_base_machine_run_budget){ form == 2u ? 16u : 2u, 0u },
                &result) != LIB_STATUS_OK ||
                x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) !=
                LIB_STATUS_OK || !ibmpc_hardware_test_board_base_composition_segment_capture(&state, &after);
            if (!failed && form == 2u) {
                failed |= result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
                    diagnostic.first_fault.valid || after.ds.selector != 0u ||
                    after.eax != (lib_u32)(codes[form][1] | (codes[form][2] << 8u)) ||
                    lib_memory_compare(&after.es, &before.es,
                    sizeof(after.es)) != 0 ||
                    lib_memory_compare(&after.ss, &before.ss,
                    sizeof(after.ss)) != 0;
            } else if (!failed) {
                const x86_core_base_cpu_debug_segment_snapshot *target = form == 3u ? &after.ss :
                    &after.ds;
                const x86_core_base_cpu_debug_segment_snapshot *before_target = form == 3u ?
                    &before.ss : &before.ds;

                failed |= result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
                    diagnostic.first_fault.valid ||
                    !diagnostic.last_delivered_exception.valid ||
                    !(((diagnostic.last_delivered_exception.exception_mask) & (exceptions[form])) != 0u) || after.eip != 0x100u ||
                    lib_memory_compare(target, before_target, sizeof(*target)) != 0 ||
                    after.eax != (lib_u32)(codes[form][1] | (codes[form][2] << 8u)) ||
                    lib_memory_compare(&after.es, &before.es,
                    sizeof(after.es)) != 0;
            }
        }
        x86_core_base_machine_destroy(state.machine);
        if (failed) return 1;
    }
    return 0;
}

typedef struct ibmpc_hardware_test_board_base_composition_segment_lxs_form {
    lib_u8 first;
    lib_u8 second;
    lib_u8 bytes;
    lib_u8 target;
} ibmpc_hardware_test_board_base_composition_segment_lxs_form;

static lib_i32 ibmpc_hardware_test_board_base_composition_segment_test_lxs_fault_atomicity(void)
{
    static const ibmpc_hardware_test_board_base_composition_segment_lxs_form forms[] = {
        { 0xc4u,0u,1u,0u }, { 0xc5u,0u,1u,1u },
        { 0x0fu,0xb2u,2u,2u }, { 0x0fu,0xb4u,2u,3u },
        { 0x0fu,0xb5u,2u,4u }
    };
    static const lib_u8 pointer[] = { 0x44u,0x33u,0x22u,0x11u,0x18u,0u };
    lib_size index;
    lib_i32 failed = 0;

    for (index = 0u; index < sizeof(forms) / sizeof(forms[0]); ++index) {
        lib_u8 code[8u] = {0};
        lib_u8 code_size = 0u;
        ibmpc_hardware_test_board_base_composition_segment_machine state;
        x86_core_base_cpu_debug_cpu_snapshot before = {0};
        x86_core_base_cpu_debug_cpu_snapshot after = {0};

        if (!ibmpc_hardware_test_board_base_composition_segment_prepare(&state, X86_CORE_BASE_CPU_PROFILE_80386) ||
            !ibmpc_hardware_test_board_base_composition_segment_boot_protected(&state)) {
            x86_core_base_machine_destroy(state.machine);
            return 1;
        }
        code[code_size++] = forms[index].first;
        if (forms[index].bytes == 2u) code[code_size++] = forms[index].second;
        code[code_size++] = 0x05u;
        code[code_size++] = 0x00u;
        code[code_size++] = 0x04u;
        code[code_size++] = 0x00u;
        code[code_size++] = 0x00u;
        failed |= !ibmpc_hardware_test_board_base_composition_segment_capture(&state, &before) ||
            !ibmpc_hardware_test_board_base_composition_segment_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_DATA_ADDRESS + 0x0400u, pointer,
                sizeof(pointer)) || !ibmpc_hardware_test_board_base_composition_segment_run_exception(&state, code,
                code_size, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_CODE_ADDRESS, &after) ||
            before.eax != after.eax ||
            before.esp != after.esp ||
            before.eflags != after.eflags ||
            lib_memory_compare(&before.es, &after.es,
                sizeof(before.es)) != 0 ||
            lib_memory_compare(&before.ds, &after.ds,
                sizeof(before.ds)) != 0 ||
            lib_memory_compare(&before.ss, &after.ss,
                sizeof(before.ss)) != 0 ||
            lib_memory_compare(&before.fs, &after.fs,
                sizeof(before.fs)) != 0 ||
            lib_memory_compare(&before.gs, &after.gs,
                sizeof(before.gs)) != 0;
        x86_core_base_machine_destroy(state.machine);
        if (failed) return 1;
    }
    return failed;
}

typedef struct ibmpc_hardware_test_board_base_composition_segment_sreg_failure {
    lib_u8 target;
    lib_u8 mov_modrm;
    lib_u16 selector;
    lib_u32 access_address;
    lib_u8 access_value;
} ibmpc_hardware_test_board_base_composition_segment_sreg_failure;

static lib_i32 ibmpc_hardware_test_board_base_composition_segment_test_protected_sreg_failures(void)
{
    static const ibmpc_hardware_test_board_base_composition_segment_sreg_failure failures[] = {
        { 1u,0xd8u,0x0018u,IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_GDT_ADDRESS + 29u,0x12u },
        { 2u,0xd0u,0x0018u,IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_GDT_ADDRESS + 29u,0x12u },
        { 3u,0xe0u,0x0020u,IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_GDT_ADDRESS + 37u,0x98u },
        { 4u,0xe8u,0x0013u,IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_GDT_ADDRESS + 21u,0x93u }
    };
    static const lib_u8 pop_fs[] = { 0x66u,0x0fu,0xa1u };
    static const lib_u8 pop_ss[] = { 0x66u,0x17u };
    static const lib_u8 selector_nonpresent[] = { 0x18u,0,0,0 };
    lib_size index;

    for (index = 0u; index < sizeof(failures) / sizeof(failures[0]); ++index) {
        lib_u8 code[] = { 0xb8u,0,0,0,0,0x8eu,failures[index].mov_modrm };
        ibmpc_hardware_test_board_base_composition_segment_machine state;
        x86_core_base_cpu_debug_cpu_snapshot before = {0};
        x86_core_base_cpu_debug_cpu_snapshot after = {0};
        const x86_core_base_cpu_debug_segment_snapshot *before_sreg;
        const x86_core_base_cpu_debug_segment_snapshot *after_sreg;
        lib_i32 case_failed;

        code[1u] = (lib_u8)failures[index].selector;
        code[2u] = (lib_u8)(failures[index].selector >> 8u);
        if (!ibmpc_hardware_test_board_base_composition_segment_prepare(&state, X86_CORE_BASE_CPU_PROFILE_80386) ||
            !ibmpc_hardware_test_board_base_composition_segment_boot_protected(&state)) {
            x86_core_base_machine_destroy(state.machine);
            return 1;
        }
        case_failed = !ibmpc_hardware_test_board_base_composition_segment_capture(&state, &before) ||
            !ibmpc_hardware_test_board_base_composition_segment_run_exception(&state, code, sizeof(code),
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_CODE_ADDRESS, &after);
        before_sreg = ibmpc_hardware_test_board_base_composition_segment_sreg(&before, failures[index].target);
        after_sreg = ibmpc_hardware_test_board_base_composition_segment_sreg(&after, failures[index].target);
        case_failed = case_failed || before_sreg == LIB_NULL || after_sreg == LIB_NULL ||
            lib_memory_compare(before_sreg, after_sreg, sizeof(*before_sreg)) != 0 ||
            before.esp != after.esp ||
            before.eflags != after.eflags;
        if (case_failed) lib_c_fprintf(lib_c_stderr,
            "SEGMENT-SELECTOR mov-fail index=%u selector=%04x esp=%08x/%08x flags=%08x/%08x\n",
            (unsigned)index, failures[index].selector, before.esp,
            after.esp, before.eflags, after.eflags);
        x86_core_base_machine_destroy(state.machine);
        if (case_failed) return 1;
    }
    for (index = 0u; index < 2u; ++index) {
        const lib_u8 *code = index == 0u ? pop_fs : pop_ss;
        lib_size code_size = index == 0u ? sizeof(pop_fs) : sizeof(pop_ss);
        lib_u8 target = index == 0u ? 3u : 2u;
        ibmpc_hardware_test_board_base_composition_segment_machine state;
        x86_core_base_cpu_debug_cpu_snapshot before = {0};
        x86_core_base_cpu_debug_cpu_snapshot after = {0};
        const x86_core_base_cpu_debug_segment_snapshot *before_sreg;
        const x86_core_base_cpu_debug_segment_snapshot *after_sreg;
        lib_i32 case_failed;

        if (!ibmpc_hardware_test_board_base_composition_segment_prepare(&state, X86_CORE_BASE_CPU_PROFILE_80386) ||
            !ibmpc_hardware_test_board_base_composition_segment_boot_protected(&state) ||
            !ibmpc_hardware_test_board_base_composition_segment_patch(&state, X86_CORE_BASE_CPU_DEBUG_ESP, 0x8000u)) {
            x86_core_base_machine_destroy(state.machine);
            return 1;
        }
        case_failed = !ibmpc_hardware_test_board_base_composition_segment_capture(&state, &before) ||
            !ibmpc_hardware_test_board_base_composition_segment_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_DATA_ADDRESS + 0x8000u,
                selector_nonpresent, sizeof(selector_nonpresent)) ||
            !ibmpc_hardware_test_board_base_composition_segment_run_exception(&state, code, code_size, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_CODE_ADDRESS,
                &after);
        before_sreg = ibmpc_hardware_test_board_base_composition_segment_sreg(&before, target);
        after_sreg = ibmpc_hardware_test_board_base_composition_segment_sreg(&after, target);
        case_failed = case_failed || before_sreg == LIB_NULL || after_sreg == LIB_NULL ||
            lib_memory_compare(before_sreg, after_sreg, sizeof(*before_sreg)) != 0 ||
            before.esp != after.esp ||
            before.eflags != after.eflags;
        if (case_failed) lib_c_fprintf(lib_c_stderr,
            "SEGMENT-SELECTOR pop-fail index=%u esp=%08x/%08x flags=%08x/%08x\n",
            (unsigned)index, before.esp, after.esp,
            before.eflags, after.eflags);
        x86_core_base_machine_destroy(state.machine);
        if (case_failed) return 1;
    }
    return 0;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_segment_test_pop_fault_atomicity(void)
{
    static const lib_u8 pop_fs[] = { 0x66u,0x0fu,0xa1u };
    static const lib_u8 selector[] = { 0x18u,0x00u,0,0 };
    const x86_core_base_machine_run_budget budget = { 8u, 0u };
    x86_core_base_machine_run_result result = {0};
    ibmpc_hardware_test_board_base_composition_segment_machine state;
    x86_core_base_cpu_debug_cpu_snapshot before = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_i32 failed = !ibmpc_hardware_test_board_base_composition_segment_prepare(&state, X86_CORE_BASE_CPU_PROFILE_80386);

    if (!failed) failed |= !ibmpc_hardware_test_board_base_composition_segment_boot_protected(&state);
    if (!failed) {
        failed |= !ibmpc_hardware_test_board_base_composition_segment_patch(&state, X86_CORE_BASE_CPU_DEBUG_ESP, 0x8000u) ||
            !ibmpc_hardware_test_board_base_composition_segment_capture(&state, &before) ||
            !ibmpc_hardware_test_board_base_composition_segment_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_DATA_ADDRESS + 0x8000u, selector,
            sizeof(selector)) || !ibmpc_hardware_test_board_base_composition_segment_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SEG_CODE_ADDRESS, pop_fs,
            sizeof(pop_fs)) || !ibmpc_hardware_test_board_base_composition_segment_patch(&state, X86_CORE_BASE_CPU_DEBUG_EIP, 0u) ||
            !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(x86_core_base_machine_run(state.machine,
                budget, &result), &result) ||
            !ibmpc_hardware_test_board_base_composition_segment_capture(&state, &after) || after.esp != before.esp ||
            lib_memory_compare(&after.fs, &before.fs, sizeof(after.fs)) != 0;
    }
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

lib_i32 main(void)
{
    lib_i32 rejected_286 = ibmpc_hardware_test_board_base_composition_segment_test_80286_protected_cache_rejections();
    lib_i32 lxs_faults = ibmpc_hardware_test_board_base_composition_segment_test_lxs_fault_atomicity();
    lib_i32 sreg_faults = ibmpc_hardware_test_board_base_composition_segment_test_protected_sreg_failures();
    lib_i32 pop_fault = ibmpc_hardware_test_board_base_composition_segment_test_pop_fault_atomicity();

    if (rejected_286 || lxs_faults || sreg_faults || pop_fault) {
        lib_c_fprintf(lib_c_stderr, "SEGMENT-SELECTOR-BOARD:FAIL 286=%d lxs=%d sreg=%d pop=%d\n",
            rejected_286, lxs_faults, sreg_faults, pop_fault);
        return 1;
    }
    lib_c_printf("SEGMENT-SELECTOR-BOARD:OK\n");
    return 0;
}
