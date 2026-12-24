#ifndef NXVM_ADAPTER_KEYBOARD_MAPPER_H
#define NXVM_ADAPTER_KEYBOARD_MAPPER_H
#include "lib/types/scalar_interface.h"
#include "kvm/types/event_interface.h"


/* Pure conversion adapts one neutral KVM key transition into the selected
 * keyboard's native serial stream. The core KBC remains the sole
 * guest-visible FIFO and performs any 8042 Set-2-to-Set-1 translation. */
#define NXVM_ADAPTER_KEYBOARD_SEQUENCE_CAPACITY 8u

typedef struct nxvm_adapter_keyboard_sequence {
    lib_u8 bytes[NXVM_ADAPTER_KEYBOARD_SEQUENCE_CAPACITY];
    lib_u8 count;
} nxvm_adapter_keyboard_sequence;

lib_status nxvm_adapter_keyboard_map_kvm_event_for_scan_set(
    const kvm_types_input_event *event, lib_u8 native_scan_set,
    nxvm_adapter_keyboard_sequence *out_sequence);

#endif
