#include "kvm/base/window_frame_interface.h"
#include "lib/types/memory_interface.h"
#include "machine/driver.h"
#include "../core/machine_fixture_interface.h"
#include "lib/types/test_interface.h"

/* Exact RGB delivery includes scenes which formerly exhausted the indexed
 * palette and entered colour quantization. No second palette is defined. */
int main(void)
{
    app_mynes_core_machine *machine = app_mynes_test_core_create_video_source();
    kvm_types_window_frame_storage *actual = lib_allocate_zero(1u, sizeof(*actual));
    lib_bool produced;
    app_mynes_machine_driver driver = { .machine = machine };
    lib_u32 rgb[512];
    lib_u32 random = 1u;
    lib_test_assert(actual != LIB_NULL);
    for (lib_u32 sample = 0u; sample < 512u; ++sample) {
        lib_u16 *samples = app_mynes_test_core_begin_frame(machine);
        for (lib_u32 index = 0u; index < APP_MYNES_CORE_MACHINE_VIDEO_SAMPLE_CAPACITY; ++index)
            samples[index] = (lib_u16)sample;
        lib_test_assert(app_mynes_machine_driver_copy_frame(&driver, actual, &produced) == LIB_STATUS_OK);
        lib_test_assert(produced && actual->frame.graphics == actual->data.graphics);
        rgb[sample] = actual->data.graphics->pixels[0];
    }
    for (lib_u32 scene = 0u; scene < 8u; ++scene) {
        lib_u16 *samples = app_mynes_test_core_begin_frame(machine);
        for (lib_u32 index = 0u; index < APP_MYNES_CORE_MACHINE_VIDEO_SAMPLE_CAPACITY; ++index) {
            random = random * 1664525u + 1013904223u;
            samples[index] = scene == 0u ? 0x20u :
                scene == 1u ? (lib_u16)((index / 8u) & 63u) :
                scene == 2u ? (lib_u16)(index & 511u) :
                scene == 3u ? (lib_u16)(0x800du | ((index & 7u) << 6u)) :
                scene == 4u ? (lib_u16)(511u - (index & 511u)) :
                scene == 5u ? (lib_u16)((index & 255u) | 0xfe00u) :
                scene == 6u ? 0u : (lib_u16)(random >> 16u);
        }
        lib_test_assert(app_mynes_machine_driver_copy_frame(&driver, actual, &produced) == LIB_STATUS_OK);
        lib_test_assert(produced && actual->frame.graphics &&
            actual->data.graphics->width == APP_MYNES_CORE_MACHINE_VIDEO_WIDTH &&
            actual->data.graphics->height == APP_MYNES_CORE_MACHINE_VIDEO_HEIGHT &&
            actual->data.graphics->stride == APP_MYNES_CORE_MACHINE_VIDEO_WIDTH);
        for (lib_u32 index = 0u; index < APP_MYNES_CORE_MACHINE_VIDEO_SAMPLE_CAPACITY; ++index)
            lib_test_assert(actual->data.graphics->pixels[index] ==
                rgb[samples[index] & 511u]);
        lib_test_assert(app_mynes_machine_driver_copy_frame(&driver, actual, &produced) == LIB_STATUS_OK);
        lib_test_assert(!produced);
    }
    kvm_base_window_frame_release(actual);
    lib_release(actual);
    lib_release(machine);
    return 0;
}
