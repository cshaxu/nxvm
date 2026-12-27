#include "lib/types/memory_interface.h"
#include "lib/types/process_interface.h"
#include "lib/types/atomic_interface.h"
#include "lib/types/test_interface.h"
#include "emulator/machine/machine_interface.h"
#include "lib/base/sync_interface.h"

/* Run the real worker synchronously; only its scheduling waits are scripted. */
static emulator_machine *emulator_machine_test_active;
static lib_base_sync_wait_result emulator_machine_test_wait_result;
static lib_u32 emulator_machine_test_idle_waits, emulator_machine_test_paused_waits, emulator_machine_test_resets, emulator_machine_test_stops, emulator_machine_test_cleanups, emulator_machine_test_facts;
static lib_u32 emulator_machine_test_action;
static lib_bool emulator_machine_test_heartbeat;
static lib_bool emulator_machine_test_fail_heartbeat;
static emulator_machine_executor_callback emulator_machine_test_executor;
static void *emulator_machine_test_executor_context;
static emulator_machine_state emulator_machine_test_observed[8];
static lib_bool emulator_machine_test_reject_join;
static lib_u32 emulator_machine_test_exits;
static void emulator_machine_test_exit(lib_status status)
{
    lib_test_assert(status == LIB_STATUS_INTERNAL_ERROR);
    ++emulator_machine_test_exits;
}
static lib_status emulator_machine_test_frame_status;
static lib_u32 emulator_machine_test_pending_kind;
static lib_bool emulator_machine_test_terminate_before_submit;
static lib_u32 emulator_machine_test_debug_wait_action, emulator_machine_test_debug_calls, emulator_machine_test_debug_cancels;
static lib_u8 *emulator_machine_test_debug_source;
static lib_status emulator_machine_test_debug_status;
static lib_bool emulator_machine_test_debug_oversize;
static lib_base_sync_event *emulator_machine_test_reject_signal, *emulator_machine_test_reject_reset;
static lib_u32 emulator_machine_test_joins;
static lib_status emulator_machine_test_signal_event(lib_base_sync_event *event)
{ return event == emulator_machine_test_reject_signal ? LIB_STATUS_IO_ERROR : lib_base_sync_event_signal(event); }
static lib_status emulator_machine_test_reset_event(lib_base_sync_event *event)
{ return event == emulator_machine_test_reject_reset ? LIB_STATUS_IO_ERROR : lib_base_sync_event_reset(event); }
static lib_status emulator_machine_test_join_task(lib_base_sync_task *task)
{
    ++emulator_machine_test_joins;
    return emulator_machine_test_reject_join ? LIB_STATUS_IO_ERROR : lib_base_sync_task_join(task);
}
static void emulator_machine_test_request_lock(lib_base_sync_mutex *mutex);
static void emulator_machine_test_register_pending(void);
static lib_status emulator_machine_test_destroy_task(lib_base_sync_task *task)
{
    if (emulator_machine_test_reject_join) return LIB_STATUS_IO_ERROR;
    return task == (lib_base_sync_task *)1 ? LIB_STATUS_OK : lib_base_sync_task_destroy(task);
}
static lib_base_sync_wait_result emulator_machine_test_paused_wait(lib_base_sync_event *const *events,
    lib_u32 count, const lib_base_sync_task *task, lib_u32 timeout, lib_u32 *out_event_index);
static lib_base_sync_wait_result emulator_machine_test_idle_wait(lib_base_sync_event *event, lib_u32 timeout);
static lib_status emulator_machine_test_no_thread(lib_base_sync_task_entry entry, void *context,
    lib_base_sync_task **out_task)
{ (void)entry; (void)context; *out_task = LIB_NULL; return LIB_STATUS_OK; }
#define lib_base_sync_task_create emulator_machine_test_no_thread
#define lib_base_sync_task_destroy emulator_machine_test_destroy_task
#define lib_base_sync_event_wait emulator_machine_test_idle_wait
#define lib_base_sync_wait_any emulator_machine_test_paused_wait
#define lib_base_sync_mutex_lock emulator_machine_test_request_lock
#define lib_base_sync_event_signal emulator_machine_test_signal_event
#define lib_base_sync_event_reset emulator_machine_test_reset_event
#define lib_base_sync_task_join emulator_machine_test_join_task
#undef lib_process_exit_immediate
#define lib_process_exit_immediate emulator_machine_test_exit
#include "emulator/machine/machine.c"
#undef lib_process_exit_immediate
#undef lib_base_sync_task_join
#undef lib_base_sync_event_reset
#undef lib_base_sync_event_signal
#undef lib_base_sync_mutex_lock
#undef lib_base_sync_wait_any
#undef lib_base_sync_event_wait
#undef lib_base_sync_task_create
#undef lib_base_sync_task_destroy

static void emulator_machine_test_request_lock(lib_base_sync_mutex *mutex)
{
    if (emulator_machine_test_terminate_before_submit && mutex == emulator_machine_test_active->request_lock) {
        emulator_machine_test_terminate_before_submit = LIB_FALSE;
        emulator_machine_finish_requests(emulator_machine_test_active, EMULATOR_MACHINE_ERROR);
    }
    lib_base_sync_mutex_lock(mutex);
}

static void emulator_machine_test_register_pending(void)
{
    switch (emulator_machine_test_pending_kind) {
    case 1:
        lib_atomic_i32_store_explicit(&emulator_machine_test_active->state_read_requested, 1, LIB_MEMORY_ORDER_SEQ_CST);
        emulator_machine_test_active->read_phase = EMULATOR_MACHINE_READ_ARMED;
        emulator_machine_test_active->state_read_continuing = LIB_TRUE;
        break;
    case 2:
        lib_atomic_i32_store_explicit(&emulator_machine_test_active->state_write_waiting, 1, LIB_MEMORY_ORDER_SEQ_CST);
        break;
    case 3:
        lib_atomic_i32_store_explicit(&emulator_machine_test_active->debug_requested, 1, LIB_MEMORY_ORDER_SEQ_CST);
        break;
    case 4:
        lib_atomic_i32_store_explicit(&emulator_machine_test_active->media_requested, 1, LIB_MEMORY_ORDER_SEQ_CST);
        break;
    case 5:
        lib_atomic_i32_store_explicit(&emulator_machine_test_active->state_write_requested, 1, LIB_MEMORY_ORDER_SEQ_CST);
        break;
    }
}

