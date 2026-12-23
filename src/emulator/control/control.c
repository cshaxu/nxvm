#include "emulator/control/control_interface.h"
#include "lib/types/text_interface.h"

lib_status emulator_control_initialize(emulator_control *control, lib_console_event_sink sink,
    void *context)
{
    lib_status status = lib_console_create(&control->monitor);
    if (status == LIB_STATUS_OK) lib_console_set_event_sink(control->monitor, sink, context);
    return status;
}

void emulator_control_dispose(emulator_control *control)
{
    lib_console_set_event_sink(control->monitor, LIB_NULL, LIB_NULL);
    lib_console_release(control->monitor);
}

lib_status emulator_control_write(emulator_control *control, const char *text)
{
    return lib_console_write_text(control->monitor, text, lib_text_length(text));
}

lib_status emulator_control_request_line(emulator_control *control)
{
    return console_broker_request_cooked_line(control->broker, control->monitor);
}

lib_status emulator_control_cancel_line(emulator_control *control, lib_bool *out_completed)
{
    return console_broker_cancel_cooked_line(control->broker, control->monitor, out_completed);
}
