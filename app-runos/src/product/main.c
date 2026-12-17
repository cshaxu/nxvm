#include "lib/types/file.h"
#include "config.h"
#include "../board/media.h"
#include "../board/pc.h"
#include "../machine/probe.h"
#include "../machine/session.h"

static lib_status disk_failure(lib_status status)
{
    lib_c_fprintf(lib_c_stderr, "runos: cannot acquire valid exclusive fixed VHD\n");
    return status;
}

static lib_status start(const char *path)
{
    /* Keep all borrowed state alive through process exit on a failed join. */
    static runos_vhd disk;
    x86_nxvm_board_media_registry *media = LIB_NULL;
    lib_status status;
    if (*path) {
        status = runos_vhd_size(path, &disk.sectors);
        if (status != LIB_STATUS_OK) return disk_failure(status);
        status = runos_media_create(&disk, &media);
        if (status != LIB_STATUS_OK) return status;
    }
    x86_core_machine *machine;
    x86_nxvm_board_state *board;
    const lib_u32 planned = disk.sectors;
    status = runos_pc_create(&machine, &board, media, planned);
    if (status == LIB_STATUS_OK) {
        if (media) {
            /* Revalidate the actual lease before any guest instruction. */
            status = runos_vhd_open(path, &disk);
            if (status == LIB_STATUS_OK && disk.sectors != planned) status = LIB_STATUS_INVALID_STATE;
            if (status != LIB_STATUS_OK) disk_failure(status);
        }
        if (status == LIB_STATUS_OK) {
            lib_c_printf("RunOS 0.1.0006 | WHP x64 preview | 128 MiB | Console\n");
            if (media)
                lib_c_printf("Exclusive VHD: %u sectors x 512 bytes | Primary IDE PIO\n", disk.sectors);
            status = runos_session(&machine, board);
        }
        if (!machine) return status;
        const lib_status cleanup = runos_finish_machine(&machine);
        if (machine) return cleanup;
        if (cleanup != LIB_STATUS_OK) status = cleanup;
    }
    if (media) x86_nxvm_board_media_registry_destroy(media);
    if (disk.medium) {
        const lib_status closed = runos_vhd_close(&disk);
        if (closed != LIB_STATUS_OK) return closed;
    }
    return status;
}

lib_i32 main(void)
{
    if (!(x86_core_machine_execution_capabilities() & X86_CORE_MACHINE_CAP_HOST_SERVICE)) {
        lib_c_fprintf(lib_c_stderr, "runos: host service unsupported\n");
        return 2;
    }
    char path[4096];
    lib_status status = runos_config_disk(path, sizeof(path));
    if (status != LIB_STATUS_OK)
        lib_c_fprintf(lib_c_stderr, "runos: invalid or unreadable runos.ini\n");
    else
        status = start(path);
    if (status == LIB_STATUS_OK) return 0;
    lib_c_fprintf(lib_c_stderr, "runos: machine failed (%d)\n", (lib_i32)status);
    return 1;
}
