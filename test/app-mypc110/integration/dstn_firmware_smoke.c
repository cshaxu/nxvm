#include "nxvm-machine/runtime/input_interface.h"
#include "app-mypc110/pc110_firmware_interface.h"
#include "app-mypc110/product_binding_interface.h"
#include "app-mypc110/pc110_font_interface.h"
#include "app-mypc110/pc110_config_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/debug_interface.h"

static lib_bool app_mypc110_test_integration_check_dstn_read_routes(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 65536u, .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80486SX};
    app_mypc110_firmware dstn = {0};
    x86_core_base_machine_context *machine = LIB_NULL;
    nxvm_hardware_chips_vl82c420_device *chip = LIB_NULL;
    lib_bool ok = LIB_FALSE;
    const lib_size sample = 0x20af6u;
    lib_u8 value;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot cpu = {0};
    x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP)};

    if (app_mypc110_firmware_create(app_mypc110_firmware_assets.bios[0].data,
            APP_MYPC110_FIRMWARE_BYTES, &dstn) != LIB_STATUS_OK ||
        nxvm_hardware_chips_vl82c420_create(&chip) != LIB_STATUS_OK ||
        app_mypc110_config_initialize_cold_image(chip) != LIB_STATUS_OK ||
        x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        x86_core_base_machine_bind_firmware_provider(machine,
            app_mypc110_firmware_provider(), &dstn) != LIB_STATUS_OK ||
        app_mypc110_firmware_install_routes(machine, &dstn) != LIB_STATUS_OK ||
        app_mypc110_config_install_routes(machine, &dstn, chip) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0xecu, 0x0cu) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0xedu, 0x09u) != LIB_STATUS_OK)
        goto done;

    if (lib_pointer_to_uptr(dstn.bios) % 4096u != 0u ||
        lib_pointer_to_uptr(dstn.shadow) % 4096u != 0u) goto done;
    for (lib_size index = 0x20000u; index < 0x24000u; ++index) {
        if (x86_core_base_machine_memory_read(machine, 0xc0000u + (lib_u32)index,
                &value, 1u) != LIB_STATUS_OK || value != app_mypc110_firmware_assets.bios[0].data[index])
            goto done;
    }
    /* Exercise fetch from the private working copy, leaving the input intact. */
    dstn.bios[0x20000u] = 0xb0u;
    dstn.bios[0x20001u] = 0x12u;
    entry.values[X86_CORE_BASE_CPU_DEBUG_CS] = 0xe000u;
    entry.values[X86_CORE_BASE_CPU_DEBUG_EIP] = 0u;
    if (x86_core_base_machine_debug_patch_registers(machine, &entry) != LIB_STATUS_OK ||
        x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u, 0u}, &result) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_capture_cpu_snapshot(machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &cpu) != LIB_STATUS_OK ||
        (cpu.eax & 0xffu) != 0x12u) goto done;
    /* Shadow writes remain independent, and a cold reset clears the shadow
     * while keeping the selected external firmware view. */
    if (x86_core_base_machine_bus_write(machine, 0xecu, 0x11u) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0xedu, 0x03u) != LIB_STATUS_OK)
        goto done;
    value = 0x5au;
    if (x86_core_base_machine_memory_write(machine, 0xc0000u + (lib_u32)sample,
            &value, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machine, 0xc0000u + (lib_u32)sample,
            &value, 1u) != LIB_STATUS_OK || value != 0x5au ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0xecu, 0x0cu) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0xedu, 0x09u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machine, 0xc0000u + (lib_u32)sample,
            &value, 1u) != LIB_STATUS_OK || value != app_mypc110_firmware_assets.bios[0].data[sample]) goto done;
    ok = LIB_TRUE;
done:
    x86_core_base_machine_destroy(machine);
    nxvm_hardware_chips_vl82c420_destroy(chip);
    app_mypc110_firmware_destroy(&dstn);
    return ok;
}

int main(void)
{
    const nxvm_machine_runtime_assets *dstn = &app_mypc110_firmware_assets;
    if (dstn->bios[0].data == LIB_NULL ||
        dstn->bios[0].bytes != APP_MYPC110_FIRMWARE_BYTES ||
        dstn->font.data == LIB_NULL ||
        dstn->font.bytes != APP_MYPC110_FONT_ROM_BYTES ||
        dstn->cmos_seed.data != LIB_NULL || dstn->cmos_seed.bytes != 0u)
        return 1;
    return app_mypc110_test_integration_check_dstn_read_routes() ? 0 : 1;
}
