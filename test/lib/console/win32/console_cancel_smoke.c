#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_console_interface.h"
#include "lib/types/os_sync_interface.h"
#include "lib/console/binding_interface.h"
#include "../../fixtures/lifetime_interface.h"

static lib_win32_handle lib_console_win32_test_entered, lib_console_win32_test_finish_read, lib_console_win32_test_delivered;
static lib_u32 lib_console_win32_test_lines, lib_console_win32_test_flushes, lib_console_win32_test_fragments;
static lib_bool lib_console_win32_test_fail_flush, lib_console_win32_test_split_line;
enum { LIB_CONSOLE_WIN32_TEST_STOP_FAILED = 1, LIB_CONSOLE_WIN32_TEST_WAKE_FAILED, LIB_CONSOLE_WIN32_TEST_WAKE_SHORT, LIB_CONSOLE_WIN32_TEST_JOIN_FAILED };
static lib_u32 lib_console_win32_test_injected;
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_read_line(lib_win32_handle h, lib_win32_lpvoid bytes, lib_win32_dword capacity, lib_win32_lpdword count, lib_win32_lpvoid p)
{
    (void)h; (void)p;
    lib_test_assert(capacity >= 9);
    lib_win32_set_event(lib_console_win32_test_entered);
    lib_test_assert(lib_win32_wait_for_single_object(lib_console_win32_test_finish_read, 5000) == LIB_WIN32_WAIT_OBJECT_0);
    if (lib_console_win32_test_split_line && lib_console_win32_test_fragments++ == 0u) {
        lib_win32_wchar *text = bytes;
        for (lib_win32_dword i = 0u; i < capacity; ++i) text[i] = L'x';
        *count = capacity;
    } else {
        lib_memory_copy(bytes, L"partial\r\n", 9u * sizeof(lib_win32_wchar)); *count = 9;
    }
    return LIB_WIN32_TRUE;
}
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_wake_read(lib_win32_handle h, const lib_win32_input_record *r, lib_win32_dword n, lib_win32_lpdword written)
{
    (void)h;
    lib_test_assert(n == 1u && r->EventType == LIB_WIN32_KEY_EVENT);
    lib_test_assert(r->Event.KeyEvent.bKeyDown && r->Event.KeyEvent.uChar.AsciiChar == '\r');
    /* Isolate the return value from the count, which is invalid on failure. */
    *written = n;
    if (lib_fixtures_test_lifetime_fault == LIB_CONSOLE_WIN32_TEST_WAKE_FAILED) {
        lib_console_win32_test_injected = LIB_CONSOLE_WIN32_TEST_WAKE_FAILED;
        return LIB_WIN32_FALSE;
    }
    if (lib_fixtures_test_lifetime_fault == LIB_CONSOLE_WIN32_TEST_WAKE_SHORT) {
        lib_console_win32_test_injected = LIB_CONSOLE_WIN32_TEST_WAKE_SHORT;
        *written = 0;
        return LIB_WIN32_TRUE;
    }
    /* Hold the worker in read_line until the failed join terminates the child. */
    return lib_fixtures_test_lifetime_fault == LIB_CONSOLE_WIN32_TEST_JOIN_FAILED || lib_win32_set_event(lib_console_win32_test_finish_read);
}
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_signal_stop(lib_win32_handle event)
{
    if (lib_fixtures_test_lifetime_fault != LIB_CONSOLE_WIN32_TEST_STOP_FAILED) return lib_win32_set_event(event);
    lib_console_win32_test_injected = LIB_CONSOLE_WIN32_TEST_STOP_FAILED;
    return LIB_WIN32_FALSE;
}
static lib_win32_dword LIB_WIN32_WINAPI lib_console_win32_test_wait_reader(lib_win32_handle handle, lib_win32_dword timeout)
{
    if (timeout && lib_fixtures_test_lifetime_fault) {
        /* Failed stop or wake must poll, never block. */
        lib_test_assert(lib_fixtures_test_lifetime_fault == LIB_CONSOLE_WIN32_TEST_JOIN_FAILED && timeout != LIB_WIN32_INFINITE);
        lib_console_win32_test_injected = LIB_CONSOLE_WIN32_TEST_JOIN_FAILED;
        return LIB_WIN32_WAIT_FAILED;
    }
    return lib_win32_wait_for_single_object(handle, timeout);
}
static void lib_console_win32_test_reader_exit(lib_i32 status)
{
    lib_test_assert(lib_console_win32_test_injected && lib_console_win32_test_injected == lib_fixtures_test_lifetime_fault);
    lib_fixtures_test_fatal_exit(status);
}
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_flush(lib_win32_handle h)
{
    (void)h;
    ++lib_console_win32_test_flushes;
    return lib_console_win32_test_fail_flush ? LIB_WIN32_FALSE : LIB_WIN32_TRUE;
}
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_set_mode(lib_win32_handle h, lib_win32_dword m) { (void)h; (void)m; return LIB_WIN32_TRUE; }
static lib_win32_dword LIB_WIN32_WINAPI lib_console_win32_test_exited_reader(void *context)
{ (void)context; return 0u; }
#undef lib_win32_read_console_w
#define lib_win32_read_console_w lib_console_win32_test_read_line
#undef lib_win32_write_console_input_a
#define lib_win32_write_console_input_a lib_console_win32_test_wake_read
#undef lib_win32_flush_console_input_buffer
#define lib_win32_flush_console_input_buffer lib_console_win32_test_flush
#undef lib_win32_set_console_mode
#define lib_win32_set_console_mode lib_console_win32_test_set_mode
#undef lib_win32_set_event
#define lib_win32_set_event lib_console_win32_test_signal_stop
#undef lib_win32_wait_for_single_object
#define lib_win32_wait_for_single_object lib_console_win32_test_wait_reader
#undef lib_process_exit_immediate
#define lib_process_exit_immediate lib_console_win32_test_reader_exit
#include "lib/console/win32/reader.c"
#include "lib/console/win32/console.c"

