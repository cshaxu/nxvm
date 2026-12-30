#ifndef APP_HOST_CONFIG_INTERFACE_H
#define APP_HOST_CONFIG_INTERFACE_H

#include "nxvm_backend_interface.h"

#define APP_HOST_PATH_CAPACITY (3u * 32768u)
#define APP_HOST_PAIR_CAPACITY 512u

typedef struct app_host_config {
    nxvm_backend_request request;
    const char *backend;
    char *document;
    nxvm_backend_pair pairs[APP_HOST_PAIR_CAPACITY];
    char directory[APP_HOST_PATH_CAPACITY];
    char ini_path[APP_HOST_PATH_CAPACITY];
} app_host_config;

/* On success all fields borrow this record and its owned document.
 * Call lib_release(config->document) after launch or on any failure. */
lib_status app_host_config_load(app_host_config *config, lib_i32 argc, char **argv);

#endif
