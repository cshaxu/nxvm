#include "lib/types/file.h"
#include "../machine/probe.h"
#include "../board/pc.h"
#include "../machine/session.h"

#include "config.h"
#include "../storage/vhd.h"

static lib_status select_disk(runos_vhd *disk)
{
    char path[4096];
    lib_status status = runos_config_disk(path, sizeof(path));
    if (status != LIB_STATUS_OK) {
        lib_c_fprintf(lib_c_stderr, "runos: invalid or unreadable runos.ini\n");
        return status;
    }
    if (!path[0]) return LIB_STATUS_OK;
    status = runos_vhd_open(path, disk);
    if (status != LIB_STATUS_OK)
        lib_c_fprintf(lib_c_stderr, "runos: cannot acquire valid exclusive fixed VHD\n");
    return status;
}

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
        runos_vhd disk = {0};
        status = select_disk(&disk);
        if (status == LIB_STATUS_OK) {
            lib_c_printf("RunOS 0.1.0006 | WHP x64 preview | 128 MiB | Console\n");
            if (disk.medium)
                lib_c_printf("Exclusive VHD: %u sectors x 512 bytes (not attached yet)\n", disk.sectors);
            status = runos_session(&machine, board);
        }
        if (machine) {
            const lib_status cleanup = runos_finish_machine(machine);
            if (cleanup != LIB_STATUS_OK) status = cleanup;
        }
        if (disk.medium) {
            const lib_status closed = runos_vhd_close(&disk);
            if (closed != LIB_STATUS_OK) status = closed;
        }
    }
    if (status == LIB_STATUS_OK) return 0;
    lib_c_fprintf(lib_c_stderr, "runos: machine failed (%d)\n", (lib_i32)status);
    return 1;
}