static void lib_console_win32_test_receive(void *p, const lib_console_event *e)
{
    (void)p;
    lib_test_assert(e->kind == LIB_CONSOLE_EVENT_COOKED_LINE);
    lib_test_assert(lib_text_compare(e->value.line.text, "partial") == 0);
    ++lib_console_win32_test_lines;
    lib_win32_set_event(lib_console_win32_test_delivered);
}
int main(int argc, char **argv)
{
    lib_console_backend b = {0};
    lib_bool completed;
    if (argc > 1) lib_test_assert(lib_test_at_exit(lib_fixtures_test_unexpected_cleanup) == 0);
    lib_console_win32_test_entered = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    lib_console_win32_test_finish_read = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    lib_console_win32_test_delivered = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    b.stop_event = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    lib_test_assert(lib_console_win32_test_entered && lib_console_win32_test_finish_read && lib_console_win32_test_delivered && b.stop_event);
    b.mode = LIB_CONSOLE_COOKED_LINES; b.generation = 1;
    lib_test_assert(lib_console_create(&b.console) == 0);
    lib_console_set_generation(b.console, 1);
    lib_console_set_event_sink(b.console, lib_console_win32_test_receive, LIB_NULL);
    /* Real worker is inside read. Cancellation joins it; its fragment cannot
     * become a command and a second read starts only after the join. */
    lib_console_win32_test_split_line = LIB_TRUE;
    lib_test_assert(lib_console_backend_request_cooked_line(&b) == 0);
    lib_test_assert(lib_win32_wait_for_single_object(lib_console_win32_test_entered, 5000) == LIB_WIN32_WAIT_OBJECT_0);
    lib_test_assert(lib_console_backend_cancel_cooked_line(&b, &completed) == 0);
    lib_test_assert(!completed && !b.reader && !b.cooked_line_pending && lib_console_win32_test_lines == 0 && lib_console_win32_test_flushes == 1);
    lib_test_assert(lib_console_win32_test_fragments == 2u);
    lib_console_win32_test_split_line = LIB_FALSE;
    lib_test_assert(lib_win32_wait_for_single_object(b.stop_event, 0) == LIB_WIN32_WAIT_TIMEOUT);
    lib_win32_reset_event(lib_console_win32_test_entered); lib_win32_reset_event(lib_console_win32_test_finish_read);
    lib_test_assert(lib_console_backend_request_cooked_line(&b) == 0);
    lib_test_assert(lib_win32_wait_for_single_object(lib_console_win32_test_entered, 5000) == LIB_WIN32_WAIT_OBJECT_0);
    /* A complete event wins the race. It remains consumable; cancellation and
     * another notification cannot turn it into an abandoned fragment. */
    lib_win32_set_event(lib_console_win32_test_finish_read);
    lib_test_assert(lib_win32_wait_for_single_object(lib_console_win32_test_delivered, 5000) == LIB_WIN32_WAIT_OBJECT_0);
    lib_test_assert(lib_console_backend_cancel_cooked_line(&b, &completed) == 0 && completed);
    lib_test_assert(!b.reader && lib_console_win32_test_lines == 1 && lib_console_win32_test_flushes == 2);
    lib_test_assert(lib_console_backend_cancel_cooked_line(&b, &completed) == 0 && completed);
    /* An unquiesced reader cannot return to an owner releasing its context. */
    lib_win32_reset_event(lib_console_win32_test_entered); lib_win32_reset_event(lib_console_win32_test_finish_read);
    lib_test_assert(lib_console_backend_request_cooked_line(&b) == 0);
    lib_test_assert(lib_win32_wait_for_single_object(lib_console_win32_test_entered, 5000) == LIB_WIN32_WAIT_OBJECT_0);
    if (argc > 1) lib_fixtures_test_lifetime_fault = (lib_u32)(argv[1][0] - '0');
    lib_test_assert(lib_console_backend_cancel_cooked_line(&b, &completed) == LIB_STATUS_OK);
    lib_test_assert(!b.reader && lib_console_win32_test_lines == 1 && lib_console_win32_test_flushes == 3);
    /* A completed reader's I/O failure must not strand its thread handle. */
    b.reader = lib_win32_create_thread(LIB_NULL, 0u, lib_console_win32_test_exited_reader, LIB_NULL, 0u, LIB_NULL);
    lib_test_assert(b.reader && lib_win32_wait_for_single_object(b.reader, 5000u) == LIB_WIN32_WAIT_OBJECT_0);
    b.reader_status = LIB_STATUS_UNSUPPORTED;
    lib_test_assert(lib_console_win32_retire_reader(&b) == LIB_STATUS_UNSUPPORTED && !b.reader);
    lib_console_release(b.console);
    /* A post-join error reports failure but still completes safe cleanup. */
    lib_console_win32_test_fail_flush = LIB_TRUE;
    lib_test_assert(lib_console_backend_deactivate(&b, LIB_NULL) == LIB_STATUS_IO_ERROR);
    lib_test_assert(b.stop_event == LIB_NULL && b.generation == 0u && lib_console_win32_test_flushes == 4);
    lib_win32_close_handle(lib_console_win32_test_entered); lib_win32_close_handle(lib_console_win32_test_finish_read); lib_win32_close_handle(lib_console_win32_test_delivered);
    return 0;
}
