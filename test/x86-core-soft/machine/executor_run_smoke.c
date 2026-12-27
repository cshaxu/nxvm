#include "support/deterministic_time.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-soft/machine/machine.h"
#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-base/machine/attachment_interface.h"
#include "x86-core-base/machine/port_interface.h"
#include "support/memory_alias_fixture.h"

static lib_bool x86_core_soft_test_machine_executor_sx_fpu_interface(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80486SX,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    const lib_u16 vector[] = {0x0100u,0u};
    const lib_u8 hlt = 0xf4u;

    for (lib_u8 controls = 0u; controls < 16u; ++controls)
    for (lib_u8 operation = 0u; operation < 9u; ++operation) {
        x86_core_base_machine_context *machine = LIB_NULL;
        x86_core_base_machine_run_result result;
        x86_core_base_cpu_diagnostic diagnostic;
        x86_core_base_cpu_debug_cpu_snapshot before, after;
        const lib_u32 cr0 = ((controls & 1u) ? X86_CORE_BASE_VCPU_CR0_EM : 0u) |
            ((controls & 2u) ? X86_CORE_BASE_VCPU_CR0_TS : 0u) |
            ((controls & 4u) ? X86_CORE_BASE_VCPU_CR0_MP : 0u) |
            ((controls & 8u) ? X86_CORE_BASE_VCPU_CR0_NE : 0u);
        const lib_bool nm = operation < 8u ? (controls & 3u) != 0u :
            (controls & 6u) == 6u;
        const lib_u8 code[] = {operation < 8u ? (lib_u8)(0xd8u + operation) : 0x9bu,
            operation < 8u ? 0xc0u : 0x90u, 0x90u};
        const lib_u32 next_eip = operation < 8u ? 2u : 1u;
        const x86_core_base_cpu_debug_register_patch entry = {
            .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CR0),
            .values = {[X86_CORE_BASE_CPU_DEBUG_ESP] = 0x8000u,
                [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = 2u, [X86_CORE_BASE_CPU_DEBUG_CR0] = cr0}
        };
        lib_u16 frame[3];
        lib_bool failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK;

        if (!failed) {
            failed = x86_core_base_machine_bind_execution_provider(machine, LIB_NULL, LIB_NULL) != LIB_STATUS_OK ||
                x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
                x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
        }
        if (!failed) {
            failed = x86_core_base_machine_debug_patch_registers(machine, &entry) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, 0u, code, sizeof(code)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, 0x1cu, vector, sizeof(vector)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, vector[0], &hlt, sizeof(hlt)) != LIB_STATUS_OK ||
                x86_core_base_machine_debug_capture_cpu_snapshot(machine, X86_CORE_BASE_CPU_SNAPSHOT_CURRENT,
                    &before) != LIB_STATUS_OK ||
                x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,0u}, &result) != LIB_STATUS_OK ||
                result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
                x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic) != LIB_STATUS_OK ||
                x86_core_base_machine_debug_capture_cpu_snapshot(machine, X86_CORE_BASE_CPU_SNAPSHOT_CURRENT,
                    &after) != LIB_STATUS_OK;
        }
        if (!failed) {
            failed = diagnostic.first_fault.valid || diagnostic.last_delivered_exception.valid != nm ||
                result.executed != (nm ? 0u : 1u) ||
                after.eip != (nm ? vector[0] : next_eip) || after.esp != (nm ? 0x7ffau : 0x8000u) ||
                after.eax != before.eax || after.ebx != before.ebx || after.ecx != before.ecx ||
                after.edx != before.edx || after.ebp != before.ebp || after.esi != before.esi ||
                after.edi != before.edi || after.eflags != before.eflags;
            if (!failed && nm) {
                failed = diagnostic.last_delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_NM ||
                    x86_core_base_machine_memory_read(machine, after.ss.base + (lib_u16)after.esp,
                        frame, sizeof(frame)) != LIB_STATUS_OK ||
                    frame[0] != 0u || frame[1] != before.cs.selector || frame[2] != before.eflags;
            }
        }
        if (!failed) {
            failed = x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,0u}, &result) != LIB_STATUS_OK ||
                result.reason != (nm ? X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT : X86_CORE_BASE_MACHINE_STOP_BUDGET) ||
                x86_core_base_machine_debug_capture_cpu_snapshot(machine, X86_CORE_BASE_CPU_SNAPSHOT_CURRENT,
                    &after) != LIB_STATUS_OK || after.eip != (nm ? vector[0] + 1u : next_eip + 1u);
        }
        x86_core_base_machine_destroy(machine);
        if (failed) {
            lib_c_fprintf(lib_c_stderr, "Core SX FPU delivery: controls=%u operation=%u\n",
                (lib_u32)controls, (lib_u32)operation);
            return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_machine_executor_event_time(void)
{
    x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS),
        .values = {[X86_CORE_BASE_CPU_DEBUG_ESP] = 0x8000u, [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = 2u}
    };
    const lib_u16 vector[] = {0x100u, 0u};
    const lib_u8 nop = 0x90u;

    for (x86_core_base_cpu_profile profile = X86_CORE_BASE_CPU_PROFILE_80386;
         profile <= X86_CORE_BASE_CPU_PROFILE_80486SX; ++profile)
    for (lib_u8 route = 0u; route < 3u; ++route) {
        x86_core_base_machine_context *machine = LIB_NULL;
        x86_core_base_machine_run_result result = {0};
        const lib_bool nmi = route == 1u;
        const lib_bool overflow = route == 2u;
        const lib_u8 code[] = {nmi ? 0x90u : 0x0fu, 0x0bu};
        /* Real SX reset disables caching: cold NOP 5 + NMI 31,
         * or the original uncached fault entry 33. */
        const lib_u64 clocks = profile == X86_CORE_BASE_CPU_PROFILE_80486SX ?
            (nmi ? 36u : 33u) : nmi ? 3u : 0u;
        const lib_u64 before = overflow ? LIB_UINT64_MAX - 25u : 0u;
        lib_status status = LIB_STATUS_INTERNAL_ERROR;
        lib_bool failed;

        if (overflow && profile != X86_CORE_BASE_CPU_PROFILE_80486SX) continue;
        config.cpu_profile = profile;
        failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK;
        if (!failed) {
            failed = x86_core_base_machine_bind_execution_provider(machine, LIB_NULL, LIB_NULL) != LIB_STATUS_OK ||
                x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
                x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
                x86_core_base_machine_debug_patch_registers(machine, &entry) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, 0u, code, sizeof(code)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, nmi ? 8u : 24u, vector, sizeof(vector)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, vector[0], &nop, sizeof(nop)) != LIB_STATUS_OK;
        }
        if (!failed) {
            machine->elapsed_ticks = before;
            failed = nmi && !x86_core_soft_cpu_request_nmi(machine->executor_cpu_execution);
            status = x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u, 0u}, &result);
            failed = failed || status != (overflow ? LIB_STATUS_INTERNAL_ERROR : LIB_STATUS_OK) ||
                result.executed != (nmi ? 1u : 0u) ||
                result.reason != (overflow ? X86_CORE_BASE_MACHINE_STOP_FAULT : X86_CORE_BASE_MACHINE_STOP_BUDGET) ||
                result.ticks != (overflow ? 0u : clocks) ||
                result.elapsed_ticks != (overflow ? before : clocks) ||
                machine->elapsed_ticks != result.elapsed_ticks;
        }
        if (!failed && !overflow) {
            failed = x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u, 0u}, &result) != LIB_STATUS_OK ||
                result.executed != 1u || result.ticks != (profile == X86_CORE_BASE_CPU_PROFILE_80486SX ? 5u : 3u) ||
                result.elapsed_ticks != clocks + result.ticks;
        }
        if (failed)
            lib_c_printf("Executor event: profile=%u route=%u status=%u count=%llu ticks=%llu elapsed=%llu source=%llu event=%llu\n",
                (lib_u32)profile, route, (lib_u32)status, result.executed, result.ticks, result.elapsed_ticks,
                x86_core_soft_cpu_capture_timing(machine->executor_cpu_execution).ticks,
                x86_core_soft_cpu_capture_timing(machine->executor_cpu_execution).event_ticks);
        x86_core_base_machine_destroy(machine);
        if (failed) return LIB_FALSE;
    }
    return LIB_TRUE;
}

typedef struct x86_core_soft_test_machine_executor_entry_fault_probe {
    lib_u32 fetches, rejected, finalized;
} x86_core_soft_test_machine_executor_entry_fault_probe;

static void x86_core_soft_test_machine_executor_entry_fault_finalize(void *opaque)
{
    ++((x86_core_soft_test_machine_executor_entry_fault_probe *)opaque)->finalized;
}

static lib_status x86_core_soft_test_machine_executor_entry_fault_memory(void *opaque, lib_u32 address,
    lib_u8 bytes, lib_bool write, lib_u8 cache_control)
{
    x86_core_soft_test_machine_executor_entry_fault_probe *probe = opaque;
    (void)bytes;
    (void)cache_control;
    if (!write && address == 8u) {
        ++probe->rejected;
        return LIB_STATUS_IO_ERROR;
    }
    if (!write && address >= 0x100u && address <= 0x10fu) ++probe->fetches;
    return LIB_STATUS_OK;
}

