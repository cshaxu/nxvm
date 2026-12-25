#ifndef APP_MYRAIDENII_MACHINE_IMAGE_HASH_H
#define APP_MYRAIDENII_MACHINE_IMAGE_HASH_H

#include "lib/types/scalar_interface.h"

enum { APP_MYRAIDENII_MACHINE_IMAGE_SHA256_BYTES = 32u };

void app_myraidenii_machine_image_sha256(const lib_u8 *bytes, lib_size byte_count,
    lib_u8 out_digest[APP_MYRAIDENII_MACHINE_IMAGE_SHA256_BYTES]);

#endif
