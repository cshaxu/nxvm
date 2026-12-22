#include "lib/types/atomic_interface.h"
#include "x86-core-base/machine/yield_interface.h"
#include "../board/power_interface.h"
#include "../board/resources_interface.h"
#include "lib/types/file_interface.h"
#include "driver_interface.h"

/* This one-shot timer only wakes the executor. The heartbeat still
 * decides when the next guest edge is due. */
static void CALLBACK on_deadline(PTP_CALLBACK_INSTANCE instance, void *context,
    PTP_WAIT listener, TP_WAIT_RESULT result)
{
    (void)instance;
    (void)listener;
    (void)result;
    runos_engine *engine = context;
    if (engine->halted) (void)base_sync_event_signal(engine->elapsed);
    else x86_core_machine_yield_budget(engine->core);
}

void runos_wake_destroy(runos_engine *engine)
{
    if (engine->listener) CloseThreadpoolWait(engine->listener);
    if (engine->timer) lib_win32_close_handle(engine->timer);
    base_sync_event_destroy(engine->elapsed);
    base_sync_event_destroy(engine->wake);
}

lib_status runos_wake_create(runos_engine *engine)
{
    lib_status status = base_sync_event_create(BASE_SYNC_EVENT_AUTO_RESET, &engine->wake);
    if (status != LIB_STATUS_OK) return status;
    /* Older hosts lack CREATE_WAITABLE_TIMER_HIGH_RESOLUTION (0x02).
     * They retain the interruptible millisecond wait. */
    engine->timer = CreateWaitableTimerExW(LIB_NULL, LIB_NULL, 0x02u,
        TIMER_MODIFY_STATE | SYNCHRONIZE);
    if (!engine->timer) {
        if (GetLastError() == ERROR_INVALID_PARAMETER) return LIB_STATUS_OK;
        status = LIB_STATUS_IO_ERROR;
    } else {
        status = base_sync_event_create(BASE_SYNC_EVENT_AUTO_RESET, &engine->elapsed);
        if (status == LIB_STATUS_OK) {
            engine->listener = CreateThreadpoolWait(on_deadline, engine, LIB_NULL);
            if (engine->listener) return LIB_STATUS_OK;
            status = LIB_STATUS_IO_ERROR;
        }
    }
    runos_wake_destroy(engine);
    return status;
}

static lib_bool arm_deadline(runos_engine *engine, lib_u32 delay)
{
    LARGE_INTEGER due;
    due.QuadPart = -(lib_i64)delay * 10000;
    if (!SetWaitableTimer(engine->timer, &due, 0, LIB_NULL, LIB_NULL, FALSE))
        return LIB_FALSE;
    SetThreadpoolWait(engine->listener, engine->timer, LIB_NULL);
    return LIB_TRUE;
}

static void drain_deadline(runos_engine *engine)
{
    SetThreadpoolWait(engine->listener, LIB_NULL, LIB_NULL);
    WaitForThreadpoolWaitCallbacks(engine->listener, TRUE);
    CancelWaitableTimer(engine->timer);
}

static base_sync_wait_result wait_halted(runos_engine *engine)
{
    const lib_u32 delay = runos_frame_wait_ms(&engine->clock);
    if (!engine->timer) return base_sync_event_wait(engine->wake, delay);
    if (!arm_deadline(engine, delay)) return BASE_SYNC_WAIT_FAULT;
    base_sync_event *events[] = {engine->wake, engine->elapsed};
    lib_u32 index;
    const base_sync_wait_result wait = base_sync_wait_any(events, 2u, LIB_NULL,
        RUNOS_MAX_WAIT_MS, &index);
    /* Quiesce before reuse, reset or teardown. Never consume a concurrent
     * control notification while clearing the old timer generation. */
    drain_deadline(engine);
    if (wait == BASE_SYNC_WAIT_SIGNALED && index == 1u) return BASE_SYNC_WAIT_TIMED_OUT;
    if (base_sync_event_reset(engine->elapsed) != LIB_STATUS_OK) return BASE_SYNC_WAIT_FAULT;
    return wait;
}

static lib_bool reset(void *context)
{
    runos_engine *engine = context;
    lib_atomic_i32_store_explicit(&engine->started, 0, LIB_MEMORY_ORDER_RELEASE);
    engine->indexed_frame = LIB_NULL;
    engine->clock = (runos_heartbeat){0};
    runos_display_reset(&engine->display);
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
    x86_core_machine_yield_budget(engine->core);
}

void runos_request_viewport(runos_engine *engine, lib_u32 size)
{
    lib_atomic_u32_store_explicit(&engine->viewport, size, LIB_MEMORY_ORDER_RELEASE);
    request_wake(engine);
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

    /* Consume the latest session request at a Machine boundary. Only
     * this thread changes device state and drives the interrupt line. */
    const lib_u32 size = lib_atomic_u32_load_explicit(&engine->viewport, LIB_MEMORY_ORDER_ACQUIRE);
    if (size != engine->display.chip.viewport) {
        runos_display_viewport(&engine->display, size);
        engine->halted = LIB_FALSE;
    }
    if (engine->halted) {
        const base_sync_wait_result wait = wait_halted(engine);
        if (wait != BASE_SYNC_WAIT_SIGNALED && wait != BASE_SYNC_WAIT_TIMED_OUT)
            return LIB_FALSE;
        engine->halted = LIB_FALSE;
    } else {
        x86_core_machine_run_result result = {0};
        /* A busy VP may outlive the next device edge on a coarse host
         * timer. Use the same deadline as HLT, capped for pending input. */
        const lib_u32 delay = engine->clock.motion_frames ? 1u : runos_frame_wait_ms(&engine->clock);
        /* Amortize partition clock transitions until the next edge.
         * Core still caps individual VP entries at 1 ms. DMA, input
         * and stop yield early. Retain polling without a wake timer. */
        const lib_u32 span = engine->timer && delay ? (delay > 4u ? 4u : delay) : 1u;
        const x86_core_machine_run_budget slice = {
            .ticks = engine->ide.write_phase == RUNOS_WRITE_SLICE ?
                RUNOS_TICKS_PER_SECOND / 10000u : span * 1000000u
        };
        if (engine->timer && delay && !arm_deadline(engine, delay)) return LIB_FALSE;
        const lib_status status = x86_core_machine_run(engine->core, slice, &result);
        if (engine->timer && delay) drain_deadline(engine);
        if (status == LIB_STATUS_OK && engine->power && engine->power->shutdown)
            return emulator_machine_stop(engine->host);
        /* CF9 is the only Machine stop producer here. Core has already
         * cold-reset the board. Start the new clock without resetting twice. */
        if (status == LIB_STATUS_OK && result.reason == X86_CORE_MACHINE_STOP_REQUESTED) {
            runos_display_reset(&engine->display);
            runos_ide_reset(&engine->ide);
            if (runos_pci_reset(&engine->pci) != LIB_STATUS_OK) return LIB_FALSE;
            engine->indexed_frame = LIB_NULL;
            engine->clock = (runos_heartbeat){0};
            runos_heartbeat_set(&engine->clock, LIB_TRUE);
            return engine->clock.status == LIB_STATUS_OK;
        }
        if (status != LIB_STATUS_OK || (result.reason != X86_CORE_MACHINE_STOP_BUDGET &&
            result.reason != X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT)) {
            lib_c_fprintf(lib_c_stderr, "VP stopped (status %d, reason %d, detail %08X, linear %08X)\n",
                status, result.reason, result.detail, result.linear_pc);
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
    lib_atomic_u32_initialize(&engine->viewport, 0);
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
