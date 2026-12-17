#include "lib/types/file.h"
#include "../machine/probe.h"

/* Failed teardown keeps the Machine and backing alive. Retry once while
 * the process still owns both and report even a recovered failure. */
static lib_status finish_machine(x86_core_machine *machine)
{
    const lib_status first = x86_core_machine_destroy(machine);
    if (first == LIB_STATUS_OK) return first;

    const lib_status retry = x86_core_machine_destroy(machine);
    lib_c_fprintf(lib_c_stderr, "runos: teardown failed (%d), retry status %d\n",
        (lib_i32)first, (lib_i32)retry);
    return first;
}

lib_i32 main(lib_i32 argc, char **argv)
{
    const char *option = argc == 2 ? argv[1] : "";
    const lib_bool probe = lib_text_compare(option, "--check-rom") == 0;
    if (!probe && lib_text_compare(option, "--check-machine") != 0) {
        lib_c_fprintf(lib_c_stderr, "Usage: runos --check-machine | --check-rom\n");
        return 1;
    }

    const x86_core_machine_executor_config config = {
        .memory_bytes = 128u * 1024u * 1024u,
        .address_decode = {0u, LIB_UINT32_MAX, 0u},
        .retirement_time_contract = X86_CORE_MACHINE_RETIREMENT_TIME_HOST_SERVICE,
        .required_capabilities = X86_CORE_MACHINE_CAP_HOST_SERVICE,
        .service_reset = X86_CORE_MACHINE_SERVICE_RESET_32,
        .protected_data_reload_policy = X86_CORE_CPU_PROTECTED_DATA_RELOAD_STRICT,
        .time_axis = {X86_CORE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 1000000000u}
    };
    x86_core_machine *machine;
    lib_status status = x86_core_machine_neutral_create(&config, &machine);
    if (status == LIB_STATUS_UNSUPPORTED) {
        lib_c_fprintf(lib_c_stderr, "runos: host service unsupported\n");
        return 2;
    }
    if (status == LIB_STATUS_OK) {
        if (probe) status = runos_probe(machine);
        const lib_status cleanup = finish_machine(machine);
        if (cleanup != LIB_STATUS_OK) status = cleanup;
    }
    if (status != LIB_STATUS_OK) {
        lib_c_fprintf(lib_c_stderr, "runos: machine check failed (%d)\n", (lib_i32)status);
        return 1;
    }
    lib_c_printf("%s\n", probe ? "runos: ROM signature 534F524E and HLT verified twice" :
        "runos: machine created and destroyed");
    return 0;
}
