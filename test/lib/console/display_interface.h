#ifndef LIB_CONSOLE_TEST_DISPLAY_INTERFACE_H
#define LIB_CONSOLE_TEST_DISPLAY_INTERFACE_H

#include "lib/console/backend_interface.h"
#include "lib/base/sync_interface.h"

typedef enum lib_console_test_display_slot { LIB_CONSOLE_TEST_DISPLAY_BEFORE, LIB_CONSOLE_TEST_DISPLAY_RAW, LIB_CONSOLE_TEST_DISPLAY_AFTER } lib_console_test_display_slot;
typedef struct lib_console_test_display_probe_state {
    lib_u32 mutex_creates, fail_mutex, live_mutexes;
    lib_i32 fail_allocate, fail_select, fail_reader, fail_query, fail_restore;
    lib_i32 fail_resize, ignore_resize;
} lib_console_test_display_probe_state;
extern lib_console_test_display_probe_state lib_console_test_display_probe;

lib_status lib_console_test_display_create_mutex(lib_base_sync_mutex **out_mutex);
void lib_console_test_display_destroy_mutex(lib_base_sync_mutex *mutex);
void lib_console_test_display_prepare(lib_i16 columns, lib_i16 rows, lib_i32 scrolled);
void lib_console_test_display_origin(lib_console_backend *backend);
void lib_console_test_display_repair(lib_console_backend *backend, const lib_console_text_frame *frame,
    lib_i32 round, lib_bool resize_fault);
void lib_console_test_display_check_frame(lib_console_backend *backend, const lib_console_text_frame *frame);
void lib_console_test_display_check_extent(lib_console_backend *backend, lib_i16 columns, lib_i16 rows, lib_i32 round);
void lib_console_test_display_arm(void);
void lib_console_test_display_read(lib_console_backend *backend);
void lib_console_test_display_shutdown(void);
void lib_console_test_display_submit(lib_console_backend *backend, lib_u16 unit);
void lib_console_test_display_begin_input(lib_console_backend *backend, lib_console *old);
void lib_console_test_display_end_input(lib_console_backend *backend, lib_console *old);
void lib_console_test_display_open(void);
lib_u32 lib_console_test_display_handle_count(void);
void lib_console_test_display_history(lib_console_backend *backend);
void lib_console_test_display_save(lib_console_test_display_slot slot);
void lib_console_test_display_expect(lib_console_test_display_slot slot);
void lib_console_test_display_fit(lib_console_text_frame *frame);
void lib_console_test_display_check_raw(lib_bool hidden);
void lib_console_test_display_check_stream(void);
void lib_console_test_display_check_clear(lib_i16 old_columns, lib_i16 old_rows);

#endif
