#ifndef MYOB300_CARD_IMAGE_H
#define MYOB300_CARD_IMAGE_H

#include "lib/types/scalar_interface.h"

#define MYOB300_CARD_BOOT_BYTES 0x800000u
#define MYOB300_SYSTEM_CARD_BYTES 0x1000000u

typedef struct myob300_card_image {
    const lib_u8 *data;
    lib_size bytes;
} myob300_card_image;

#endif