static lib_bool x86_core_soft_test_machine_executor_sx_bounded_retirement(void)
{
    const lib_u8 code[] = {0x90u, 0x90u};
    const x86_core_base_machine_retirement_eligibility_key key = {
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80486SX,
        .timing_origin = X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_L2_80486_MODEL,
        .source_timing_form_id = 0x90u, .opcode = 0x90u,
        .escape_opcode = X86_CORE_BASE_MACHINE_RETIREMENT_CONTEXT_UNAVAILABLE,
        .modrm_extension = X86_CORE_BASE_MACHINE_RETIREMENT_CONTEXT_UNAVAILABLE,
        .next_lexeme_components = X86_CORE_BASE_MACHINE_RETIREMENT_CONTEXT_UNAVAILABLE
    };
    const x86_core_base_machine_retirement_qualification_descriptor qualification = {&key, 1u};
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CR0),
        .values = {[X86_CORE_BASE_CPU_DEBUG_EIP] = 0x100u,
            [X86_CORE_BASE_CPU_DEBUG_ESP] = 0x8000u, [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = 2u,
            [X86_CORE_BASE_CPU_DEBUG_CR0] = 0x60000010u}
    };

    for (lib_u8 wait = 0u; wait <= 6u; wait += 3u)
    for (lib_u8 quantum = 1u; quantum <= 3u; ++quantum)
    for (lib_u8 mode = 0u; mode < 7u; ++mode) {
        x86_core_base_machine_executor_config config = {.memory_bytes = 2u * 1024u * 1024u,
            .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80486SX, .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE};
        x86_core_base_machine_context *machine = LIB_NULL;
        x86_core_soft_test_machine_executor_entry_fault_probe probe = {0};
        const x86_core_base_machine_attachment attachment = {.context = &probe,
            .finalize_devices = x86_core_soft_test_machine_executor_entry_fault_finalize,
            .memory_cache_control = x86_core_soft_test_machine_executor_entry_fault_memory};
        x86_core_base_machine_run_result result = {0};
        const lib_u64 expected = 5u + wait;
        const lib_u64 initial = mode == 3u ? LIB_UINT64_MAX - expected + 1u : 0u;
        lib_u64 elapsed = 0u, retired = 0u;
        lib_status status = LIB_STATUS_OK;
        lib_bool failed;

        if (mode == 1u || mode == 2u) {
            config.time_axis = (x86_core_base_machine_time_axis){
                X86_CORE_BASE_MACHINE_TIME_AXIS_VERIFIED_PHYSICAL, 25000000u};
            config.retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_PHYSICAL;
            if (mode == 1u) config.retirement_qualification = &qualification;
        }
        config.transaction_contract.external_access_wait_windows[0] =
            (x86_core_base_machine_external_access_wait_window){X86_CORE_BASE_CPU_EXTERNAL_CYCLE_SPACE_MEMORY,
                0x100u, 0x10fu, wait};
        failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK;
        if (!failed) failed = x86_core_base_machine_bind_attachment(machine, &attachment) != LIB_STATUS_OK ||
            x86_core_base_machine_bind_execution_provider(machine, LIB_NULL, LIB_NULL) != LIB_STATUS_OK ||
            x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
        if (!failed) {
            failed = machine->maximum_instruction_ticks != 0u ||
                x86_core_base_machine_debug_patch_registers(machine, &entry) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, 0x100u, code, sizeof(code)) != LIB_STATUS_OK;
            machine->elapsed_ticks = initial;
        }
        for (lib_u32 calls = 0u; !failed && retired == 0u && status == LIB_STATUS_OK &&
                calls < 32u; ++calls) {
            status = x86_core_base_machine_run(machine,
                (x86_core_base_machine_run_budget){1u, quantum}, &result);
            elapsed += result.ticks;
            retired += result.executed;
            failed = result.ticks > quantum || result.elapsed_ticks != initial + elapsed ||
                probe.fetches != 1u || probe.rejected != 0u;
            if (mode == 2u || mode == 3u) {
                failed = failed || status != LIB_STATUS_INTERNAL_ERROR || elapsed != 0u ||
                    retired != 0u || machine->lifecycle != X86_CORE_BASE_MACHINE_FAULTED;
                break;
            }
            failed = failed || status != LIB_STATUS_OK || result.ticks == 0u ||
                result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || elapsed > expected ||
                (elapsed < expected && retired != 0u);
            if (mode == 6u && retired == 0u) {
                lib_u8 output = 0xa5u;
                x86_core_base_cpu_debug_cpu_snapshot snapshot;

                failed = failed || x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                        X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &snapshot) != LIB_STATUS_OK ||
                    snapshot.eip != 0x101u ||
                    x86_core_base_machine_debug_patch_registers(machine, &entry) !=
                        LIB_STATUS_INVALID_STATE ||
                    x86_core_base_machine_debug_read_linear(machine, 0x100u, &output, 1u) !=
                        LIB_STATUS_INVALID_STATE || output != 0xa5u ||
                    x86_core_base_machine_debug_write_linear(machine, 0x100u, code, 1u) !=
                        LIB_STATUS_INVALID_STATE ||
                    x86_core_base_machine_debug_set_watchpoint(machine,
                        X86_CORE_BASE_CPU_DEBUG_WATCH_EXECUTE, 0x101u) != LIB_STATUS_INVALID_STATE;
            }
            if (mode == 4u || mode == 5u) {
                failed = failed || retired != 0u || !machine->cpu_retirement_wait_pending ||
                    (mode == 4u ? x86_core_base_machine_reset(machine) :
                        x86_core_base_machine_request_stop(machine)) != LIB_STATUS_OK;
                if (!failed && mode == 5u)
                    failed = x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,1u},
                            &result) != LIB_STATUS_OK || result.reason != X86_CORE_BASE_MACHINE_STOP_REQUESTED ||
                        result.ticks != 0u || result.executed != 0u;
                failed = failed || machine->cpu_retirement_wait_pending || machine->elapsed_ticks != 0u;
                break;
            }
        }
        if (mode < 2u || mode == 6u) failed = failed || elapsed != expected || retired != 1u ||
            machine->cpu_retirement_wait_pending || x86_core_base_machine_linear_pc(machine) != 0x101u;
        if (!failed && mode == 6u) {
            lib_u8 output = 0u;

            failed = x86_core_base_machine_debug_read_linear(machine, 0x100u, &output, 1u) !=
                LIB_STATUS_OK || output != code[0];
        }
        if (failed) lib_c_fprintf(lib_c_stderr,
            "Core SX bounded: wait=%u quantum=%u mode=%u status=%u ticks=%llu retired=%llu fetches=%u\n",
            (lib_u32)wait, (lib_u32)quantum, (lib_u32)mode, (lib_u32)status,
            elapsed, retired, probe.fetches);
        x86_core_base_machine_destroy(machine);
        if (failed || probe.finalized != 1u) return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_machine_executor_retired_before_entry_fault(void)
{
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CR0),
        .values = {[X86_CORE_BASE_CPU_DEBUG_EIP] = 0x100u, [X86_CORE_BASE_CPU_DEBUG_ESP] = 0x8000u,
            [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = 2u, [X86_CORE_BASE_CPU_DEBUG_CR0] = 0x60000010u}
    };
    const lib_u8 code[] = {0x90u, 0x90u};

    for (lib_u8 wait = 0u; wait <= 3u; wait += 3u)
    for (lib_u8 bounded = 0u; bounded < 2u; ++bounded) {
        x86_core_base_machine_executor_config config = {.memory_bytes = 2u * 1024u * 1024u,
            .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80486SX, .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE};
        x86_core_base_machine_context *machine = LIB_NULL;
        x86_core_soft_test_machine_executor_entry_fault_probe probe = {0};
        const x86_core_base_machine_attachment attachment = {.context = &probe,
            .finalize_devices = x86_core_soft_test_machine_executor_entry_fault_finalize,
            .memory_cache_control = x86_core_soft_test_machine_executor_entry_fault_memory};
        x86_core_base_machine_run_result result = {0};
        x86_core_base_cpu_diagnostic diagnostic;
        lib_u64 ticks = 0u, retired = 0u;
        lib_status status = LIB_STATUS_OK;
        lib_bool failed;

        config.transaction_contract.external_access_wait_windows[0] =
            (x86_core_base_machine_external_access_wait_window){X86_CORE_BASE_CPU_EXTERNAL_CYCLE_SPACE_MEMORY,
                0x100u, 0x10fu, wait};
        failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK;
        if (!failed) {
            failed = x86_core_base_machine_bind_attachment(machine, &attachment) != LIB_STATUS_OK ||
                x86_core_base_machine_bind_execution_provider(machine, LIB_NULL, LIB_NULL) != LIB_STATUS_OK ||
                x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
                x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
        }
        if (!failed) {
            failed = x86_core_base_machine_debug_patch_registers(machine, &entry) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, 0x100u, code, sizeof(code)) != LIB_STATUS_OK ||
                !x86_core_soft_cpu_request_nmi(machine->executor_cpu_execution);
        }
        for (lib_u32 calls = 0u; !failed && status == LIB_STATUS_OK && calls < 128u; ++calls) {
            status = x86_core_base_machine_run(machine,
                (x86_core_base_machine_run_budget){1u, bounded ? 1u : 0u}, &result);
            ticks += result.ticks;
            retired += result.executed;
            failed = result.elapsed_ticks != ticks || result.ticks > (bounded ? 1u : LIB_UINT64_MAX) ||
                (status == LIB_STATUS_OK && (result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
                    machine->lifecycle != X86_CORE_BASE_MACHINE_PAUSED));
        }
        if (!failed) {
            /* Cold NOP (5), accepted entry writes (6), failed-entry setup (3).
             * The one original fetch owns its accepted wait; entry does not
             * speculatively fetch the interrupted next instruction. */
            const lib_u64 expected = 14u + wait;
            failed = status != LIB_STATUS_INTERNAL_ERROR || result.reason != X86_CORE_BASE_MACHINE_STOP_FAULT ||
                retired != 1u || ticks != expected || probe.fetches != 1u || probe.rejected != 1u ||
                machine->lifecycle != X86_CORE_BASE_MACHINE_FAULTED ||
                x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic) != LIB_STATUS_OK ||
                !diagnostic.first_fault.valid || diagnostic.first_fault.point.eip != 0x101u ||
                diagnostic.first_fault.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_CE ||
                diagnostic.first_fault.exception_code != 8u ||
                x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,1u}, &result) !=
                    LIB_STATUS_INTERNAL_ERROR || result.executed != 0u || result.ticks != 0u ||
                result.elapsed_ticks != ticks || probe.rejected != 1u;
        }
        if (failed) lib_c_printf("Retired before entry fault: wait=%u bounded=%u status=%u ticks=%llu retired=%llu fetches=%u rejected=%u\n",
            (lib_u32)wait, (lib_u32)bounded, (lib_u32)status, ticks, retired,
            probe.fetches, probe.rejected);
        x86_core_base_machine_destroy(machine);
        if (failed || probe.finalized != 1u) return LIB_FALSE;
    }
    return LIB_TRUE;
}

