#ifndef RUNOS_BOARD_IDE_H
#define RUNOS_BOARD_IDE_H

#include "atapi_interface.h"
#include "nxvm-hardware/board-base/machine_board_interface.h"

typedef struct runos_ide_channel {
    lib_u32 table;
    lib_u8 command, status;
} runos_ide_channel;

typedef struct runos_ide {
    runos_pci_bus *bus;
    runos_atapi *cd;
    runos_ide_channel primary, secondary;
    lib_bool cancel;
    enum { RUNOS_WRITE_IDLE, RUNOS_WRITE_START, RUNOS_WRITE_SLICE } write_phase;
    lib_u64 read_bytes, written_bytes;
    lib_u32 faults;
} runos_ide;

lib_status runos_ide_attach(x86_core_base_machine_context *core, runos_pci_bus *bus, runos_ide *ide);
void runos_ide_reset(runos_ide *ide);
lib_bool runos_ide_service(runos_ide *ide, nxvm_hardware_board_base_state *board);

#endif
