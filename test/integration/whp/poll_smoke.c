#include "lib/types/atomic_interface.h"
#include "lib/types/test_interface.h"
#include "x86-core-whp/observation_interface.h"
#include "x86-core-base/machine/machine_interface.h"

/* Use real VP exits and actual port dispatch. Replay a measured delay
 * deterministically after dispatch, independent of host load. */
static lib_u64 x86_core_whp_test_integration_observed[5];
static lib_u32 x86_core_whp_test_integration_reads;
static lib_u32 x86_core_whp_test_integration_exits;
static lib_u32 x86_core_whp_test_integration_delay;
static lib_bool x86_core_whp_test_integration_polling;

lib_status __wrap_x86_core_whp_run_scheduled(x86_core_base_executor *executor,
    const x86_core_base_machine_context *machine, lib_u64 remaining, x86_core_whp_interval service,
    const lib_atomic_i32 *yield_budget, x86_core_base_run_result *result)
{
    /* The 500-tick split allows just 16 us on the host. Give native
     * dispatch its own guard while replaying guest time below. */
    lib_test_assert(yield_budget != LIB_NULL);
    lib_test_assert(service(machine, remaining) > 0u);
    lib_status status = x86_core_base_executor_run(executor, 100000u, result);
    if (status != LIB_STATUS_OK) return status;
    lib_test_assert(result->reason != X86_CORE_BASE_EXIT_CANCELLED);
    const lib_u32 interval[] = {10u, x86_core_whp_test_integration_delay, 100u, 100u, 10u, 20u};
    lib_test_assert(x86_core_whp_test_integration_exits < 6u && result->repeated_input == (x86_core_whp_test_integration_polling && x86_core_whp_test_integration_exits >= 1u && x86_core_whp_test_integration_exits <= 3u));
    result->service_ticks = interval[x86_core_whp_test_integration_exits++];
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_test_integration_input(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    lib_test_assert(owner == x86_core_whp_test_integration_observed && port == 0x80u && x86_core_whp_test_integration_reads < 5u);
    x86_core_whp_test_integration_observed[x86_core_whp_test_integration_reads++] = tick;
    *value = 0u;
    return LIB_STATUS_OK;
}

static void x86_core_whp_test_integration_check(lib_bool enabled, lib_u32 stall, lib_bool split)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 4096u, .address_decode = {0u, LIB_UINT32_MAX, 0u},
        .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 33000000u},
        .retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE,
        .required_capabilities = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE |
            (enabled ? X86_CORE_BASE_MACHINE_CAP_POLL_INTERVAL : 0u),
        .service_poll_ticks = enabled ? 498u : 0u
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    const x86_core_base_machine_port_provider provider = {.read = x86_core_whp_test_integration_input};
    /* Four reads at one site, then another IN on the same port, then HLT. */
    lib_u8 image[4096] = {[0xff0] = 0xb9,4,0,0xe4,0x80,0xe2,0xfc,0xe4,0x80,0xf4};
    x86_core_base_machine_run_result result;
    x86_core_whp_test_integration_reads = x86_core_whp_test_integration_exits = 0u;
    x86_core_whp_test_integration_delay = stall;
    x86_core_whp_test_integration_polling = enabled;
    lib_test_assert(x86_core_base_machine_neutral_create(&config, &machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_install_port_provider(machine, 0x80u, 0x80u,
        &provider, x86_core_whp_test_integration_observed) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_register_immutable_rom_mapping(machine,
        0xf0000u, image, sizeof(image)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_register_immutable_rom_mapping_reset_window(
        machine, 0xf0000u, 0xfffff000u, sizeof(image)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    if (split) {
        lib_test_assert(x86_core_base_machine_run(machine,
            (x86_core_base_machine_run_budget){.ticks = 500u}, &result) == LIB_STATUS_OK);
        lib_test_assert(x86_core_whp_test_integration_reads == 2u && result.ticks == 508u);
    }
    lib_test_assert(x86_core_base_machine_run(machine,
        (x86_core_base_machine_run_budget){.ticks = 33000000u}, &result) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_integration_reads == 5u && x86_core_whp_test_integration_exits == 6u && result.elapsed_ticks == 240u + stall);
    lib_test_assert(x86_core_whp_test_integration_observed[0] == 0u && x86_core_whp_test_integration_observed[1] == 10u);
    if (enabled && stall <= 99498u)
        lib_test_assert(x86_core_whp_test_integration_observed[2] == 508u && x86_core_whp_test_integration_observed[3] == 1006u && x86_core_whp_test_integration_observed[4] == 1504u);
    else
        lib_test_assert(x86_core_whp_test_integration_observed[2] == 10u + stall && x86_core_whp_test_integration_observed[4] == 210u + stall);
    if (split) {
        x86_core_whp_test_integration_reads = x86_core_whp_test_integration_exits = 0u;
        lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
        const x86_core_base_machine_run_budget slice = {.ticks = 500u};
        lib_test_assert(x86_core_base_machine_run(machine, slice, &result) == LIB_STATUS_OK &&
            result.ticks == 508u);
        lib_test_assert(x86_core_base_machine_request_stop(machine) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_run(machine, slice, &result) == LIB_STATUS_OK &&
            result.reason == X86_CORE_BASE_MACHINE_STOP_REQUESTED && x86_core_whp_test_integration_reads == 2u &&
            result.ticks == stall - 498u && result.elapsed_ticks == stall + 10u);
    }
    lib_test_assert(x86_core_base_machine_destroy(machine) == LIB_STATUS_OK);
}

int main(void)
{
    x86_core_whp_test_integration_check(LIB_FALSE, 14022u, LIB_FALSE);
    x86_core_whp_test_integration_check(LIB_TRUE, 14022u, LIB_FALSE);
    x86_core_whp_test_integration_check(LIB_TRUE, 14022u, LIB_TRUE);
    /* Recorded burst, exact 3 ms balance, then one tick over. */
    x86_core_whp_test_integration_check(LIB_TRUE, 58454u, LIB_TRUE);
    x86_core_whp_test_integration_check(LIB_TRUE, 99498u, LIB_TRUE);
    x86_core_whp_test_integration_check(LIB_TRUE, 99499u, LIB_FALSE);
    return 0;
}
