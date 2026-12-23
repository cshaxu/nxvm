#ifndef LIB_BASE_SHA256_INTERFACE_H
#define LIB_BASE_SHA256_INTERFACE_H

#include "lib/types/scalar_interface.h"

enum { BASE_SHA256_BYTES = 32 };
typedef struct base_sha256 base_sha256;

/* Supply a writable slot. Failure clears it. Success gives the caller
 * one independent stream. Finish consumes it even on error.
 * Pass a null digest to abandon an incomplete stream. */
lib_status base_sha256_create(base_sha256 **out_hash);
lib_status base_sha256_update(base_sha256 *hash, const lib_u8 *bytes, lib_size count);
lib_status base_sha256_finish(base_sha256 *hash, lib_u8 out_digest[BASE_SHA256_BYTES]);

#endif
