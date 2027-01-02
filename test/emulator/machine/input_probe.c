#include "input_probe_interface.h"
#include "lib/types/atomic_interface.h"
#include "lib/types/test_interface.h"
#include "emulator/machine/input_queue.h"

static lib_size emulator_machine_test_count, emulator_machine_test_limit;
static lib_status emulator_machine_test_rejection;

static lib_status emulator_machine_test_push(emulator_machine_input_queue *queue,
    const kvm_types_input_event *event)
{
    ++emulator_machine_test_count;
    return emulator_machine_input_queue_push(queue, event);
}
#define emulator_machine_input_queue_push emulator_machine_test_push
#include "../../lib/base/sync_probe_interface.h"
#include "../../lib/types/allocation_interface.h"
#include "emulator/machine/machine.c"
#undef emulator_machine_input_queue_push

lib_size emulator_machine_test_attempts(void) { return emulator_machine_test_count; }

static void emulator_machine_test_wake(void *context)
{
    emulator_machine *machine = context;
    if (emulator_machine_test_rejection == LIB_STATUS_INVALID_STATE &&
        emulator_machine_test_count == emulator_machine_test_limit)
        emulator_machine_input_queue_admit(&machine->input_queue, LIB_FALSE);
}

/* With the executor stopped, only this test owns the pending input. */
void emulator_machine_test_admit(emulator_machine *machine, lib_size count, lib_status rejection)
{
    emulator_machine_input_queue *queue = &machine->input_queue;
    emulator_machine_input_queue_clear(queue);
    emulator_machine_test_count = 0;
    emulator_machine_test_limit = count;
    emulator_machine_test_rejection = rejection;
    machine->driver.context = machine;
    machine->driver.request_wake = emulator_machine_test_wake;
    emulator_machine_input_queue_admit(queue, (rejection != LIB_STATUS_INVALID_STATE || count != 0u) ? LIB_TRUE : LIB_FALSE);
    if (rejection == LIB_STATUS_LIMIT_EXCEEDED) {
        for (lib_size i = count + 1u; i < EMULATOR_MACHINE_INPUT_QUEUE_CAPACITY; ++i)
            lib_test_assert(emulator_machine_input_queue_push(queue, &(kvm_types_input_event){0}) == LIB_STATUS_OK);
    }
}

lib_bool emulator_machine_test_take(emulator_machine *machine, kvm_types_input_event *event)
{
    while (emulator_machine_input_queue_pop(&machine->input_queue, event))
        if (event->data.key.scan_code) return LIB_TRUE;
    return LIB_FALSE;
}

static void emulator_machine_test_idle(void *context) { (void)context; }
static _Thread_local emulator_machine_executor_callback emulator_machine_test_execute;
static _Thread_local void *emulator_machine_test_data;
static lib_bool emulator_machine_test_reset(void *context) { (void)context; return LIB_TRUE; }
static lib_bool emulator_machine_test_run(void *context)
{
    (void)context;
    emulator_machine_test_execute(emulator_machine_test_data);
    return LIB_TRUE;
}

static void emulator_machine_test_state(void *event, emulator_machine_state state, lib_u32 generation)
{
    (void)generation;
    if (state == EMULATOR_MACHINE_RESET_COMPLETED) lib_base_sync_event_signal(event);
}

