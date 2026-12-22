#ifndef RUNVID_VBE_H
#define RUNVID_VBE_H

#include "lib/types/types_interface.h"

typedef struct runvid_mode {
    lib_u16 number, width, height, pitch;
    lib_u32 base;
} runvid_mode;

lib_u16 runvid_word(const lib_u8 *bytes);
lib_u32 runvid_dword(const lib_u8 *bytes);
int runvid_describe(runvid_mode *mode, lib_u16 number, const lib_u8 *info,
    lib_u16 version, lib_u32 capacity);

/* Unordered VBE modes. Return count for an empty inventory. */
lib_u32 runvid_fit(const runvid_mode *modes, lib_u32 count, lib_u32 width, lib_u32 height);

#endif
