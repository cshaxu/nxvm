#include "driver.h"

static lib_bool reset(void *context)
{
    runos_engine *engine = context;
    lib_atomic_i32_store_explicit(&engine->boot_halted, 0, LIB_MEMORY_ORDER_RELEASE);
    engine->clock = (runos_heartbeat){0};
    engine->halted = LIB_FALSE;
    return x86_core_machine_reset(engine->core) == LIB_STATUS_OK;
}

static void request_wake(void *context)
{
    runos_engine *engine = context;
    /* The finite wait also polls control if this notification is lost. */
    (void)base_sync_event_signal(engine->wake);
}

static void request_stop(void *context)
{
    runos_engine *engine = context;
    lib_atomic_i32_store_explicit(&engine->stop, 1, LIB_MEMORY_ORDER_RELEASE);
    request_wake(context);
}

static void set_heartbeat(void *context, lib_bool enabled)
{
    runos_engine *engine = context;
    runos_heartbeat_set(&engine->clock, enabled);
}

static void set_callback(void *context, emulator_machine_executor_callback callback,
    void *callback_context)
{
    runos_engine *engine = context;
    engine->callback = callback;
    engine->callback_context = callback_context;
}

static lib_bool run(void *context)
{
    runos_engine *engine = context;
    /* Emulator owns the stop decision. A late edge from a previous reset
     * can yield this slice, but cannot stop the next generation. */
    if (lib_atomic_i32_exchange_explicit(&engine->stop, 0, LIB_MEMORY_ORDER_ACQ_REL))
        return LIB_TRUE;

    if (engine->halted) {
        const base_sync_wait_result wait = base_sync_event_wait(engine->wake,
            runos_wait_ms(&engine->clock));
        if (wait != BASE_SYNC_WAIT_SIGNALED && wait != BASE_SYNC_WAIT_TIMED_OUT)
            return LIB_FALSE;
        engine->halted = LIB_FALSE;
    } else {
        const x86_core_machine_run_budget slice = {.ticks = 1000000u}; /* 1 ms */
        x86_core_machine_run_result result;
        if (x86_core_machine_run(engine->core, slice, &result) != LIB_STATUS_OK)
            return LIB_FALSE;
        engine->halted = result.reason == X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
        if (!engine->halted && result.reason != X86_CORE_MACHINE_STOP_BUDGET)
            return LIB_FALSE;
    }
    if (runos_settle(&engine->clock, engine->core) != LIB_STATUS_OK)
        return LIB_FALSE;
    if (engine->halted)
        lib_atomic_i32_store_explicit(&engine->boot_halted, 1, LIB_MEMORY_ORDER_RELEASE);
    engine->callback(engine->callback_context);
    return LIB_TRUE;
}

/* Emulator requires both hooks even before the board exposes input or video. */
static void deliver_input(void *context, const kvm_input_event *event)
{
    (void)context;
    (void)event;
}

static lib_status copy_frame(void *context, kvm_window_frame_storage *frame,
    kvm_console_text_frame *console, lib_bool *produced)
{
    (void)context;
    (void)frame;
    (void)console;
    *produced = LIB_FALSE;
    return LIB_STATUS_OK;
}

emulator_machine_driver runos_driver(runos_engine *engine)
{
    lib_atomic_i32_initialize(&engine->boot_halted, 0);
    return (emulator_machine_driver){
        .context = engine,
        .reset = reset,
        .run = run,
        .request_stop = request_stop,
        .request_wake = request_wake,
        .set_heartbeat = set_heartbeat,
        .set_executor_callback = set_callback,
        .deliver_input = deliver_input,
        .copy_frame = copy_frame
    };
}
