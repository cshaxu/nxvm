#ifndef NXVM_MACHINE_TEST_RUNTIME_SUPPORT_NXVM_PRESENTATION_CAPTURE_INTERFACE_H
#define NXVM_MACHINE_TEST_RUNTIME_SUPPORT_NXVM_PRESENTATION_CAPTURE_INTERFACE_H
#include "lib/types/memory_interface.h"
#include "nxvm-machine/runtime/machine_interface.h"
#include "../../../nxvm-hardware/adapter/capture_interface.h"

/* DOS observers consume the first 80 x 25 cells of a live text frame. */
typedef struct nxvm_machine_test_runtime_support_dos_text {
    lib_u8 characters[80u * 25u];
} nxvm_machine_test_runtime_support_dos_text;

lib_status nxvm_machine_test_runtime_support_machine_capture_dos_text(const nxvm_machine_runtime_instance *machine,
    nxvm_machine_test_runtime_support_dos_text *text);

/* Unbound owner tests refresh/inspect the guest snapshot without consuming driver
 * delivery. Bound observers read only the executor's published frame. */
lib_status nxvm_machine_test_runtime_support_machine_capture_presentation(const nxvm_machine_runtime_instance *machine,
    nxvm_hardware_test_adapter_guest_display_frame *out_frame);

#endif
