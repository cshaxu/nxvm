#ifndef APP_RUNOS_BOARD_IDE_INTERFACE_H
#define APP_RUNOS_BOARD_IDE_INTERFACE_H

#include "atapi_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"

typedef struct app_runos_board_ide_channel {
    lib_u32 table;
    lib_u8 command, status;
} app_runos_board_ide_channel;

typedef struct app_runos_board_ide {
    app_runos_board_pci_bus *bus;
    app_runos_board_atapi *cd;
    app_runos_board_ide_channel primary, secondary;
    lib_bool cancel;
    enum { APP_RUNOS_BOARD_WRITE_IDLE, APP_RUNOS_BOARD_WRITE_START, APP_RUNOS_BOARD_WRITE_SLICE } write_phase;
    lib_u64 read_bytes, written_bytes;
    lib_u32 faults;
} app_runos_board_ide;

lib_status app_runos_board_ide_attach(x86_core_base_machine_context *core, app_runos_board_pci_bus *bus, app_runos_board_ide *ide);
void app_runos_board_ide_reset(app_runos_board_ide *ide);
lib_bool app_runos_board_ide_service(app_runos_board_ide *ide, ibmpc_hardware_board_base_state *board);

#endif