typedef struct x86_core_soft_test_machine_executor_smm_probe {
    lib_u32 assertions;
    lib_u32 releases;
    lib_u32 finalized;
    lib_bool active;
    lib_bool bad_order;
    lib_u32 transfers;
    lib_u32 fail_transfer;
    lib_bool fail_restore;
    lib_u64 due_tick;
    lib_u64 delivered_tick;
} x86_core_soft_test_machine_executor_smm_probe;

static void x86_core_soft_test_machine_executor_smm_active(void *context, lib_bool active)
{
    x86_core_soft_test_machine_executor_smm_probe *probe = context;

    if (probe->active == active || probe->finalized) probe->bad_order = LIB_TRUE;
    probe->active = active;
    if (active) ++probe->assertions;
    else ++probe->releases;
}

static void x86_core_soft_test_machine_executor_smm_finalize(void *context)
{
    x86_core_soft_test_machine_executor_smm_probe *probe = context;

    if (probe->active) probe->bad_order = LIB_TRUE;
    ++probe->finalized;
}

static lib_status x86_core_soft_test_machine_executor_smm_memory_control(void *context, lib_u32 address,
    lib_u8 bytes, lib_bool write, lib_u8 cache_control)
{
    x86_core_soft_test_machine_executor_smm_probe *probe = context;
    (void)cache_control;

    if (probe->fail_transfer != 0u && address >= 0x3fe00u && address < 0x40000u &&
        write != probe->fail_restore) {
        ++probe->transfers;
        if (!probe->active || bytes != 4u || address != 0x40000u - probe->transfers * 4u)
            probe->bad_order = LIB_TRUE;
        if (probe->transfers == probe->fail_transfer) return LIB_STATUS_IO_ERROR;
    }
    return LIB_STATUS_OK;
}

static void x86_core_soft_test_machine_executor_smm_deadline(void *owner, lib_u64 now,
    x86_core_base_machine_attachment_deadline_observation *out_observation)
{
    const x86_core_soft_test_machine_executor_smm_probe *probe = owner;
    if (probe->due_tick == 0u) return;
    if (probe->due_tick <= now) {
        out_observation->immediate_due = LIB_TRUE;
    } else {
        out_observation->source_ticks = probe->due_tick - now;
    }
}

static void x86_core_soft_test_machine_executor_smm_advance(void *owner, lib_u64 ticks, lib_u64 now)
{
    x86_core_soft_test_machine_executor_smm_probe *probe = owner;
    (void)ticks;
    if (probe->due_tick != 0u && probe->due_tick <= now) {
        probe->delivered_tick = now;
        probe->due_tick = 0u;
    }
}

static lib_bool x86_core_soft_test_machine_executor_smm_return_at(x86_core_base_machine_context *machine, lib_u32 base)
{
    const lib_u8 rsm[] = {0x0fu, 0xaau};
    x86_core_base_machine_run_result result;

    return x86_core_base_machine_memory_write(machine, base + 0x8000u, rsm,
            sizeof(rsm)) == LIB_STATUS_OK &&
        x86_core_base_machine_set_smi(machine, LIB_FALSE) == LIB_STATUS_OK &&
        x86_core_base_machine_set_smi(machine, LIB_TRUE) == LIB_STATUS_OK &&
        x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u, 0u},
            &result) == LIB_STATUS_OK && result.executed == 0u &&
        result.linear_pc == base + 0x8000u &&
        x86_core_base_machine_set_smi(machine, LIB_FALSE) == LIB_STATUS_OK &&
        x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u, 0u},
            &result) == LIB_STATUS_OK && result.executed == 1u;
}

static lib_bool x86_core_soft_test_machine_executor_sx_soft_reset(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80486SX,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    const lib_u8 marker = 0x5au;
    /* Relocate through the architectural SMM save area, not CPU-private state. */
    const lib_u8 relocate[] = {
        0x26u, 0x66u, 0x67u, 0xc7u, 0x05u, 0xf8u, 0xfeu, 0x03u, 0u,
        0u, 0u, 0x18u, 0u, 0x0fu, 0xaau
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_machine_run_result result;
    lib_u8 observed = 0u;
    x86_core_soft_test_machine_executor_smm_probe probe = {0};
    const x86_core_base_machine_attachment attachment = {
        .context = &probe,
        .finalize_devices = x86_core_soft_test_machine_executor_smm_finalize,
        .deadline = x86_core_soft_test_machine_executor_smm_deadline,
        .before_internal_advance = x86_core_soft_test_machine_executor_smm_advance
    };
    lib_u8 advanced = LIB_FALSE;
    lib_u64 ticks;
    lib_bool failed = x86_core_base_machine_signal_soft_processor_reset(LIB_NULL) !=
        LIB_STATUS_INVALID_ARGUMENT || x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK;

    if (!failed) {
        failed = x86_core_base_machine_bind_attachment(machine, &attachment) != LIB_STATUS_OK ||
            x86_core_base_machine_bind_execution_provider(machine, LIB_NULL, LIB_NULL) != LIB_STATUS_OK ||
            x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    }
    if (!failed) {
        failed = x86_core_base_machine_debug_write_register(machine, X86_CORE_BASE_CPU_DEBUG_CR0,
                X86_CORE_BASE_VCPU_CR0_ET) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x38000u, relocate,
                sizeof(relocate)) != LIB_STATUS_OK ||
            x86_core_base_machine_set_smi(machine, LIB_TRUE) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u, 0u},
                &result) != LIB_STATUS_OK || result.executed != 0u ||
            result.linear_pc != 0x38000u ||
            x86_core_base_machine_set_smi(machine, LIB_FALSE) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){2u, 0u},
                &result) != LIB_STATUS_OK || result.executed != 2u ||
            !x86_core_soft_test_machine_executor_smm_return_at(machine, 0x180000u);
    }
    if (!failed) {
        ticks = machine->elapsed_ticks;
        probe.due_tick = ticks + 10u;
        failed = x86_core_base_machine_memory_write(machine, 0x100u, &marker, sizeof(marker)) != LIB_STATUS_OK ||
            x86_core_base_machine_signal_soft_processor_reset(machine) != LIB_STATUS_OK ||
            probe.due_tick != ticks + 10u || probe.delivered_tick != 0u ||
            x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,0u}, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_RESET_REQUESTED || result.executed != 0u ||
            result.ticks != 0u || result.linear_pc != 0xfffffff0u ||
            machine->elapsed_ticks != ticks || machine->lifecycle != X86_CORE_BASE_MACHINE_STOPPED ||
            x86_core_base_machine_memory_read(machine, 0x100u, &observed, sizeof(observed)) != LIB_STATUS_OK ||
            observed != marker || !x86_core_soft_test_machine_executor_smm_return_at(machine, 0x180000u);
    }
    if (!failed) {
        /* SMI entry now advances guest time: the earlier deadline fires
         * during the round trip. Re-arm one to prove hard-reset preservation. */
        failed = probe.delivered_tick != ticks + 10u || probe.due_tick != 0u;
        ticks = machine->elapsed_ticks;
        probe.delivered_tick = 0u;
        probe.due_tick = ticks + 10u;
    }
    if (!failed) {
        x86_core_base_machine_signal_processor_reset(machine);
        failed = x86_core_base_machine_signal_soft_processor_reset(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,0u}, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_RESET_REQUESTED || result.executed != 0u ||
            probe.due_tick != ticks + 10u || probe.delivered_tick != 0u ||
            x86_core_base_machine_advance_to_next_deadline(machine, &advanced) != LIB_STATUS_OK ||
            !advanced || probe.delivered_tick != ticks + 10u || probe.due_tick != 0u ||
            x86_core_base_machine_memory_read(machine, 0x100u, &observed, sizeof(observed)) != LIB_STATUS_OK ||
            observed != marker || !x86_core_soft_test_machine_executor_smm_return_at(machine, 0x30000u);
    }
    x86_core_base_machine_destroy(machine);
    return !failed;
}

typedef struct x86_core_soft_test_machine_executor_smm_memory_probe {
    lib_u8 image[0x128];
    lib_u16 reads;
    lib_u16 writes;
    lib_u16 observations;
    lib_u16 port_writes;
    lib_u32 fail_read;
    lib_u32 fail_write;
    lib_bool active;
} x86_core_soft_test_machine_executor_smm_memory_probe;

#define X86_CORE_SOFT_TEST_MACHINE_EXECUTOR_SMM_ORDINARY_RAM 0x9c4b6u

