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
    kvm_window_frame_release(&engine->previous);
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

static lib_bool arm_deadline(runos_engine *engine, lib_u32 delay_us)
{
    LARGE_INTEGER due;
    due.QuadPart = -(lib_i64)delay_us * 10;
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
    const lib_u32 delay = runos_frame_wait_us(&engine->clock);
    if (!engine->timer) return base_sync_event_wait(engine->wake, (delay + 999u) / 1000u);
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

static lib_bool failed(runos_engine *engine, const char *stage, int status,
    const x86_core_machine_run_result *vp)
{
    const runos_display *display = &engine->display;
    (void)lib_c_snprintf(engine->failure, sizeof(engine->failure),
        "%s status %d VP %d detail %08X linear %08X BAR0 %08X/%d mode %08X armed %d IDE %02X faults %u clock %d",
        stage, status, vp ? (int)vp->reason : 0, vp ? vp->detail : 0u, vp ? vp->linear_pc : 0u,
        display->pci.bars[0].base, display->pci.bars[0].enabled, display->chip.mode,
        display->chip.armed, engine->ide.status, engine->ide.faults, engine->clock.status);
    return LIB_FALSE;
}

static lib_bool reset(void *context)
{
    runos_engine *engine = context;
    engine->failure[0] = 0;
    lib_atomic_i32_store_explicit(&engine->started, 0, LIB_MEMORY_ORDER_RELEASE);
    engine->indexed_frame = LIB_FALSE;
    kvm_window_frame_release(&engine->previous);
    engine->clock = (runos_heartbeat){0};
    runos_display_reset(&engine->display);
    runos_ide_reset(&engine->ide);
    lib_status status = runos_pci_reset(&engine->pci);
    if (status != LIB_STATUS_OK) return failed(engine, "PCI reset", status, LIB_NULL);
    engine->halted = LIB_FALSE;
    status = x86_core_machine_reset(engine->core);
    if (status != LIB_STATUS_OK) return failed(engine, "reset", status, LIB_NULL);
    return LIB_TRUE;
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
    if (runos_viewport_ready(&engine->clock, size != engine->display.chip.viewport)) {
        runos_display_viewport(&engine->display, size);
        engine->halted = LIB_FALSE;
    }
    if (engine->halted) {
        const base_sync_wait_result wait = wait_halted(engine);
        if (wait != BASE_SYNC_WAIT_SIGNALED && wait != BASE_SYNC_WAIT_TIMED_OUT)
            return failed(engine, "halt wait", wait, LIB_NULL);
        engine->halted = LIB_FALSE;
    } else {
        x86_core_machine_run_result result = {0};
        /* A busy VP may outlive the next device edge on a coarse host
         * timer. Use the same deadline as HLT, capped for pending input. */
        lib_u32 delay = runos_frame_wait_us(&engine->clock);
        if (engine->clock.motion_frames && delay > 1000u) delay = 1000u;
        /* Amortize partition clock transitions until the next edge.
         * Core still caps individual VP entries at 1 ms. DMA, input
         * and stop yield early. Retain polling without a wake timer. */
        const lib_u32 span = engine->timer && delay ? (delay > 4000u ? 4000u : delay) : 1000u;
        /* A DMA write needs one real VP slice before completion. Wake a
         * blocked VP at that same deadline, even without a display edge. */
        const lib_bool writing = engine->ide.write_phase == RUNOS_WRITE_SLICE;
        const lib_u32 budget_us = writing ? 100u : span;
        const lib_u32 wake_us = writing ? budget_us : delay;
        const x86_core_machine_run_budget slice = {
            .ticks = budget_us * (RUNOS_TICKS_PER_SECOND / 1000000u)
        };
        if (engine->timer && wake_us && !arm_deadline(engine, wake_us))
            return failed(engine, "timer", (int)GetLastError(), LIB_NULL);
        const lib_status status = x86_core_machine_run(engine->core, slice, &result);
        if (engine->timer && wake_us) drain_deadline(engine);
        if (status == LIB_STATUS_OK && engine->power && engine->power->shutdown)
            return emulator_machine_stop(engine->host);
        /* CF9 is the only Machine stop producer here. Core has already
         * cold-reset the board. Start the new clock without resetting twice. */
        if (status == LIB_STATUS_OK && result.reason == X86_CORE_MACHINE_STOP_REQUESTED) {
            runos_display_reset(&engine->display);
            runos_ide_reset(&engine->ide);
            const lib_status pci = runos_pci_reset(&engine->pci);
            if (pci != LIB_STATUS_OK) return failed(engine, "CF9 PCI", pci, &result);
            engine->indexed_frame = LIB_FALSE;
            kvm_window_frame_release(&engine->previous);
            engine->clock = (runos_heartbeat){0};
            runos_heartbeat_set(&engine->clock, LIB_TRUE);
            if (engine->clock.status != LIB_STATUS_OK)
                return failed(engine, "CF9 clock", engine->clock.status, &result);
            return LIB_TRUE;
        }
        if (status != LIB_STATUS_OK || (result.reason != X86_CORE_MACHINE_STOP_BUDGET &&
            result.reason != X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT)) {
            return failed(engine, "execution", status, &result);
        }
        engine->halted = result.reason == X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
            result.ticks == 0u;
        if (!lib_atomic_i32_load_explicit(&engine->started, LIB_MEMORY_ORDER_RELAXED))
            lib_atomic_i32_store_explicit(&engine->started, 1, LIB_MEMORY_ORDER_RELEASE);
    }
    const lib_status settled = runos_settle(engine);
    if (settled != LIB_STATUS_OK) return failed(engine, "settle", settled, LIB_NULL);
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
