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
    x86_core_base_machine_yield_budget(engine->core);
}

void runos_wake_destroy(runos_engine *engine)
{
    kvm_base_window_frame_release(&engine->previous);
    if (engine->listener) CloseThreadpoolWait(engine->listener);
    if (engine->timer) lib_win32_close_handle(engine->timer);
    if (engine->wake) lib_win32_close_handle(engine->wake);
}

lib_status runos_wake_create(runos_engine *engine)
{
    engine->wake = lib_win32_create_event_a(LIB_NULL, FALSE, FALSE, LIB_NULL);
    if (!engine->wake) return LIB_STATUS_IO_ERROR;
    /* Older hosts lack CREATE_WAITABLE_TIMER_HIGH_RESOLUTION (0x02).
     * They retain the interruptible millisecond wait. */
    engine->timer = CreateWaitableTimerExW(LIB_NULL, LIB_NULL, 0x02u,
        TIMER_MODIFY_STATE | SYNCHRONIZE);
    if (!engine->timer) {
        if (GetLastError() == ERROR_INVALID_PARAMETER) return LIB_STATUS_OK;
    } else {
        engine->listener = CreateThreadpoolWait(on_deadline, engine, LIB_NULL);
        if (engine->listener) return LIB_STATUS_OK;
    }
    runos_wake_destroy(engine);
    return LIB_STATUS_IO_ERROR;
}

static lib_bool arm_deadline(runos_engine *engine, lib_u32 delay_us)
{
    LARGE_INTEGER due;
    due.QuadPart = -(lib_i64)delay_us * 10;
    if (!SetWaitableTimer(engine->timer, &due, 0, LIB_NULL, LIB_NULL, FALSE))
        return LIB_FALSE;
    return LIB_TRUE;
}

static void drain_deadline(runos_engine *engine)
{
    SetThreadpoolWait(engine->listener, LIB_NULL, LIB_NULL);
    WaitForThreadpoolWaitCallbacks(engine->listener, TRUE);
    CancelWaitableTimer(engine->timer);
}

static lib_bool wait_halted(runos_engine *engine)
{
    const lib_u32 delay = runos_frame_wait_us(&engine->clock);
    if (!engine->timer)
        return lib_win32_wait_for_single_object(engine->wake, (delay + 999u) / 1000u) != LIB_WIN32_WAIT_FAILED;
    /* The VP listener has drained. Wait directly, giving control priority
     * when both objects are ready. Rearming clears any late timer signal. */
    if (!arm_deadline(engine, delay)) return LIB_FALSE;
    const lib_win32_handle events[] = {engine->wake, engine->timer};
    const lib_u32 result = lib_win32_wait_for_multiple_objects(2u, events, FALSE, RUNOS_MAX_WAIT_MS);
    if (result == LIB_WIN32_WAIT_FAILED) return LIB_FALSE;
    if (result != LIB_WIN32_WAIT_OBJECT_0 + 1u) CancelWaitableTimer(engine->timer);
    return LIB_TRUE;
}

static lib_bool failed(runos_engine *engine, const char *stage, int status,
    const x86_core_base_machine_run_result *vp)
{
    const runos_display *display = &engine->display;
    (void)lib_c_snprintf(engine->failure, sizeof(engine->failure),
        "%s status %d VP %d detail %08X linear %08X BAR0 %08X/%d mode %08X armed %d IDE %02X faults %u clock %d",
        stage, status, vp ? (int)vp->reason : 0, vp ? vp->detail : 0u, vp ? vp->linear_pc : 0u,
        display->pci.bars[0].base, display->pci.bars[0].enabled, nxvm_hardware_chips_svga_read(&display->chip, 0),
        display->armed, engine->ide.primary.status, engine->ide.faults, engine->clock.status);
    return LIB_FALSE;
}

enum { BUTTON_OFF, BUTTON_READY, BUTTON_PENDING, BUTTON_SENT };

static lib_bool reset(void *context)
{
    runos_engine *engine = context;
    lib_atomic_i32_store_explicit(&engine->button, BUTTON_OFF, LIB_MEMORY_ORDER_RELEASE);
    engine->failure[0] = 0;
    lib_atomic_i32_store_explicit(&engine->started, 0, LIB_MEMORY_ORDER_RELEASE);
    engine->indexed_frame = LIB_FALSE;
    kvm_base_window_frame_release(&engine->previous);
    engine->clock = (runos_heartbeat){0};
    runos_display_reset(&engine->display);
    if (engine->scsi) runos_scsi_reset(engine->scsi);
    if (engine->usb) runos_ohci_reset(engine->usb);
    runos_ide_reset(&engine->ide);
    lib_status status = runos_pci_reset(&engine->pci);
    if (status != LIB_STATUS_OK) return failed(engine, "PCI reset", status, LIB_NULL);
    engine->halted = LIB_FALSE;
    status = x86_core_base_machine_reset(engine->core);
    if (status != LIB_STATUS_OK) return failed(engine, "reset", status, LIB_NULL);
    return LIB_TRUE;
}

static void request_wake(void *context)
{
    runos_engine *engine = context;
    /* The finite wait also polls control if this notification is lost. */
    (void)lib_win32_set_event(engine->wake);
    x86_core_base_machine_yield_budget(engine->core);
}

