#include "lib/types/file_interface.h"
#include "probe_interface.h"

#define APP_RUNOS_MACHINE_PROBE_ROM_ADDRESS 0xff000u
#define APP_RUNOS_MACHINE_PROBE_MARKER_ADDRESS 0x500u

static const lib_u8 app_runos_machine_probe_rom[4096] = {
    /* Reset DS is zero. Store the signature at 0000:0500 and halt. */
    0x66, 0xc7, 0x06, 0x00, 0x05, 0x4e, 0x52, 0x4f, 0x53,
    0xf4,
    /* Physical fffffff0: far jump to ff00:0000 in the low ROM. */
    [0xff0] = 0xea, 0x00, 0x00, 0x00, 0xff
};

static lib_status app_runos_machine_run_reset_pass(x86_core_base_machine_context *machine)
{
    lib_status status = x86_core_base_machine_reset(machine);
    if (status != LIB_STATUS_OK) return status;

    lib_u32 marker = 0u;
    status = x86_core_base_machine_memory_write(machine, APP_RUNOS_MACHINE_PROBE_MARKER_ADDRESS, &marker, sizeof(marker));
    if (status != LIB_STATUS_OK) return status;

    const x86_core_base_machine_run_budget budget = {.ticks = 1000000000u};
    x86_core_base_machine_run_result result;
    status = x86_core_base_machine_run(machine, budget, &result);
    if (status != LIB_STATUS_OK) return status;
    if (result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT)
        return LIB_STATUS_LIMIT_EXCEEDED;

    status = x86_core_base_machine_memory_read(machine, APP_RUNOS_MACHINE_PROBE_MARKER_ADDRESS, &marker, sizeof(marker));
    if (status != LIB_STATUS_OK) return status;
    return marker == 0x534f524eu ? LIB_STATUS_OK : LIB_STATUS_INTERNAL_ERROR;
}

lib_status app_runos_machine_map_probe(x86_core_base_machine_context *machine, const lib_u8 image[4096])
{
    lib_status status = x86_core_base_machine_register_immutable_rom_mapping(machine,
        APP_RUNOS_MACHINE_PROBE_ROM_ADDRESS, image, sizeof(app_runos_machine_probe_rom));
    if (status != LIB_STATUS_OK) return status;
    return x86_core_base_machine_register_immutable_rom_mapping_reset_alias(machine,
        APP_RUNOS_MACHINE_PROBE_ROM_ADDRESS, 0xfffff000u, sizeof(app_runos_machine_probe_rom));
}

lib_status app_runos_machine_map_boot(x86_core_base_machine_context *machine)
{
    return app_runos_machine_map_probe(machine, app_runos_machine_probe_rom);
}

lib_status app_runos_machine_probe(x86_core_base_machine_context *machine)
{
    lib_status status = app_runos_machine_map_boot(machine);
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_base_machine_freeze_execution_providers(machine);
    if (status != LIB_STATUS_OK) return status;
    status = app_runos_machine_run_reset_pass(machine);
    if (status != LIB_STATUS_OK) return status;
    return app_runos_machine_run_reset_pass(machine);
}

/* Failed teardown keeps the Machine and backing alive. Retry once while
 * the process still owns both and report even a recovered failure. */
lib_status app_runos_machine_finish_machine(x86_core_base_machine_context **machine)
{
    const lib_status first = x86_core_base_machine_destroy(*machine);
    if (first == LIB_STATUS_OK) {
        *machine = LIB_NULL;
        return first;
    }

    const lib_status retry = x86_core_base_machine_destroy(*machine);
    if (retry == LIB_STATUS_OK) *machine = LIB_NULL;
    lib_c_fprintf(lib_c_stderr, "runos: teardown failed (%d), retry status %d\n",
        (lib_i32)first, (lib_i32)retry);
    return first;
}