static const lib_u8 x86_core_soft_test_machine_executor_smm_vector[16] = {0xeau, 0u, 2u, 0u, 0u};
static const lib_u8 x86_core_soft_test_machine_executor_smm_handler[48] = {
    0xb8u, 0u, 0x60u,             /* AX = management save segment */
    0x8eu, 0xd8u,                 /* DS = AX */
    0x8eu, 0xc0u,                 /* ES = AX */
    0x66u, 0x31u, 0xffu,          /* EDI = 0 */
    0x0fu, 0x12u, 0x1eu, 0u, 0u,  /* UMOV BL,[0], from ordinary RAM */
    0x88u, 0x1eu, 0x28u, 0u,       /* Patch saved AL in management RAM */
    0x80u, 0x26u, 0x2du, 0u, 0xefu, /* Clear bit 12 of saved DR6 */
    0x80u, 0x26u, 0x31u, 0u, 0xefu, /* Clear bit 12 of saved DR7 */
    0xe6u, 0x42u,                 /* OUT 42h, AL uses ordinary I/O */
    0x0fu, 0x07u                  /* RES3 ES:EDI */
};

static const lib_u8 x86_core_soft_test_machine_executor_smm_software[] = {
    0x66u, 0xb8u, 0u, 0x10u, 0u, 0u, /* EAX = 1000h */
    0x0fu, 0x23u, 0xf0u,              /* DR6 = EAX */
    0x0fu, 0x23u, 0xf8u,              /* DR7 = EAX */
    0xf1u,                            /* Software SMI */
    0x0fu, 0x21u, 0xf0u,              /* Copy DR6 to EAX after returning */
    0x0fu, 0x21u, 0xfbu               /* Copy DR7 to EBX after returning */
};

static void x86_core_soft_test_machine_executor_smm_memory_finalize(void *context)
{
    (void)context;
}

static void x86_core_soft_test_machine_executor_smm_memory_active(void *context, lib_bool active)
{
    ((x86_core_soft_test_machine_executor_smm_memory_probe *)context)->active = active;
}

static lib_status x86_core_soft_test_machine_executor_smm_memory_read(void *context, lib_u32 address,
    void *destination, lib_u8 bytes, lib_bool observe_only)
{
    x86_core_soft_test_machine_executor_smm_memory_probe *probe = context;

    if (!observe_only && address == probe->fail_read && probe->fail_read != 0u)
        return LIB_STATUS_IO_ERROR;
    if (address == X86_CORE_SOFT_TEST_MACHINE_EXECUTOR_SMM_ORDINARY_RAM)
        return X86_CORE_BASE_MACHINE_SMM_ROUTE_ORDINARY;
    if (address >= 0x60000u && address + bytes <= 0x60000u + sizeof(probe->image)) {
        lib_memory_copy(destination, probe->image + (address - 0x60000u), bytes);
    } else if (probe->active && address >= 0xfffff0u && address + bytes <= 0x1000000u) {
        lib_memory_copy(destination, x86_core_soft_test_machine_executor_smm_vector + (address - 0xfffff0u), bytes);
    } else if (probe->active && address >= 0x200u &&
        address + bytes <= 0x200u + sizeof(x86_core_soft_test_machine_executor_smm_handler)) {
        lib_memory_copy(destination, x86_core_soft_test_machine_executor_smm_handler + (address - 0x200u), bytes);
    } else return LIB_STATUS_UNSUPPORTED;
    if (observe_only) ++probe->observations;
    else ++probe->reads;
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_executor_smm_memory_write(void *context, lib_u32 address,
    const void *source, lib_u8 bytes)
{
    x86_core_soft_test_machine_executor_smm_memory_probe *probe = context;

    if (address == probe->fail_write && probe->fail_write != 0u)
        return LIB_STATUS_IO_ERROR;
    if (address == X86_CORE_SOFT_TEST_MACHINE_EXECUTOR_SMM_ORDINARY_RAM)
        return X86_CORE_BASE_MACHINE_SMM_ROUTE_ORDINARY;
    if (address < 0x60000u || address + bytes > 0x60000u + sizeof(probe->image) ||
        (probe->active && address < 0x60100u && address + bytes > 0x600ccu))
        return LIB_STATUS_UNSUPPORTED;
    lib_memory_copy(probe->image + (address - 0x60000u), source, bytes);
    ++probe->writes;
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_executor_smm_memory_port_write(void *context, lib_u16 port,
    lib_u8 bytes, lib_u32 value)
{
    x86_core_soft_test_machine_executor_smm_memory_probe *probe = context;

    if (!probe->active || port != 0x42u || bytes != 1u || value != 0u)
        return LIB_STATUS_INVALID_STATE;
    ++probe->port_writes;
    return LIB_STATUS_OK;
}

static lib_bool x86_core_soft_test_machine_executor_sxlv_smm_memory(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_AM386SXLV,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    const x86_core_soft_cpu_bus_provider *bus = &x86_core_soft_machine_cpu_bus;
    const x86_core_base_cpu_memory_access_provenance smm_fetch =
        X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_FETCH | X86_CORE_BASE_CPU_MEMORY_ACCESS_SMM;
    x86_core_soft_test_machine_executor_smm_memory_probe probe = {0};
    const x86_core_base_machine_attachment attachment = {
        .finalize_devices = x86_core_soft_test_machine_executor_smm_memory_finalize,
        .context = &probe,
        .system_management_active = x86_core_soft_test_machine_executor_smm_memory_active,
        .read_smm_memory = x86_core_soft_test_machine_executor_smm_memory_read,
        .write_smm_memory = x86_core_soft_test_machine_executor_smm_memory_write
    };
    const x86_core_base_machine_port_route route = {
        .address = 0x42u, .write = x86_core_soft_test_machine_executor_smm_memory_port_write, .owner = &probe
    };
    const lib_u8 ordinary = 0x21u, hidden = 0x43u;
    lib_u8 value = 0u;
    x86_core_base_machine_context *machine = LIB_NULL;

    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK)
        return LIB_FALSE;
    lib_bool passed =
        bus->write_memory(machine, 0x60000u, &hidden, 1u,
            X86_CORE_BASE_CPU_MEMORY_ACCESS_SMM, 0u) == LIB_STATUS_UNSUPPORTED &&
        x86_core_base_machine_bind_attachment(machine, &attachment) == LIB_STATUS_OK &&
        bus->write_memory(machine, 0x60000u, &ordinary, 1u,
            X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) == LIB_STATUS_OK &&
        bus->write_memory(machine, 0x60000u, &hidden, 1u,
            X86_CORE_BASE_CPU_MEMORY_ACCESS_SMM, 0u) == LIB_STATUS_OK &&
        bus->read_memory(machine, 0x60000u, &value, 1u, smm_fetch,
            LIB_TRUE, LIB_FALSE, 0u) == LIB_STATUS_OK && value == hidden &&
        bus->read_memory(machine, 0x60000u, &value, 1u, smm_fetch,
            LIB_FALSE, LIB_TRUE, 0u) == LIB_STATUS_OK && value == hidden &&
        bus->read_memory(machine, 0x60128u, &value, 1u, smm_fetch,
            LIB_FALSE, LIB_FALSE, 0u) == LIB_STATUS_UNSUPPORTED &&
        bus->write_memory(machine, X86_CORE_SOFT_TEST_MACHINE_EXECUTOR_SMM_ORDINARY_RAM, &hidden, 1u,
            X86_CORE_BASE_CPU_MEMORY_ACCESS_SMM, 0u) == LIB_STATUS_OK &&
        bus->read_memory(machine, X86_CORE_SOFT_TEST_MACHINE_EXECUTOR_SMM_ORDINARY_RAM, &value, 1u,
            X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) ==
                LIB_STATUS_OK && value == hidden &&
        bus->write_memory(machine, X86_CORE_SOFT_TEST_MACHINE_EXECUTOR_SMM_ORDINARY_RAM, &ordinary, 1u,
            X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) == LIB_STATUS_OK &&
        bus->read_memory(machine, X86_CORE_SOFT_TEST_MACHINE_EXECUTOR_SMM_ORDINARY_RAM, &value, 1u, smm_fetch,
            LIB_FALSE, LIB_FALSE, 0u) == LIB_STATUS_OK && value == ordinary &&
        bus->read_memory(machine, X86_CORE_SOFT_TEST_MACHINE_EXECUTOR_SMM_ORDINARY_RAM, &value, 1u, smm_fetch,
            LIB_TRUE, LIB_FALSE, 0u) == LIB_STATUS_OK && value == ordinary &&
        bus->read_memory(machine, 0x60000u, &value, 1u,
            X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) ==
                LIB_STATUS_OK && value == ordinary &&
        probe.reads == 1u && probe.observations == 1u &&
        machine->transaction.owner == X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE;
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EAX),
        .values = {[X86_CORE_BASE_CPU_DEBUG_EIP] = 0x100u,
            [X86_CORE_BASE_CPU_DEBUG_EAX] = 0x87654300u}
    };
    x86_core_base_machine_run_result run = {0};
    probe.image[0xccu] = 0x5au;
    passed = passed &&
        x86_core_base_machine_install_port_routes(machine, &route, 1u) == LIB_STATUS_OK &&
        x86_core_base_machine_freeze_execution_providers(machine) == LIB_STATUS_OK &&
        x86_core_base_machine_reset(machine) == LIB_STATUS_OK &&
        x86_core_base_machine_debug_patch_registers(machine, &entry) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(machine, 0x60000u, &ordinary, sizeof(ordinary)) ==
            LIB_STATUS_OK &&
        x86_core_base_machine_set_smi(machine, LIB_TRUE) == LIB_STATUS_OK &&
        x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,0u}, &run) ==
            LIB_STATUS_OK && run.executed == 0u && run.linear_pc == 0xfffff0u &&
        probe.active && probe.writes == 123u && probe.image[0xccu] == 0x5au &&
        x86_core_base_machine_set_smi(machine, LIB_FALSE) == LIB_STATUS_OK;
    for (lib_u8 i = 0u; passed && i < 11u; ++i)
        passed = x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,0u},
            &run) == LIB_STATUS_OK && run.executed == 1u;
    x86_core_base_cpu_debug_cpu_snapshot snapshot;
    passed = passed && !probe.active && probe.writes == 126u && probe.port_writes == 1u &&
        x86_core_base_machine_debug_capture_cpu_snapshot(machine, X86_CORE_BASE_CPU_SNAPSHOT_CURRENT,
            &snapshot) == LIB_STATUS_OK && snapshot.eip == 0x100u &&
        snapshot.eax == 0x87654321u;
    passed = passed && x86_core_base_machine_memory_write(machine, 0x100u,
        x86_core_soft_test_machine_executor_smm_software, sizeof(x86_core_soft_test_machine_executor_smm_software)) == LIB_STATUS_OK;
    for (lib_u8 i = 0u; passed && i < 4u; ++i)
        passed = x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,0u},
            &run) == LIB_STATUS_OK && run.executed == 1u;
    passed = passed && probe.active && run.linear_pc == 0xfffff0u &&
        probe.image[0x2du] == 0x10u && probe.image[0x31u] == 0x10u;
    for (lib_u8 i = 0u; passed && i < 13u; ++i)
        passed = x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,0u},
            &run) == LIB_STATUS_OK && run.executed == 1u;
    passed = passed && !probe.active && probe.port_writes == 2u &&
        x86_core_base_machine_debug_capture_cpu_snapshot(machine, X86_CORE_BASE_CPU_SNAPSHOT_CURRENT,
            &snapshot) == LIB_STATUS_OK && snapshot.eip == 0x113u &&
        (snapshot.eax & 0x1000u) == 0u && (snapshot.ebx & 0x1000u) == 0u;
    for (lib_u8 restore = 0u; passed && restore < 2u; ++restore) {
        const lib_u32 fault_address = restore ? 0x60120u : 0x6000au;

        passed = x86_core_base_machine_reset(machine) == LIB_STATUS_OK && !probe.active &&
            x86_core_base_machine_debug_patch_registers(machine, &entry) == LIB_STATUS_OK &&
            x86_core_base_machine_set_smi(machine, LIB_TRUE) == LIB_STATUS_OK;
        probe.fail_read = restore ? fault_address : 0u;
        probe.fail_write = restore ? 0u : fault_address;
        if (restore && passed) {
            passed = x86_core_soft_cpu_request_nmi(machine->executor_cpu_execution) &&
                x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,0u},
                &run) == LIB_STATUS_OK && run.executed == 0u &&
                run.linear_pc == 0xfffff0u &&
                x86_core_base_machine_set_smi(machine, LIB_FALSE) == LIB_STATUS_OK;
            for (lib_u8 i = 0u; passed && i < 10u; ++i)
                passed = x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,0u},
                    &run) == LIB_STATUS_OK && run.executed == 1u;
        }
        const lib_u64 cancelled = machine->transaction.cancelled_count;
        x86_core_base_cpu_diagnostic fault;

        passed = passed &&
            x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,0u}, &run) ==
                LIB_STATUS_INTERNAL_ERROR && run.reason == X86_CORE_BASE_MACHINE_STOP_FAULT &&
            run.executed == 0u && probe.active &&
            run.linear_pc == (restore ? 0x21fu : 0x100u) &&
            x86_core_base_machine_get_cpu_diagnostic(machine, &fault) == LIB_STATUS_OK &&
            fault.first_fault.valid && fault.first_fault.exception_mask == X86_CORE_BASE_VCPUINS_EXCEPT_CE &&
            fault.first_fault.exception_code == fault_address &&
            machine->transaction.owner == X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE &&
            machine->transaction.cancelled_count == cancelled + 1u;
        probe.fail_read = probe.fail_write = 0u;
    }
    if (!passed) {
        x86_core_base_cpu_diagnostic diagnostic = {0};
        (void)x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic);
        const x86_core_soft_cpu_timing_result timing =
            x86_core_soft_cpu_capture_timing(machine->executor_cpu_execution);
        lib_c_fprintf(lib_c_stderr, "AMD SMM pc=%08x reason=%u detail=%08x executed=%llu writes=%u active=%u ticks=%llu events=%llu exception=%x/%x\n",
            run.linear_pc, (lib_u32)run.reason, run.detail, run.executed, probe.writes,
            (lib_u32)probe.active, timing.ticks, timing.event_ticks,
            diagnostic.first_fault.exception_mask, diagnostic.first_fault.exception_code);
    }
    x86_core_base_machine_destroy(machine);
    return passed && !probe.active;
}

