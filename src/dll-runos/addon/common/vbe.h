#ifndef DLL_RUNOS_ADDON_COMMON_VBE_H
#define DLL_RUNOS_ADDON_COMMON_VBE_H

#include "lib/types/scalar_interface.h"

typedef struct dll_runos_addon_common_mode {
    lib_u16 number, width, height, pitch;
    lib_u32 base;
} dll_runos_addon_common_mode;

lib_u16 dll_runos_addon_common_word(const lib_u8 *bytes);
lib_u32 dll_runos_addon_common_dword(const lib_u8 *bytes);
int dll_runos_addon_common_describe(dll_runos_addon_common_mode *mode, lib_u16 number, const lib_u8 *info,
    lib_u16 version, lib_u32 capacity);

lib_u32 dll_runos_addon_common_size(lib_u32 viewport);

#endif
