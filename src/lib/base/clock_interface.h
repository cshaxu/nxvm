#ifndef LIB_BASE_CLOCK_INTERFACE_H
#define LIB_BASE_CLOCK_INTERFACE_H

#include "lib/types/scalar_interface.h"

/* Both operations require writable outputs and report only host monotonic time. */
lib_status lib_base_clock_monotonic_counter(lib_u64 *out_units,
    lib_u64 *out_units_per_second);
lib_status lib_base_clock_milliseconds(lib_u64 *out_milliseconds);

#endif
