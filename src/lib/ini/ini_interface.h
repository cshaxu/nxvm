#ifndef LIB_INI_INTERFACE_H
#define LIB_INI_INTERFACE_H

#include "lib/types/scalar_interface.h"

typedef enum lib_ini_kind {
    LIB_INI_END,
    LIB_INI_SECTION,
    LIB_INI_PAIR,
    LIB_INI_INVALID
} lib_ini_kind;

/* Fields borrow the mutable document. SECTION returns the name without
 * brackets. Only PAIR has a value, possibly empty. INVALID consumes one
 * malformed line. END clears both outputs. */
lib_ini_kind lib_ini_next(char **cursor, const char **out_key,
    const char **out_value);
char *lib_ini_trim(char *field);

#endif
