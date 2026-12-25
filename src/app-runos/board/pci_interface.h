#ifndef RUNOS_BOARD_PCI_H
#define RUNOS_BOARD_PCI_H

#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/port_interface.h"
#include "x86-core-base/machine/memory_interface.h"
#include "nxvm-hardware/board-base/pic_bus_interface.h"

/* Type 0, 32-bit BARs. Each populated BAR has a power-of-two extent.
 * Memory owners install one disabled movable Core route before execution. */
typedef struct runos_pci_bar {
    struct runos_pci_bar *next;
    lib_u32 bytes;
    lib_u32 base;
    lib_bool enabled;
    lib_bool io;
    lib_bool prefetch;
    void *owner;
    void (*decode_changed)(void *owner, lib_bool enabled);
    x86_core_base_machine_port_provider ports;
} runos_pci_bar;

typedef struct runos_pci_function {
    lib_u32 identity;
    lib_u32 class_revision;
    lib_u8 command;
    lib_u8 cache_line;
    lib_u8 line;
    lib_u8 wired_irq;
    lib_bool master_capable;
    nxvm_hardware_board_base_pic_irq_source *interrupt;
    runos_pci_bar bars[6];
} runos_pci_function;

/* Bus zero, one function per slot. Endpoints live through Core teardown. */
typedef struct runos_pci_bus {
    x86_core_base_machine_context *core;
    lib_u32 address;
    runos_pci_bar *resources;
    struct runos_power *power;
    runos_pci_function fixed[4];
    runos_pci_function *slots[32];
} runos_pci_bus;

/* Executor boundary only. The endpoint owns the buffer and publishes
 * completion and INTx only after the synchronous transfer has returned. */
lib_status runos_pci_transfer(const runos_pci_bus *bus, const runos_pci_function *device,
    lib_u32 address, void *buffer, lib_size bytes, x86_core_base_machine_memory_access access);

/* Access is relative to guest memory. The table must describe exactly bytes. */
lib_status runos_ide_transfer(const runos_pci_bus *bus, const runos_pci_function *device,
    lib_u32 table, lib_u8 *buffer, lib_u32 bytes, x86_core_base_machine_memory_access access);

lib_status runos_pci_ports(runos_pci_bus *bus);
lib_status runos_pci_move(runos_pci_bus *bus, runos_pci_bar *bar, lib_u32 value,
    lib_u8 command);
lib_status runos_pci_reset(runos_pci_bus *bus);
lib_status runos_pci_install(x86_core_base_machine_context *core, runos_pci_bus *bus);

#endif
