#ifndef APP_UTILS_INI_INTERFACE_H
#define APP_UTILS_INI_INTERFACE_H

#include "lib/types/scalar_interface.h"

typedef enum app_utils_ini_kind {
    APP_UTILS_INI_END,
    APP_UTILS_INI_SECTION,
    APP_UTILS_INI_PAIR,
    APP_UTILS_INI_INVALID
} app_utils_ini_kind;

/* Fields borrow the mutable document. SECTION returns the name without
 * brackets. Only PAIR has a value, possibly empty. INVALID consumes one
 * malformed line. END clears both outputs. */
app_utils_ini_kind app_utils_ini_next(char **cursor, const char **out_key,
    const char **out_value);
char *app_utils_ini_trim(char *field);

#endif
