#include "lib/types/test_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "x86-nxvm/board-base/machine_board_interface.h"
#include "x86-nxvm/machine/machine_interface.h"

static lib_status configure(void *owner, x86_core_machine_firmware_context *firmware)
{
    /* Reset vector to F000:0000. Disable interrupts, then halt. */
    static const lib_u8 jump[] = {0xea, 0, 0, 0, 0xf0};
    lib_u8 image[65536] = {0xfa, 0xf4};
    (void)owner;
    lib_memory_copy(image + 0xfff0u, jump, sizeof(jump));
    return x86_core_machine_firmware_register_immutable_rom(firmware,
        0xf0000u, image, sizeof(image));
}

static lib_status reset(void *owner, x86_core_machine_firmware_context *firmware)
{
    (void)owner;
    return x86_core_machine_firmware_port_write(firmware, 0x92u, 2u);
}

typedef struct session_probe {
    x86_core_machine *core;
    lib_u32 releases;
} session_probe;

static lib_status after_firmware(void *owner, x86_core_machine *machine)
{
    session_probe *test = owner;
    test->core = machine;
    return LIB_STATUS_OK;
}

static void release(void *owner)
{
    session_probe *test = owner;
    ++test->releases;
}

static void session_contract(x86_nxvm_board_config config, lib_u32 capability)
{
    session_probe test = {0};
    const x86_core_machine_firmware_provider firmware = {configure, reset, LIB_NULL};
    const x86_nxvm_machine_config runtime = {0};
    const x86_nxvm_machine_construction construction = {
        .core_config = config, .firmware_provider = &firmware, .firmware_context = &test,
        .profile = {.after_firmware = after_firmware, .release = release, .context = &test}
    };
    x86_nxvm_machine *session = LIB_NULL;
    lib_status status = x86_nxvm_machine_create(&runtime, &construction, &session);
    if (!(x86_core_machine_execution_capabilities() & capability)) {
        lib_test_assert(status == LIB_STATUS_UNSUPPORTED && session == LIB_NULL &&
            test.core == LIB_NULL && test.releases == 1u);
        return;
    }
    lib_test_assert(status == LIB_STATUS_OK && session != LIB_NULL && test.core != LIB_NULL);
    x86_nxvm_machine_information information = {0};
    status = x86_nxvm_machine_get_information(session, &information);
    if (capability == X86_CORE_MACHINE_CAP_HOST_SERVICE) {
        /* An unlabelled service fixture has no configured CPU to report.
         * Explicit instruction budgets remain unavailable. */
        x86_core_machine_run_result result;
        lib_test_assert(status == LIB_STATUS_UNSUPPORTED);
        lib_test_assert(x86_core_machine_run(test.core,
            (x86_core_machine_run_budget){.instructions = 256u, .ticks = 256u},
            &result) == LIB_STATUS_UNSUPPORTED && result.ticks == 0u);
    } else {
        lib_test_assert(status == LIB_STATUS_OK &&
            information.cpu_profile == X86_CORE_CPU_PROFILE_80386);
    }
    lib_test_assert(x86_nxvm_machine_destroy(session) == LIB_STATUS_OK && test.releases == 1u);
}

static lib_status after_run(void *owner, x86_core_machine_firmware_context *firmware)
{
    (void)firmware;
    return *(lib_status *)owner;
}

