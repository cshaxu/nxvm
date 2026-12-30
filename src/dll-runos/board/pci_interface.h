#ifndef DLL_RUNOS_BOARD_PCI_INTERFACE_H
#define DLL_RUNOS_BOARD_PCI_INTERFACE_H

#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/port_interface.h"
#include "x86-core-base/machine/memory_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"

/* Type 0, 32-bit BARs. Each populated BAR has a power-of-two extent.
 * Memory owners install one disabled movable Core route before execution. */
typedef struct dll_runos_board_pci_bar {
    struct dll_runos_board_pci_bar *next;
    lib_u32 bytes;
    lib_u32 decoded_bytes; /* Zero selects the complete BAR. */
    lib_u32 base;
    lib_bool enabled;
    lib_bool io;
    lib_bool prefetch;
    void *owner;
    void (*decode_changed)(void *owner, lib_bool enabled);
    x86_core_base_machine_port_provider ports;
} dll_runos_board_pci_bar;

typedef struct dll_runos_board_pci_function {
    lib_u32 identity;
    lib_u32 class_revision;
    lib_u32 subsystem;
    lib_u8 command;
    lib_u8 cache_line;
    lib_u8 line;
    lib_u8 wired_irq;
    lib_bool master_capable;
    ibmpc_hardware_board_base_pic_irq_source *interrupt;
    dll_runos_board_pci_bar bars[6];
} dll_runos_board_pci_function;

/* Bus zero, one function per slot. Endpoints live through Core teardown. */
typedef struct dll_runos_board_pci_bus {
    x86_core_base_machine_context *core;
    lib_size memory_bytes;
    lib_u32 address;
    dll_runos_board_pci_bar *resources;
    struct dll_runos_board_power *power;
    dll_runos_board_pci_function fixed[4];
    dll_runos_board_pci_function *slots[32];
} dll_runos_board_pci_bus;

/* Executor boundary only. The endpoint owns the buffer and publishes
 * completion and INTx only after the synchronous transfer has returned. */
lib_status dll_runos_board_pci_transfer(const dll_runos_board_pci_bus *bus, const dll_runos_board_pci_function *device,
    lib_u32 address, void *buffer, lib_size bytes, x86_core_base_machine_memory_access access);

/* Access is relative to guest memory. The table must describe exactly bytes. */
lib_status dll_runos_board_ide_transfer(const dll_runos_board_pci_bus *bus, const dll_runos_board_pci_function *device,
    lib_u32 table, lib_u8 *buffer, lib_u32 bytes, x86_core_base_machine_memory_access access);

lib_status dll_runos_board_pci_ports(dll_runos_board_pci_bus *bus);
lib_status dll_runos_board_pci_move(dll_runos_board_pci_bus *bus, dll_runos_board_pci_bar *bar, lib_u32 value,
    lib_u8 command);
lib_status dll_runos_board_pci_reset(dll_runos_board_pci_bus *bus);
lib_status dll_runos_board_pci_install(x86_core_base_machine_context *core, dll_runos_board_pci_bus *bus);

#endif
