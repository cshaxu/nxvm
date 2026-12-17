#include "lib/types/file.h"
#include "../machine/probe.h"
#include "../board/pc.h"
#include "../machine/session.h"

lib_i32 main(void)
{
    x86_core_machine *machine;
    x86_nxvm_board_state *board;
    lib_status status = runos_pc_create(&machine, &board);
    if (status == LIB_STATUS_UNSUPPORTED) {
        lib_c_fprintf(lib_c_stderr, "runos: host service unsupported\n");
        return 2;
    }
    if (status == LIB_STATUS_OK) {
        lib_c_printf("RunOS 0.0.0005 | WHP x64 preview | 128 MiB | Diskless console\n");
        status = runos_session(&machine, board);
        if (machine) {
            const lib_status cleanup = runos_finish_machine(machine);
            if (cleanup != LIB_STATUS_OK) status = cleanup;
        }
    }
    if (status == LIB_STATUS_OK) return 0;
    lib_c_fprintf(lib_c_stderr, "runos: machine failed (%d)\n", (lib_i32)status);
    return 1;
}