static void exercise(x86_nxvm_board_config config, lib_u32 capability)
{
    static const x86_core_machine_firmware_provider firmware = {configure, reset, after_run};
    lib_status completion = LIB_STATUS_OK;
    x86_core_machine *machine = LIB_NULL;
    x86_nxvm_board_state *board = LIB_NULL;
    x86_core_machine_run_result result;
    x86_core_cpu_state cpu;
    lib_u32 mask;
    session_contract(config, capability);
    lib_status status = x86_nxvm_board_create(&config, &machine, &board);
    if (!(x86_core_machine_execution_capabilities() & capability)) {
        lib_test_assert(status == LIB_STATUS_UNSUPPORTED && machine == LIB_NULL &&
            board == LIB_NULL);
        return;
    }
    lib_test_assert(status == LIB_STATUS_OK && board != LIB_NULL && machine != LIB_NULL);
    lib_test_assert(x86_core_machine_bind_firmware_provider(machine, &firmware,
        &completion) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_freeze_execution_providers(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_observe_address_clear_mask(machine, &mask) ==
        LIB_STATUS_OK && mask == 0u);
    /* PIT channel zero, one-shot count one. Sample the terminal output
     * through 8254 read-back on both sides of the first run. */
    lib_u32 pit;
    lib_test_assert(x86_core_machine_bus_write(machine, 0x43u, 0x30u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_bus_write(machine, 0x40u, 1u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_bus_write(machine, 0x40u, 0u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_bus_write(machine, 0x43u, 0xe2u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_bus_read(machine, 0x40u, &pit) == LIB_STATUS_OK &&
        (pit & 0xbfu) == 0x30u);
    lib_test_assert(x86_core_machine_run(machine,
        (x86_core_machine_run_budget){.ticks = 25000000u}, &result) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_bus_write(machine, 0x43u, 0xe2u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_bus_read(machine, 0x40u, &pit) == LIB_STATUS_OK &&
        (pit & 0xffu) == 0xb0u);
    lib_test_assert(result.reason == X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
    lib_test_assert(x86_core_machine_get_cpu_state(machine, &cpu) == LIB_STATUS_OK &&
        cpu.cs == 0xf000u && cpu.cs_base == 0xf0000u && cpu.eip == 2u && cpu.halted);
    lib_test_assert(x86_core_machine_request_stop(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_run(machine, (x86_core_machine_run_budget){.ticks = 1u},
        &result) == LIB_STATUS_OK && result.reason == X86_CORE_MACHINE_STOP_REQUESTED);
    completion = LIB_STATUS_IO_ERROR;
    lib_test_assert(x86_core_machine_run(machine,
        (x86_core_machine_run_budget){.ticks = 25000000u}, &result) == LIB_STATUS_INTERNAL_ERROR);
    lib_test_assert(result.reason == X86_CORE_MACHINE_STOP_FAULT && result.detail == 0x46575245u);
    completion = LIB_STATUS_OK;
    lib_test_assert(x86_core_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_run(machine,
        (x86_core_machine_run_budget){.ticks = 25000000u}, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
    lib_test_assert(x86_core_machine_destroy(machine) == LIB_STATUS_OK);
}

static void check_service_profiles(x86_nxvm_board_config source)
{
    const lib_u32 service = X86_CORE_MACHINE_CAP_HOST_SERVICE;
    if (!(x86_core_machine_execution_capabilities() & service)) return;

    const lib_u32 sxlv = service | X86_CORE_MACHINE_CAP_SXLV_EXTERNAL_SMI;
    source.cpu_profile = X86_CORE_CPU_PROFILE_AM386SXLV;
    source.time_axis.ticks_per_second = 20000000u;
    x86_nxvm_machine_construction prepared = {.core_config = source};
    lib_test_assert(x86_nxvm_machine_require_service(&prepared, 20000000u, sxlv,
        LIB_FALSE, 0u) == LIB_STATUS_OK);
    lib_test_assert(prepared.configured_cpu == source.cpu_profile &&
        prepared.core_config.required_capabilities == sxlv &&
        prepared.core_config.service_reset == X86_CORE_MACHINE_SERVICE_RESET_24);

    const lib_u32 sx = service | X86_CORE_MACHINE_CAP_STOP_CLOCK |
        X86_CORE_MACHINE_CAP_SX_EXTERNAL_SMI | X86_CORE_MACHINE_CAP_POLL_INTERVAL;
    source.cpu_profile = X86_CORE_CPU_PROFILE_80486SX;
    source.time_axis.ticks_per_second = 33000000u;
    source.protected_data_reload_policy =
        X86_CORE_CPU_PROTECTED_DATA_RELOAD_VISIBLE_CACHE_OR_REAL_ADDRESS;
    prepared = (x86_nxvm_machine_construction){.core_config = source};
    lib_test_assert(x86_nxvm_machine_require_service(&prepared, 33000000u, sx,
        LIB_TRUE, 498u) == LIB_STATUS_OK);
    lib_test_assert(prepared.configured_cpu == source.cpu_profile &&
        prepared.core_config.required_capabilities == sx && prepared.core_config.service_poll_ticks == 498u &&
        prepared.core_config.service_reset == X86_CORE_MACHINE_SERVICE_RESET_32 &&
        prepared.core_config.protected_data_reload_policy == X86_CORE_CPU_PROTECTED_DATA_RELOAD_STRICT);
}

int main(void)
{
    x86_nxvm_board_config config = {
        .memory_bytes = 0x200000u, .ticks_per_instruction = 1u,
        .shared_pit_personality = X86_PIT_PERSONALITY_8254,
        .clock_plan.pit = {1u, 1u, 0u},
        .time_axis = {X86_CORE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 25000000u}
    };
    check_service_profiles(config);
    x86_nxvm_board_config historical = config;
    historical.cpu_profile = X86_CORE_CPU_PROFILE_80386;
    historical.time_axis = (x86_core_machine_time_axis){0};
    historical.instruction_timing.base_ticks = 1u;
    session_contract(historical, X86_CORE_MACHINE_CAP_INSTRUCTION_BUDGET);
    exercise(config, X86_CORE_MACHINE_CAP_INSTRUCTION_BUDGET);
    config.retirement_time_contract = X86_CORE_MACHINE_RETIREMENT_TIME_HOST_SERVICE;
    config.ticks_per_instruction = 0u;
    exercise(config, X86_CORE_MACHINE_CAP_HOST_SERVICE);
    return 0;
}
