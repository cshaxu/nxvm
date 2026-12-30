#ifndef DLL_RAIDENII_MACHINE_IMAGE_HASH_H
#define DLL_RAIDENII_MACHINE_IMAGE_HASH_H

#include "lib/types/scalar_interface.h"

enum { DLL_RAIDENII_MACHINE_IMAGE_SHA256_BYTES = 32u };

void dll_raidenii_machine_image_sha256(const lib_u8 *bytes, lib_size byte_count,
    lib_u8 out_digest[DLL_RAIDENII_MACHINE_IMAGE_SHA256_BYTES]);

#endif
