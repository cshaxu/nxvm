#ifndef IBMPC_HARDWARE_ADAPTER_FRAME_INTERFACE_H
#define IBMPC_HARDWARE_ADAPTER_FRAME_INTERFACE_H
#include "lib/types/scalar_interface.h"


#include "kvm/base/window_frame_interface.h"
#include "ibmpc-hardware/chips/video/video_values_interface.h"

/* Pure copied-snapshot conversion; the adapter supplies its presentation
 * sequence. Failure preserves the destination. No capture or guest mutation. */
lib_status ibmpc_hardware_adapter_frame_from_display(
    const ibmpc_hardware_chips_video_snapshot *source, lib_u64 sequence,
    kvm_types_window_frame_storage *destination);

lib_status ibmpc_hardware_adapter_frame_validate_source(const ibmpc_hardware_chips_video_snapshot *source);
#endif
