#ifndef MYNES_VIDEO_ROM_FIXTURE_H
#define MYNES_VIDEO_ROM_FIXTURE_H

#include "machine/driver.h"
#include "core/machine.h"
#include "lib/types/test.h"

static inline void emit(lib_u8 *program, lib_u32 *size, lib_u8 value)
{
    program[(*size)++] = value;
}

static inline void load_store(lib_u8 *program, lib_u32 *size, lib_u8 value, lib_u16 address)
{
    emit(program, size, 0xa9u); emit(program, size, value);
    emit(program, size, 0x8du); emit(program, size, (lib_u8)address);
    emit(program, size, (lib_u8)(address >> 8u));
}

static inline void ppu_address(lib_u8 *program, lib_u32 *size, lib_u16 address)
{
    load_store(program, size, (lib_u8)(address >> 8u), 0x2006u);
    load_store(program, size, (lib_u8)address, 0x2006u);
}

static inline void run_frame(machine_driver *driver)
{
    lib_u32 index;
    for (index = 0u; index < 64u; ++index) lib_test_assert(machine_driver_run(driver));
}

static inline void run_fresh_frames(machine_driver *driver, lib_u32 count)
{
    lib_u32 revision = driver->machine->ppu.frame_revision + count;
    lib_u32 limit;
    for (limit = 0u; driver->machine->ppu.frame_revision < revision && limit < 256u; ++limit)
        lib_test_assert(machine_driver_run(driver));
    lib_test_assert(driver->machine->ppu.frame_revision >= revision);
}

static inline lib_u32 rgb_at(const kvm_window_frame_storage *frame, lib_u32 x, lib_u32 y)
{
    return frame->data.graphics->pixels[y * 256u + x];
}

#endif
