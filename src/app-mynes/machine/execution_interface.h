#ifndef APP_MYNES_MACHINE_EXECUTION_INTERFACE_H
#define APP_MYNES_MACHINE_EXECUTION_INTERFACE_H

#include "emulator/machine/machine_interface.h"

lib_bool app_mynes_machine_driver_run(void *context);
void app_mynes_machine_driver_set_heartbeat(void *context, lib_bool enabled);
void app_mynes_machine_driver_deliver_input(void *context, const kvm_types_input_event *event);
lib_status app_mynes_machine_driver_copy_frame(void *context, kvm_types_window_frame_storage *out_frame,
    lib_bool *produced);
lib_bool app_mynes_machine_driver_set_media(void *context, const char *path,
    lib_storage_medium_mode mode);

#endif
