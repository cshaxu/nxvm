#ifndef CONSOLE_BROKER_WIN32_BACKEND_H
#define CONSOLE_BROKER_WIN32_BACKEND_H

#include "lib/types/scalar_interface.h"
#include "lib/types/win32/input_interface.h"
#include "lib/types/win32/scalar_interface.h"
#include "lib/types/win32/sync_interface.h"
#include "lib/console/binding_interface.h"
#include "lib/console-broker/console_backend.h"
#include "lib/base/sync_interface.h"
#include "lib/base/input_adapter_interface.h"
#include "lib/types/win32/console_interface.h"

struct console_broker_backend {
    lib_win32_handle input;
    lib_win32_handle output;
    /* Stream output retains its native cells, scrollback and cursor while
     * frame output uses a separate screen buffer. Only output is active. */
    lib_win32_handle cooked_output;
    lib_win32_handle raw_output;
    lib_win32_console_screen_buffer_infoex cooked_display;
    lib_win32_console_screen_buffer_infoex raw_display;
    lib_bool output_ready;
    lib_win32_handle stop_event;
    lib_win32_handle reader;
    /* Written by reader, observed only after its completion. */
    lib_status reader_status;
    /* A cooked reader owns exactly one native line.  It clears this before
     * delivering that line, so host can safely rearm after the app consumes
     * it without confusing an in-flight line with a thread that is merely
     * returning from its callback. */
    volatile lib_win32_long cooked_line_pending;
    base_sync_mutex *output_lock;
    base_sync_mutex *transaction_lock;
    lib_win32_dword original_mode;
    lib_console *console;
    console_broker_mode mode;
    lib_u32 generation;
    base_keyboard_decoder keyboard;
    lib_u32 previous_palette[16u];
    lib_u16 previous_columns;
    lib_u16 previous_rows;
    lib_u16 coverage_rows;
    lib_u16 coverage_columns;
    lib_win32_char_info *cells;
    lib_size cell_count;
};

lib_status console_broker_start_reader(console_broker_backend *backend);
lib_status console_broker_retire_reader(console_broker_backend *backend);
lib_status console_broker_select_output(console_broker_backend *backend,
    lib_win32_handle output);

#endif
