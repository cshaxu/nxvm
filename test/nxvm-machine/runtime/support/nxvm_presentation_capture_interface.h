#ifndef TEST_NXVM_MACHINE_SUPPORT_NXVM_PRESENTATION_CAPTURE_H
#define TEST_NXVM_MACHINE_SUPPORT_NXVM_PRESENTATION_CAPTURE_H
#include "lib/types/memory_interface.h"
#include "nxvm-machine/runtime/machine_interface.h"
#include "../../../nxvm-hardware/adapter/capture_interface.h"

/* DOS observers consume the first 80 x 25 cells of a live text frame. */
typedef struct nxvm_test_dos_text {
    lib_u8 characters[80u * 25u];
} nxvm_test_dos_text;

lib_status test_nxvm_machine_capture_dos_text(const nxvm_machine *machine,
    nxvm_test_dos_text *text);

/* Unbound owner tests refresh/inspect the guest snapshot without consuming driver
 * delivery. Bound observers read only the executor's published frame. */
lib_status test_nxvm_machine_capture_presentation(const nxvm_machine *machine,
    nxvm_test_guest_display_frame *out_frame);

#endif