lib_bool runos_request_power_button(runos_engine *engine)
{
    lib_i32 state = BUTTON_READY;
    if (lib_atomic_i32_compare_exchange_strong_explicit(&engine->button, &state,
        BUTTON_PENDING, LIB_MEMORY_ORDER_ACQ_REL, LIB_MEMORY_ORDER_ACQUIRE))
        request_wake(engine);
    return state != BUTTON_OFF;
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
    if (lib_atomic_i32_load_explicit(&engine->button, LIB_MEMORY_ORDER_ACQUIRE) == BUTTON_PENDING) {
        runos_power_button(engine->power);
        lib_atomic_i32_store_explicit(&engine->button, BUTTON_SENT, LIB_MEMORY_ORDER_RELEASE);
        engine->halted = LIB_FALSE;
    }
    const lib_u32 size = lib_atomic_u32_load_explicit(&engine->viewport, LIB_MEMORY_ORDER_ACQUIRE);
    if (runos_viewport_ready(&engine->clock, size != engine->display.viewport)) {
        runos_display_viewport(&engine->display, size);
        engine->halted = LIB_FALSE;
    }
    if (engine->halted) {
        if (!wait_halted(engine)) return failed(engine, "halt wait", (int)GetLastError(), LIB_NULL);
        engine->halted = LIB_FALSE;
    } else {
        x86_core_base_machine_run_result result = {0};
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
        const x86_core_base_machine_run_budget slice = {
            .ticks = budget_us * (RUNOS_TICKS_PER_SECOND / 1000000u)
        };
        if (engine->timer && wake_us) {
            if (!arm_deadline(engine, wake_us))
                return failed(engine, "timer", (int)GetLastError(), LIB_NULL);
            SetThreadpoolWait(engine->listener, engine->timer, LIB_NULL);
        }
        const lib_status status = x86_core_base_machine_run(engine->core, slice, &result);
        if (engine->timer && wake_us) drain_deadline(engine);
        if (status == LIB_STATUS_OK && engine->power && engine->power->shutdown)
            return emulator_machine_stop(engine->host);
        /* CF9 is the only Machine stop producer here. Core has already
         * cold-reset the board. Start the new clock without resetting twice. */
        if (status == LIB_STATUS_OK && result.reason == X86_CORE_BASE_MACHINE_STOP_REQUESTED) {
            lib_atomic_i32_store_explicit(&engine->button, BUTTON_OFF, LIB_MEMORY_ORDER_RELEASE);
            runos_display_reset(&engine->display);
            if (engine->scsi) runos_scsi_reset(engine->scsi);
            if (engine->usb) runos_ohci_reset(engine->usb);
            runos_ide_reset(&engine->ide);
            const lib_status pci = runos_pci_reset(&engine->pci);
            if (pci != LIB_STATUS_OK) return failed(engine, "CF9 PCI", pci, &result);
            engine->indexed_frame = LIB_FALSE;
            kvm_base_window_frame_release(&engine->previous);
            engine->clock = (runos_heartbeat){0};
            runos_heartbeat_set(&engine->clock, LIB_TRUE);
            if (engine->clock.status != LIB_STATUS_OK)
                return failed(engine, "CF9 clock", engine->clock.status, &result);
            return LIB_TRUE;
        }
        if (status != LIB_STATUS_OK || (result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET &&
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT)) {
            return failed(engine, "execution", status, &result);
        }
        engine->halted = result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
            result.ticks == 0u;
        /* Re-arm after guest acknowledgement so cancelling shutdown permits another press. */
        const lib_i32 button = lib_atomic_i32_load_explicit(&engine->button, LIB_MEMORY_ORDER_RELAXED);
        if (!engine->power || !runos_power_button_enabled(engine->power)) {
            if (button != BUTTON_OFF)
                lib_atomic_i32_store_explicit(&engine->button, BUTTON_OFF, LIB_MEMORY_ORDER_RELEASE);
        } else if (button == BUTTON_OFF || (button == BUTTON_SENT && !runos_power_button_pending(engine->power))) {
            lib_atomic_i32_store_explicit(&engine->button, BUTTON_READY, LIB_MEMORY_ORDER_RELEASE);
        }
        if (!lib_atomic_i32_load_explicit(&engine->started, LIB_MEMORY_ORDER_RELAXED))
            lib_atomic_i32_store_explicit(&engine->started, 1, LIB_MEMORY_ORDER_RELEASE);
    }
    const lib_status settled = runos_settle(engine);
    if (settled != LIB_STATUS_OK) return failed(engine, "settle", settled, LIB_NULL);
    if (runos_ide_service(&engine->ide, engine->board)) engine->halted = LIB_FALSE;
    runos_scsi *scsi = engine->scsi;
    if (scsi && runos_scsi_service(scsi)) engine->halted = LIB_FALSE;
    if (engine->usb && runos_ohci_service(engine->usb, engine->clock.target_ticks))
        engine->halted = LIB_FALSE;
    engine->callback(engine->callback_context);
    return LIB_TRUE;
}

/* Emulator requires both hooks even before the board exposes input or video. */
static void deliver_input(void *context, const kvm_types_input_event *event)
{
    (void)context;
    (void)event;
}

static lib_status copy_frame(void *context, kvm_types_window_frame_storage *frame,
    lib_bool *produced)
{
    (void)context;
    (void)frame;
    *produced = LIB_FALSE;
    return LIB_STATUS_OK;
}

emulator_machine_driver runos_driver(runos_engine *engine)
{
    lib_atomic_i32_initialize(&engine->button, BUTTON_OFF);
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
