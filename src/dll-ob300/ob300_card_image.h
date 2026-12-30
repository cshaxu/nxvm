#ifndef DLL_OB300_CARD_IMAGE_H
#define DLL_OB300_CARD_IMAGE_H

#include "lib/types/scalar_interface.h"

#define DLL_OB300_CARD_BOOT_BYTES 0x800000u
#define DLL_OB300_SYSTEM_CARD_BYTES 0x1000000u

typedef struct dll_ob300_card_image {
    const lib_u8 *data;
    lib_size bytes;
} dll_ob300_card_image;

#endif
