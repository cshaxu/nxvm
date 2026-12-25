#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "app-mypc110/product_binding_interface.h"
#include "../product_fixture_interface.h"
#include "app-mypc110/pc110_plan_interface.h"
#include "app-mypc110/pc110_clock_interface.h"
#include "app-mypc110/pc110_firmware_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/test_interface.h"

static app_mypc110_firmware *app_mypc110_test_integration_firmware;
static lib_bool app_mypc110_test_integration_resume_boot;

static nxvm_machine_runtime_profile_binding app_mypc110_test_integration_profile;
static lib_u32 app_mypc110_test_integration_releases;

static void app_mypc110_test_integration_release_profile(void *context)
{
    lib_test_assert(context == app_mypc110_test_integration_profile.context && app_mypc110_test_integration_releases == 0u);
    ++app_mypc110_test_integration_releases;
    app_mypc110_test_integration_profile.release(context);
}

static lib_status app_mypc110_test_integration_prepare(const nxvm_machine_runtime_config *config,
    const nxvm_machine_runtime_assets *assets, nxvm_machine_runtime_construction *out)
{
    lib_status status = app_mypc110_machine_construction_create(config, assets, out);
    if (status != LIB_STATUS_OK) return status;
    lib_test_assert(out->core_config.cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        out->core_config.protected_data_reload_policy ==
            X86_CORE_BASE_CPU_PROTECTED_DATA_RELOAD_VISIBLE_CACHE_OR_REAL_ADDRESS);
    if (app_mypc110_test_integration_resume_boot) {
        app_mypc110_test_integration_firmware = out->firmware_context;
        /* Use the original suspend branch in the working copy, as in
         * the Soft --resume-boot receiver. Leave the embedded ROM alone. */
        lib_memory_copy(app_mypc110_test_integration_firmware->bios + 0x33ffau, assets->bios[0].data + 0x33ffau, 2u);
    }
    app_mypc110_test_integration_profile = out->profile;
    lib_test_assert(app_mypc110_test_integration_profile.release != LIB_NULL);
    out->profile.release = app_mypc110_test_integration_release_profile;
    return LIB_STATUS_OK;
}

static void app_mypc110_test_integration_reject(const nxvm_product_composition_machine_binding *binding)
{
    const nxvm_product_composition_request request = {.memory_bytes = 20u << 20};
    nxvm_product_composition_machine machine = {.composition.machine = &app_mypc110_test_integration_releases};
    app_mypc110_test_integration_releases = 0u;
    lib_test_assert(nxvm_product_composition_compose_machine(binding, &request, &machine) ==
        LIB_STATUS_UNSUPPORTED && machine.composition.machine == LIB_NULL &&
        machine.composition.driver.context == LIB_NULL && app_mypc110_test_integration_releases == 1u);
}