static lib_base_sync_wait_result emulator_machine_test_idle_wait(lib_base_sync_event *event, lib_u32 timeout)
{
    if (event == emulator_machine_test_active->completion_event) {
        lib_test_assert(timeout == LIB_UINT32_MAX);
        if (emulator_machine_test_debug_source != LIB_NULL) *emulator_machine_test_debug_source = 0xffu; /* Already copied. */
        if (emulator_machine_test_debug_wait_action == 1u) emulator_machine_debug_invalidate(emulator_machine_test_active);
        if (emulator_machine_test_debug_wait_action == 2u) emulator_machine_finish_requests(emulator_machine_test_active, EMULATOR_MACHINE_ERROR);
        else if (emulator_machine_test_debug_wait_action == 3u) return LIB_BASE_SYNC_WAIT_FAULT;
        else emulator_machine_service_debug(emulator_machine_test_active);
        return lib_base_sync_event_wait(event, 0u);
    }
    lib_test_assert(event == emulator_machine_test_active->command_event && timeout == LIB_UINT32_MAX);
    /* This event was consumed by the paused callback after shutdown signaled it.
     * An uncancellable infinite wait here would hang instead of returning. */
    lib_test_assert(emulator_machine_test_action != 5u || emulator_machine_test_idle_waits == 0u);
    ++emulator_machine_test_idle_waits;
    lib_test_assert(emulator_machine_test_idle_waits <= 3u);
    if (emulator_machine_test_action == 4u) {
        emulator_machine_test_register_pending();
        return LIB_BASE_SYNC_WAIT_FAULT;
    }
    if (emulator_machine_test_idle_waits > 1u && !(emulator_machine_test_action == 2u && emulator_machine_test_resets == 1u))
        lib_atomic_i32_exchange_explicit(&emulator_machine_test_active->terminate_requested, 1, LIB_MEMORY_ORDER_SEQ_CST);
    return LIB_BASE_SYNC_WAIT_SIGNALED;
}

