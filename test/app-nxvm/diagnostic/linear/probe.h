#ifndef NXVM_LINEAR_PROBE_H
#define NXVM_LINEAR_PROBE_H

#include "surface.h"
#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"

x86_core_base_machine_executor_config probe_config(void);
void probe_collect(linear_surface *surface, lib_bool mapped);
void probe_window(linear_surface *surface);
void probe_matrix(linear_surface *surface);

#endif
