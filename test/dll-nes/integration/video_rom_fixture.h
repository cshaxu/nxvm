#ifndef DLL_NES_TEST_INTEGRATION_VIDEO_ROM_FIXTURE_H
#define DLL_NES_TEST_INTEGRATION_VIDEO_ROM_FIXTURE_H

#include "../machine/rom_fixture_interface.h"
#include "lib/types/test_interface.h"

static inline void dll_nes_test_integration_emit(lib_u8 *program, lib_u32 *size, lib_u8 value)
{
    program[(*size)++] = value;
}

static inline void dll_nes_test_integration_load_store(lib_u8 *program, lib_u32 *size, lib_u8 value, lib_u16 address)
{
    dll_nes_test_integration_emit(program, size, 0xa9u); dll_nes_test_integration_emit(program, size, value);
    dll_nes_test_integration_emit(program, size, 0x8du); dll_nes_test_integration_emit(program, size, (lib_u8)address);
    dll_nes_test_integration_emit(program, size, (lib_u8)(address >> 8u));
}

static inline void dll_nes_test_integration_ppu_address(lib_u8 *program, lib_u32 *size, lib_u16 address)
{
    dll_nes_test_integration_load_store(program, size, (lib_u8)(address >> 8u), 0x2006u);
    dll_nes_test_integration_load_store(program, size, (lib_u8)address, 0x2006u);
}

static inline void dll_nes_test_integration_run_frame(dll_nes_machine_driver *driver)
{
    lib_u32 index;
    for (index = 0u; index < 64u; ++index) lib_test_assert(dll_nes_machine_driver_run(driver));
}

static inline void dll_nes_test_integration_run_fresh_frames(dll_nes_machine_driver *driver, lib_u32 count)
{
    const dll_nes_core_machine *machine = dll_nes_test_machine_driver_core(driver);
    lib_u32 frames = dll_nes_test_core_read_counters(machine).frames;
    const lib_u32 revision = frames + count;
    for (lib_u32 limit = 0u; frames < revision && limit < 256u; ++limit) {
        lib_test_assert(dll_nes_machine_driver_run(driver));
        frames = dll_nes_test_core_read_counters(machine).frames;
    }
    lib_test_assert(frames >= revision);
}

static inline lib_u32 dll_nes_test_integration_rgb_at(const kvm_types_window_frame_storage *frame, lib_u32 x, lib_u32 y)
{
    return frame->data.graphics->pixels[y * 256u + x];
}

#endif
