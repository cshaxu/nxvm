#include "lib/types/text_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"

static lib_status ibmpc_machine_test_runtime_configure(void *owner, x86_core_base_machine_firmware_context *firmware)
{
    /* Reset vector to F000:0000. Disable interrupts, then halt. */
    static const lib_u8 jump[] = {0xea, 0, 0, 0, 0xf0};
    lib_u8 image[65536] = {0xfa, 0xf4};
    (void)owner;
    lib_memory_copy(image + 0xfff0u, jump, sizeof(jump));
    return x86_core_base_machine_firmware_register_immutable_rom(firmware,
        0xf0000u, image, sizeof(image));
}

static lib_status ibmpc_machine_test_runtime_reset(void *owner, x86_core_base_machine_firmware_context *firmware)
{
    (void)owner;
    return x86_core_base_machine_firmware_port_write(firmware, 0x92u, 2u);
}

typedef struct ibmpc_machine_test_runtime_session_probe {
    x86_core_base_machine_context *core;
    lib_u32 releases;
} ibmpc_machine_test_runtime_session_probe;

static lib_status ibmpc_machine_test_runtime_after_firmware(void *owner, x86_core_base_machine_context *machine)
{
    ibmpc_machine_test_runtime_session_probe *test = owner;
    test->core = machine;
    return LIB_STATUS_OK;
}

static void ibmpc_machine_test_runtime_release(void *owner)
{
    ibmpc_machine_test_runtime_session_probe *test = owner;
    ++test->releases;
}

static void ibmpc_machine_test_runtime_session_contract(ibmpc_hardware_board_base_config config, lib_u32 capability)
{
    ibmpc_machine_test_runtime_session_probe test = {0};
    const x86_core_base_machine_firmware_provider firmware = {ibmpc_machine_test_runtime_configure, ibmpc_machine_test_runtime_reset, LIB_NULL};
    const ibmpc_machine_runtime_config runtime = {0};
    const ibmpc_machine_runtime_construction construction = {
        .core_config = config, .firmware_provider = &firmware, .firmware_context = &test,
        .profile = {.after_firmware = ibmpc_machine_test_runtime_after_firmware, .release = ibmpc_machine_test_runtime_release, .context = &test}
    };
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    lib_status status = ibmpc_machine_runtime_create(&runtime, &construction, &session);
    if (!(x86_core_base_machine_execution_capabilities() & capability)) {
        lib_test_assert(status == LIB_STATUS_UNSUPPORTED && session == LIB_NULL &&
            test.core == LIB_NULL && test.releases == 1u);
        return;
    }
    lib_test_assert(status == LIB_STATUS_OK && session != LIB_NULL && test.core != LIB_NULL);
    ibmpc_machine_runtime_information information = {0};
    status = ibmpc_machine_runtime_get_information(session, &information);
    if (capability == X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE) {
        /* An unlabelled service fixture has no configured CPU to report.
         * Explicit instruction budgets remain unavailable. */
        x86_core_base_machine_run_result result;
        lib_test_assert(status == LIB_STATUS_UNSUPPORTED);
        lib_test_assert(x86_core_base_machine_run(test.core,
            (x86_core_base_machine_run_budget){.instructions = 256u, .ticks = 256u},
            &result) == LIB_STATUS_UNSUPPORTED && result.ticks == 0u);
    } else {
        lib_test_assert(status == LIB_STATUS_OK &&
            information.cpu_profile == X86_CORE_BASE_CPU_PROFILE_80386 &&
            lib_text_compare(information.cpu_name, "80386") == 0);
    }
    lib_test_assert(ibmpc_machine_runtime_destroy(session) == LIB_STATUS_OK && test.releases == 1u);
}

static lib_status ibmpc_machine_test_runtime_after_run(void *owner, x86_core_base_machine_firmware_context *firmware)
{
    (void)firmware;
    return *(lib_status *)owner;
}

