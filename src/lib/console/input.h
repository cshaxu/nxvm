#ifndef LIB_CONSOLE_INPUT_H
#define LIB_CONSOLE_INPUT_H

#include "lib/console/backend_interface.h"

/* Native reads can split a line arbitrarily. Keep draining to LF even
 * after rejection so the next request starts on a line boundary. */
typedef struct lib_console_input_line {
    lib_u16 units[LIB_CONSOLE_LINE_CAPACITY];
    lib_u32 count;
    lib_bool rejected;
} lib_console_input_line;

lib_bool lib_console_append_line(lib_console_input_line *line,
    const lib_u16 *units, lib_u32 count);
lib_status lib_console_finish_line(lib_console *console, lib_u32 generation,
    lib_console_event *event, lib_bool rejected);
lib_status lib_console_key(lib_console *console, lib_u32 generation,
    const lib_key_record *key);
lib_status lib_console_mouse(lib_console *console, lib_u32 generation,
    lib_console_raw_mouse mouse);
lib_status lib_console_reset(lib_console *console, lib_u32 generation);
void lib_console_redraw(lib_console *console, lib_u32 generation);
void lib_console_failure(lib_console *console, lib_u32 generation);

#endif
