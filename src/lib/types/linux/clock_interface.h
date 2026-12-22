#ifndef LIB_TYPES_LINUX_CLOCK_H
#define LIB_TYPES_LINUX_CLOCK_H

#include <time.h>
#include "lib/types/linux/scalar_interface.h"

typedef struct timespec lib_linux_timespec;
#define lib_linux_clock_gettime clock_gettime
#define lib_linux_nanosleep nanosleep
#define LIB_LINUX_CLOCK_MONOTONIC CLOCK_MONOTONIC

#endif