void emulator_machine_test_reset_paused(emulator_machine *machine)
{
    lib_base_sync_event *ready;
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &ready) == LIB_STATUS_OK);
    emulator_machine_set_state_sink(machine, emulator_machine_test_state, ready);
    lib_test_assert(emulator_machine_reset(machine));
    lib_test_assert(lib_base_sync_event_wait(ready, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    emulator_machine_set_state_sink(machine, LIB_NULL, LIB_NULL);
    lib_base_sync_event_destroy(ready);
}
static void emulator_machine_test_heartbeat(void *context, lib_bool on) { (void)context; (void)on; }
static void emulator_machine_test_callback(void *context, emulator_machine_executor_callback callback, void *data)
{ (void)context; emulator_machine_test_execute = callback; emulator_machine_test_data = data; }
static void emulator_machine_test_input(void *context, const kvm_types_input_event *event)
{ (void)context; (void)event; }
static lib_status emulator_machine_test_frame(void *context, kvm_types_window_frame_storage *frame, lib_bool *produced)
{ (void)context; (void)frame; *produced = LIB_FALSE; return LIB_STATUS_OK; }
static lib_status emulator_machine_test_capture(void *context, lib_u32 generation, kvm_types_frame_fill fill,
    void *source, const kvm_types_window_frame **frame)
{ (void)context; (void)generation; (void)fill; (void)source; *frame = LIB_NULL; return LIB_STATUS_OK; }

emulator_machine_driver emulator_machine_test_driver(emulator_machine_driver driver)
{
    driver.reset = emulator_machine_test_reset;
    driver.run = emulator_machine_test_run;
    driver.request_stop = driver.request_wake = emulator_machine_test_idle;
    driver.set_heartbeat = emulator_machine_test_heartbeat;
    driver.set_executor_callback = emulator_machine_test_callback;
    driver.deliver_input = emulator_machine_test_input;
    driver.copy_frame = emulator_machine_test_frame;
    return driver;
}

emulator_machine *emulator_machine_test_stopped(emulator_machine_driver driver)
{
    emulator_machine *machine;
    driver = emulator_machine_test_driver(driver);
    lib_test_assert(emulator_machine_create(&driver, (kvm_types_frame_output){
        .capture = emulator_machine_test_capture, .invalidate = emulator_machine_test_idle }, &machine) == LIB_STATUS_OK);
    return machine;
}

/* A single caller services its own debug requests at the wait boundary.
 * Keep the real lease, request buffers, driver, completion and result path. */
static emulator_machine *emulator_machine_test_debug_machine;
static void emulator_machine_test_service(void)
{
    emulator_machine_service_debug(emulator_machine_test_debug_machine);
}

emulator_machine *emulator_machine_test_debug_loop(emulator_machine_driver driver)
{
    lib_base_test_sync.manual = LIB_TRUE;
    emulator_machine *machine = emulator_machine_test_stopped(driver);
    lib_base_test_sync.manual = LIB_FALSE;
    lib_atomic_i32_store_explicit(&machine->pause_requested, 1, LIB_MEMORY_ORDER_SEQ_CST);
    lib_atomic_i32_store_explicit(&machine->state, EMULATOR_MACHINE_PAUSED, LIB_MEMORY_ORDER_SEQ_CST);
    emulator_machine_test_debug_machine = machine;
    lib_base_test_sync.before_wait = emulator_machine_test_service;
    return machine;
}

/* A parked executor leaves the effect of each control request observable. */
static void emulator_machine_test_park(void *context, const lib_base_sync_task *task)
{
    (void)context;
    lib_test_assert(lib_base_sync_wait_any(LIB_NULL, 0u, task, LIB_UINT32_MAX, LIB_NULL) == LIB_BASE_SYNC_WAIT_CANCELLED);
}

emulator_machine *emulator_machine_test_parked(void)
{
    lib_base_test_sync.manual = LIB_TRUE;
    emulator_machine *machine = emulator_machine_test_stopped((emulator_machine_driver){0});
    lib_base_test_sync.manual = LIB_FALSE;
    lib_test_assert(lib_base_sync_task_create(emulator_machine_test_park, LIB_NULL, &machine->worker) == LIB_STATUS_OK);
    return machine;
}

void emulator_machine_test_stage(emulator_machine *machine, emulator_machine_state state, lib_u32 run)
{
    lib_atomic_i32_store_explicit(&machine->state, state, LIB_MEMORY_ORDER_SEQ_CST);
    lib_atomic_u32_store_explicit(&machine->run_generation, run, LIB_MEMORY_ORDER_SEQ_CST);
    lib_atomic_i32_store_explicit(&machine->pause_requested, state == EMULATOR_MACHINE_PAUSED, LIB_MEMORY_ORDER_SEQ_CST);
    lib_atomic_i32_store_explicit(&machine->stop_requested, 0, LIB_MEMORY_ORDER_SEQ_CST);
    lib_atomic_i32_store_explicit(&machine->reset_requested, 0, LIB_MEMORY_ORDER_SEQ_CST);
}

lib_bool emulator_machine_test_pausing(emulator_machine *machine)
{ return lib_atomic_i32_load_explicit(&machine->pause_requested, LIB_MEMORY_ORDER_SEQ_CST) != 0; }

lib_bool emulator_machine_test_stopping(emulator_machine *machine)
{ return lib_atomic_i32_load_explicit(&machine->stop_requested, LIB_MEMORY_ORDER_SEQ_CST) != 0; }

lib_bool emulator_machine_test_resetting(emulator_machine *machine)
{ return lib_atomic_i32_load_explicit(&machine->reset_requested, LIB_MEMORY_ORDER_SEQ_CST) != 0; }

void emulator_machine_test_fail_start(lib_status status)
{
    lib_base_test_sync.start_failure = status;
}

/* Exercise the retryable post-retirement failure, never the fatal live-worker case. */
void emulator_machine_test_fail_cleanup(emulator_machine *machine)
{
    if (machine) {
        lib_test_assert(lib_base_sync_task_request_cancel(machine->worker) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_task_join(machine->worker) == LIB_STATUS_OK);
    }
    lib_base_test_sync.fail_join = machine != LIB_NULL;
}

lib_size emulator_machine_test_live(void) { return lib_types_test_live(); }

void *emulator_machine_test_sinks(emulator_machine *machine)
{
    lib_test_assert(machine->state_sink && machine->frame_sink && machine->state_context == machine->frame_context);
    machine->frame_sink(machine->frame_context, 1u, LIB_TRUE, 17u);
    for (lib_u32 i = 0; i <= EMULATOR_MACHINE_RESET_COMPLETED; ++i)
        machine->state_sink(machine->state_context, (emulator_machine_state)i, 17u + i);
    return machine->state_context;
}
