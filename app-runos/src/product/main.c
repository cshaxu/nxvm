#include "lib/types/file.h"
#include "../machine/probe.h"
#include "../machine/profile.h"
#include "../machine/session.h"

lib_i32 main(void)
{
    x86_core_machine *machine;
    lib_status status = x86_core_machine_neutral_create(&runos_profile, &machine);
    if (status == LIB_STATUS_UNSUPPORTED) {
        lib_c_fprintf(lib_c_stderr, "runos: host service unsupported\n");
        return 2;
    }
    if (status == LIB_STATUS_OK) {
        lib_c_printf("RunOS 0.0.0003 | WHP x64 preview | 128 MiB | Diskless console\n");
        status = runos_session(&machine);
        if (machine) {
            const lib_status cleanup = runos_finish_machine(machine);
            if (cleanup != LIB_STATUS_OK) status = cleanup;
        }
    }
    if (status == LIB_STATUS_OK) return 0;
    lib_c_fprintf(lib_c_stderr, "runos: machine failed (%d)\n", (lib_i32)status);
    return 1;
}