static lib_bool x86_core_soft_test_machine_executor_sx_smm(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80486SX,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    const lib_u8 handler[] = {
        0x26u,0x66u,0x67u,0xc7u,0x05u,0xd0u,0xffu,0x03u,0u,0x78u,0x56u,0x34u,0x12u,
        0x0fu,0xaau
    };
    const lib_u8 nop = 0x90u;
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CR0),
        .values = {[X86_CORE_BASE_CPU_DEBUG_EIP] = 0x100u, [X86_CORE_BASE_CPU_DEBUG_ESP] = 0x8000u,
            [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = 2u,
            [X86_CORE_BASE_CPU_DEBUG_CR0] = X86_CORE_BASE_VCPU_CR0_ET | X86_CORE_BASE_VCPU_CR0_CD | X86_CORE_BASE_VCPU_CR0_NW}
    };
    x86_core_soft_test_machine_executor_smm_probe probe = {0};
    const x86_core_base_machine_attachment attachment = {.context = &probe,
        .finalize_devices = x86_core_soft_test_machine_executor_smm_finalize,
        .system_management_active = x86_core_soft_test_machine_executor_smm_active,
        .deadline = x86_core_soft_test_machine_executor_smm_deadline,
        .before_internal_advance = x86_core_soft_test_machine_executor_smm_advance};
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot after;
    lib_u8 observed = 0u;
    lib_bool failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK;

    if (!failed) {
        failed = x86_core_base_machine_set_smi(LIB_NULL, LIB_TRUE) != LIB_STATUS_INVALID_ARGUMENT ||
            x86_core_base_machine_bind_attachment(machine, &attachment) != LIB_STATUS_OK ||
            x86_core_base_machine_bind_execution_provider(machine, LIB_NULL, LIB_NULL) != LIB_STATUS_OK ||
            x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    }
    if (!failed) {
        probe.due_tick = 150u;
        failed = x86_core_base_machine_debug_patch_registers(machine, &entry) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x38000u, handler, sizeof(handler)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x100u, &nop, sizeof(nop)) != LIB_STATUS_OK ||
            x86_core_base_machine_set_smi(machine, LIB_TRUE) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,100u}, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 0u || result.ticks != 100u ||
            !machine->cpu_retirement_wait_pending || machine->cpu_retirement_completion_ticks != 198u ||
            probe.delivered_tick != 0u || result.linear_pc != 0x38000u || !probe.active || probe.assertions != 1u ||
            x86_core_base_machine_memory_read(machine, 0x100u, &observed, sizeof(observed)) != LIB_STATUS_OK ||
            observed != nop;
    }
    for (lib_u8 slice = 0u; !failed && slice < 2u; ++slice) {
        const lib_u64 ticks = slice == 0u ? 100u : 98u;

        failed = x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,ticks}, &result) != LIB_STATUS_OK ||
            result.executed != 0u || result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.ticks != ticks ||
            result.elapsed_ticks != (slice == 0u ? 200u : 298u) || probe.delivered_tick != 150u ||
            machine->cpu_retirement_wait_pending != (slice == 0u) ||
            machine->cpu_retirement_completion_ticks != (slice == 0u ? 98u : 0u) ||
            probe.assertions != 1u || result.linear_pc != 0x38000u;
    }
    for (lib_u8 instruction = 0u; !failed && instruction < 2u; ++instruction) {
        failed = x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,0u}, &result) != LIB_STATUS_OK ||
            result.executed != 1u || result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET;
    }
    if (!failed) {
        failed = x86_core_base_machine_debug_capture_cpu_snapshot(machine, X86_CORE_BASE_CPU_SNAPSHOT_CURRENT,
            &after) != LIB_STATUS_OK || after.eip != 0x100u || after.cs.base != 0u ||
            after.eax != 0x12345678u || probe.active || probe.releases != 1u ||
            x86_core_base_machine_set_smi(machine, LIB_FALSE) != LIB_STATUS_OK ||
            x86_core_base_machine_set_smi(machine, LIB_TRUE) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,0u}, &result) != LIB_STATUS_OK ||
            result.executed != 0u || !probe.active;
    }
    if (failed && machine != LIB_NULL)
        lib_c_fprintf(lib_c_stderr,
            "Core SMM time: count=%llu ticks=%llu elapsed=%llu pc=%08x pending=%u "
            "remaining=%llu deadline=%llu active=%u assertions=%u\n",
            result.executed, result.ticks, result.elapsed_ticks, result.linear_pc,
            (lib_u32)machine->cpu_retirement_wait_pending, machine->cpu_retirement_completion_ticks,
            probe.delivered_tick, (lib_u32)probe.active, probe.assertions);
    x86_core_base_machine_destroy(machine);
    return !failed && probe.finalized == 1u && probe.assertions == 2u &&
        probe.releases == 2u && !probe.bad_order;
}

