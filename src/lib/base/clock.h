#ifndef LIB_BASE_CLOCK_H
#define LIB_BASE_CLOCK_H

#include "lib/types/scalar_interface.h"

/* Both outputs are required. Success supplies a positive frequency. */
lib_status base_clock_platform_counter(lib_u64 *out_units,
    lib_u64 *out_units_per_second);

#endif
