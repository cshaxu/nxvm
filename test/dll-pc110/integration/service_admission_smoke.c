#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "dll-pc110/product_binding_interface.h"
#include "../product_fixture_interface.h"
#include "dll-pc110/pc110_plan_interface.h"
#include "dll-pc110/pc110_clock_interface.h"
#include "dll-pc110/pc110_firmware_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/test_interface.h"

static dll_pc110_firmware *dll_pc110_test_integration_firmware;
static lib_bool dll_pc110_test_integration_resume_boot;

static ibmpc_machine_runtime_profile_binding dll_pc110_test_integration_profile;
static lib_u32 dll_pc110_test_integration_releases;

static void dll_pc110_test_integration_release_profile(void *context)
{
    lib_test_assert(context == dll_pc110_test_integration_profile.context && dll_pc110_test_integration_releases == 0u);
    ++dll_pc110_test_integration_releases;
    dll_pc110_test_integration_profile.release(context);
}

static lib_status dll_pc110_test_integration_prepare(const ibmpc_machine_runtime_config *config,
    const ibmpc_machine_runtime_assets *assets, ibmpc_machine_runtime_construction *out)
{
    lib_status status = dll_pc110_machine_construction_create(config, assets, out);
    if (status != LIB_STATUS_OK) return status;
    lib_test_assert(out->core_config.cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        out->core_config.protected_data_reload_policy ==
            X86_CORE_BASE_CPU_PROTECTED_DATA_RELOAD_VISIBLE_CACHE_OR_REAL_ADDRESS);
    if (dll_pc110_test_integration_resume_boot) {
        dll_pc110_test_integration_firmware = out->firmware_context;
        /* Use the original suspend branch in the working copy, as in
         * the Soft --resume-boot receiver. Leave the embedded ROM alone. */
        lib_memory_copy(dll_pc110_test_integration_firmware->bios + 0x33ffau, assets->bios[0].data + 0x33ffau, 2u);
    }
    dll_pc110_test_integration_profile = out->profile;
    lib_test_assert(dll_pc110_test_integration_profile.release != LIB_NULL);
    out->profile.release = dll_pc110_test_integration_release_profile;
    return LIB_STATUS_OK;
}

static void dll_pc110_test_integration_reject(const ibmpc_machine_backend_machine_binding *binding)
{
    const ibmpc_machine_backend_request request = {.memory_bytes = 20u << 20};
    ibmpc_machine_backend_machine machine = {.composition.machine = &dll_pc110_test_integration_releases};
    dll_pc110_test_integration_releases = 0u;
    lib_test_assert(ibmpc_machine_backend_compose_machine(binding, &request, &machine) ==
        LIB_STATUS_UNSUPPORTED && machine.composition.machine == LIB_NULL &&
        machine.composition.driver.context == LIB_NULL && dll_pc110_test_integration_releases == 1u);
}

/* This probe drives Core without the runtime runner. Service an ordinary
 * HLT through Core deadlines, never the suspended clock or CPU shutdown. */
static lib_bool dll_pc110_test_integration_wait(x86_core_base_machine_context *machine,
    const x86_core_base_machine_run_result *result)
{
    lib_u8 advanced;
    if (result->detail == X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN ||
        ibmpc_hardware_chips_vl82c420_suspend_refresh_enabled(dll_pc110_test_integration_firmware->configuration_chip))
        return LIB_FALSE;
    lib_test_assert(x86_core_base_machine_advance_to_next_deadline(machine, &advanced) == LIB_STATUS_OK);
    if (!advanced)
        lib_test_assert(x86_core_base_machine_advance_l1_compatibility(machine, &advanced) == LIB_STATUS_OK);
    return advanced;
}

