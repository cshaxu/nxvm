#include "emulator/control/control_interface.h"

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
    char chunk[1024];
    lib_size used = 0u;
    char previous = '\0';
    for (; *text; previous = *text++) {
        /* Keep a complete UTF-8 scalar or one expanded CRLF in the same write. */
        if (used + 4u > sizeof(chunk) && ((lib_u8)*text & 0xc0u) != 0x80u) {
            lib_status status = lib_console_write_text(control->monitor, chunk, used);
            if (status != LIB_STATUS_OK) return status;
            used = 0u;
        }
        if (used == sizeof(chunk)) return LIB_STATUS_INVALID_ARGUMENT;
        if (*text == '\n' && previous != '\r') chunk[used++] = '\r';
        chunk[used++] = *text;
    }
    return used ? lib_console_write_text(control->monitor, chunk, used) : LIB_STATUS_OK;
}

lib_status emulator_control_request_line(emulator_control *control, lib_console_broker *broker)
{
    return lib_console_broker_request_cooked_line(broker, control->monitor);
}

lib_status emulator_control_cancel_line(emulator_control *control, lib_console_broker *broker,
    lib_bool *out_completed)
{
    return lib_console_broker_cancel_cooked_line(broker, control->monitor, out_completed);
}
