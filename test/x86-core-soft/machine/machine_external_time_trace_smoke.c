#include "support/deterministic_time.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"
#include "x86-core-soft/machine/machine.h"
#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "executor_fixture.h"
typedef struct { x86_core_base_machine_trace_event event, retirement; lib_i32 count, retired; } x86_core_soft_test_machine_fixture;
static void x86_core_soft_test_machine_capture(void *context, const x86_core_base_machine_trace_event *event)
{ x86_core_soft_test_machine_fixture *state = (x86_core_soft_test_machine_fixture *)context; if (event->type == X86_CORE_BASE_MACHINE_TRACE_EXTERNAL_TIME) { state->event = *event; ++state->count; }
  if (event->type == X86_CORE_BASE_MACHINE_TRACE_CPU_RETIRE) { state->retirement = *event; ++state->retired; } }

static lib_bool x86_core_soft_test_machine_bounded_retirement_trace(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    const lib_u8 code[] = {0x90u, 0x90u};
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CR0),
        .values = {[X86_CORE_BASE_CPU_DEBUG_EIP] = 0x100u,
            [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = 2u, [X86_CORE_BASE_CPU_DEBUG_CR0] = 0x60000010u}
    };
    x86_core_soft_test_machine_fixture state = {0};
    const x86_core_base_machine_trace_provider trace = {x86_core_soft_test_machine_capture, &state};
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_bool failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK;

    if (!failed) failed = x86_core_base_machine_set_trace_provider(machine, &trace) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    if (!failed) {
        failed = x86_core_base_machine_debug_patch_registers(machine, &entry) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x100u, code, sizeof(code)) != LIB_STATUS_OK;
    }
    for (lib_u8 tick = 1u; !failed && tick <= 5u; ++tick) {
        x86_core_base_machine_run_result result;

        failed = x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u, 1u},
                &result) != LIB_STATUS_OK || result.ticks != 1u || result.elapsed_ticks != tick ||
            result.executed != (tick == 5u ? 1u : 0u) ||
            state.retired != (tick == 5u ? 1 : 0) || state.count != (tick < 5u ? tick : 4);
    }
    if (!failed) failed = state.retirement.value != 5u ||
        state.retirement.elapsed_ticks != 4u || state.event.elapsed_ticks != 3u ||
        state.event.value != 1u || machine->cpu_retirement_wait_pending;
    x86_core_base_machine_destroy(machine);
    return !failed;
}

lib_i32 main(void)
{ x86_core_base_machine_context *machine = LIB_NULL; x86_core_base_machine_trace_provider trace; x86_core_soft_test_machine_fixture state = {0}; lib_i32 failed = 0;
  trace.callback = x86_core_soft_test_machine_capture; trace.context = &state;
  if (x86_core_soft_test_machine_create_executor(16u * 1024u * 1024u, &machine) != LIB_STATUS_OK) return 1;
  machine->retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_DETERMINISTIC;
  failed |= x86_core_base_machine_set_trace_provider(machine, &trace) != LIB_STATUS_OK || x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK || x86_core_base_machine_reset(machine) != LIB_STATUS_OK || x86_core_soft_test_machine_support_advance_time(machine, 37u) != LIB_STATUS_OK || state.count != 1 || state.event.value != 37u || state.event.elapsed_ticks != 0u;
  x86_core_base_machine_destroy(machine); if (failed || !x86_core_soft_test_machine_bounded_retirement_trace()) return 1; lib_c_printf("EXTERNAL-TIME-TRACE:OK\n"); return 0; }
