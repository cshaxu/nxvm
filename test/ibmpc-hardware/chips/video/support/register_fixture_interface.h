#ifndef IBMPC_HARDWARE_TEST_CHIPS_VIDEO_SUPPORT_REGISTER_FIXTURE_INTERFACE_H
#define IBMPC_HARDWARE_TEST_CHIPS_VIDEO_SUPPORT_REGISTER_FIXTURE_INTERFACE_H

#include "ibmpc-hardware/chips/video/video_interface.h"

typedef struct ibmpc_hardware_test_chips_video_support_registers {
    lib_u64 raster_phase;
    lib_u8 sequencer[2];
    lib_u8 graphics[7];
    lib_u8 attribute[19];
    lib_u8 crtc[25];
} ibmpc_hardware_test_chips_video_support_registers;

lib_u32 ibmpc_hardware_test_chips_video_support_raster_phase(const ibmpc_hardware_chips_video_device *chip);
lib_bool ibmpc_hardware_test_chips_video_support_capture_registers(const ibmpc_hardware_chips_video_device *chip, ibmpc_hardware_test_chips_video_support_registers *registers);

#endif
