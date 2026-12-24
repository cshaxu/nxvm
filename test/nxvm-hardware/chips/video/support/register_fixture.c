#include "lib/types/memory_interface.h"
#include "register_fixture_interface.h"
#include "nxvm-hardware/chips/video/video.h"

lib_u32 nxvm_hardware_test_chips_video_support_raster_phase(const nxvm_hardware_chips_video_device *chip)
{
    return chip != LIB_NULL ? (lib_u32)chip->data.raster_phase : 0u;
}

lib_bool nxvm_hardware_test_chips_video_support_capture_registers(const nxvm_hardware_chips_video_device *chip, nxvm_hardware_test_chips_video_support_registers *registers)
{
    if (chip == LIB_NULL) return LIB_FALSE;
    const nxvm_hardware_chips_video_data *video = &chip->data;
    registers->raster_phase = video->raster_phase;
    lib_memory_copy(registers->sequencer, video->sequencer, sizeof(registers->sequencer));
    lib_memory_copy(registers->graphics, video->graphics, sizeof(registers->graphics));
    lib_memory_copy(registers->attribute, video->attribute, sizeof(registers->attribute));
    lib_memory_copy(registers->crtc, video->crtc, sizeof(registers->crtc));
    return LIB_TRUE;
}
