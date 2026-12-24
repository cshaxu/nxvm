#ifndef LIB_BASE_SHA256_INTERFACE_H
#define LIB_BASE_SHA256_INTERFACE_H

#include "lib/types/scalar_interface.h"

enum { LIB_BASE_SHA256_BYTES = 32 };
typedef struct lib_base_sha256 lib_base_sha256;

/* Supply a writable slot. Failure clears it. Success gives the caller
 * one independent stream. Finish consumes it even on error.
 * Pass a null digest to abandon an incomplete stream. */
lib_status lib_base_sha256_create(lib_base_sha256 **out_hash);
lib_status lib_base_sha256_update(lib_base_sha256 *hash, const lib_u8 *bytes, lib_size count);
lib_status lib_base_sha256_finish(lib_base_sha256 *hash, lib_u8 out_digest[LIB_BASE_SHA256_BYTES]);

#endif
