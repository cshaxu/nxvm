#include "lib/types/file.h"
#include "x86-core-base/machine/machine_interface.h"

lib_i32 main(lib_i32 argc, char **argv)
{
    if (argc != 2 || lib_text_compare(argv[1], "--check-machine") != 0) {
        lib_c_fprintf(lib_c_stderr, "Usage: runos --check-machine\n");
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
    if (status == LIB_STATUS_OK) status = x86_core_machine_destroy(machine);
    if (status != LIB_STATUS_OK) {
        lib_c_fprintf(lib_c_stderr, "runos: machine check failed (%d)\n", (lib_i32)status);
        return 1;
    }
    lib_c_printf("runos: machine created and destroyed\n");
    return 0;
}
