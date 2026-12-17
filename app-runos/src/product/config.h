#ifndef RUNOS_PRODUCT_CONFIG_H
#define RUNOS_PRODUCT_CONFIG_H

#include "lib/types/types_interface.h"

/* Startup only. Empty UTF-8 output on success selects diskless boot. */
lib_status runos_config_disk(char *path, lib_size capacity);

#endif
