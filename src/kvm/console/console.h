#ifndef KVM_CONSOLE_H
#define KVM_CONSOLE_H

#include "kvm/console/console_interface.h"
#include "kvm/base/worker_interface.h"
#include "kvm/base/input_interface.h"

struct kvm_console {
    kvm_base_component base;
    lib_console *logical_console;
    lib_base_keyboard_decoder keyboard;
    lib_base_sync_task *worker;
    lib_console_cell *mapped_cells; /* Worker-owned native-independent output conversion. */
    lib_size mapped_count;
    lib_i32 previous_mouse_x, previous_mouse_y;
    lib_bool previous_mouse_valid;
};

lib_status kvm_console_publish_text_frame(kvm_console *console,
    const kvm_types_text_frame *text, const kvm_types_text_frame *previous);

void kvm_console_receive_event(void *context, const lib_console_event *event);

lib_status kvm_console_worker_start(kvm_console *console);
lib_status kvm_console_worker_join(kvm_console *console);

#endif
