#ifndef LIB_TYPES_PROCESS_INTERFACE_H
#define LIB_TYPES_PROCESS_INTERFACE_H

#include <stdlib.h>

/* Immediate process termination: no atexit callbacks or ordinary cleanup. */
#define lib_process_exit_immediate _Exit

#endif
