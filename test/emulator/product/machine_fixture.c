#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "kvm/base/window_frame_interface.h"
#include "lib/types/atomic_interface.h"
#include "machine_fixture.h"

/* C11 thread-local identity verifies executor affinity without an OS thread ID. */
static _Thread_local emulator_product_test_machine_fake *emulator_product_test_executor_fixture;

static lib_bool emulator_product_test_fake_reset(void *opaque)
{
    emulator_product_test_machine_fake *fake = (emulator_product_test_machine_fake *)opaque;
    lib_base_sync_event_reset(fake->stopped);
    lib_base_sync_event_reset(fake->wake);
    lib_base_sync_event_reset(fake->run_waiting);
    lib_atomic_i32_fetch_add_explicit(&fake->resets, 1, LIB_MEMORY_ORDER_SEQ_CST);
    return LIB_TRUE;
}

static lib_bool emulator_product_test_fake_run(void *opaque)
{
    emulator_product_test_machine_fake *fake = (emulator_product_test_machine_fake *)opaque;
    lib_base_sync_event *events[2] = { fake->stopped, fake->wake };
    lib_atomic_i32_fetch_add_explicit(&fake->runs, 1, LIB_MEMORY_ORDER_SEQ_CST);
    emulator_product_test_executor_fixture = fake;
    if (fake->callback != LIB_NULL) fake->callback(fake->callback_context);
    for (;;) {
        lib_base_sync_event_signal(fake->run_waiting);
        lib_u32 index;
        if (lib_base_sync_wait_any(events, 2u, LIB_NULL, 5000u, &index) !=
            LIB_BASE_SYNC_WAIT_SIGNALED) return LIB_FALSE;
        if (index == 0u) return LIB_TRUE;
        lib_base_sync_event_reset(fake->wake);
        if (lib_atomic_i32_load_explicit(&fake->fail_run, LIB_MEMORY_ORDER_SEQ_CST)) return LIB_FALSE;
        if (fake->callback != LIB_NULL) fake->callback(fake->callback_context);
    }
}

static void emulator_product_test_fake_request_stop(void *opaque)
{ lib_base_sync_event_signal(((emulator_product_test_machine_fake *)opaque)->stopped); }
static void emulator_product_test_fake_request_wake(void *opaque)
{
    emulator_product_test_machine_fake *fake = (emulator_product_test_machine_fake *)opaque;
    if (lib_atomic_i32_exchange_explicit(&fake->fail_on_read_wake, 0, LIB_MEMORY_ORDER_SEQ_CST))
        lib_atomic_i32_exchange_explicit(&fake->fail_frame, 1, LIB_MEMORY_ORDER_SEQ_CST);
    if (lib_atomic_i32_exchange_explicit(&fake->state_read_waiting, 0, LIB_MEMORY_ORDER_SEQ_CST) != 0) {
        lib_test_assert(fake->deferred_state_writer.write(
            fake->deferred_state_writer.context, &fake->state_byte, 1u) ==
            LIB_STATUS_OK);
        lib_atomic_i32_fetch_add_explicit(&fake->state_reads, 1, LIB_MEMORY_ORDER_SEQ_CST);
        lib_atomic_i32_exchange_explicit(&fake->state_read_ready, 1, LIB_MEMORY_ORDER_SEQ_CST);
    }
    lib_base_sync_event_signal(fake->wake);
}
static lib_bool emulator_product_test_fake_set_media(void *opaque, const char *path,
    lib_storage_medium_mode mode)
{
    emulator_product_test_machine_fake *fake = (emulator_product_test_machine_fake *)opaque;
    if (mode > LIB_STORAGE_MEDIUM_OVERLAY) return LIB_FALSE;
    ++fake->media_calls;
    fake->media_mode = mode;
    if (path == LIB_NULL) fake->media_path[0] = '\0';
    else {
        lib_test_assert(lib_text_length(path) < sizeof(fake->media_path));
        lib_memory_copy(fake->media_path, path, lib_text_length(path) + 1u);
    }
    return LIB_TRUE;
}
static void emulator_product_test_fake_heartbeat(void *opaque, lib_bool enabled)
{ (void)opaque; (void)enabled; }
static void emulator_product_test_fake_set_callback(void *opaque, emulator_machine_executor_callback callback,
    void *context)
{
    emulator_product_test_machine_fake *fake = (emulator_product_test_machine_fake *)opaque;
    fake->callback = callback;
    fake->callback_context = context;
}
static void emulator_product_test_fake_deliver_input(void *opaque, const kvm_types_input_event *event)
{
    emulator_product_test_machine_fake *fake = (emulator_product_test_machine_fake *)opaque;
    (void)event;
    lib_atomic_i32_fetch_add_explicit(&fake->inputs, 1, LIB_MEMORY_ORDER_SEQ_CST);
    lib_base_sync_event_signal(fake->input);
}
static lib_status emulator_product_test_fake_copy_frame(void *opaque, kvm_types_window_frame_storage *frame,
    lib_bool *out_produced)
{
    emulator_product_test_machine_fake *fake = opaque;
    if (lib_atomic_i32_load_explicit(&fake->fail_frame, LIB_MEMORY_ORDER_SEQ_CST))
        return LIB_STATUS_IO_ERROR;
    lib_test_assert(kvm_base_window_frame_prepare_text(frame, 80u, 50u, 80u, LIB_TRUE) == LIB_STATUS_OK);
    *out_produced = LIB_TRUE;
    frame->data.text->text_columns = 80u;
    frame->data.text->text_rows = 50u;
    return LIB_STATUS_OK;
}

