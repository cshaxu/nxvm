#ifndef APP_MYNES_TEST_INTEGRATION_VIDEO_ROM_FIXTURE_H
#define APP_MYNES_TEST_INTEGRATION_VIDEO_ROM_FIXTURE_H

#include "../machine/rom_fixture_interface.h"
#include "lib/types/test_interface.h"

static inline void app_mynes_test_integration_emit(lib_u8 *program, lib_u32 *size, lib_u8 value)
{
    program[(*size)++] = value;
}

static inline void app_mynes_test_integration_load_store(lib_u8 *program, lib_u32 *size, lib_u8 value, lib_u16 address)
{
    app_mynes_test_integration_emit(program, size, 0xa9u); app_mynes_test_integration_emit(program, size, value);
    app_mynes_test_integration_emit(program, size, 0x8du); app_mynes_test_integration_emit(program, size, (lib_u8)address);
    app_mynes_test_integration_emit(program, size, (lib_u8)(address >> 8u));
}

static inline void app_mynes_test_integration_ppu_address(lib_u8 *program, lib_u32 *size, lib_u16 address)
{
    app_mynes_test_integration_load_store(program, size, (lib_u8)(address >> 8u), 0x2006u);
    app_mynes_test_integration_load_store(program, size, (lib_u8)address, 0x2006u);
}

static inline void app_mynes_test_integration_run_frame(app_mynes_machine_driver *driver)
{
    lib_u32 index;
    for (index = 0u; index < 64u; ++index) lib_test_assert(app_mynes_machine_driver_run(driver));
}

static inline void app_mynes_test_integration_run_fresh_frames(app_mynes_machine_driver *driver, lib_u32 count)
{
    lib_u32 revision = app_mynes_test_core_read_counters(app_mynes_test_machine_driver_core(driver)).frames + count;
    lib_u32 limit;
    for (limit = 0u; app_mynes_test_core_read_counters(app_mynes_test_machine_driver_core(driver)).frames < revision && limit < 256u; ++limit)
        lib_test_assert(app_mynes_machine_driver_run(driver));
    lib_test_assert(app_mynes_test_core_read_counters(app_mynes_test_machine_driver_core(driver)).frames >= revision);
}

static inline lib_u32 app_mynes_test_integration_rgb_at(const kvm_types_window_frame_storage *frame, lib_u32 x, lib_u32 y)
{
    return frame->data.graphics->pixels[y * 256u + x];
}

#endif
