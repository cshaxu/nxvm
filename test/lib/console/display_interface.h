#ifndef LIB_TEST_CONSOLE_DISPLAY_INTERFACE_H
#define LIB_TEST_CONSOLE_DISPLAY_INTERFACE_H

#include "lib/console/backend_interface.h"
#include "lib/base/sync_interface.h"

typedef enum test_display_slot { DISPLAY_BEFORE, DISPLAY_RAW, DISPLAY_AFTER } test_display_slot;
typedef struct test_display_probe {
    lib_u32 mutex_creates, fail_mutex, live_mutexes;
    lib_i32 fail_allocate, fail_select, fail_reader, fail_query, fail_restore;
    lib_i32 fail_resize, ignore_resize;
} test_display_probe;
extern test_display_probe display_probe;

lib_status test_display_create_mutex(base_sync_mutex **out);
void test_display_destroy_mutex(base_sync_mutex *mutex);
void test_display_prepare(lib_i16 columns, lib_i16 rows, lib_i32 scrolled);
void test_display_origin(lib_console_backend *backend);
void test_display_repair(lib_console_backend *backend, const lib_console_text_frame *frame,
    lib_i32 round, lib_bool resize_fault);
void test_display_check_frame(lib_console_backend *backend, const lib_console_text_frame *frame);
void test_display_check_extent(lib_console_backend *backend, lib_i16 columns, lib_i16 rows, lib_i32 round);
void test_display_arm(void);
void test_display_read(lib_console_backend *backend);
void test_display_shutdown(void);
void test_display_submit(lib_console_backend *backend, lib_u16 unit);
void test_display_begin_input(lib_console_backend *backend, lib_console *old);
void test_display_end_input(lib_console_backend *backend, lib_console *old);
void test_display_open(void);
lib_u32 test_display_handle_count(void);
void test_display_history(lib_console_backend *backend);
void test_display_save(test_display_slot slot);
void test_display_expect(test_display_slot slot);
void test_display_fit(lib_console_text_frame *frame);
void test_display_check_raw(lib_bool hidden);
void test_display_check_stream(void);
void test_display_check_clear(lib_i16 old_columns, lib_i16 old_rows);

#endif
