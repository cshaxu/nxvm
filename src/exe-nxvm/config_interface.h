#ifndef EXE_NXVM_CONFIG_INTERFACE_H
#define EXE_NXVM_CONFIG_INTERFACE_H

#include "exe-nxvm/nxvm_backend_interface.h"

#define EXE_NXVM_PATH_CAPACITY (3u * 32768u)
#define EXE_NXVM_PAIR_CAPACITY 512u

typedef struct exe_nxvm_config {
    nxvm_backend_request request;
    lib_i32 console_control, initial_full_screen; /* -1 means unspecified. */
    const char *backend;
    char *document;
    nxvm_backend_pair pairs[EXE_NXVM_PAIR_CAPACITY];
    char directory[EXE_NXVM_PATH_CAPACITY];
    char ini_path[EXE_NXVM_PATH_CAPACITY];
} exe_nxvm_config;

/* On success all fields borrow this record and its owned document.
 * Call lib_release(config->document) after launch or on any failure. */
lib_status exe_nxvm_config_load(exe_nxvm_config *config, lib_i32 argc, char **argv);

#endif
