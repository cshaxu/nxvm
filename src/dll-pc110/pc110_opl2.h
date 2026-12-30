#ifndef DLL_PC110_OPL2_H
#define DLL_PC110_OPL2_H

#include "x86-core-base/machine/machine_interface.h"

enum {
    DLL_PC110_OPL2_OFF,
    DLL_PC110_OPL2_ATTACK,
    DLL_PC110_OPL2_DECAY,
    DLL_PC110_OPL2_SUSTAIN,
    DLL_PC110_OPL2_RELEASE
};

typedef struct dll_pc110_opl2 {
    x86_core_base_machine_context *core;
    void *output_context;
    lib_status (*before_write)(void *context, lib_u64 tick);
    lib_u64 deadline[2];
    lib_u8 registers[256];
    lib_u8 address;
    lib_u8 control;
    lib_u8 overflow;
    lib_u32 phase[9][2];
    double level[9][2];
    double feedback[9];
    lib_u8 envelope[9][2];
} dll_pc110_opl2;

static inline lib_bool dll_pc110_opl2_channel_active(const dll_pc110_opl2 *device, lib_u8 channel)
{
    return device->envelope[channel][0] != DLL_PC110_OPL2_OFF ||
        device->envelope[channel][1] != DLL_PC110_OPL2_OFF;
}

void dll_pc110_opl2_reset(dll_pc110_opl2 *device);
void dll_pc110_opl2_render(dll_pc110_opl2 *device, lib_i16 *samples, lib_u32 count);
lib_status dll_pc110_opl2_install_routes(x86_core_base_machine_context *core, dll_pc110_opl2 *device);

#endif
