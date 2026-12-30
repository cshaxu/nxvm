#ifndef DLL_RUNOS_STORAGE_OPTICAL_INTERFACE_H
#define DLL_RUNOS_STORAGE_OPTICAL_INTERFACE_H

#include "lib/types/scalar_interface.h"

#include "ibmpc-hardware/chips/optical/optical_interface.h"

typedef enum dll_runos_storage_optical_bus {
    DLL_RUNOS_STORAGE_OPTICAL_OTHER,
    DLL_RUNOS_STORAGE_OPTICAL_ATA,
    DLL_RUNOS_STORAGE_OPTICAL_USB,
    DLL_RUNOS_STORAGE_OPTICAL_SCSI
} dll_runos_storage_optical_bus;

/* DeviceNumber identifies a live CD-ROM, not the volume in its tray. */
typedef struct dll_runos_storage_optical {
    void *handle;
    dll_runos_storage_optical_bus bus;
    lib_u32 number;
    lib_u32 sectors;
    lib_u32 generation;
    char letter;
    lib_bool counted;
    lib_u32 next;
    lib_u32 end;
    struct dll_runos_storage_optical_window *window;
} dll_runos_storage_optical;

lib_u32 dll_runos_storage_optical_letters(void);
lib_bool dll_runos_storage_optical_probe(dll_runos_storage_optical *drive, char letter);
lib_size dll_runos_storage_optical_discover(dll_runos_storage_optical *drives, lib_size capacity, lib_bool usb);
void dll_runos_storage_optical_begin_probe(dll_runos_storage_optical *drive);
void dll_runos_storage_optical_end_probe(dll_runos_storage_optical *drive);
void dll_runos_storage_optical_close(dll_runos_storage_optical *drive);
ibmpc_hardware_chips_optical_device dll_runos_storage_optical_source(dll_runos_storage_optical *drive);

#endif
