#ifndef IBMPC_HARDWARE_ADAPTER_KEYBOARD_MAPPER_INTERFACE_H
#define IBMPC_HARDWARE_ADAPTER_KEYBOARD_MAPPER_INTERFACE_H
#include "lib/types/scalar_interface.h"
#include "kvm/types/event_interface.h"


/* Pure conversion adapts one neutral KVM key transition into the selected
 * keyboard's native serial stream. The core KBC remains the sole
 * guest-visible FIFO and performs any 8042 Set-2-to-Set-1 translation. */
#define IBMPC_HARDWARE_ADAPTER_KEYBOARD_SEQUENCE_CAPACITY 8u

typedef struct ibmpc_hardware_adapter_keyboard_sequence {
    lib_u8 bytes[IBMPC_HARDWARE_ADAPTER_KEYBOARD_SEQUENCE_CAPACITY];
    lib_u8 count;
} ibmpc_hardware_adapter_keyboard_sequence;

lib_status ibmpc_hardware_adapter_keyboard_map_kvm_event_for_scan_set(
    const kvm_types_input_event *event, lib_u8 native_scan_set,
    ibmpc_hardware_adapter_keyboard_sequence *out_sequence);

#endif
