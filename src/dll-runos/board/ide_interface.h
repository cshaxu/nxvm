#ifndef DLL_RUNOS_BOARD_IDE_INTERFACE_H
#define DLL_RUNOS_BOARD_IDE_INTERFACE_H

#include "atapi_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"

typedef struct dll_runos_board_ide_channel {
    lib_u32 table;
    lib_u8 command, status;
} dll_runos_board_ide_channel;

typedef struct dll_runos_board_ide {
    dll_runos_board_pci_bus *bus;
    dll_runos_board_atapi *cd;
    dll_runos_board_ide_channel primary, secondary;
    lib_bool cancel;
    enum { DLL_RUNOS_BOARD_WRITE_IDLE, DLL_RUNOS_BOARD_WRITE_START, DLL_RUNOS_BOARD_WRITE_SLICE } write_phase;
    lib_u64 read_bytes, written_bytes;
    lib_u32 faults;
} dll_runos_board_ide;

lib_status dll_runos_board_ide_attach(x86_core_base_machine_context *core, dll_runos_board_pci_bus *bus, dll_runos_board_ide *ide);
void dll_runos_board_ide_reset(dll_runos_board_ide *ide);
lib_bool dll_runos_board_ide_service(dll_runos_board_ide *ide, ibmpc_hardware_board_base_state *board);

#endif
