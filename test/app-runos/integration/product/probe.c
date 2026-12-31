#include "lib/types/text_interface.h"
#include "lib/types/file_interface.h"
#include "machine/probe_interface.h"
#include "board/profile_interface.h"

lib_i32 main(lib_i32 argc, char **argv)
{
    const lib_bool probe = argc == 2 && lib_text_compare(argv[1], "--check-rom") == 0;
    x86_core_base_machine_context *machine;
    lib_status status = x86_core_base_machine_neutral_create(&app_runos_board_profile, &machine);
    if (status == LIB_STATUS_UNSUPPORTED) {
        lib_c_fprintf(lib_c_stderr, "runos: host service unsupported\n");
        return 2;
    }
    if (status == LIB_STATUS_OK) {
        if (probe) status = app_runos_machine_probe(machine);
        const lib_status cleanup = app_runos_machine_finish_machine(&machine);
        if (cleanup != LIB_STATUS_OK) status = cleanup;
    }
    if (status != LIB_STATUS_OK) {
        lib_c_fprintf(lib_c_stderr, "runos: machine failed (%d)\n", (lib_i32)status);
        return 1;
    }
    lib_c_printf("%s\n", probe ? "runos: ROM signature 534F524E and HLT verified twice" :
        "runos: machine created and destroyed");
    return 0;
}
