#ifndef LIB_BASE_PROCESS_INTERFACE_H
#define LIB_BASE_PROCESS_INTERFACE_H

#include "lib/types/scalar_interface.h"

/* Copies the current executable's containing directory as NUL-terminated UTF-8,
 * without a trailing separator except for a filesystem root. Capacity is bytes
 * including NUL and must accommodate the full executable path. Insufficient
 * capacity returns LIMIT_EXCEEDED; an unrepresentable native name is UNSUPPORTED.
 * POSIX non-UTF-8 filenames are not supported. Use the output only on success. */
lib_status lib_base_process_executable_directory(char *out_directory, lib_size capacity);

/* Adjacent writes the executable-adjacent name into path without reading
 * its old contents. The exported ABI keeps path and capacity first.
 * Input strings are NUL-terminated UTF-8 and separate from the output.
 * Resolve operates in place on a path already fitting capacity. Empty and
 * rooted names pass through. Both separator styles are accepted. */
lib_status lib_base_process_adjacent(char *path, lib_size capacity, const char *name);
lib_bool lib_base_process_resolve(char *path, lib_size capacity, const char *anchor);

/* A nonempty stem and the native shared module suffix. Callers own path policy. */
lib_bool lib_base_process_module_name(const char *name);

/* Load a trusted absolute UTF-8 path and keep it resident until exit.
 * A successful load with no matching export yields a null entry. */
typedef void (*lib_base_process_entry)(void);
lib_status lib_base_process_module(const char *path, const char *symbol,
    lib_base_process_entry *out_entry, lib_u32 *out_error);

#endif
