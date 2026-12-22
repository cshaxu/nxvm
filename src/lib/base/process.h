#ifndef LIB_BASE_PROCESS_H
#define LIB_BASE_PROCESS_H

#include "lib/types/scalar_interface.h"

/* Implemented once by the selected host platform source. */
lib_status base_process_platform_executable_directory(char *output, lib_size capacity);

#endif
