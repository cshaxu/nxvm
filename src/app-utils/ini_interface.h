#ifndef APP_UTILS_INI_INTERFACE_H
#define APP_UTILS_INI_INTERFACE_H

#include "lib/types/scalar_interface.h"

/* Advance a mutable NUL-terminated document. The returned fields borrow it.
 * A line without '=' has a null value, leaving section syntax to the caller.
 * Empty values point to an empty string. Only paired outer quotes are removed. */
lib_bool app_utils_ini_next(char **cursor, const char **out_key, const char **out_value);

#endif
