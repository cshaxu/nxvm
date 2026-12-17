#ifndef MYNES_MACHINE_EXECUTION_INTERFACE_H
#define MYNES_MACHINE_EXECUTION_INTERFACE_H

#include "emulator/machine/machine_interface.h"

lib_bool machine_driver_run(void *context);
void machine_driver_set_heartbeat(void *context, lib_bool enabled);
void machine_driver_deliver_input(void *context, const kvm_input_event *event);
lib_status machine_driver_copy_frame(void *context, kvm_window_frame_storage *out_frame,
    kvm_console_text_frame *out_console, lib_bool *produced);
lib_bool machine_driver_set_media(void *context, const char *path,
    lib_storage_medium_mode mode);

#endif
