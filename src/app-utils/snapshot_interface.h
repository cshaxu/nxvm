#ifndef APP_UTILS_SNAPSHOT_INTERFACE_H
#define APP_UTILS_SNAPSHOT_INTERFACE_H

#include "emulator/machine/machine_interface.h"

/* Synchronous Machine state streams. The caller owns the machine and UTF-8
 * path. Save truncates at the first nonempty write. A later failure may leave
 * a partial file. Both operations report close failure after successful I/O. */
lib_status app_utils_snapshot_save(emulator_machine *machine, const char *path);
lib_status app_utils_snapshot_load(emulator_machine *machine, const char *path);

#endif