static lib_bool x86_core_soft_test_machine_executor_sx_smm_fault(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80486SX,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    const lib_u8 rsm[] = {0x0fu,0xaau};
    const lib_u32 positions[] = {2u,127u};
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CR0),
        .values = {[X86_CORE_BASE_CPU_DEBUG_EIP] = 0x100u,
            [X86_CORE_BASE_CPU_DEBUG_CR0] = X86_CORE_BASE_VCPU_CR0_ET | X86_CORE_BASE_VCPU_CR0_CD | X86_CORE_BASE_VCPU_CR0_NW}
    };

    for (lib_u8 bounded = 0u; bounded < 3u; ++bounded)
    for (lib_u8 restore = 0u; restore < 2u; ++restore)
    for (lib_size index = 0u; index < sizeof(positions) / sizeof(positions[0]); ++index) {
        x86_core_soft_test_machine_executor_smm_probe probe = {.fail_restore = restore != 0u};
        const x86_core_base_machine_attachment attachment = {.context = &probe,
            .finalize_devices = x86_core_soft_test_machine_executor_smm_finalize,
            .system_management_active = x86_core_soft_test_machine_executor_smm_active,
            .memory_cache_control = x86_core_soft_test_machine_executor_smm_memory_control,
            .deadline = x86_core_soft_test_machine_executor_smm_deadline,
            .before_internal_advance = x86_core_soft_test_machine_executor_smm_advance};
        x86_core_base_machine_context *machine = LIB_NULL;
        x86_core_base_machine_run_result result = {0};
        x86_core_base_cpu_diagnostic diagnostic = {0};
        x86_core_base_cpu_debug_cpu_snapshot before = {0}, after = {0};
        lib_status run_status = LIB_STATUS_OK;
        lib_u8 image[512], observed[4];
        lib_u64 cancelled = 0u;
        lib_u64 before_ticks = 0u;
        const lib_u64 prefix_ticks = (restore ? 5u : 42u) + 2u * (positions[index] - 1u);
        const lib_bool reset_prefix = bounded == 2u;
        lib_bool failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK;

        lib_memory_set(image, 0xa5u, sizeof(image));
        if (!failed) {
            failed = x86_core_base_machine_bind_attachment(machine, &attachment) != LIB_STATUS_OK ||
                x86_core_base_machine_bind_execution_provider(machine, LIB_NULL, LIB_NULL) != LIB_STATUS_OK ||
                x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
                x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
        }
        if (!failed) {
            failed = x86_core_base_machine_debug_patch_registers(machine, &entry) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, 0x38000u, rsm, sizeof(rsm)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, 0x3fe00u, image, sizeof(image)) != LIB_STATUS_OK ||
                x86_core_base_machine_set_smi(machine, LIB_TRUE) != LIB_STATUS_OK;
        }
        if (!failed && restore != 0u) {
            failed = x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,0u}, &result) != LIB_STATUS_OK ||
                result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 0u || !probe.active;
        }
        if (!failed) {
            probe.fail_transfer = positions[index];
            cancelled = machine->transaction.cancelled_count;
            before_ticks = machine->elapsed_ticks;
            probe.due_tick = before_ticks + prefix_ticks / 2u;
            failed = x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                    X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK;
            const lib_u64 calls = reset_prefix ? 1u : bounded ? prefix_ticks : 1u;

            for (lib_u64 step = 0u; !failed && step < calls; ++step) {
                const lib_bool final = !reset_prefix && step + 1u == calls;

                run_status = x86_core_base_machine_run(machine,
                    (x86_core_base_machine_run_budget){1u,bounded ? 1u : 0u}, &result);
                failed = run_status != (final ? LIB_STATUS_INTERNAL_ERROR : LIB_STATUS_OK) ||
                    result.reason != (final ? X86_CORE_BASE_MACHINE_STOP_FAULT : X86_CORE_BASE_MACHINE_STOP_BUDGET) ||
                    result.executed != 0u || result.ticks != (bounded ? 1u : prefix_ticks) ||
                    result.elapsed_ticks != before_ticks + (bounded ? step + 1u : prefix_ticks) ||
                    machine->lifecycle != (final ? X86_CORE_BASE_MACHINE_FAULTED : X86_CORE_BASE_MACHINE_PAUSED);
            }
            failed = failed || probe.delivered_tick != (reset_prefix ? 0u : before_ticks + prefix_ticks / 2u) ||
                probe.transfers != positions[index] || probe.bad_order || !probe.active ||
                x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic) != LIB_STATUS_OK ||
                !diagnostic.first_fault.valid ||
                diagnostic.first_fault.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_CE ||
                diagnostic.first_fault.exception_code != 0x40000u - positions[index] * 4u ||
                x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                    X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
                lib_memory_compare(&before, &after, sizeof(before)) ||
                machine->transaction.owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE ||
                machine->transaction.cancelled_count != cancelled + 1u;
        }
        if (!failed && reset_prefix) {
            const lib_u8 nop = 0x90u;

            if (restore) failed = x86_core_base_machine_signal_soft_processor_reset(machine) != LIB_STATUS_OK;
            else x86_core_base_machine_signal_processor_reset(machine);
            failed = failed || x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,1u},
                    &result) != LIB_STATUS_OK || result.reason != X86_CORE_BASE_MACHINE_STOP_RESET_REQUESTED ||
                result.executed != 0u || result.ticks != 0u || machine->fault_detail != 0u ||
                machine->cpu_retirement_wait_pending || result.elapsed_ticks != before_ticks + 1u ||
                probe.due_tick != before_ticks + prefix_ticks / 2u ||
                x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic) != LIB_STATUS_OK ||
                !diagnostic.first_fault.valid ||
                x86_core_base_machine_debug_patch_registers(machine, &entry) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, 0x100u, &nop, sizeof(nop)) != LIB_STATUS_OK ||
                x86_core_base_machine_set_smi(machine, LIB_FALSE) != LIB_STATUS_OK ||
                x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,0u}, &result) != LIB_STATUS_OK ||
                result.executed != 1u || machine->fault_detail != 0u ||
                probe.transfers != positions[index] || probe.active;
        }
        if (!failed && !reset_prefix) {
            x86_core_base_machine_run_result repeated = {0};

            failed = x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,1u},
                    &repeated) != LIB_STATUS_INTERNAL_ERROR || repeated.executed != 0u || repeated.ticks != 0u ||
                repeated.elapsed_ticks != before_ticks + prefix_ticks ||
                probe.transfers != positions[index] || machine->transaction.cancelled_count != cancelled + 1u;
        }
        if (!failed && restore == 0u) {
            const lib_u8 cr0[] = {0x10u,0u,0u,0x60u};

            /* The first save write is committed even though a later cycle
             * fails; the rejected write retains the original RAM bytes. */
            failed = x86_core_base_machine_memory_inspect(machine, 0x3fffcu, observed, sizeof(observed)) !=
                    LIB_STATUS_OK || lib_memory_compare(observed, cr0, sizeof(cr0)) ||
                x86_core_base_machine_memory_inspect(machine, 0x40000u - positions[index] * 4u,
                    observed, sizeof(observed)) != LIB_STATUS_OK ||
                lib_memory_compare(observed, image, sizeof(observed));
        }
        if (failed && machine != LIB_NULL) {
            (void)x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic);
            lib_c_fprintf(lib_c_stderr,
                "Core SMM fault detail: status=%u reason=%u retired=%llu ticks=%llu expected=%llu active=%u bad=%u "
                "mask=%08x code=%08x cancelled=%llu/%llu\n",
                (lib_u32)run_status, (lib_u32)result.reason,
                (unsigned long long)result.executed, result.ticks, prefix_ticks, (lib_u32)probe.active,
                (lib_u32)probe.bad_order, diagnostic.first_fault.exception_mask,
                diagnostic.first_fault.exception_code,
                (unsigned long long)machine->transaction.cancelled_count,
                (unsigned long long)cancelled);
        }
        x86_core_base_machine_destroy(machine);
        if (failed || probe.active || probe.assertions != 1u || probe.releases != 1u ||
            probe.finalized != 1u || probe.bad_order) {
            lib_c_fprintf(lib_c_stderr, "Core SMM fault: restore=%u cycle=%u transfers=%u\n",
                (lib_u32)restore, positions[index], probe.transfers);
            return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

typedef struct x86_core_soft_test_machine_executor_dma_probe {
    x86_core_base_machine_context *machine;
    lib_u64 granted_ticks;
    lib_bool locked;
    lib_bool bad_grant;
    lib_bool requested;
    lib_bool clear_after_grant;
    lib_u32 request_observations;
} x86_core_soft_test_machine_executor_dma_probe;

static lib_u64 x86_core_soft_test_machine_executor_dma_ticks(void *context, lib_u64 source_ticks)
{
    (void)context;
    return source_ticks;
}

static lib_bool x86_core_soft_test_machine_executor_dma_request(void *context)
{
    x86_core_soft_test_machine_executor_dma_probe *probe = context;
    ++probe->request_observations;
    return probe->requested;
}

static void x86_core_soft_test_machine_executor_dma_advance(void *context, lib_u64 ticks)
{
    x86_core_soft_test_machine_executor_dma_probe *probe = context;
    const x86_core_base_machine_transaction_state *transaction = &probe->machine->transaction;

    if (probe->locked) {
        if (transaction->owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_CPU ||
            transaction->kind != X86_CORE_BASE_MACHINE_TRANSACTION_CPU_MEMORY_LOCK ||
            transaction->hold_acknowledged) probe->bad_grant = LIB_TRUE;
        return;
    }
    if (transaction->hold_owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_DMA ||
        !transaction->hold_acknowledged ||
        transaction->owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE) {
        probe->bad_grant = LIB_TRUE;
        return;
    }
    if (probe->machine->dma_cycle_wait_remaining !=
        probe->machine->transaction_contract.dma_cycle_wait_quanta)
        probe->bad_grant = LIB_TRUE;
    probe->granted_ticks += ticks;
    if (probe->clear_after_grant) probe->requested = LIB_FALSE;
}

static void x86_core_soft_test_machine_executor_dma_finalize(void *context)
{
    x86_core_soft_test_machine_executor_dma_probe *probe = context;

    if (probe->machine->transaction.hold_owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE)
        probe->bad_grant = LIB_TRUE;
}

static lib_bool x86_core_soft_test_machine_executor_dma_hold(void)
{
    const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_AM386SXLV, X86_CORE_BASE_CPU_PROFILE_80486SX
    };

    for (lib_size profile = 0u; profile < sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (lib_u32 wait = 0u; wait < 2u; ++wait) {
        const x86_core_base_machine_executor_config config = {
            .memory_bytes = (2u * 1024u * 1024u),
            .cpu_profile = profiles[profile],
            .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
            .transaction_contract = {.dma_cycle_wait_quanta = wait,
                .cpu_prefetch_reservation_enabled = LIB_TRUE,
                .dma_cycle_bus_ready_gate_enabled = wait != 0u}
        };
        x86_core_soft_test_machine_executor_dma_probe probe = {.requested = LIB_TRUE};
        const x86_core_base_machine_attachment attachment = {.context = &probe,
            .dma_ticks = x86_core_soft_test_machine_executor_dma_ticks, .dma_request = x86_core_soft_test_machine_executor_dma_request,
            .dma_advance = x86_core_soft_test_machine_executor_dma_advance, .finalize_devices = x86_core_soft_test_machine_executor_dma_finalize};
        x86_core_base_machine_context *machine = LIB_NULL;
        lib_u64 before = 0u;
        const char *stage = "create";
        lib_bool failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK;

        probe.machine = machine;
        if (!failed) {
            stage = "bind-reset";
            failed = x86_core_base_machine_bind_attachment(machine, &attachment) != LIB_STATUS_OK ||
                x86_core_base_machine_bind_execution_provider(machine, LIB_NULL, LIB_NULL) != LIB_STATUS_OK ||
                x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
                x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
        }
        if (!failed) {
            stage = "grant";

            failed = x86_core_soft_test_machine_support_advance_time(machine, 4u) != LIB_STATUS_OK ||
                probe.bad_grant || probe.granted_ticks != (wait != 0u ? 2u : 4u) ||
                machine->transaction.hold_owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE;
        }
        if (!failed && wait != 0u) {
            stage = "ready";
            before = probe.granted_ticks;
            failed = x86_core_base_machine_set_dma_bus_ready(machine, LIB_FALSE) != LIB_STATUS_OK ||
                x86_core_soft_test_machine_support_advance_time(machine, 4u) != LIB_STATUS_OK ||
                probe.granted_ticks != before || machine->dma_cycle_wait_remaining != 0u ||
                x86_core_base_machine_set_dma_bus_ready(machine, LIB_TRUE) != LIB_STATUS_OK ||
                x86_core_soft_test_machine_support_advance_time(machine, 1u) != LIB_STATUS_OK ||
                probe.granted_ticks != before || machine->dma_cycle_wait_remaining != 1u ||
                x86_core_soft_test_machine_support_advance_time(machine, 1u) != LIB_STATUS_OK ||
                probe.granted_ticks != before + 1u || machine->dma_cycle_wait_remaining != 0u;
        }
        if (!failed && wait == 0u) {
            stage = "idle-dma";
            before = probe.granted_ticks;
            probe.requested = LIB_FALSE;
            failed = x86_core_soft_test_machine_support_advance_time(machine, 4u) != LIB_STATUS_OK ||
                probe.bad_grant || probe.granted_ticks != before;
            probe.requested = LIB_TRUE;
        }
        if (!failed) {
            stage = "lock";
            before = probe.granted_ticks;
            probe.locked = LIB_TRUE;
            failed = x86_core_base_machine_transaction_begin(&machine->transaction,
                X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_CPU, X86_CORE_BASE_MACHINE_TRANSACTION_CPU_MEMORY_LOCK,
                0x100u, 0u, 0u) != LIB_STATUS_OK ||
                x86_core_soft_test_machine_support_advance_time(machine, 4u) != LIB_STATUS_OK ||
                probe.bad_grant || probe.granted_ticks != before ||
                machine->transaction.owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_CPU;
            x86_core_base_machine_transaction_commit(&machine->transaction);
            probe.locked = LIB_FALSE;
            failed = failed || x86_core_soft_test_machine_support_advance_time(machine, 4u) != LIB_STATUS_OK ||
                probe.bad_grant || probe.granted_ticks != before + (wait != 0u ? 2u : 4u) ||
                machine->transaction.hold_owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE;
        }
        if (!failed && wait != 0u) {
            stage = "reset-wait";
            failed = x86_core_soft_test_machine_support_advance_time(machine, 1u) != LIB_STATUS_OK ||
                machine->dma_cycle_wait_remaining != 1u ||
                x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
                machine->dma_cycle_wait_remaining != 0u;
        }
        if (!failed && wait != 0u) {
            stage = "bounded-dma-service";
            const lib_u64 interval = 4096u;
            before = probe.granted_ticks;
            failed = x86_core_soft_test_machine_support_advance_time(machine, 1u) != LIB_STATUS_OK ||
                machine->dma_cycle_wait_remaining != 1u;
            probe.requested = LIB_FALSE;
            probe.request_observations = 0u;
            failed = failed || x86_core_soft_test_machine_support_advance_time(machine, interval) != LIB_STATUS_OK ||
                machine->dma_cycle_wait_remaining != 1u || probe.granted_ticks != before;
            const lib_u32 idle = probe.request_observations;
            probe.requested = LIB_TRUE;
            probe.request_observations = 0u;
            failed = failed || x86_core_base_machine_set_dma_bus_ready(machine, LIB_FALSE) != LIB_STATUS_OK ||
                x86_core_soft_test_machine_support_advance_time(machine, interval) != LIB_STATUS_OK ||
                machine->dma_cycle_wait_remaining != 1u || probe.granted_ticks != before;
            const lib_u32 blocked = probe.request_observations;
            probe.clear_after_grant = LIB_TRUE;
            probe.request_observations = 0u;
            failed = failed || x86_core_base_machine_set_dma_bus_ready(machine, LIB_TRUE) != LIB_STATUS_OK ||
                x86_core_soft_test_machine_support_advance_time(machine, interval) != LIB_STATUS_OK ||
                machine->dma_cycle_wait_remaining != 0u || probe.granted_ticks != before + 1u ||
                probe.requested || probe.bad_grant;
            /* Only idle arbitration can supply the prefetch observation.
             * A grant that withdraws the request also ends the service loop. */
            failed = failed || idle != 1u || blocked != 2u ||
                probe.request_observations != 3u;
        }
        x86_core_base_machine_destroy(machine);
        failed = failed || probe.bad_grant;
        if (failed) {
            lib_c_fprintf(lib_c_stderr,
                "Core DMA HOLD: profile=%u wait=%u stage=%s granted=%llu bad=%u\n",
                (lib_u32)profiles[profile], wait, stage,
                (unsigned long long)probe.granted_ticks, (lib_u32)probe.bad_grant);
            return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

typedef struct x86_core_soft_test_machine_executor_locked_port_probe {
    lib_u32 calls, fail, value;
} x86_core_soft_test_machine_executor_locked_port_probe;

static lib_status x86_core_soft_test_machine_executor_locked_port_read(void *opaque, lib_u16 port,
    lib_u64 tick, lib_u32 *value)
{
    x86_core_soft_test_machine_executor_locked_port_probe *probe=opaque;
    (void)tick;
    if (++probe->calls==probe->fail) return LIB_STATUS_IO_ERROR;
    *value=0x11u*(port-0x1233u);
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_executor_locked_port_write(void *opaque, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    x86_core_soft_test_machine_executor_locked_port_probe *probe=opaque;
    const lib_u32 shift = 8u * (port - 0x1234u);

    if (value > 0xffu || access_bytes != 1u) return LIB_STATUS_INVALID_ARGUMENT;
    if (++probe->calls==probe->fail) return LIB_STATUS_IO_ERROR;
    probe->value = (probe->value & ~(0xffu << shift)) | (value << shift);
    return LIB_STATUS_OK;
}

static lib_bool x86_core_soft_test_machine_executor_locked_ports(void)
{
    const x86_core_base_machine_executor_config config={.memory_bytes=2u*1024u*1024u,
        .cpu_profile=X86_CORE_BASE_CPU_PROFILE_80386,.fpu_profile=X86_CORE_BASE_FPU_PROFILE_NONE};
    for (lib_u8 locked=0u; locked<2u; ++locked)
    for (lib_u8 write=0u; write<2u; ++write)
    for (lib_u8 bytes=1u; bytes<=4u; bytes*=2u)
    for (lib_u8 fail=0u; fail<=bytes; ++fail) {
        x86_core_base_machine_context *machine=LIB_NULL;
        x86_core_soft_test_machine_executor_locked_port_probe probe={.fail=fail};
        const x86_core_base_machine_port_route route={.address=0x1234u,
            .read=x86_core_soft_test_machine_executor_locked_port_read,.write=x86_core_soft_test_machine_executor_locked_port_write,
            .owner=&probe,.byte_lane_end=0x1238u};
        if (x86_core_base_machine_neutral_create(&config,&machine)!=LIB_STATUS_OK) return LIB_FALSE;
        lib_bool failed=x86_core_base_machine_install_port_routes(machine,&route,1u)!=LIB_STATUS_OK;
        if (!failed && locked)
            failed=x86_core_soft_machine_cpu_bus.begin_memory_lock(machine)!=LIB_STATUS_OK;
        const x86_core_base_machine_transaction_state before=machine->transaction;
        lib_u32 value=0x44332211u;
        if (!failed) {
            const lib_status status=x86_core_soft_machine_cpu_bus.ports.transfer(machine,0x1234u,
                bytes,write != 0u,&value);
            failed=status!=(fail ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK);
            if (status==LIB_STATUS_OK)
                x86_core_soft_machine_cpu_bus.ports.complete(machine,0x1234u,bytes,write != 0u);
            const lib_u8 accepted=fail ? fail-1u : bytes;
            const lib_u32 mask=accepted==4u ? LIB_UINT32_MAX :
                ((1u << (8u*accepted))-1u);
            failed=failed || probe.calls!=(fail ? fail : bytes) ||
                (write && probe.value!=(0x44332211u&mask)) ||
                (!write && !fail && value!=(0x44332211u&mask));
            if (!failed && !locked && write && bytes == 2u && fail == 0u) {
                probe.calls = 0u;
                probe.value = 0u;
                value = 0x44332211u;
                failed = x86_core_soft_machine_cpu_bus.ports.transfer(machine, 0x1234u,
                    2u, LIB_TRUE, &value) != LIB_STATUS_OK;
                if (!failed)
                    x86_core_soft_machine_cpu_bus.ports.complete(machine, 0x1234u,
                        2u, LIB_TRUE);
                value = 0xaau;
                if (!failed)
                    failed = x86_core_soft_machine_cpu_bus.ports.transfer(machine, 0x1234u,
                        1u, LIB_TRUE, &value) != LIB_STATUS_OK;
                if (!failed)
                    x86_core_soft_machine_cpu_bus.ports.complete(machine, 0x1234u,
                        1u, LIB_TRUE);
                failed = failed || probe.value != 0x000022aau;
            }
            if (locked) {
                failed=failed || lib_memory_compare(&before,&machine->transaction,sizeof(before));
                x86_core_soft_machine_cpu_bus.complete_memory_lock(machine,fail==0u);
            }
            failed=failed || machine->transaction.owner!=X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE;
        }
        x86_core_base_machine_destroy(machine);
        if (failed) {
            lib_c_printf("CORE:LOCKED-PORT:FAIL lock=%u write=%u bytes=%u fail=%u calls=%u\n",
                locked,write,bytes,fail,probe.calls);
            return LIB_FALSE;
        }
    }
    lib_c_printf("CORE:LOCKED-PORT:OK\n");
    return LIB_TRUE;
}

typedef struct x86_core_soft_test_machine_executor_callback_fault_probe {
    x86_core_base_machine_context *machine;
    lib_bool reported;
    lib_u32 finalized;
} x86_core_soft_test_machine_executor_callback_fault_probe;

static void x86_core_soft_test_machine_executor_callback_fault_advance(void *owner, lib_u64 ticks, lib_u64 due)
{
    x86_core_soft_test_machine_executor_callback_fault_probe *probe = owner;
    (void)ticks;
    (void)due;
    if (!probe->reported) {
        probe->reported = x86_core_base_machine_report_fault(probe->machine,
            0x53524331u) == LIB_STATUS_OK;
    }
}

static void x86_core_soft_test_machine_executor_callback_fault_finalize(void *owner)
{
    ++((x86_core_soft_test_machine_executor_callback_fault_probe *)owner)->finalized;
}

static lib_bool x86_core_soft_test_machine_executor_callback_fault(void)
{
    const x86_core_base_machine_executor_config config = {.memory_bytes = 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_V30, .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE};
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP),
        .values = {[X86_CORE_BASE_CPU_DEBUG_EIP] = 0x1000u}
    };
    const lib_u8 nop = 0x90u;

    for (lib_u8 phase = 0u; phase < 2u; ++phase)
    for (lib_u8 bounded = 0u; bounded < 2u; ++bounded) {
        x86_core_base_machine_context *machine = LIB_NULL;
        x86_core_soft_test_machine_executor_callback_fault_probe probe = {0};
        const x86_core_base_machine_attachment attachment = {.context = &probe,
            .finalize_devices = x86_core_soft_test_machine_executor_callback_fault_finalize,
            .before_internal_advance = phase == 0u ? x86_core_soft_test_machine_executor_callback_fault_advance : LIB_NULL,
            .after_internal_advance = phase == 1u ? x86_core_soft_test_machine_executor_callback_fault_advance : LIB_NULL};
        x86_core_base_machine_run_result result = {0};
        x86_core_base_machine_observation observation;
        lib_bool failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK;

        probe.machine = machine;
        if (!failed) {
            failed = x86_core_base_machine_bind_attachment(machine, &attachment) != LIB_STATUS_OK ||
                x86_core_base_machine_bind_execution_provider(machine, LIB_NULL, LIB_NULL) != LIB_STATUS_OK ||
                x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
                x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
                x86_core_base_machine_debug_patch_registers(machine, &entry) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, 0x1000u, &nop, sizeof(nop)) != LIB_STATUS_OK ||
                x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u, bounded ? 1u : 0u},
                    &result) != LIB_STATUS_INTERNAL_ERROR || !probe.reported ||
                x86_core_base_machine_capture_observation(machine, &observation) != LIB_STATUS_OK ||
                observation.lifecycle != X86_CORE_BASE_MACHINE_FAULTED ||
                result.reason != X86_CORE_BASE_MACHINE_STOP_FAULT || result.detail != 0x53524331u ||
                result.ticks == 0u || result.elapsed_ticks != result.ticks ||
                result.elapsed_ticks != observation.elapsed_ticks;
        }
        if (!failed) {
            failed = x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u, 0u},
                &result) != LIB_STATUS_INTERNAL_ERROR || result.reason != X86_CORE_BASE_MACHINE_STOP_FAULT ||
                result.detail != 0x53524331u || result.ticks != 0u;
        }
        x86_core_base_machine_destroy(machine);
        if (failed || probe.finalized != 1u) return LIB_FALSE;
    }
    return LIB_TRUE;
}

