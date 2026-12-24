#ifndef RUNOS_OPTICAL_INTERFACE_H
#define RUNOS_OPTICAL_INTERFACE_H

#include "lib/types/scalar_interface.h"

#include "nxvm-hardware/chips/optical/optical_interface.h"

typedef enum runos_optical_bus {
    RUNOS_OPTICAL_OTHER,
    RUNOS_OPTICAL_ATA,
    RUNOS_OPTICAL_USB,
    RUNOS_OPTICAL_SCSI
} runos_optical_bus;

/* DeviceNumber identifies a live CD-ROM, not the volume in its tray. */
typedef struct runos_optical {
    void *handle;
    runos_optical_bus bus;
    lib_u32 number;
    lib_u32 sectors;
    lib_u32 generation;
    char letter;
    lib_bool counted;
    lib_u32 next;
    lib_u32 end;
    struct runos_optical_window *window;
} runos_optical;

lib_u32 runos_optical_letters(void);
lib_bool runos_optical_probe(runos_optical *drive, char letter);
lib_size runos_optical_discover(runos_optical *drives, lib_size capacity, lib_bool usb);
void runos_optical_begin_probe(runos_optical *drive);
void runos_optical_end_probe(runos_optical *drive);
void runos_optical_close(runos_optical *drive);
nxvm_hardware_chips_optical_device runos_optical_source(runos_optical *drive);

#endif