static void dll_pc110_test_integration_verify_resume(emulator_machine_driver *driver)
{
    x86_core_base_machine_context *machine = dll_pc110_test_integration_firmware->machine;
    x86_core_base_machine_run_result result = {0};
    const x86_core_base_machine_run_budget slice = {.ticks = DLL_PC110_CPU_CLOCK_HZ / 1000u};
    lib_u32 runs = 0;
    while (runs < 30000u) {
        ++runs;
        lib_test_assert(x86_core_base_machine_run(machine, slice, &result) == LIB_STATUS_OK);
        if (result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
            !dll_pc110_test_integration_wait(machine, &result)) break;
    }
    const lib_bool refresh = ibmpc_hardware_chips_vl82c420_suspend_refresh_enabled(
        dll_pc110_test_integration_firmware->configuration_chip);
    lib_c_printf("PC110 suspend pc=%08x ticks=%llu runs=%u reason=%u detail=%08x smram=%u refresh=%u\n",
        result.linear_pc, (unsigned long long)result.elapsed_ticks, runs, (lib_u32)result.reason, result.detail,
        (lib_u32)dll_pc110_test_integration_firmware->smram_active, (lib_u32)refresh);
    lib_c_fflush(lib_c_stdout);
    lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
        result.linear_pc == 0x39333u && dll_pc110_test_integration_firmware->smram_active && refresh);
    lib_u8 saved[X86_CORE_BASE_SX_IMAGE_BYTES];
    const lib_u8 *image = dll_pc110_test_integration_firmware->shadow + DLL_PC110_FIRMWARE_BYTES +
        X86_CORE_BASE_SX_ENTRY + X86_CORE_BASE_SX_IMAGE_OFFSET;
    lib_memory_copy(saved, image, sizeof(saved));
    lib_test_assert(x86_core_base_machine_run(machine, slice, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
        result.ticks == 0u && result.linear_pc == 0x39333u);
    kvm_types_input_event key = {.type = KVM_TYPES_EVENT_KEY,
        .data.key = {.key = LIB_KEY_F12, .pressed = LIB_TRUE}};
    driver->deliver_input(driver->context, &key);
    key.data.key.pressed = LIB_FALSE;
    driver->deliver_input(driver->context, &key);
    lib_test_assert(!ibmpc_hardware_chips_vl82c420_suspend_refresh_enabled(dll_pc110_test_integration_firmware->configuration_chip));
    /* Stop at each service boundary to observe the first return from SMM. */
    const x86_core_base_machine_run_budget step = {.ticks = 1u};
    runs = 0;
    while (runs < 100000u) {
        ++runs;
        lib_test_assert(x86_core_base_machine_run(machine, step, &result) == LIB_STATUS_OK);
        if (result.linear_pc == 0xfdd11u && !dll_pc110_test_integration_firmware->smram_active) break;
        if (result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
            !dll_pc110_test_integration_wait(machine, &result)) break;
    }
    lib_c_printf("PC110 resume pc=%08x ticks=%llu runs=%u reason=%u detail=%08x smram=%u\n",
        result.linear_pc, (unsigned long long)result.elapsed_ticks, runs, (lib_u32)result.reason, result.detail,
        (lib_u32)dll_pc110_test_integration_firmware->smram_active);
    lib_c_fflush(lib_c_stdout);
    lib_test_assert(result.linear_pc == 0xfdd11u && !dll_pc110_test_integration_firmware->smram_active &&
        lib_memory_compare(saved, image, sizeof(saved)) == 0);
}

int main(int argc, char **argv)
{
    dll_pc110_test_integration_resume_boot = argc == 2 && lib_text_compare(argv[1], "--resume-boot") == 0;
    ibmpc_machine_backend_machine_binding binding = dll_pc110_machine;
    ibmpc_machine_backend_execution policy = *binding.execution;
    const lib_u32 required = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE |
        X86_CORE_BASE_MACHINE_CAP_SX_EXTERNAL_SMI | X86_CORE_BASE_MACHINE_CAP_STOP_CLOCK |
        X86_CORE_BASE_MACHINE_CAP_POLL_INTERVAL;
    lib_test_assert(policy.strict_data_reload && binding.allow_strict_data_reload &&
        policy.service_rate == DLL_PC110_CPU_CLOCK_HZ && policy.required_capabilities == required &&
        policy.service_poll_ticks == DLL_PC110_REFRESH_SOURCE_TICKS);
    binding.prepare = dll_pc110_test_integration_prepare;
    binding.execution = &policy;
    if (!dll_pc110_test_integration_resume_boot) {
        /* A rejected exact request must release its prepared profile once. */
        policy.strict_data_reload = LIB_FALSE;
        dll_pc110_test_integration_reject(&binding);
        policy.strict_data_reload = LIB_TRUE;
    }
    lib_test_assert((x86_core_base_machine_execution_capabilities() & required) == required);
    const ibmpc_machine_backend_request request = {.memory_bytes = 20u << 20};
    dll_pc110_product_context *product = dll_pc110_test_product_initialize();
    ibmpc_machine_backend_machine machine = {0};
    ibmpc_machine_backend_information info = {0};
    binding.context = product;
    dll_pc110_test_integration_releases = 0u;
    lib_test_assert(ibmpc_machine_backend_compose_machine(&binding, &request, &machine) ==
        LIB_STATUS_OK && dll_pc110_test_integration_releases == 0u);
    lib_test_assert(machine.information(machine.context, machine.composition.machine, &info) ==
        LIB_STATUS_OK && info.host_service && info.strict_data_reload &&
        info.service_poll_ticks == DLL_PC110_REFRESH_SOURCE_TICKS);
    if (dll_pc110_test_integration_resume_boot) dll_pc110_test_integration_verify_resume(&machine.composition.driver);
    lib_test_assert(dll_pc110_machine_close_audio(product) == LIB_STATUS_OK);
    lib_test_assert(dll_pc110_machine_release_cards(product) == LIB_STATUS_OK);
    lib_test_assert(machine.composition.destroy(machine.composition.machine) ==
        LIB_STATUS_OK && dll_pc110_test_integration_releases == 1u);
    return 0;
}