lib_i32 main(void)
{
    x86_core_base_machine_executor_config config = { .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386, .memory_bytes = 16u * 1024u * 1024u };
    x86_core_base_machine_run_budget budget = {1u, 0u};
    const x86_core_base_machine_run_budget alu_budget = {2u, 0u};
    x86_core_base_machine_run_result result;
    x86_core_base_machine_observation observation;
    lib_status status;
    x86_core_base_machine_context *machine = LIB_NULL;
    const x86_core_base_machine_cpu_execution_context *cpu;
    const lib_u8 program[] = {0x90u, 0xf4u};
    const lib_u8 register_or_program[] = {
        0xbau, 0x00u, 0x03u, /* mov dx, 0300h */
        0x0au, 0xdfu,       /* or bh, bl */
        0xf4u
    };

    static const struct {
        const char *name;
        lib_bool (*run)(void);
    } cases[] = {
        {"event-time",x86_core_soft_test_machine_executor_event_time}, {"callback-fault",x86_core_soft_test_machine_executor_callback_fault},
        {"sx-fpu-interface",x86_core_soft_test_machine_executor_sx_fpu_interface},
        {"sx-bounded-retirement",x86_core_soft_test_machine_executor_sx_bounded_retirement},
        {"retired-before-entry-fault",x86_core_soft_test_machine_executor_retired_before_entry_fault},
        {"sx-soft-reset",x86_core_soft_test_machine_executor_sx_soft_reset}, {"sx-smm",x86_core_soft_test_machine_executor_sx_smm},
        {"sx-smm-fault",x86_core_soft_test_machine_executor_sx_smm_fault}, {"sxlv-smm-memory",x86_core_soft_test_machine_executor_sxlv_smm_memory},
        {"dma-hold",x86_core_soft_test_machine_executor_dma_hold},
        {"locked-ports",x86_core_soft_test_machine_executor_locked_ports}
    };
    lib_bool failed = LIB_FALSE;

    for (lib_size index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        if (!cases[index].run()) {
            lib_c_fprintf(lib_c_stderr, "Core executor case failed: %s\n", cases[index].name);
            failed = LIB_TRUE;
        }
    }
    if (failed) return 1;
    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    cpu = machine->executor_cpu_execution;
    if (cpu == LIB_NULL) {
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    if (x86_core_soft_test_machine_support_fixture_register_reset_mapping(machine, 0xfffffff0u,
            0x000ffff0u, 16u) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        machine->executor_cpu_execution != cpu) {
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    if (x86_core_base_machine_memory_write(machine, 0xfffffff0u, program, sizeof(program)) !=
        LIB_STATUS_OK) {
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    status = x86_core_base_machine_run(machine, budget, &result);
    if (status != LIB_STATUS_OK || result.executed != 1u ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET) {
        lib_c_fprintf(lib_c_stderr,
            "CORE-EXECUTOR-RUN:FAIL status=%d executed=%llu reason=%d\n",
            (lib_i32)status,
            (unsigned long long)result.executed, (lib_i32)result.reason);
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    if (x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        machine->executor_cpu_execution != cpu ||
        x86_core_base_machine_memory_write(machine, 0xfffffff0u, register_or_program,
            sizeof(register_or_program)) != LIB_STATUS_OK ||
        x86_core_base_machine_run(machine, alu_budget, &result) != LIB_STATUS_OK ||
        result.executed != 2u || result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        x86_core_base_machine_capture_observation(machine, &observation) != LIB_STATUS_OK ||
        observation.cpu.eip != 0x0000fff5u) {
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    status = x86_core_base_machine_run(machine, budget, &result);
    if (status != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT) {
        lib_c_fprintf(lib_c_stderr,
            "CORE-EXECUTOR-WAIT:FAIL status=%d executed=%llu reason=%d\n",
            (lib_i32)status, (unsigned long long)result.executed,
            (lib_i32)result.reason);
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    x86_core_base_machine_destroy(machine);
    lib_c_printf("%s\n", "CORE-EXECUTOR-RUN:OK");
    return 0;
}