static void ibmpc_machine_test_runtime_exercise(ibmpc_hardware_board_base_config config, lib_u32 capability)
{
    static const x86_core_base_machine_firmware_provider firmware = {ibmpc_machine_test_runtime_configure, ibmpc_machine_test_runtime_reset, ibmpc_machine_test_runtime_after_run};
    lib_status completion = LIB_STATUS_OK;
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_state cpu;
    lib_u32 mask;
    ibmpc_machine_test_runtime_session_contract(config, capability);
    lib_status status = ibmpc_hardware_board_base_create(&config, &machine, &board);
    if (!(x86_core_base_machine_execution_capabilities() & capability)) {
        lib_test_assert(status == LIB_STATUS_UNSUPPORTED && machine == LIB_NULL &&
            board == LIB_NULL);
        return;
    }
    lib_test_assert(status == LIB_STATUS_OK && board != LIB_NULL && machine != LIB_NULL);
    lib_test_assert(x86_core_base_machine_bind_firmware_provider(machine, &firmware,
        &completion) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_observe_address_clear_mask(machine, &mask) ==
        LIB_STATUS_OK && mask == 0u);
    /* PIT channel zero, one-shot count one. Sample the terminal output
     * through 8254 read-back on both sides of the first run. */
    lib_u32 pit;
    lib_test_assert(x86_core_base_machine_bus_write(machine, 0x43u, 0x30u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_bus_write(machine, 0x40u, 1u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_bus_write(machine, 0x40u, 0u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_bus_write(machine, 0x43u, 0xe2u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_bus_read(machine, 0x40u, &pit) == LIB_STATUS_OK &&
        (pit & 0xbfu) == 0x30u);
    lib_test_assert(x86_core_base_machine_run(machine,
        (x86_core_base_machine_run_budget){.ticks = 25000000u}, &result) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_bus_write(machine, 0x43u, 0xe2u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_bus_read(machine, 0x40u, &pit) == LIB_STATUS_OK &&
        (pit & 0xffu) == 0xb0u);
    lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
    lib_test_assert(x86_core_base_machine_get_cpu_state(machine, &cpu) == LIB_STATUS_OK &&
        cpu.cs == 0xf000u && cpu.cs_base == 0xf0000u && cpu.eip == 2u && cpu.halted);
    lib_test_assert(x86_core_base_machine_request_stop(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){.ticks = 1u},
        &result) == LIB_STATUS_OK && result.reason == X86_CORE_BASE_MACHINE_STOP_REQUESTED);
    completion = LIB_STATUS_IO_ERROR;
    lib_test_assert(x86_core_base_machine_run(machine,
        (x86_core_base_machine_run_budget){.ticks = 25000000u}, &result) == LIB_STATUS_INTERNAL_ERROR);
    lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_FAULT && result.detail == 0x46575245u);
    completion = LIB_STATUS_OK;
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_run(machine,
        (x86_core_base_machine_run_budget){.ticks = 25000000u}, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
    lib_test_assert(x86_core_base_machine_destroy(machine) == LIB_STATUS_OK);
}

static void ibmpc_machine_test_runtime_check_service_profiles(ibmpc_hardware_board_base_config source)
{
    const lib_u32 service = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE;
    if (!(x86_core_base_machine_execution_capabilities() & service)) return;

    const lib_u32 sxlv = service | X86_CORE_BASE_MACHINE_CAP_SXLV_EXTERNAL_SMI;
    source.cpu_profile = X86_CORE_BASE_CPU_PROFILE_AM386SXLV;
    source.time_axis.ticks_per_second = 20000000u;
    ibmpc_machine_runtime_construction prepared = {.core_config = source};
    lib_test_assert(ibmpc_machine_runtime_require_service(&prepared, 20000000u, sxlv,
        LIB_FALSE, 0u) == LIB_STATUS_OK);
    lib_test_assert(prepared.configured_cpu == source.cpu_profile &&
        prepared.core_config.required_capabilities == sxlv &&
        prepared.core_config.service_reset == X86_CORE_BASE_MACHINE_SERVICE_RESET_24);

    const lib_u32 sx = service | X86_CORE_BASE_MACHINE_CAP_STOP_CLOCK |
        X86_CORE_BASE_MACHINE_CAP_SX_EXTERNAL_SMI | X86_CORE_BASE_MACHINE_CAP_POLL_INTERVAL;
    source.cpu_profile = X86_CORE_BASE_CPU_PROFILE_80486SX;
    source.time_axis.ticks_per_second = 33000000u;
    source.protected_data_reload_policy =
        X86_CORE_BASE_CPU_PROTECTED_DATA_RELOAD_VISIBLE_CACHE_OR_REAL_ADDRESS;
    prepared = (ibmpc_machine_runtime_construction){.core_config = source};
    lib_test_assert(ibmpc_machine_runtime_require_service(&prepared, 33000000u, sx,
        LIB_TRUE, 498u) == LIB_STATUS_OK);
    lib_test_assert(prepared.configured_cpu == source.cpu_profile &&
        prepared.core_config.required_capabilities == sx && prepared.core_config.service_poll_ticks == 498u &&
        prepared.core_config.service_reset == X86_CORE_BASE_MACHINE_SERVICE_RESET_32 &&
        prepared.core_config.protected_data_reload_policy == X86_CORE_BASE_CPU_PROTECTED_DATA_RELOAD_STRICT);
}

static void ibmpc_machine_test_runtime_check_routing(ibmpc_hardware_board_base_config config)
{
    if (!(x86_core_base_machine_execution_capabilities() & X86_CORE_BASE_MACHINE_CAP_LOCAL_APIC)) return;
    config.required_capabilities = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE | X86_CORE_BASE_MACHINE_CAP_LOCAL_APIC;
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_test_assert(ibmpc_hardware_board_base_create(&config, &machine, &board) == LIB_STATUS_OK);
    lib_u8 image[4096] = {0};
    const lib_u8 jump[] = {0xea, 0x00, 0x01, 0x00, 0x00};
    lib_memory_copy(image + 0xff0u, jump, sizeof(jump));
    lib_test_assert(x86_core_base_machine_register_immutable_rom_mapping(machine,
        0xf0000u, image, sizeof(image)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_register_immutable_rom_mapping_reset_window(
        machine, 0xf0000u, 0xfffff000u, 4096u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(machine) == LIB_STATUS_OK);
    /* Enter protected mode, isolate PIC via IMCR and route PIT to vector 40h.
     * Count one edge then unmask a held level. Observe Remote IRR, service
     * twice across EOI, mask before final EOI and reconnect PIC. */
    static const lib_u8 program[] = {
        0xfa,0x0f,0x01,0x16,0x30,0x01,0x0f,0x20,0xc0,0x0c,0x01,0x0f,0x22,0xc0,
        0x66,0xea,0x3c,0x01,0x00,0x00,0x08,0x00,0x90,0x90,0x00,0x00,0x00,0x00,
        0x00,0x00,0x00,0x00,0xff,0xff,0x00,0x00,0x00,0x9b,0xcf,0x00,0xff,0xff,
        0x00,0x00,0x00,0x93,0xcf,0x00,0x17,0x00,0x18,0x01,0x00,0x00,0xff,0x07,
        0x00,0x08,0x00,0x00,0x66,0xb8,0x10,0x00,0x8e,0xd8,0x8e,0xc0,0x8e,0xd0,
        0xbc,0xf0,0x07,0x00,0x00,0x0f,0x01,0x1d,0x36,0x01,0x00,0x00,0xc7,0x05,
        0x00,0x0a,0x00,0x00,0x15,0x02,0x08,0x00,0xc7,0x05,0x04,0x0a,0x00,0x00,
        0x00,0x8e,0x00,0x00,0xbb,0x00,0x00,0xe0,0xfe,0x8b,0x83,0xf0,0x00,0x00,
        0x00,0xa3,0x20,0x00,0x00,0x00,0xc7,0x83,0xf0,0x00,0x00,0x00,0xff,0x01,
        0x00,0x00,0xc7,0x83,0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xb0,0x70,
        0xe6,0x22,0xb0,0x01,0xe6,0x23,0xe4,0x23,0xa2,0x34,0x00,0x00,0x00,0xbe,
        0x00,0x00,0xc0,0xfe,0xc7,0x06,0x01,0x00,0x00,0x00,0x8b,0x46,0x10,0xa3,
        0x38,0x00,0x00,0x00,0xc7,0x06,0x14,0x00,0x00,0x00,0x8b,0x46,0x10,0xa3,
        0x3c,0x00,0x00,0x00,0xc7,0x46,0x10,0x40,0x00,0x00,0x00,0xe8,0x42,0x00,
        0x00,0x00,0xfb,0x80,0x3d,0x24,0x00,0x00,0x00,0x01,0x72,0xf7,0xc7,0x46,
        0x10,0x40,0x80,0x01,0x00,0xe8,0x2c,0x00,0x00,0x00,0xc7,0x46,0x10,0x40,
        0x80,0x00,0x00,0x80,0x3d,0x24,0x00,0x00,0x00,0x03,0x72,0xf7,0xfa,0x8b,
        0x46,0x10,0xa3,0x30,0x00,0x00,0x00,0xb0,0x00,0xe6,0x23,0xe4,0x23,0xa2,
        0x35,0x00,0x00,0x00,0xc6,0x05,0x40,0x00,0x00,0x00,0x42,0xf4,0xb0,0x30,
        0xe6,0x43,0xb0,0x01,0xe6,0x40,0xb0,0x00,0xe6,0x40,0xc3,0xff,0x05,0x24,
        0x00,0x00,0x00,0x8b,0x46,0x10,0x80,0x3d,0x24,0x00,0x00,0x00,0x01,0x75,
        0x07,0xa3,0x28,0x00,0x00,0x00,0xeb,0x15,0xa3,0x2c,0x00,0x00,0x00,0x80,
        0x3d,0x24,0x00,0x00,0x00,0x03,0x72,0x07,0xc7,0x46,0x10,0x40,0x80,0x01,
        0x00,0xc7,0x83,0xb0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xcf,
    };
    for (lib_u32 boot = 0; boot < 2u; ++boot) {
        lib_u32 state[9] = {0};
        lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_memory_write(machine, 0x20u, state,
            sizeof(state)) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_memory_write(machine, 0x100u, program,
            sizeof(program)) == LIB_STATUS_OK);
        for (lib_u32 i = 0; i < 100u && !state[8]; ++i) {
            x86_core_base_machine_run_result result;
            lib_test_assert(x86_core_base_machine_run(machine,
                (x86_core_base_machine_run_budget){.ticks = 25000u}, &result) == LIB_STATUS_OK);
            lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET);
            lib_test_assert(x86_core_base_machine_memory_read(machine, 0x20u, state,
                sizeof(state)) == LIB_STATUS_OK);
        }
        lib_test_assert(state[0] == 0xffu && state[1] == 3u && state[2] == 0x40u);
        lib_test_assert(state[3] == 0xc040u && state[4] == 0x18040u && state[5] == 1u);
        lib_test_assert(state[6] == 0x170011u && state[7] == 0x10000u && state[8] == 0x42u);
    }
    lib_test_assert(x86_core_base_machine_destroy(machine) == LIB_STATUS_OK);
}


int main(void)
{
    ibmpc_hardware_board_base_config config = {
        .memory_bytes = 0x200000u, .ticks_per_instruction = 1u,
        .shared_pit_personality = IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254,
        .clock_plan.pit = {1u, 1u, 0u},
        .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 25000000u}
    };
    ibmpc_machine_test_runtime_check_service_profiles(config);
    ibmpc_hardware_board_base_config historical = config;
    historical.cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386;
    historical.time_axis = (x86_core_base_machine_time_axis){0};
    historical.instruction_timing.base_ticks = 1u;
    ibmpc_machine_test_runtime_session_contract(historical, X86_CORE_BASE_MACHINE_CAP_INSTRUCTION_BUDGET);
    ibmpc_machine_test_runtime_exercise(config, X86_CORE_BASE_MACHINE_CAP_INSTRUCTION_BUDGET);
    config.retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE;
    config.ticks_per_instruction = 0u;
    ibmpc_machine_test_runtime_exercise(config, X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE);
    ibmpc_machine_test_runtime_check_routing(config);
    return 0;
}
