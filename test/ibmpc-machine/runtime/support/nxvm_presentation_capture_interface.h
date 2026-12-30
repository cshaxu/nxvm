#ifndef IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_NXVM_PRESENTATION_CAPTURE_INTERFACE_H
#define IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_NXVM_PRESENTATION_CAPTURE_INTERFACE_H
#include "lib/types/memory_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "../../../ibmpc-hardware/adapter/capture_interface.h"

/* DOS observers consume the first 80 x 25 cells of a live text frame. */
typedef struct ibmpc_machine_test_runtime_support_dos_text {
    lib_u8 characters[80u * 25u];
} ibmpc_machine_test_runtime_support_dos_text;

lib_status ibmpc_machine_test_runtime_support_machine_capture_dos_text(const ibmpc_machine_runtime_instance *machine,
    ibmpc_machine_test_runtime_support_dos_text *text);

/* Unbound owner tests refresh/inspect the guest snapshot without consuming driver
 * delivery. Bound observers read only the executor's published frame. */
lib_status ibmpc_machine_test_runtime_support_machine_capture_presentation(const ibmpc_machine_runtime_instance *machine,
    ibmpc_hardware_test_adapter_guest_display_frame *out_frame);

#endif
