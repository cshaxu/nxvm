#ifndef RUNVID_VBE_H
#define RUNVID_VBE_H

#include "lib/types/scalar_interface.h"

typedef struct runvid_mode {
    lib_u16 number, width, height, pitch;
    lib_u32 base;
} runvid_mode;

lib_u16 runvid_word(const lib_u8 *bytes);
lib_u32 runvid_dword(const lib_u8 *bytes);
int runvid_describe(runvid_mode *mode, lib_u16 number, const lib_u8 *info,
    lib_u16 version, lib_u32 capacity);

lib_u32 runvid_size(lib_u32 viewport);

#endif
