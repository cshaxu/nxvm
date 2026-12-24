#ifndef EMULATOR_CONTROL_INTERFACE_H
#define EMULATOR_CONTROL_INTERFACE_H

#include "lib/console-broker/console_interface.h"

/* Control borrows the Broker from Session and owns the cooked logical Console. */
typedef struct emulator_control {
    lib_console *monitor;
} emulator_control;

lib_status emulator_control_initialize(emulator_control *control, lib_console_event_sink sink,
    void *context);
void emulator_control_dispose(emulator_control *control);
/* The borrowed binding remains valid until dispose. */
static inline lib_console *emulator_control_console(const emulator_control *control)
{ return control->monitor; }

lib_status emulator_control_write(emulator_control *control, const char *text);
lib_status emulator_control_request_line(emulator_control *control, lib_console_broker *broker);
lib_status emulator_control_cancel_line(emulator_control *control, lib_console_broker *broker,
    lib_bool *out_completed);

#endif
