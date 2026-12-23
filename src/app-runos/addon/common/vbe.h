#ifndef RUNVBE_VBE_H
#define RUNVBE_VBE_H

#include "lib/types/scalar_interface.h"

typedef struct runvbe_mode {
    lib_u16 number, width, height, pitch;
    lib_u32 base;
} runvbe_mode;

lib_u16 runvbe_word(const lib_u8 *bytes);
lib_u32 runvbe_dword(const lib_u8 *bytes);
int runvbe_describe(runvbe_mode *mode, lib_u16 number, const lib_u8 *info,
    lib_u16 version, lib_u32 capacity);

lib_u32 runvbe_size(lib_u32 viewport);

#endif
