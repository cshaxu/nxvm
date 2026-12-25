#ifndef APP_MYPC110_OPL2_H
#define APP_MYPC110_OPL2_H

#include "x86-core-base/machine/machine_interface.h"

enum {
    APP_MYPC110_OPL2_OFF,
    APP_MYPC110_OPL2_ATTACK,
    APP_MYPC110_OPL2_DECAY,
    APP_MYPC110_OPL2_SUSTAIN,
    APP_MYPC110_OPL2_RELEASE
};

typedef struct app_mypc110_opl2 {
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
} app_mypc110_opl2;

static inline lib_bool app_mypc110_opl2_channel_active(const app_mypc110_opl2 *device, lib_u8 channel)
{
    return device->envelope[channel][0] != APP_MYPC110_OPL2_OFF ||
        device->envelope[channel][1] != APP_MYPC110_OPL2_OFF;
}

void app_mypc110_opl2_reset(app_mypc110_opl2 *device);
void app_mypc110_opl2_render(app_mypc110_opl2 *device, lib_i16 *samples, lib_u32 count);
lib_status app_mypc110_opl2_install_routes(x86_core_base_machine_context *core, app_mypc110_opl2 *device);

#endif
