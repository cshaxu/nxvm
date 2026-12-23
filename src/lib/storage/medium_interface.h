#ifndef LIB_STORAGE_MEDIUM_INTERFACE_H
#define LIB_STORAGE_MEDIUM_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include "lib/base/sha256_interface.h"

/* File paths use NUL-terminated UTF-8, including on POSIX (non-UTF-8 names are
 * unsupported). Malformed UTF-8 is INVALID_ARGUMENT. Medium bytes are binary. */

typedef enum lib_storage_medium_mode {
    LIB_STORAGE_MEDIUM_DIRECT,
    LIB_STORAGE_MEDIUM_READONLY,
    LIB_STORAGE_MEDIUM_OVERLAY
} lib_storage_medium_mode;

typedef struct lib_storage_medium lib_storage_medium;

/* A medium is one exclusive byte-addressed lease. DIRECT and READONLY retain
 * their opened backing file; OVERLAY retains its readonly base and sparse
 * 4-KiB dirty pages. */
lib_status lib_storage_medium_open(const char *path, lib_storage_medium_mode mode,
    lib_storage_medium **out_medium);
lib_status lib_storage_medium_create_overlay(const void *bytes, lib_size byte_count,
    lib_storage_medium **out_medium);
lib_status lib_storage_medium_create_zero_overlay(lib_size byte_count,
    lib_storage_medium **out_medium);
/* Require a valid owner slot. An empty slot succeeds. Clear *medium even
 * when final file close reports failure. */
lib_status lib_storage_medium_destroy(lib_storage_medium **medium);

/* Hash the backing bytes, excluding overlay changes. An optional visitor
 * receives only differing 4 KiB pages in order, clipped to the medium end.
 * Bytes are borrowed for the call. Do not mutate the medium from visit. */
typedef lib_status (*lib_storage_changed_page)(void *context, lib_size offset,
    const lib_u8 *bytes, lib_size count);
lib_status lib_storage_medium_base_sha256(const lib_storage_medium *medium,
    lib_storage_changed_page visit, void *context, lib_u8 out_digest[BASE_SHA256_BYTES]);

lib_size lib_storage_medium_byte_count(const lib_storage_medium *medium);
lib_status lib_storage_medium_read_at(const lib_storage_medium *medium,
    lib_size offset, lib_size byte_count, void *out_bytes);
/* In-range empty writes and fills succeed on every mode without I/O.
 * A nonempty direct write flushes only after a successful transfer. */
lib_status lib_storage_medium_write_at(lib_storage_medium *medium,
    lib_size offset, const void *bytes, lib_size byte_count);
/* Nonempty DIRECT fills flush once, including after partial failure.
 * The first write error takes precedence; failure does not roll back writes.
 * Empty fills do no I/O. Flush is not an OS power-loss durability guarantee. */
lib_status lib_storage_medium_fill_at(lib_storage_medium *medium,
    lib_size offset, lib_size byte_count, lib_u8 value);

/* Replacement is the sole generic transfer of a live medium lease. */
lib_status lib_storage_medium_replace(lib_storage_medium **lease,
    lib_storage_medium *replacement, lib_storage_medium **out_retired);

#endif
