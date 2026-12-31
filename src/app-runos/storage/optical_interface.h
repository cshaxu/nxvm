#ifndef APP_RUNOS_STORAGE_OPTICAL_INTERFACE_H
#define APP_RUNOS_STORAGE_OPTICAL_INTERFACE_H

#include "lib/types/scalar_interface.h"

#include "ibmpc-hardware/chips/optical/optical_interface.h"

typedef enum app_runos_storage_optical_bus {
    APP_RUNOS_STORAGE_OPTICAL_OTHER,
    APP_RUNOS_STORAGE_OPTICAL_ATA,
    APP_RUNOS_STORAGE_OPTICAL_USB,
    APP_RUNOS_STORAGE_OPTICAL_SCSI
} app_runos_storage_optical_bus;

/* DeviceNumber identifies a live CD-ROM, not the volume in its tray. */
typedef struct app_runos_storage_optical {
    void *handle;
    app_runos_storage_optical_bus bus;
    lib_u32 number;
    lib_u32 sectors;
    lib_u32 generation;
    char letter;
    lib_bool counted;
    lib_u32 next;
    lib_u32 end;
    struct app_runos_storage_optical_window *window;
} app_runos_storage_optical;

lib_u32 app_runos_storage_optical_letters(void);
lib_bool app_runos_storage_optical_probe(app_runos_storage_optical *drive, char letter);
lib_size app_runos_storage_optical_discover(app_runos_storage_optical *drives, lib_size capacity, lib_bool usb);
void app_runos_storage_optical_begin_probe(app_runos_storage_optical *drive);
void app_runos_storage_optical_end_probe(app_runos_storage_optical *drive);
void app_runos_storage_optical_close(app_runos_storage_optical *drive);
ibmpc_hardware_chips_optical_device app_runos_storage_optical_source(app_runos_storage_optical *drive);

#endif
