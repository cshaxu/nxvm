#ifndef APP_MYPC110_CMOS_H
#define APP_MYPC110_CMOS_H

#include "nxvm-machine/runtime/machine_interface.h"

/* The executable links one immutable persistence policy. Never migrate
 * guest-owned configuration between execution profiles implicitly. */
extern const char app_mypc110_cmos_name[];

lib_status app_mypc110_cmos_load(const char *path, lib_u8 *image, lib_bool *present);
lib_status app_mypc110_cmos_save(const char *path, nxvm_machine_runtime_instance *machine);
lib_status app_mypc110_cmos_save_image(const char *path, const lib_u8 *image);

#endif
