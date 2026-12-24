#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "emulator/session/presentation_interface.h"
#include "lib/types/scalar_interface.h"

#define APP_CONFIG_PATH_CAPACITY 1024u

typedef struct app_startup_config {
    lib_u8 rom_path[APP_CONFIG_PATH_CAPACITY];
    kvm_types_session_selection display;
    lib_bool console_control;
} app_startup_config;

/* Consumes a mutable NUL-terminated buffer in place. Parses the contents of MyNes's fixed startup file.  This is public for
 * focused App tests; normal startup obtains the bytes from mynes.ini. */
lib_bool app_config_load_text(char *text,
    app_startup_config *out_config);
lib_bool app_config_parse(lib_i32 argc, char **argv, app_startup_config *out_config);

#endif