static lib_base_sync_wait_result emulator_machine_test_paused_wait(lib_base_sync_event *const *events,
    lib_u32 count, const lib_base_sync_task *task, lib_u32 timeout, lib_u32 *out_event_index)
{
    if (count == 1u) {
        if (emulator_machine_test_reject_join) return LIB_BASE_SYNC_WAIT_CANCELLED;
        if (emulator_machine_test_reject_signal == events[0])
            return lib_base_sync_wait_any(events, count, task, 0u, out_event_index);
        if (events[0] == emulator_machine_test_active->completion_event)
            return emulator_machine_test_idle_wait(events[0], timeout);
        lib_test_assert(events[0] == emulator_machine_test_active->command_event && timeout == LIB_UINT32_MAX);
        if (emulator_machine_test_action == 5u && emulator_machine_test_idle_waits != 0u) {
            lib_test_assert(task == emulator_machine_test_active->worker);
            lib_test_assert(lib_base_sync_event_wait(events[0], 0u) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
            ++emulator_machine_test_idle_waits;
            return lib_base_sync_wait_any(events, count, task, 0u, out_event_index);
        }
        return emulator_machine_test_idle_wait(events[0], timeout);
    }
    lib_test_assert(count == 2u && events[0] == emulator_machine_test_active->resume_event);
    lib_test_assert(emulator_machine_enqueue_input(emulator_machine_test_active,
        &(kvm_types_input_event) { .type = KVM_TYPES_EVENT_KEY }) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(timeout == LIB_UINT32_MAX);
    lib_test_assert(!emulator_machine_test_heartbeat);
    if (emulator_machine_test_action == 6u || emulator_machine_test_action == 8u)
        lib_test_assert(emulator_machine_input_queue_pending(&emulator_machine_test_active->input_queue));
    ++emulator_machine_test_paused_waits;
    if (emulator_machine_test_action == 6u) {
        lib_test_assert(emulator_machine_test_paused_waits <= 2u);
        if (emulator_machine_test_paused_waits == 1u) {
            lib_atomic_i32_store_explicit(&emulator_machine_test_active->state_read_requested, 1,
                LIB_MEMORY_ORDER_SEQ_CST);
            *out_event_index = 1u;
        } else {
            lib_test_assert(emulator_machine_test_active->state_status == LIB_STATUS_OK);
            lib_test_assert(!emulator_machine_test_active->state_read_continuing && emulator_machine_test_active->read_phase == EMULATOR_MACHINE_READ_IDLE);
            lib_test_assert(lib_base_sync_event_wait(emulator_machine_test_active->completion_event, 0u) == LIB_BASE_SYNC_WAIT_SIGNALED);
            lib_test_assert(emulator_machine_stop(emulator_machine_test_active));
            *out_event_index = 0u;
        }
        return LIB_BASE_SYNC_WAIT_SIGNALED;
    }
    if (emulator_machine_test_action == 5u) {
        /* Debug woke the inner wait; shutdown then signals before its reset. */
        emulator_machine_debug_cancel(emulator_machine_test_active);
        lib_test_assert(emulator_machine_stop(emulator_machine_test_active));
        lib_atomic_i32_store_explicit(&emulator_machine_test_active->terminate_requested, 1, LIB_MEMORY_ORDER_SEQ_CST);
        lib_test_assert(lib_base_sync_event_signal(emulator_machine_test_active->command_event) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_task_request_cancel(emulator_machine_test_active->worker) == LIB_STATUS_OK);
        *out_event_index = 1u;
        return LIB_BASE_SYNC_WAIT_SIGNALED;
    }
    emulator_machine_test_register_pending();
    lib_test_assert(emulator_machine_test_paused_waits <= (emulator_machine_test_action == 2u ? 2u : 1u));
    if (emulator_machine_test_action == 3u) lib_test_assert(emulator_machine_reset(emulator_machine_test_active));
    if (emulator_machine_test_wait_result != LIB_BASE_SYNC_WAIT_SIGNALED) return emulator_machine_test_wait_result;
    if (emulator_machine_test_action == 0u || emulator_machine_test_action == 7u) lib_test_assert(emulator_machine_resume(emulator_machine_test_active));
    else if (emulator_machine_test_action == 2u && emulator_machine_test_resets == 1u) {
        lib_test_assert(emulator_machine_reset(emulator_machine_test_active));
        lib_atomic_i32_store_explicit(&emulator_machine_test_active->state_read_requested, 1, LIB_MEMORY_ORDER_SEQ_CST);
    }
    else lib_test_assert(emulator_machine_stop(emulator_machine_test_active));
    *out_event_index = 0u;
    return LIB_BASE_SYNC_WAIT_SIGNALED;
}

static lib_bool emulator_machine_test_reset(void *context)
{
    (void)context;
    lib_test_assert(!emulator_machine_test_heartbeat);
    if (++emulator_machine_test_resets == 2u) {
        lib_test_assert(emulator_machine_test_active->state_status == LIB_STATUS_IO_ERROR);
        lib_test_assert(!lib_atomic_i32_load_explicit(&emulator_machine_test_active->state_read_requested, LIB_MEMORY_ORDER_SEQ_CST));
        lib_test_assert(lib_base_sync_event_wait(emulator_machine_test_active->completion_event, 0u) == LIB_BASE_SYNC_WAIT_SIGNALED);
        lib_base_sync_event_reset(emulator_machine_test_active->completion_event);
        emulator_machine_test_active->state_status = LIB_STATUS_UNSUPPORTED;
    }
    return LIB_TRUE;
}
static void emulator_machine_test_stop(void *context)
{ (void)context; ++emulator_machine_test_stops; }
static void emulator_machine_test_set_heartbeat(void *context, lib_bool enabled)
{
    (void)context; emulator_machine_test_heartbeat = enabled;
    if (enabled && emulator_machine_test_fail_heartbeat) {
        emulator_machine_test_fail_heartbeat = LIB_FALSE;
        (void)emulator_machine_fail_sync(emulator_machine_test_active);
    }
}
static void emulator_machine_test_callback(void *context, emulator_machine_executor_callback entry, void *opaque)
{
    (void)context; emulator_machine_test_executor = entry; emulator_machine_test_executor_context = opaque;
    if (entry == LIB_NULL) ++emulator_machine_test_cleanups;
}
static lib_bool emulator_machine_test_take_debug_stop(void *context)
{ (void)context; return emulator_machine_test_action == 7u; }
static lib_status emulator_machine_test_begin_state_read(void *context,
    const emulator_machine_state_writer *writer)
{
    (void)context; (void)writer;
    lib_test_assert(!emulator_machine_test_heartbeat);
    return LIB_STATUS_OK;
}
static lib_bool emulator_machine_test_take_state_read_result(void *context, lib_status *out_status)
{
    (void)context;
    if (!emulator_machine_test_active->state_read_continuing) return LIB_FALSE;
    lib_test_assert(emulator_machine_test_heartbeat);
    *out_status = LIB_STATUS_OK;
    return LIB_TRUE;
}
static lib_bool emulator_machine_test_run(void *context)
{
    (void)context;
    lib_test_assert(emulator_machine_test_heartbeat && emulator_machine_test_executor != LIB_NULL);
    if (emulator_machine_test_frame_status != LIB_STATUS_OK) emulator_machine_test_register_pending();
    if (emulator_machine_test_action == 6u || emulator_machine_test_action == 8u)
        lib_test_assert(emulator_machine_enqueue_input(emulator_machine_test_active,
            &(kvm_types_input_event) { .type = KVM_TYPES_EVENT_KEY }) == LIB_STATUS_OK);
    if (emulator_machine_test_action == 8u) {
        /* The driver captured before this callback; servicing completion must
         * freeze input before it can mutate the just-captured device state. */
        lib_atomic_i32_store_explicit(&emulator_machine_test_active->state_read_requested, 1, LIB_MEMORY_ORDER_SEQ_CST);
        emulator_machine_test_active->read_phase = EMULATOR_MACHINE_READ_READY;
        emulator_machine_test_active->state_status = LIB_STATUS_OK;
    } else if (emulator_machine_test_action != 7u) lib_test_assert(emulator_machine_pause(emulator_machine_test_active));
    emulator_machine_test_executor(emulator_machine_test_executor_context);
    if (emulator_machine_test_action == 1u || emulator_machine_test_action == 2u || emulator_machine_test_action == 5u)
        lib_test_assert(!emulator_machine_test_heartbeat); /* Stop from parking never re-enables it. */
    if (emulator_machine_test_action == 6u) {
        lib_test_assert(emulator_machine_test_heartbeat && emulator_machine_test_active->state_read_continuing && emulator_machine_test_active->read_phase == EMULATOR_MACHINE_READ_ARMED);
        lib_test_assert(emulator_machine_enqueue_input(emulator_machine_test_active,
            &(kvm_types_input_event) { .type = KVM_TYPES_EVENT_KEY }) == LIB_STATUS_INVALID_STATE);
        lib_test_assert(emulator_machine_test_facts == 2u); /* Private continuation emits no RUNNING. */
        emulator_machine_test_executor(emulator_machine_test_executor_context);
        lib_test_assert(!emulator_machine_test_heartbeat && emulator_machine_test_facts == 2u); /* No duplicate PAUSED. */
    }
    if (emulator_machine_test_frame_status == LIB_STATUS_OK && emulator_machine_test_wait_result == LIB_BASE_SYNC_WAIT_SIGNALED &&
        (emulator_machine_test_action == 0u || emulator_machine_test_action == 7u)) {
        lib_test_assert(emulator_machine_test_heartbeat);
        lib_test_assert(emulator_machine_stop(emulator_machine_test_active));
    }
    lib_test_assert(emulator_machine_test_stops != 0u);
    return LIB_TRUE; /* Unwinding the driver itself succeeds, even after fault. */
}
static void emulator_machine_test_input(void *context, const kvm_types_input_event *event)
{ (void)context; (void)event; lib_test_assert(!"paused/capture input must remain queued"); }
static lib_u32 emulator_machine_test_invalidations;

static void emulator_machine_test_invalidate_frame(void *context)
{ ++*(lib_u32 *)context; }

static lib_status emulator_machine_test_capture_frame(void *context, lib_u32 generation, kvm_types_frame_fill fill,
    void *source, const kvm_types_window_frame **out_published)
{
    kvm_types_window_frame_storage window = { 0 };
    lib_bool produced = LIB_FALSE;
    lib_test_assert(context == &emulator_machine_test_invalidations && generation == emulator_machine_run_generation(emulator_machine_test_active));
    *out_published = LIB_NULL;
    lib_status status = fill(source, &window, &produced);
    lib_test_assert(!produced);
    return status;
}

static const kvm_types_frame_output emulator_machine_test_frame_output = {
    .capture = emulator_machine_test_capture_frame, .invalidate = emulator_machine_test_invalidate_frame, .context = &emulator_machine_test_invalidations
};

static void emulator_machine_test_unexpected_publication(void *context, const kvm_types_window_frame *value)
{
    (void)context;
    (void)value;
    lib_test_assert(LIB_FALSE);
}

static lib_status emulator_machine_test_frame(void *context, kvm_types_window_frame_storage *value, lib_bool *out_produced)
{ (void)context; (void)value; *out_produced = LIB_FALSE; return emulator_machine_test_frame_status; }
static void emulator_machine_test_state(void *context, emulator_machine_state value, lib_u32 generation)
{
    (void)context;
    lib_test_assert(generation == (emulator_machine_test_action == 4u ? 1u : emulator_machine_test_resets) && emulator_machine_test_facts < 8u);
    if (value == EMULATOR_MACHINE_PAUSED || value == EMULATOR_MACHINE_RESET_COMPLETED)
        lib_test_assert(!emulator_machine_test_heartbeat);
    if (value == EMULATOR_MACHINE_RUNNING) lib_test_assert(emulator_machine_test_heartbeat);
    if (value == EMULATOR_MACHINE_STOPPED || value == EMULATOR_MACHINE_ERROR) {
        lib_test_assert(!emulator_machine_test_heartbeat && emulator_machine_test_executor == LIB_NULL && emulator_machine_test_cleanups == emulator_machine_test_resets);
        if (emulator_machine_test_pending_kind != 0u) {
            lib_base_sync_event *event = emulator_machine_test_active->completion_event;
            lib_test_assert(lib_base_sync_event_wait(event, 0u) == LIB_BASE_SYNC_WAIT_SIGNALED);
            lib_test_assert(emulator_machine_test_active->state_status == LIB_STATUS_IO_ERROR ||
                emulator_machine_test_pending_kind == 3u || emulator_machine_test_pending_kind == 4u);
            if (emulator_machine_test_pending_kind == 3u) lib_test_assert(emulator_machine_test_active->debug_status == LIB_STATUS_IO_ERROR);
            if (emulator_machine_test_pending_kind == 4u) lib_test_assert(!emulator_machine_test_active->media_succeeded);
            lib_test_assert(!emulator_machine_test_active->state_read_continuing);
            /* Consume completion; subsequent worker disposal must not send it again. */
            lib_test_assert(lib_base_sync_event_reset(event) == LIB_STATUS_OK);
        }
    }
    emulator_machine_test_observed[emulator_machine_test_facts++] = value;
}

static void emulator_machine_test_completed_task(void *context, const lib_base_sync_task *task)
{ (void)context; (void)task; }

static void emulator_machine_test_cancellation_task(void *context, const lib_base_sync_task *task)
{
    lib_test_assert(lib_base_sync_wait_any(LIB_NULL, 0u, task, LIB_UINT32_MAX, LIB_NULL) == LIB_BASE_SYNC_WAIT_CANCELLED);
    *(lib_bool *)context = LIB_TRUE;
}

static lib_u32 emulator_machine_test_media_calls;
static lib_bool emulator_machine_test_replace_media(void *context, const char *path, lib_storage_medium_mode mode)
{ (void)context; (void)path; (void)mode; ++emulator_machine_test_media_calls; return LIB_TRUE; }

static lib_status emulator_machine_test_unexpected_write(void *context, const lib_u8 *bytes, lib_size count)
{ (void)context; (void)bytes; (void)count; lib_test_assert(0); return LIB_STATUS_IO_ERROR; }
static lib_status emulator_machine_test_unexpected_read(void *context, lib_u8 *bytes, lib_size count)
{ (void)context; (void)bytes; (void)count; lib_test_assert(0); return LIB_STATUS_IO_ERROR; }

/* Intercept the terminal decision only in the scripted, threadless fixture. */
static void emulator_machine_test_reclamation(emulator_machine *machine, lib_u32 expected_exits)
{
    lib_u32 before = emulator_machine_test_exits;
    machine->worker = (lib_base_sync_task *)1;
    emulator_machine_test_reject_join = LIB_TRUE;
    lib_test_assert(emulator_machine_wait_request(machine) == LIB_STATUS_IO_ERROR);
    lib_test_assert(emulator_machine_test_exits == before + expected_exits);
    lib_test_assert(emulator_machine_shutdown(machine) == LIB_STATUS_IO_ERROR);
    lib_test_assert(emulator_machine_test_exits == before + 2u * expected_exits);
    lib_test_assert(emulator_machine_destroy(machine) == LIB_STATUS_IO_ERROR);
    lib_test_assert(emulator_machine_test_exits == before + 3u * expected_exits);
    lib_test_assert(machine->worker == (lib_base_sync_task *)1 && machine->output.capture == emulator_machine_test_frame_output.capture);
    lib_test_assert(lib_base_sync_event_signal(machine->command_event) == LIB_STATUS_OK);
    emulator_machine_test_reject_join = LIB_FALSE;
    lib_test_assert(emulator_machine_shutdown(machine) == LIB_STATUS_OK && !machine->worker);
}

static void emulator_machine_test_last_callback(void *context, emulator_machine_state state,
    lib_u32 generation)
{
    (void)generation;
    lib_test_assert(state == EMULATOR_MACHINE_ERROR);
    lib_test_assert(!lib_atomic_i32_load_explicit(&emulator_machine_test_active->retired, LIB_MEMORY_ORDER_ACQUIRE));
    *(lib_bool *)context = LIB_TRUE;
}

static void emulator_machine_test_check_request_failures(void)
{
    emulator_machine_driver driver = { .reset = emulator_machine_test_reset, .run = emulator_machine_test_run,
        .request_stop = emulator_machine_test_stop, .request_wake = emulator_machine_test_stop, .set_heartbeat = emulator_machine_test_set_heartbeat,
        .set_executor_callback = emulator_machine_test_callback, .deliver_input = emulator_machine_test_input, .copy_frame = emulator_machine_test_frame,
        .set_removable_media = emulator_machine_test_replace_media };
    driver.begin_state_read = emulator_machine_test_begin_state_read;
    lib_test_assert(emulator_machine_create(&driver, emulator_machine_test_frame_output, &emulator_machine_test_active) == LIB_STATUS_INVALID_ARGUMENT && !emulator_machine_test_active);
    driver.begin_state_read = LIB_NULL;
    driver.take_state_read_result = emulator_machine_test_take_state_read_result;
    lib_test_assert(emulator_machine_create(&driver, emulator_machine_test_frame_output, &emulator_machine_test_active) == LIB_STATUS_INVALID_ARGUMENT && !emulator_machine_test_active);
    driver.take_state_read_result = LIB_NULL;
    lib_test_assert(emulator_machine_create(&driver, emulator_machine_test_frame_output, &emulator_machine_test_active) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_write_state(emulator_machine_test_active,
        &(emulator_machine_state_reader){ .read = emulator_machine_test_unexpected_read }) == LIB_STATUS_UNSUPPORTED);
    lib_atomic_i32_store_explicit(&emulator_machine_test_active->state, EMULATOR_MACHINE_RUNNING, LIB_MEMORY_ORDER_SEQ_CST);
    lib_test_assert(emulator_machine_read_state(emulator_machine_test_active,
        &(emulator_machine_state_writer){ .write = emulator_machine_test_unexpected_write }) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(!emulator_machine_test_active->state_reader.read && !emulator_machine_test_active->state_writer.write);
    lib_test_assert(!lib_atomic_i32_load_explicit(&emulator_machine_test_active->pause_requested, LIB_MEMORY_ORDER_SEQ_CST));
    lib_test_assert(lib_base_sync_event_wait(emulator_machine_test_active->command_event, 0u) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
    lib_atomic_i32_store_explicit(&emulator_machine_test_active->state, EMULATOR_MACHINE_STOPPED, LIB_MEMORY_ORDER_SEQ_CST);
    lib_atomic_i32 *requests[] = { &emulator_machine_test_active->debug_requested, &emulator_machine_test_active->media_requested,
        &emulator_machine_test_active->state_read_requested, &emulator_machine_test_active->state_write_requested };
    for (lib_u32 i = 0; i < 4u; ++i) {
        /* A previous completion must never satisfy a failed new request. */
        lib_test_assert(lib_base_sync_event_signal(emulator_machine_test_active->completion_event) == LIB_STATUS_OK);
        emulator_machine_test_reject_reset = emulator_machine_test_active->completion_event;
        lib_test_assert(emulator_machine_submit_request(emulator_machine_test_active, requests[i],
            1u << EMULATOR_MACHINE_STOPPED) == LIB_STATUS_IO_ERROR);
        lib_test_assert(!emulator_machine_take_request(emulator_machine_test_active, requests[i]));
        emulator_machine_test_reject_reset = LIB_NULL;
        emulator_machine_test_reject_signal = emulator_machine_test_active->command_event;
        lib_test_assert(emulator_machine_submit_request(emulator_machine_test_active, requests[i],
            1u << EMULATOR_MACHINE_STOPPED) == LIB_STATUS_IO_ERROR);
        lib_test_assert(lib_base_sync_event_wait(emulator_machine_test_active->completion_event, 0u) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
        lib_test_assert(!emulator_machine_take_request(emulator_machine_test_active, requests[i]));
        emulator_machine_test_reject_signal = LIB_NULL;
        lib_test_assert(lib_base_sync_event_signal(emulator_machine_test_active->completion_event) == LIB_STATUS_OK);
        lib_test_assert(emulator_machine_submit_request(emulator_machine_test_active, requests[i],
            1u << EMULATOR_MACHINE_STOPPED) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_event_wait(emulator_machine_test_active->completion_event, 0u) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
        lib_test_assert(emulator_machine_take_request(emulator_machine_test_active, requests[i]));
        lib_test_assert(!emulator_machine_take_request(emulator_machine_test_active, requests[i]));
    }
    emulator_machine_test_reclamation(emulator_machine_test_active, 1u);
    lib_test_assert(emulator_machine_destroy(emulator_machine_test_active) == LIB_STATUS_OK);
    /* A fault concurrent with startup cannot be overwritten by RUNNING. */
    lib_test_assert(emulator_machine_create(&driver, emulator_machine_test_frame_output, &emulator_machine_test_active) == LIB_STATUS_OK);
    emulator_machine_test_action = 1u; emulator_machine_test_idle_waits = emulator_machine_test_resets = 0u;
    emulator_machine_test_fail_heartbeat = LIB_TRUE;
    lib_test_assert(emulator_machine_begin_run(emulator_machine_test_active, EMULATOR_MACHINE_START));
    emulator_machine_worker(emulator_machine_test_active, LIB_NULL);
    lib_test_assert(!emulator_machine_test_fail_heartbeat && !emulator_machine_test_heartbeat &&
        emulator_machine_state_get(emulator_machine_test_active) == EMULATOR_MACHINE_ERROR);
    lib_test_assert(emulator_machine_destroy(emulator_machine_test_active) == LIB_STATUS_OK);
    /* A failed lifecycle wake is a machine fault, not an accepted command. */
    for (lib_u32 i = 0; i < 7u; ++i) {
        lib_bool unwound = LIB_FALSE;
        lib_bool accepted = LIB_FALSE;
        lib_test_assert(emulator_machine_create(&driver, emulator_machine_test_frame_output, &emulator_machine_test_active) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_task_create(emulator_machine_test_cancellation_task, &unwound, &emulator_machine_test_active->worker) == LIB_STATUS_OK);
        if (i != 0u && i != 4u && i != 6u)
            lib_atomic_i32_store_explicit(&emulator_machine_test_active->state, EMULATOR_MACHINE_PAUSED, LIB_MEMORY_ORDER_SEQ_CST);
        emulator_machine_test_reject_signal = i == 0u || i >= 4u ? emulator_machine_test_active->command_event : emulator_machine_test_active->resume_event;
        switch (i) {
        case 0u: accepted = emulator_machine_start(emulator_machine_test_active); break;
        case 1u: accepted = emulator_machine_resume(emulator_machine_test_active); break;
        case 2u: accepted = emulator_machine_stop(emulator_machine_test_active); break;
        case 3u: case 4u: accepted = emulator_machine_reset(emulator_machine_test_active); break;
        case 5u: emulator_machine_debug_cancel(emulator_machine_test_active); break;
        case 6u: accepted = emulator_machine_begin_run(emulator_machine_test_active, EMULATOR_MACHINE_RESTORE); break;
        }
        lib_test_assert(!accepted && emulator_machine_state_get(emulator_machine_test_active) == EMULATOR_MACHINE_ERROR);
        lib_test_assert(lib_base_sync_task_cancelled(emulator_machine_test_active->worker));
        emulator_machine_test_reject_signal = LIB_NULL;
        if (i == 6u) {
            emulator_machine_finish_requests(emulator_machine_test_active, EMULATOR_MACHINE_ERROR);
            lib_test_assert(emulator_machine_test_active->state_status == LIB_STATUS_IO_ERROR);
            lib_test_assert(lib_base_sync_event_wait(emulator_machine_test_active->completion_event, 0u) == LIB_BASE_SYNC_WAIT_SIGNALED);
        }
        lib_test_assert(emulator_machine_destroy(emulator_machine_test_active) == LIB_STATUS_OK && unwound);
    }
    for (lib_u32 i = 0; i < 3u; ++i) {
        lib_bool unwound = LIB_FALSE;
        lib_test_assert(emulator_machine_create(&driver, emulator_machine_test_frame_output, &emulator_machine_test_active) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_task_create(emulator_machine_test_cancellation_task, &unwound, &emulator_machine_test_active->worker) == LIB_STATUS_OK);
        emulator_machine_test_reject_signal = emulator_machine_test_active->completion_event;
        lib_u32 before = emulator_machine_test_joins;
        if (i == 1u) {
            emulator_machine_test_media_calls = 0u;
            lib_atomic_i32_store_explicit(&emulator_machine_test_active->media_requested, 1, LIB_MEMORY_ORDER_SEQ_CST);
            emulator_machine_service_media(emulator_machine_test_active);
            emulator_machine_service_media(emulator_machine_test_active);
            lib_test_assert(emulator_machine_test_media_calls == 1u);
        } else if (i == 0u) {
            lib_atomic_i32_store_explicit(&emulator_machine_test_active->debug_requested, 1, LIB_MEMORY_ORDER_SEQ_CST);
            emulator_machine_service_debug(emulator_machine_test_active);
        } else {
            lib_atomic_i32_store_explicit(&emulator_machine_test_active->state_read_requested, 1, LIB_MEMORY_ORDER_SEQ_CST);
            emulator_machine_complete_state_read(emulator_machine_test_active);
        }
        lib_test_assert(emulator_machine_state_get(emulator_machine_test_active) == EMULATOR_MACHINE_ERROR);
        lib_test_assert(lib_base_sync_task_cancelled(emulator_machine_test_active->worker));
        lib_test_assert(emulator_machine_wait_request(emulator_machine_test_active) == LIB_STATUS_IO_ERROR);
        lib_test_assert(emulator_machine_test_joins == before + 1u && unwound);
        lib_test_assert(emulator_machine_submit_request(emulator_machine_test_active, &emulator_machine_test_active->debug_requested,
            1u << EMULATOR_MACHINE_ERROR) == LIB_STATUS_INVALID_STATE);
        emulator_machine_finish_requests(emulator_machine_test_active, EMULATOR_MACHINE_STOPPED);
        lib_test_assert(emulator_machine_state_get(emulator_machine_test_active) == EMULATOR_MACHINE_ERROR);
        emulator_machine_test_reject_signal = LIB_NULL;
        lib_test_assert(emulator_machine_destroy(emulator_machine_test_active) == LIB_STATUS_OK);
    }
    /* A dispatch reset failure must not execute a pending start or spin on
     * the still-signaled event. */
    lib_test_assert(emulator_machine_create(&driver, emulator_machine_test_frame_output, &emulator_machine_test_active) == LIB_STATUS_OK);
    emulator_machine_test_action = 1u; emulator_machine_test_idle_waits = emulator_machine_test_resets = 0u;
    lib_test_assert(emulator_machine_begin_run(emulator_machine_test_active, EMULATOR_MACHINE_START));
    emulator_machine_test_reject_reset = emulator_machine_test_active->command_event;
    lib_bool notified = LIB_FALSE;
    emulator_machine_set_state_sink(emulator_machine_test_active, emulator_machine_test_last_callback, &notified);
    emulator_machine_worker(emulator_machine_test_active, LIB_NULL);
    lib_test_assert(notified);
    lib_test_assert(emulator_machine_state_get(emulator_machine_test_active) == EMULATOR_MACHINE_ERROR && emulator_machine_test_resets == 0u);
    emulator_machine_test_reject_reset = LIB_NULL;
    lib_test_assert(emulator_machine_destroy(emulator_machine_test_active) == LIB_STATUS_OK);
}

static void emulator_machine_test_check(lib_base_sync_wait_result result, lib_u32 requested_action)
{
    emulator_machine_driver driver = {0};
    emulator_machine_test_wait_result = result; emulator_machine_test_action = requested_action;
    emulator_machine_test_idle_waits = emulator_machine_test_paused_waits = emulator_machine_test_resets = emulator_machine_test_stops = emulator_machine_test_cleanups = emulator_machine_test_facts = 0u;
    driver.reset = emulator_machine_test_reset; driver.run = emulator_machine_test_run; driver.request_stop = emulator_machine_test_stop;
    driver.request_wake = emulator_machine_test_stop; driver.set_heartbeat = emulator_machine_test_set_heartbeat;
    driver.set_executor_callback = emulator_machine_test_callback; driver.deliver_input = emulator_machine_test_input;
    driver.copy_frame = emulator_machine_test_frame;
    driver.frame_published = emulator_machine_test_unexpected_publication;
    driver.take_debug_stop = emulator_machine_test_take_debug_stop;
    driver.begin_state_read = emulator_machine_test_begin_state_read;
    driver.take_state_read_result = emulator_machine_test_take_state_read_result;
    lib_test_assert(emulator_machine_create(&driver, emulator_machine_test_frame_output, &emulator_machine_test_active) == LIB_STATUS_OK);
    if (emulator_machine_test_action == 5u)
        lib_test_assert(lib_base_sync_task_create(emulator_machine_test_completed_task, LIB_NULL, &emulator_machine_test_active->worker) == LIB_STATUS_OK);
    emulator_machine_test_active->state_status = emulator_machine_test_active->debug_status = LIB_STATUS_UNSUPPORTED;
    emulator_machine_test_active->media_succeeded = LIB_TRUE;
    emulator_machine_set_state_sink(emulator_machine_test_active, emulator_machine_test_state, LIB_NULL);
    lib_test_assert(emulator_machine_begin_run(emulator_machine_test_active, EMULATOR_MACHINE_START));
    emulator_machine_worker(emulator_machine_test_active, emulator_machine_test_active->worker);
    if (emulator_machine_test_action == 5u) {
        lib_test_assert(emulator_machine_test_idle_waits == 2u && emulator_machine_test_paused_waits == 1u);
        lib_test_assert(lib_base_sync_task_destroy(emulator_machine_test_active->worker) == LIB_STATUS_OK);
        emulator_machine_test_active->worker = LIB_NULL;
    }
    if (emulator_machine_test_action == 4u) {
        lib_test_assert(emulator_machine_test_facts == 1u && emulator_machine_test_observed[0] == EMULATOR_MACHINE_ERROR);
        lib_test_assert(emulator_machine_test_resets == 0u && emulator_machine_test_cleanups == 0u && emulator_machine_test_paused_waits == 0u);
    } else if (emulator_machine_test_frame_status != LIB_STATUS_OK) {
        lib_test_assert(emulator_machine_test_facts == 2u && emulator_machine_test_observed[1] == EMULATOR_MACHINE_ERROR);
        lib_test_assert(emulator_machine_test_paused_waits == 0u && emulator_machine_test_stops == 1u && emulator_machine_test_cleanups == 1u);
    } else if (result != LIB_BASE_SYNC_WAIT_SIGNALED) {
        lib_test_assert(emulator_machine_test_observed[1] == EMULATOR_MACHINE_PAUSED);
        emulator_machine_state terminal = result == LIB_BASE_SYNC_WAIT_CANCELLED ?
            EMULATOR_MACHINE_STOPPED : EMULATOR_MACHINE_ERROR;
        lib_test_assert(emulator_machine_test_paused_waits == 1u && emulator_machine_test_resets == 1u && emulator_machine_test_cleanups == 1u);
        lib_test_assert(emulator_machine_test_facts == 3u && emulator_machine_test_observed[2] == terminal);
        lib_test_assert(emulator_machine_state_get(emulator_machine_test_active) == terminal);
    } else if (emulator_machine_test_action == 0u || emulator_machine_test_action == 7u) {
        lib_test_assert(emulator_machine_test_facts == 4u && emulator_machine_test_observed[2] == EMULATOR_MACHINE_RUNNING);
        lib_test_assert(emulator_machine_test_observed[3] == EMULATOR_MACHINE_STOPPED);
    } else if (emulator_machine_test_action == 2u) {
        lib_test_assert(emulator_machine_test_resets == 2u && emulator_machine_test_paused_waits == 2u && emulator_machine_test_facts == 4u);
        lib_test_assert(emulator_machine_test_observed[2] == EMULATOR_MACHINE_RESET_COMPLETED);
        lib_test_assert(emulator_machine_test_observed[3] == EMULATOR_MACHINE_STOPPED);
    } else lib_test_assert(emulator_machine_test_facts == 3u && emulator_machine_test_observed[2] == EMULATOR_MACHINE_STOPPED);
    if (emulator_machine_test_pending_kind != 0u) {
        lib_test_assert(lib_base_sync_event_wait(emulator_machine_test_active->completion_event, 0u) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
        lib_test_assert(!lib_atomic_i32_load_explicit(&emulator_machine_test_active->state_read_requested, LIB_MEMORY_ORDER_SEQ_CST));
        lib_test_assert(emulator_machine_test_active->read_phase == EMULATOR_MACHINE_READ_IDLE);
        lib_test_assert(!lib_atomic_i32_load_explicit(&emulator_machine_test_active->state_write_requested, LIB_MEMORY_ORDER_SEQ_CST));
        lib_test_assert(!lib_atomic_i32_load_explicit(&emulator_machine_test_active->state_write_waiting, LIB_MEMORY_ORDER_SEQ_CST));
        lib_test_assert(!lib_atomic_i32_load_explicit(&emulator_machine_test_active->debug_requested, LIB_MEMORY_ORDER_SEQ_CST));
        lib_test_assert(!lib_atomic_i32_load_explicit(&emulator_machine_test_active->media_requested, LIB_MEMORY_ORDER_SEQ_CST));
    } else {
        lib_test_assert(emulator_machine_test_active->state_status == ((emulator_machine_test_action == 6u || emulator_machine_test_action == 8u)
            ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED));
        lib_test_assert(emulator_machine_test_active->debug_status == LIB_STATUS_UNSUPPORTED && emulator_machine_test_active->media_succeeded);
    }
    /* A dead worker rejects all registrations, even with an allowed state. */
    lib_test_assert(emulator_machine_submit_request(emulator_machine_test_active, &emulator_machine_test_active->state_write_requested,
        1u << emulator_machine_state_get(emulator_machine_test_active)) == LIB_STATUS_INVALID_STATE);
    /* Deterministically finish between the public precheck and registration. */
    lib_atomic_i32_store_explicit(&emulator_machine_test_active->terminate_requested, 0, LIB_MEMORY_ORDER_SEQ_CST);
    lib_atomic_i32_store_explicit(&emulator_machine_test_active->state, EMULATOR_MACHINE_RUNNING, LIB_MEMORY_ORDER_SEQ_CST);
    emulator_machine_test_terminate_before_submit = LIB_TRUE;
    lib_test_assert(emulator_machine_submit_request(emulator_machine_test_active, &emulator_machine_test_active->state_read_requested,
        1u << EMULATOR_MACHINE_RUNNING) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(!emulator_machine_test_terminate_before_submit && !lib_atomic_i32_load_explicit(
        &emulator_machine_test_active->state_read_requested, LIB_MEMORY_ORDER_SEQ_CST));
    /* Even an error reported after the last callback must allow return. */
    emulator_machine_test_reclamation(emulator_machine_test_active, 0u);
    lib_test_assert(emulator_machine_destroy(emulator_machine_test_active) == LIB_STATUS_OK);
}

static void emulator_machine_test_check_publication(void)
{
    emulator_machine_driver driver = {0};
    driver.reset = emulator_machine_test_reset; driver.run = emulator_machine_test_run; driver.request_stop = emulator_machine_test_stop;
    driver.set_heartbeat = emulator_machine_test_set_heartbeat; driver.set_executor_callback = emulator_machine_test_callback;
    driver.deliver_input = emulator_machine_test_input; driver.copy_frame = emulator_machine_test_frame;
    driver.frame_published = emulator_machine_test_unexpected_publication;
    lib_test_assert(emulator_machine_create(&driver, emulator_machine_test_frame_output, &emulator_machine_test_active) == LIB_STATUS_INVALID_ARGUMENT);
    driver.request_wake = emulator_machine_test_stop;
    driver.deliver_input = LIB_NULL;
    lib_test_assert(emulator_machine_create(&driver, emulator_machine_test_frame_output, &emulator_machine_test_active) == LIB_STATUS_INVALID_ARGUMENT);
    driver.deliver_input = emulator_machine_test_input;
    kvm_types_frame_output missing = emulator_machine_test_frame_output;
    missing.capture = LIB_NULL;
    lib_test_assert(emulator_machine_create(&driver, missing, &emulator_machine_test_active) == LIB_STATUS_INVALID_ARGUMENT);
    missing = emulator_machine_test_frame_output;
    missing.invalidate = LIB_NULL;
    lib_test_assert(emulator_machine_create(&driver, missing, &emulator_machine_test_active) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(emulator_machine_create(&driver, emulator_machine_test_frame_output, &emulator_machine_test_active) == LIB_STATUS_OK);
    emulator_machine_test_invalidations = 0u;
    lib_test_assert(emulator_machine_begin_run(emulator_machine_test_active, EMULATOR_MACHINE_START));
    lib_test_assert(emulator_machine_test_invalidations == 1u);
    emulator_machine_test_frame_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(emulator_machine_publish(emulator_machine_test_active) == LIB_STATUS_IO_ERROR);
    emulator_machine_test_frame_status = LIB_STATUS_OK;
    lib_test_assert(emulator_machine_publish(emulator_machine_test_active) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_destroy(emulator_machine_test_active) == LIB_STATUS_OK);
}


/* A byte-reversal protocol unrelated to registers, segments or instruction sets.
 * Scheduling is deterministic here; emulator_machine_smoke proves native thread
 * identity through the same public rendezvous with a neutral token protocol. */
static lib_status emulator_machine_test_debug_bytes(void *context, const void *request, lib_size size,
    void *out_response, lib_size capacity, lib_size *out_response_size)
{
    const lib_u8 *source = request;
    lib_u8 *destination = out_response;
    (void)context;
    ++emulator_machine_test_debug_calls;
    lib_test_assert(request == emulator_machine_test_active->debug_request && out_response == emulator_machine_test_active->debug_response);
    lib_test_assert(emulator_machine_test_debug_source == LIB_NULL || source[0] != *emulator_machine_test_debug_source);
    if (size > capacity) return LIB_STATUS_INVALID_ARGUMENT;
    for (lib_size i = 0; i < size; ++i) destination[i] = source[size - 1u - i];
    *out_response_size = emulator_machine_test_debug_oversize ? capacity + 1u : size;
    return emulator_machine_test_debug_status;
}

static void emulator_machine_test_cancel_debug(void *context)
{ (void)context; ++emulator_machine_test_debug_cancels; }

static void emulator_machine_test_check_debug(void)
{
    emulator_machine_driver driver = { .reset = emulator_machine_test_reset, .run = emulator_machine_test_run,
        .request_stop = emulator_machine_test_stop, .request_wake = emulator_machine_test_stop, .set_heartbeat = emulator_machine_test_set_heartbeat,
        .set_executor_callback = emulator_machine_test_callback, .deliver_input = emulator_machine_test_input, .copy_frame = emulator_machine_test_frame,
        .execute_debug = emulator_machine_test_debug_bytes, .cancel_debug = emulator_machine_test_cancel_debug };
    emulator_machine_debug_lease lease;
    lib_u8 request[EMULATOR_MACHINE_DEBUG_REQUEST_CAPACITY] = { 1, 2, 3 };
    lib_u8 response[EMULATOR_MACHINE_DEBUG_RESPONSE_CAPACITY];
    lib_size size;
    lib_test_assert(emulator_machine_create(&driver, emulator_machine_test_frame_output, &emulator_machine_test_active) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_begin_run(emulator_machine_test_active, EMULATOR_MACHINE_START));
    lib_atomic_i32_store_explicit(&emulator_machine_test_active->state, EMULATOR_MACHINE_PAUSED, LIB_MEMORY_ORDER_SEQ_CST);
    lib_atomic_i32_store_explicit(&emulator_machine_test_active->pause_requested, 1, LIB_MEMORY_ORDER_SEQ_CST);
    lib_test_assert(emulator_machine_debug_acquire(emulator_machine_test_active, &lease) == LIB_STATUS_OK);
    /* Resume has returned, but the executor has not published RUNNING yet. */
    lib_test_assert(emulator_machine_resume(emulator_machine_test_active));
    lib_test_assert(emulator_machine_state_get(emulator_machine_test_active) == EMULATOR_MACHINE_PAUSED);
    lib_test_assert(emulator_machine_debug_execute_with_lease(emulator_machine_test_active, &lease,
        request, 1, response, 1, &size) == LIB_STATUS_INVALID_STATE && size == 0u);
    lib_test_assert(emulator_machine_debug_acquire(emulator_machine_test_active, &lease) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(emulator_machine_submit_request(emulator_machine_test_active, &emulator_machine_test_active->media_requested,
        (1u << EMULATOR_MACHINE_STOPPED) | (1u << EMULATOR_MACHINE_PAUSED)) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(emulator_machine_submit_request(emulator_machine_test_active, &emulator_machine_test_active->state_read_requested,
        (1u << EMULATOR_MACHINE_RUNNING) | (1u << EMULATOR_MACHINE_PAUSED)) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_take_request(emulator_machine_test_active, &emulator_machine_test_active->state_read_requested));
    lib_atomic_i32_store_explicit(&emulator_machine_test_active->pause_requested, 1, LIB_MEMORY_ORDER_SEQ_CST);
    lib_test_assert(emulator_machine_debug_acquire(emulator_machine_test_active, &lease) == LIB_STATUS_OK);
    emulator_machine_test_debug_source = request;
    lib_test_assert(emulator_machine_debug_execute_with_lease(emulator_machine_test_active, &lease, request, 3,
        response, sizeof(response), &size) == LIB_STATUS_OK);
    lib_test_assert(size == 3 && response[0] == 3 && response[2] == 1 && request[0] == 0xff);
    emulator_machine_test_debug_source = LIB_NULL;
    lib_test_assert(emulator_machine_debug_execute_with_lease(emulator_machine_test_active, &lease, request, sizeof(request),
        response, sizeof(response), &size) == LIB_STATUS_OK && size == sizeof(request));
    emulator_machine_debug_cancel(emulator_machine_test_active);
    lib_test_assert(emulator_machine_debug_execute_with_lease(emulator_machine_test_active, &lease, LIB_NULL, 0,
        LIB_NULL, 0, &size) == LIB_STATUS_OK && size == 0 && emulator_machine_test_debug_cancels == 1);
    lib_u32 calls = emulator_machine_test_debug_calls;
    const struct { const void *request; lib_size size; void *response; lib_size capacity;
        lib_status expected; } invalid[] = {
        {LIB_NULL, 1, response, 1, LIB_STATUS_INVALID_ARGUMENT},
        {request, 1, LIB_NULL, 1, LIB_STATUS_INVALID_ARGUMENT},
        {request, sizeof(request) + 1u, response, 1, LIB_STATUS_UNSUPPORTED},
        {request, 1, response, sizeof(response) + 1u, LIB_STATUS_UNSUPPORTED}
    };
    for (lib_u32 i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        size = 99; response[0] = 0x55;
        lib_test_assert(emulator_machine_debug_execute_with_lease(emulator_machine_test_active, &lease,
            invalid[i].request, invalid[i].size, invalid[i].response, invalid[i].capacity,
            &size) == invalid[i].expected);
        lib_test_assert(size == 0 && response[0] == 0x55 && emulator_machine_test_debug_calls == calls);
    }
    lib_test_assert(emulator_machine_debug_execute_with_lease(emulator_machine_test_active, &lease, request, 1,
        response, 1, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT && emulator_machine_test_debug_calls == calls);
    for (lib_u32 scenario = 0; scenario < 6; ++scenario) {
        emulator_machine_test_debug_status = scenario == 0 ? LIB_STATUS_UNSUPPORTED : LIB_STATUS_OK;
        emulator_machine_test_debug_oversize = scenario == 1;
        emulator_machine_test_debug_wait_action = scenario >= 3 ? scenario - 2u : 0u;
        response[0] = 0x55; size = 99;
        lib_status expected = scenario == 0 ? LIB_STATUS_UNSUPPORTED :
            (scenario == 2 ? LIB_STATUS_INVALID_ARGUMENT :
            (scenario == 3 ? LIB_STATUS_INVALID_STATE : LIB_STATUS_IO_ERROR));
        lib_test_assert(emulator_machine_debug_execute_with_lease(emulator_machine_test_active, &lease, request, 3,
            response, scenario == 2 ? 2 : sizeof(response), &size) == expected);
        lib_test_assert(size == 0 && response[0] == 0x55);
        if (scenario == 3) {
            calls = emulator_machine_test_debug_calls;
            lib_test_assert(emulator_machine_debug_execute_with_lease(emulator_machine_test_active, &lease, request, 3,
                response, sizeof(response), &size) == LIB_STATUS_INVALID_STATE);
            lib_test_assert(emulator_machine_test_debug_calls == calls);
            lib_test_assert(emulator_machine_debug_acquire(emulator_machine_test_active, &lease) == LIB_STATUS_OK);
        }
        if (scenario == 4) {
            lib_test_assert(emulator_machine_test_active->debug_response_size == 0);
            lib_atomic_i32_store_explicit(&emulator_machine_test_active->state, EMULATOR_MACHINE_PAUSED, LIB_MEMORY_ORDER_SEQ_CST);
        }
    }
    /* Failed wait retains the copied request, never a borrowed caller buffer.
     * Script executor unwind before freeing resources; no retry is attempted. */
    lib_test_assert(lib_atomic_i32_load_explicit(&emulator_machine_test_active->debug_requested, LIB_MEMORY_ORDER_SEQ_CST));
    emulator_machine_finish_requests(emulator_machine_test_active, EMULATOR_MACHINE_STOPPED);
    lib_test_assert(emulator_machine_test_active->debug_response_size == 0);
    lib_test_assert(emulator_machine_destroy(emulator_machine_test_active) == LIB_STATUS_OK);
}

int main(void)
{
    emulator_machine_driver invalid_driver = { 0 };
    emulator_machine *output = (emulator_machine *)&invalid_driver;
    lib_test_assert(emulator_machine_create(LIB_NULL, emulator_machine_test_frame_output, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(emulator_machine_create(LIB_NULL, emulator_machine_test_frame_output, &output)
        == LIB_STATUS_INVALID_ARGUMENT && output == LIB_NULL);
    output = (emulator_machine *)&invalid_driver;
    lib_test_assert(emulator_machine_create(&invalid_driver, emulator_machine_test_frame_output,
        &output) == LIB_STATUS_INVALID_ARGUMENT && output == LIB_NULL);
    lib_test_assert(lib_offsetof(kvm_types_window_frame_storage, frame) == 0u);
    emulator_machine_test_check(LIB_BASE_SYNC_WAIT_FAULT, 0u);
    emulator_machine_test_check(LIB_BASE_SYNC_WAIT_INVALID_ARGUMENT, 0u);
    emulator_machine_test_check(LIB_BASE_SYNC_WAIT_TIMED_OUT, 0u);
    emulator_machine_test_check(LIB_BASE_SYNC_WAIT_CANCELLED, 0u);
    emulator_machine_test_check(LIB_BASE_SYNC_WAIT_FAULT, 3u); /* A reset arriving at the failed wait. */
    emulator_machine_test_check(LIB_BASE_SYNC_WAIT_CANCELLED, 3u);
    emulator_machine_test_check(LIB_BASE_SYNC_WAIT_SIGNALED, 0u); /* Resume. */
    emulator_machine_test_check(LIB_BASE_SYNC_WAIT_SIGNALED, 1u); /* Stop. */
    emulator_machine_test_check(LIB_BASE_SYNC_WAIT_SIGNALED, 2u); /* Reset, then stop. */
    emulator_machine_test_check(LIB_BASE_SYNC_WAIT_SIGNALED, 5u); /* Debug-close/shutdown loses command wake. */
    emulator_machine_test_check(LIB_BASE_SYNC_WAIT_SIGNALED, 6u); /* Paused capture continues to a safe point. */
    emulator_machine_test_check(LIB_BASE_SYNC_WAIT_SIGNALED, 7u); /* Driver debug stop, then resume. */
    emulator_machine_test_check(LIB_BASE_SYNC_WAIT_SIGNALED, 8u); /* Capture completion precedes input. */
    emulator_machine_test_frame_status = LIB_STATUS_UNSUPPORTED;
    emulator_machine_test_check(LIB_BASE_SYNC_WAIT_SIGNALED, 0u);
    emulator_machine_test_frame_status = LIB_STATUS_INVALID_ARGUMENT;
    emulator_machine_test_check(LIB_BASE_SYNC_WAIT_SIGNALED, 0u);
    for (emulator_machine_test_pending_kind = 1u; emulator_machine_test_pending_kind <= 5u; ++emulator_machine_test_pending_kind) {
        emulator_machine_test_frame_status = LIB_STATUS_IO_ERROR;
        emulator_machine_test_check(LIB_BASE_SYNC_WAIT_SIGNALED, 0u);
        emulator_machine_test_frame_status = LIB_STATUS_OK;
        emulator_machine_test_check(LIB_BASE_SYNC_WAIT_FAULT, 0u);
        emulator_machine_test_check(LIB_BASE_SYNC_WAIT_CANCELLED, 0u);
        emulator_machine_test_check(LIB_BASE_SYNC_WAIT_FAULT, 4u);
    }
    emulator_machine_test_check_publication();
    emulator_machine_test_check_debug();
    emulator_machine_test_check_request_failures();
    return 0;
}
