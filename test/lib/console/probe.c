#include "lib/types/atomic_interface.h"
#include "lib/types/memory_interface.h"
#include "probe_interface.h"
#include "lib/console/backend_interface.h"
#include "lib/types/test_interface.h"
#include "../base/sync_probe_interface.h"
#include "lib/console/console.c"

/* Exercise real binding, ownership and output validation without a native reader. */
struct lib_console_backend { lib_console *console; lib_u32 generation; };
static lib_console_backend lib_console_test_backend;
lib_console_test_probe_state lib_console_test_probe;

void lib_console_test_fail_next_create(void)
{
    lib_base_test_sync.fail_mutex_at = lib_base_test_sync.mutex_ordinal + 1u;
    lib_base_test_sync.mutex_failure = LIB_STATUS_IO_ERROR;
}

lib_bool lib_console_test_detached(lib_console *console)
{
    return !console->event_sink && !console->event_context &&
        lib_atomic_u32_load_explicit(&console->references, LIB_MEMORY_ORDER_RELAXED) == 1u;
}

lib_status lib_console_backend_create(lib_console_backend **out_backend)
{
    if (lib_console_test_probe.create_status) return lib_console_test_probe.create_status;
    *out_backend = &lib_console_test_backend;
    return LIB_STATUS_OK;
}

void lib_console_test_send(lib_console_event event)
{
    event.binding_generation = lib_console_test_backend.generation;
    lib_test_assert(lib_console_deliver_event(lib_console_test_backend.console, &event) == LIB_STATUS_OK);
}

void lib_console_request_focus(void) { ++lib_console_test_probe.focuses; }
lib_status lib_console_backend_destroy(lib_console_backend *backend)
{ (void)backend; ++lib_console_test_probe.destroys; return lib_console_test_probe.destroy_status; }
lib_status lib_console_backend_prepare(lib_console_backend *backend, lib_console_mode mode)
{ (void)backend; (void)mode; return LIB_STATUS_OK; }
lib_status lib_console_backend_activate(lib_console_backend *backend, lib_console *console,
    lib_console_mode mode, lib_u32 generation, lib_bool start)
{
    (void)mode; (void)start;
    *backend = (lib_console_backend){ console, generation };
    return LIB_STATUS_OK;
}
lib_status lib_console_backend_deactivate(lib_console_backend *backend, lib_bool *out_cooked_request)
{
    *backend = (lib_console_backend){0};
    if (out_cooked_request) *out_cooked_request = LIB_FALSE;
    return LIB_STATUS_OK;
}
void lib_console_backend_lock_output(lib_console_backend *backend) { (void)backend; }
void lib_console_backend_unlock_output(lib_console_backend *backend) { (void)backend; }
lib_status lib_console_backend_request_cooked_line(lib_console_backend *backend)
{ (void)backend; return lib_console_test_probe.status; }
lib_status lib_console_backend_cancel_cooked_line(lib_console_backend *backend, lib_bool *out_completed)
{
    (void)backend;
    *out_completed = lib_console_test_probe.completed;
    return lib_console_test_probe.status;
}
lib_status lib_console_backend_write_bound(void *context, lib_console *console,
    lib_u32 generation, const char *text, lib_size length)
{
    lib_console_backend *backend = context;
    lib_test_assert(lib_console_bound(backend->console, backend->generation, console, generation));
    if (lib_console_test_probe.status) return lib_console_test_probe.status;
    lib_test_assert(length && lib_console_test_probe.used + length < sizeof(lib_console_test_probe.text));
    lib_memory_copy(lib_console_test_probe.text + lib_console_test_probe.used, text, length);
    lib_console_test_probe.used += length;
    lib_console_test_probe.text[lib_console_test_probe.used] = 0;
    return LIB_STATUS_OK;
}
lib_status lib_console_backend_write_text_frame_bound(void *context, lib_console *console,
    lib_u32 generation, const lib_console_text_frame *frame)
{
    (void)context; (void)console; (void)generation; (void)frame;
    return LIB_STATUS_UNSUPPORTED;
}