static void app_mypc110_test_integration_verify_resume(emulator_machine_driver *driver)
{
    x86_core_base_machine_context *machine = app_mypc110_test_integration_firmware->machine;
    x86_core_base_machine_run_result result = {0};
    const x86_core_base_machine_run_budget slice = {.ticks = APP_MYPC110_CPU_CLOCK_HZ / 1000u};
    for (lib_u32 i = 0; i < 30000u; ++i) {
        lib_test_assert(x86_core_base_machine_run(machine, slice, &result) == LIB_STATUS_OK);
        if (result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
            nxvm_hardware_chips_vl82c420_suspend_refresh_enabled(app_mypc110_test_integration_firmware->configuration_chip)) break;
    }
    lib_c_printf("PC110 suspend pc=%08x ticks=%llu\n", result.linear_pc,
        (unsigned long long)result.elapsed_ticks);
    lib_c_fflush(lib_c_stdout);
    lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
        result.linear_pc == 0x39333u && app_mypc110_test_integration_firmware->smram_active &&
        nxvm_hardware_chips_vl82c420_suspend_refresh_enabled(app_mypc110_test_integration_firmware->configuration_chip));
    lib_u8 saved[X86_CORE_BASE_SX_IMAGE_BYTES];
    const lib_u8 *image = app_mypc110_test_integration_firmware->shadow + APP_MYPC110_FIRMWARE_BYTES +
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
    lib_test_assert(!nxvm_hardware_chips_vl82c420_suspend_refresh_enabled(app_mypc110_test_integration_firmware->configuration_chip));
    /* Stop at each service boundary to observe the first return from SMM. */
    const x86_core_base_machine_run_budget step = {.ticks = 1u};
    for (lib_u32 i = 0; i < 100000u; ++i) {
        lib_test_assert(x86_core_base_machine_run(machine, step, &result) == LIB_STATUS_OK);
        if (result.linear_pc == 0xfdd11u && !app_mypc110_test_integration_firmware->smram_active) break;
    }
    lib_c_printf("PC110 resume pc=%08x ticks=%llu\n", result.linear_pc,
        (unsigned long long)result.elapsed_ticks);
    lib_c_fflush(lib_c_stdout);
    lib_test_assert(result.linear_pc == 0xfdd11u && !app_mypc110_test_integration_firmware->smram_active &&
        lib_memory_compare(saved, image, sizeof(saved)) == 0);
}

int main(int argc, char **argv)
{
    app_mypc110_test_integration_resume_boot = argc == 2 && lib_text_compare(argv[1], "--resume-boot") == 0;
    nxvm_product_composition_machine_binding binding = app_mypc110_machine;
    nxvm_product_composition_execution policy = *binding.execution;
    const lib_u32 required = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE |
        X86_CORE_BASE_MACHINE_CAP_SX_EXTERNAL_SMI | X86_CORE_BASE_MACHINE_CAP_STOP_CLOCK |
        X86_CORE_BASE_MACHINE_CAP_POLL_INTERVAL;
    lib_test_assert(policy.strict_data_reload && binding.allow_strict_data_reload &&
        policy.service_rate == APP_MYPC110_CPU_CLOCK_HZ && policy.required_capabilities == required &&
        policy.service_poll_ticks == APP_MYPC110_REFRESH_SOURCE_TICKS);
    binding.prepare = app_mypc110_test_integration_prepare;
    binding.execution = &policy;
    if (!app_mypc110_test_integration_resume_boot) {
        /* A rejected exact request must release its prepared profile once. */
        policy.strict_data_reload = LIB_FALSE;
        app_mypc110_test_integration_reject(&binding);
        policy.strict_data_reload = LIB_TRUE;
    }
    lib_test_assert((x86_core_base_machine_execution_capabilities() & required) == required);
    const nxvm_product_composition_request request = {.memory_bytes = 20u << 20};
    app_mypc110_product_context *product = app_mypc110_test_product_initialize();
    nxvm_product_composition_machine machine = {0};
    nxvm_product_composition_information info = {0};
    binding.context = product;
    app_mypc110_test_integration_releases = 0u;
    lib_test_assert(nxvm_product_composition_compose_machine(&binding, &request, &machine) ==
        LIB_STATUS_OK && app_mypc110_test_integration_releases == 0u);
    lib_test_assert(machine.information(machine.context, machine.composition.machine, &info) ==
        LIB_STATUS_OK && info.host_service && info.strict_data_reload &&
        info.service_poll_ticks == APP_MYPC110_REFRESH_SOURCE_TICKS);
    if (app_mypc110_test_integration_resume_boot) app_mypc110_test_integration_verify_resume(&machine.composition.driver);
    lib_test_assert(app_mypc110_machine_close_audio(product) == LIB_STATUS_OK);
    lib_test_assert(app_mypc110_machine_release_cards(product) == LIB_STATUS_OK);
    lib_test_assert(machine.composition.destroy(machine.composition.machine) ==
        LIB_STATUS_OK && app_mypc110_test_integration_releases == 1u);
    return 0;
}