/* State transfer is deliberately exercised through the injected driver, on
 * the executor thread.  The Emulator test never needs to know what the byte
 * represents. */
static lib_status emulator_product_test_fake_begin_state_read(void *opaque,
    const emulator_machine_state_writer *writer)
{
    emulator_product_test_machine_fake *fake = (emulator_product_test_machine_fake *)opaque;
    lib_test_assert(emulator_product_test_executor_fixture == fake);
    if (writer == LIB_NULL || writer->write == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (lib_atomic_i32_exchange_explicit(&fake->fail_after_read_arm, 0, LIB_MEMORY_ORDER_SEQ_CST)) {
        lib_atomic_i32_exchange_explicit(&fake->fail_run, 1, LIB_MEMORY_ORDER_SEQ_CST);
        lib_base_sync_event_signal(fake->wake);
        return LIB_STATUS_OK;
    }
    if (lib_atomic_i32_exchange_explicit(&fake->defer_state_read, 0, LIB_MEMORY_ORDER_SEQ_CST) != 0) {
        fake->deferred_state_writer = *writer;
        lib_atomic_i32_exchange_explicit(&fake->state_read_waiting, 1, LIB_MEMORY_ORDER_SEQ_CST);
        return LIB_STATUS_OK;
    }
    if (writer->write(writer->context, &fake->state_byte, 1u) != LIB_STATUS_OK)
        return LIB_STATUS_IO_ERROR;
    lib_atomic_i32_fetch_add_explicit(&fake->state_reads, 1, LIB_MEMORY_ORDER_SEQ_CST);
    lib_atomic_i32_exchange_explicit(&fake->state_read_ready, 1, LIB_MEMORY_ORDER_SEQ_CST);
    return LIB_STATUS_OK;
}

static lib_bool emulator_product_test_fake_take_state_read_result(void *opaque, lib_status *out_status)
{
    emulator_product_test_machine_fake *fake = (emulator_product_test_machine_fake *)opaque;
    if (out_status == LIB_NULL) return LIB_FALSE;
    if (lib_atomic_i32_exchange_explicit(&fake->state_read_ready, 0, LIB_MEMORY_ORDER_SEQ_CST) == 0) return LIB_FALSE;
    *out_status = LIB_STATUS_OK;
    return LIB_TRUE;
}

static lib_status emulator_product_test_fake_write_state(void *opaque,
    const emulator_machine_state_reader *reader)
{
    emulator_product_test_machine_fake *fake = (emulator_product_test_machine_fake *)opaque;
    lib_u8 byte = 0u;
    if (reader == LIB_NULL || reader->read == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (reader->read(reader->context, &byte, 1u) != LIB_STATUS_OK)
        return LIB_STATUS_IO_ERROR;
    fake->state_byte = byte;
    lib_atomic_i32_fetch_add_explicit(&fake->state_writes, 1, LIB_MEMORY_ORDER_SEQ_CST);
    return LIB_STATUS_OK;
}

static lib_status emulator_product_test_fake_execute_debug(void *opaque, const void *bytes, lib_size size,
    void *out_response, lib_size capacity, lib_size *out_response_size)
{
    emulator_product_test_machine_fake *fake = opaque;
    lib_test_assert(emulator_product_test_executor_fixture == fake);
    lib_atomic_i32_fetch_add_explicit(&fake->debug_calls, 1, LIB_MEMORY_ORDER_SEQ_CST);
    return fake->debug(fake->debug_context, bytes, size, out_response, capacity,
        out_response_size);
}

void emulator_product_test_machine_fake_note_state(void *opaque, emulator_machine_state state,
    lib_u32 generation)
{
    emulator_product_test_machine_fake *fake = (emulator_product_test_machine_fake *)opaque;
    (void)generation;
    lib_atomic_i32_fetch_add_explicit(&fake->notifications, 1, LIB_MEMORY_ORDER_SEQ_CST);
    if (state == EMULATOR_MACHINE_RUNNING) {
        lib_atomic_i32_fetch_add_explicit(&fake->running_notifications, 1, LIB_MEMORY_ORDER_SEQ_CST);
        lib_base_sync_event_signal(fake->running);
    }
    if (state == EMULATOR_MACHINE_PAUSED)
        lib_atomic_i32_fetch_add_explicit(&fake->paused_notifications, 1, LIB_MEMORY_ORDER_SEQ_CST);
    if (state == EMULATOR_MACHINE_STOPPED && fake->callback_entered != LIB_NULL) {
        lib_base_sync_event_signal(fake->callback_entered);
        lib_test_assert(lib_base_sync_event_wait(fake->callback_release, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    }
    if (state == EMULATOR_MACHINE_STOPPED) lib_base_sync_event_signal(fake->state_stopped);
    if (state == EMULATOR_MACHINE_RESET_COMPLETED) lib_base_sync_event_signal(fake->reset_completed);
}
void emulator_product_test_machine_fake_note_frame(void *opaque, lib_u32 sequence, lib_bool graphics,
    lib_u32 generation)
{
    emulator_product_test_machine_fake *fake = (emulator_product_test_machine_fake *)opaque;
    (void)sequence; (void)graphics; (void)generation;
    lib_atomic_i32_fetch_add_explicit(&fake->notifications, 1, LIB_MEMORY_ORDER_SEQ_CST);
    lib_base_sync_event_signal(fake->frame);
}

static void emulator_product_test_machine_fake_events(emulator_product_test_machine_fake *fake, lib_bool create)
{
    lib_base_sync_event **slots[] = {
        &fake->stopped, &fake->state_stopped, &fake->reset_completed, &fake->wake,
        &fake->running, &fake->run_waiting, &fake->frame, &fake->input
    };
    for (lib_size i = 0; i < sizeof(slots) / sizeof(slots[0]); ++i) {
        if (create) {
            lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, slots[i]) == LIB_STATUS_OK);
            lib_test_assert(*slots[i] != LIB_NULL);
        } else {
            lib_base_sync_event_destroy(*slots[i]);
        }
    }
}

void emulator_product_test_machine_fake_initialize(emulator_product_test_machine_fake *fake, emulator_machine_driver *out_driver)
{
    emulator_product_test_machine_fake_events(fake, LIB_TRUE);
    out_driver->context = fake;
    out_driver->reset = emulator_product_test_fake_reset;
    out_driver->run = emulator_product_test_fake_run;
    out_driver->request_stop = emulator_product_test_fake_request_stop;
    out_driver->request_wake = emulator_product_test_fake_request_wake;
    out_driver->set_heartbeat = emulator_product_test_fake_heartbeat;
    out_driver->set_executor_callback = emulator_product_test_fake_set_callback;
    out_driver->deliver_input = emulator_product_test_fake_deliver_input;
    out_driver->copy_frame = emulator_product_test_fake_copy_frame;
    out_driver->set_removable_media = emulator_product_test_fake_set_media;
    out_driver->begin_state_read = emulator_product_test_fake_begin_state_read;
    out_driver->take_state_read_result = emulator_product_test_fake_take_state_read_result;
    out_driver->write_state = emulator_product_test_fake_write_state;
    out_driver->execute_debug = emulator_product_test_fake_execute_debug;
}

void emulator_product_test_machine_fake_dispose(emulator_product_test_machine_fake *fake)
{
    emulator_product_test_machine_fake_events(fake, LIB_FALSE);
}
