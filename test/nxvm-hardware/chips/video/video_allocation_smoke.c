/* Video-owner allocation failure; no board memory or port implementation. */
#include "lib/types/memory_interface.h"
#include "nxvm-hardware/chips/video/video.h"

typedef struct nxvm_hardware_test_chips_video_allocation_fixture {
    lib_bool fail;
    lib_size attempts;
} nxvm_hardware_test_chips_video_allocation_fixture;

static void *nxvm_hardware_test_chips_video_allocate_zero(void *context, lib_size count, lib_size bytes)
{
    nxvm_hardware_test_chips_video_allocation_fixture *fixture = context;

    ++fixture->attempts;
    return fixture->fail ? LIB_NULL : lib_allocate_zero(count, bytes);
}

lib_i32 main(void)
{
    const nxvm_hardware_chips_video_ega_sequencer_config config = {
        0xa0000u, 0x10000u, 0x03u, 0x00u, 0x0fu, 0x02u, LIB_TRUE
    };
    nxvm_hardware_test_chips_video_allocation_fixture fixture = { LIB_TRUE, 0u };
    nxvm_hardware_chips_video_device *video = LIB_NULL;
    lib_bool failed = LIB_FALSE;

    if (nxvm_hardware_chips_video_create(&video) != LIB_STATUS_OK) return 1;
    nxvm_hardware_chips_video_set_allocate_zero(video, nxvm_hardware_test_chips_video_allocate_zero, &fixture);
    failed |= nxvm_hardware_chips_video_configure_ega_sequencer(video, &config) != LIB_STATUS_NO_MEMORY;
    failed |= fixture.attempts != 1u || video->data.ega_sequencer_configured ||
        video->data.ega_planar_enabled || video->data.ega_planar_vram != LIB_NULL;
    fixture.fail = LIB_FALSE;
    failed |= nxvm_hardware_chips_video_configure_ega_sequencer(video, &config) != LIB_STATUS_OK;
    failed |= fixture.attempts != 2u || !video->data.ega_sequencer_configured ||
        !video->data.ega_planar_enabled || video->data.ega_planar_vram == LIB_NULL;
    nxvm_hardware_chips_video_destroy(video);
    return failed ? 1 : 0;
}
