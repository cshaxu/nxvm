#ifndef TEST_VIDEO_REGISTER_FIXTURE_H
#define TEST_VIDEO_REGISTER_FIXTURE_H

#include "nxvm-hardware/chips/video/video_interface.h"

typedef struct test_video_registers {
    lib_u64 raster_phase;
    lib_u8 sequencer[2];
    lib_u8 graphics[7];
    lib_u8 attribute[19];
    lib_u8 crtc[25];
} test_video_registers;

lib_u32 test_video_raster_phase(const x86_video *chip);
lib_bool test_video_capture_registers(const x86_video *chip, test_video_registers *registers);

#endif
