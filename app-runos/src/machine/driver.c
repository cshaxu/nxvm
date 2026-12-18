#include "lib/types/file_interface.h"
#include "driver_interface.h"

static lib_bool reset(void *context)
{
    runos_engine *engine = context;
    lib_atomic_i32_store_explicit(&engine->started, 0, LIB_MEMORY_ORDER_RELEASE);
    engine->clock = (runos_heartbeat){0};
    engine->display.mode = 0u;
    runos_ide_reset(&engine->ide);
    if (runos_pci_reset(&engine->pci) != LIB_STATUS_OK) return LIB_FALSE;
    engine->halted = LIB_FALSE;
    lib_status status = x86_core_machine_reset(engine->core);
    if (status != LIB_STATUS_OK) lib_c_fprintf(lib_c_stderr, "Reset failed (%d)\n", status);
    return status == LIB_STATUS_OK;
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
            engine->clock.wait_ms);
        if (wait != BASE_SYNC_WAIT_SIGNALED && wait != BASE_SYNC_WAIT_TIMED_OUT)
            return LIB_FALSE;
        engine->halted = LIB_FALSE;
    } else {
        const x86_core_machine_run_budget slice = {.ticks = 1000000u}; /* 1 ms */
        x86_core_machine_run_result result = {0};
        const lib_status status = x86_core_machine_run(engine->core, slice, &result);
        /* CF9 is the only Machine stop producer here. Core has already
         * cold-reset the board. Start the new clock without resetting twice. */
        if (status == LIB_STATUS_OK && result.reason == X86_CORE_MACHINE_STOP_REQUESTED) {
            engine->display.mode = 0u;
            runos_ide_reset(&engine->ide);
            if (runos_pci_reset(&engine->pci) != LIB_STATUS_OK) return LIB_FALSE;
            engine->clock = (runos_heartbeat){0};
            runos_heartbeat_set(&engine->clock, LIB_TRUE);
            return engine->clock.status == LIB_STATUS_OK;
        }
        if (status != LIB_STATUS_OK || (result.reason != X86_CORE_MACHINE_STOP_BUDGET &&
            result.reason != X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT)) {
            lib_c_fprintf(lib_c_stderr, "VP stopped (status %d, reason %d)\n",
                status, result.reason);
            return LIB_FALSE;
        }
        engine->halted = result.reason == X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
            result.ticks == 0u;
        if (!lib_atomic_i32_load_explicit(&engine->started, LIB_MEMORY_ORDER_RELAXED))
            lib_atomic_i32_store_explicit(&engine->started, 1, LIB_MEMORY_ORDER_RELEASE);
    }
    if (runos_settle(engine) != LIB_STATUS_OK) return LIB_FALSE;
    if (runos_ide_service(&engine->ide, engine->board)) engine->halted = LIB_FALSE;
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
    lib_atomic_i32_initialize(&engine->window, 0);
    lib_atomic_i32_initialize(&engine->started, 0);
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
