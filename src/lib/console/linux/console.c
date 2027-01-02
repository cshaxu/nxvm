#include "lib/console/backend_interface.h"

lib_bool lib_console_is_attached(void) { return LIB_FALSE; }
lib_bool lib_console_is_interactive_and_unshared(void) { return LIB_FALSE; }
void lib_console_wait_line(void) {}
void lib_console_request_focus(void) {}

lib_status lib_console_backend_create(lib_console_backend **out_backend)
{
    *out_backend = LIB_NULL;
    return LIB_STATUS_UNSUPPORTED;
}
lib_status lib_console_backend_destroy(lib_console_backend *backend)
{ return backend == LIB_NULL ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED; }
lib_status lib_console_backend_request_cooked_line(lib_console_backend *backend)
{ (void)backend; return LIB_STATUS_UNSUPPORTED; }
lib_status lib_console_backend_cancel_cooked_line(lib_console_backend *backend,
    lib_bool *out_completed)
{ (void)backend; if (out_completed != LIB_NULL) *out_completed = LIB_FALSE;
  return LIB_STATUS_UNSUPPORTED; }
lib_status lib_console_backend_prepare(lib_console_backend *backend,
    lib_console_mode mode)
{ (void)backend; (void)mode; return LIB_STATUS_UNSUPPORTED; }
lib_status lib_console_backend_activate(lib_console_backend *backend,
    lib_console *console, lib_console_mode mode, lib_u32 generation,
    lib_bool start_reader)
{ (void)backend; (void)console; (void)mode; (void)generation;
  (void)start_reader; return LIB_STATUS_UNSUPPORTED; }
lib_status lib_console_backend_deactivate(lib_console_backend *backend,
    lib_bool *out_cooked_request)
{ (void)backend; (void)out_cooked_request; return LIB_STATUS_UNSUPPORTED; }
void lib_console_backend_lock_output(lib_console_backend *backend)
{ (void)backend; }
void lib_console_backend_unlock_output(lib_console_backend *backend)
{ (void)backend; }
lib_status lib_console_backend_write_bound(void *context,
    lib_console *expected_console, lib_u32 expected_generation,
    const char *text, lib_size length)
{ (void)context; (void)expected_console; (void)expected_generation;
  (void)text; (void)length; return LIB_STATUS_UNSUPPORTED; }
lib_status lib_console_backend_write_text_frame_bound(void *context,
    lib_console *expected_console, lib_u32 expected_generation,
    const lib_console_text_frame *frame)
{ (void)context; (void)expected_console; (void)expected_generation;
  (void)frame; return LIB_STATUS_UNSUPPORTED; }
