#include "lib/types/atomic_interface.h"
#include "lib/base/sync_interface.h"
#include "emulator/machine/machine_interface.h"

/* Only the driver behavior needed by Debug's paused-lease integration.
 * Emulator owns the sole executor; this fixture creates no thread or runner. */
typedef struct x86_debug_product_test_machine_fake {
    lib_base_sync_event *stopped, *wake, *running, *reset_completed;
    emulator_machine_executor_callback callback;
    void *callback_context;
    emulator_machine_debug_execute debug;
    void *debug_context;
    lib_atomic_i32 debug_calls;
} x86_debug_product_test_machine_fake;

static _Thread_local x86_debug_product_test_machine_fake *x86_debug_product_test_executor_fixture;

static lib_bool x86_debug_product_test_fixture_reset(void *opaque)
{
    x86_debug_product_test_machine_fake *fake = opaque;
    lib_base_sync_event_reset(fake->stopped);
    lib_base_sync_event_reset(fake->wake);
    return LIB_TRUE;
}

static lib_bool x86_debug_product_test_fixture_run(void *opaque)
{
    x86_debug_product_test_machine_fake *fake = opaque;
    lib_base_sync_event *events[] = { fake->stopped, fake->wake };
    x86_debug_product_test_executor_fixture = fake;
    if (fake->callback != LIB_NULL) fake->callback(fake->callback_context);
    for (;;) {
        lib_u32 index;
        if (lib_base_sync_wait_any(events, 2u, LIB_NULL, 5000u, &index) != LIB_BASE_SYNC_WAIT_SIGNALED)
            return LIB_FALSE;
        if (index == 0u) return LIB_TRUE;
        lib_base_sync_event_reset(fake->wake);
        if (fake->callback != LIB_NULL) fake->callback(fake->callback_context);
    }
}

static void x86_debug_product_test_fixture_stop(void *opaque)
{ lib_base_sync_event_signal(((x86_debug_product_test_machine_fake *)opaque)->stopped); }
static void x86_debug_product_test_fixture_wake(void *opaque)
{ lib_base_sync_event_signal(((x86_debug_product_test_machine_fake *)opaque)->wake); }
static void x86_debug_product_test_fixture_heartbeat(void *opaque, lib_bool enabled)
{ (void)opaque; (void)enabled; }
static void x86_debug_product_test_fixture_callback(void *opaque,
    emulator_machine_executor_callback callback, void *context)
{
    x86_debug_product_test_machine_fake *fake = opaque;
    fake->callback = callback;
    fake->callback_context = context;
}
static void x86_debug_product_test_fixture_input(void *opaque, const kvm_types_input_event *event)
{ (void)opaque; (void)event; }
static lib_status x86_debug_product_test_fixture_frame(void *opaque, kvm_types_window_frame_storage *frame,
    lib_bool *out_produced)
{
    (void)opaque;
    (void)frame;
    *out_produced = LIB_FALSE;
    return LIB_STATUS_OK;
}
static void x86_debug_product_test_invalidate(void *context) { (void)context; }

static lib_status x86_debug_product_test_capture(void *context, lib_u32 generation, kvm_types_frame_fill fill,
    void *source, const kvm_types_window_frame **out_published)
{
    (void)context;
    (void)generation;
    lib_bool produced;
    *out_published = LIB_NULL;
    return fill(source, LIB_NULL, &produced);
}

static lib_status x86_debug_product_test_fixture_debug(void *opaque, const void *request, lib_size size,
    void *out_response, lib_size capacity, lib_size *out_response_size)
{
    x86_debug_product_test_machine_fake *fake = opaque;
    lib_test_assert(x86_debug_product_test_executor_fixture == fake);
    lib_atomic_i32_fetch_add_explicit(&fake->debug_calls, 1, LIB_MEMORY_ORDER_SEQ_CST);
    return fake->debug(fake->debug_context, request, size, out_response, capacity,
        out_response_size);
}
static inline void x86_debug_product_test_machine_fake_note_state(void *opaque, emulator_machine_state state,
    lib_u32 generation)
{
    x86_debug_product_test_machine_fake *fake = opaque;
    (void)generation;
    if (state == EMULATOR_MACHINE_RUNNING) lib_base_sync_event_signal(fake->running);
    if (state == EMULATOR_MACHINE_RESET_COMPLETED)
        lib_base_sync_event_signal(fake->reset_completed);
}
static void x86_debug_product_test_machine_fake_initialize(x86_debug_product_test_machine_fake *fake,
    emulator_machine_driver *out_driver)
{
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &fake->stopped) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &fake->wake) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &fake->running) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &fake->reset_completed) == LIB_STATUS_OK);
    lib_atomic_i32_initialize(&fake->debug_calls, 0);
    *out_driver = (emulator_machine_driver) { .context = fake, .reset = x86_debug_product_test_fixture_reset,
        .run = x86_debug_product_test_fixture_run, .request_stop = x86_debug_product_test_fixture_stop,
        .request_wake = x86_debug_product_test_fixture_wake, .set_heartbeat = x86_debug_product_test_fixture_heartbeat,
        .set_executor_callback = x86_debug_product_test_fixture_callback, .deliver_input = x86_debug_product_test_fixture_input,
        .copy_frame = x86_debug_product_test_fixture_frame, .execute_debug = x86_debug_product_test_fixture_debug };
}
static void x86_debug_product_test_machine_fake_dispose(x86_debug_product_test_machine_fake *fake)
{
    lib_base_sync_event_destroy(fake->reset_completed);
    lib_base_sync_event_destroy(fake->running);
    lib_base_sync_event_destroy(fake->wake);
    lib_base_sync_event_destroy(fake->stopped);
}
