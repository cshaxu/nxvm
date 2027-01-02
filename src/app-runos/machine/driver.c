#include "../board/input_interface.h"
#include "lib/types/atomic_interface.h"
#include "x86-core-base/machine/yield_interface.h"
#include "../board/power_interface.h"
#include "../board/resources_interface.h"
#include "lib/types/file_interface.h"
#include "driver_interface.h"
#include <mmsystem.h>

/* Wait callbacks only yield the VP. Machine services devices and
 * decides which guest interrupts are due on its own thread. */
static void CALLBACK app_runos_machine_yield_slice(PTP_CALLBACK_INSTANCE instance, void *context,
    PTP_WAIT listener, TP_WAIT_RESULT result)
{
    (void)instance;
    (void)listener;
    (void)result;
    app_runos_machine_engine *engine = context;
    x86_core_base_machine_yield_budget(engine->core);
}

void app_runos_machine_wake_destroy(app_runos_machine_engine *engine)
{
    app_runos_machine_gpu_destroy(&engine->gpu);
    kvm_base_window_frame_release(&engine->history.previous);
    if (engine->device_listener) CloseThreadpoolWait(engine->device_listener);
    if (engine->listener) CloseThreadpoolWait(engine->listener);
    if (engine->timer) lib_win32_close_handle(engine->timer);
    if (engine->wake) lib_win32_close_handle(engine->wake);
}

lib_status app_runos_machine_wake_create(app_runos_machine_engine *engine)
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
        engine->listener = CreateThreadpoolWait(app_runos_machine_yield_slice, engine, LIB_NULL);
        engine->device_listener = CreateThreadpoolWait(app_runos_machine_yield_slice, engine, LIB_NULL);
        if (engine->listener && engine->device_listener) return LIB_STATUS_OK;
    }
    app_runos_machine_wake_destroy(engine);
    return LIB_STATUS_IO_ERROR;
}

static lib_bool app_runos_machine_arm_deadline(app_runos_machine_engine *engine, lib_u32 delay_us)
{
    /* Both wait paths arm before listening. SetWaitableTimer replaces
     * the private one-shot and clears any previous signal. */
    LARGE_INTEGER due;
    due.QuadPart = -(lib_i64)delay_us * 10;
    return SetWaitableTimer(engine->timer, &due, 0, LIB_NULL, LIB_NULL, FALSE) != FALSE;
}

static void app_runos_machine_drain_wait(PTP_WAIT listener)
{
    SetThreadpoolWait(listener, LIB_NULL, LIB_NULL);
    WaitForThreadpoolWaitCallbacks(listener, TRUE);
}

static lib_bool app_runos_machine_wait_halted(app_runos_machine_engine *engine, lib_u32 delay)
{
    if (!engine->timer)
        return lib_win32_wait_for_single_object(engine->wake, (delay + 999u) / 1000u) != LIB_WIN32_WAIT_FAILED;
    /* The VP listener has drained. Wait directly, giving control priority
     * when both objects are ready. Rearming clears any late timer signal. */
    if (!app_runos_machine_arm_deadline(engine, delay)) return LIB_FALSE;
    const lib_win32_handle events[] = {engine->wake, engine->timer, engine->gpu.ready};
    const lib_bool rendering = engine->gpu.submitted && engine->gpu.ready;
    return lib_win32_wait_for_multiple_objects(rendering ? 3u : 2u, events, FALSE, APP_RUNOS_MACHINE_MAX_WAIT_MS)
        != LIB_WIN32_WAIT_FAILED;
}

static lib_bool app_runos_machine_failed(app_runos_machine_engine *engine, const char *stage, int status,
    const x86_core_base_machine_run_result *vp)
{
    const app_runos_board_display *display = &engine->display;
    (void)lib_c_snprintf(engine->failure, sizeof(engine->failure),
        "%s status %d VP %d detail %08X linear %08X BAR0 %08X/%d mode %08X armed %d IDE %02X faults %u clock %d",
        stage, status, vp ? (int)vp->reason : 0, vp ? vp->detail : 0u, vp ? vp->linear_pc : 0u,
        display->pci.bars[0].base, display->pci.bars[0].enabled, ibmpc_hardware_chips_svga_read(&display->chip, 0),
        display->armed, engine->ide.primary.status, engine->ide.faults, engine->clock.status);
    return LIB_FALSE;
}

enum { APP_RUNOS_MACHINE_BUTTON_OFF, APP_RUNOS_MACHINE_BUTTON_READY, APP_RUNOS_MACHINE_BUTTON_PENDING, APP_RUNOS_MACHINE_BUTTON_SENT };

/* A new time origin also invalidates the previous raster comparison. */
static void app_runos_machine_reset_epoch(app_runos_machine_engine *engine)
{
    engine->indexed_frame = LIB_FALSE;
    kvm_base_window_frame_release(&engine->history.previous);
    engine->clock = (app_runos_machine_heartbeat){0};
}

static lib_status app_runos_machine_reset_devices(app_runos_machine_engine *engine)
{
    app_runos_board_display_reset(&engine->display);
    if (engine->scsi) app_runos_board_scsi_reset(engine->scsi);
    for (unsigned i = 0; i < engine->adapters; ++i) {
        app_runos_board_net *net = &engine->net[i];
        if (net->link.reset && !net->link.reset(net->link.context)) return LIB_STATUS_IO_ERROR;
        app_runos_board_net_reset(net);
    }
    if (engine->usb) app_runos_board_ohci_reset(engine->usb);
    app_runos_board_ide_reset(&engine->ide);
    return app_runos_board_pci_reset(&engine->pci);
}

static lib_bool app_runos_machine_reset(void *context)
{
    app_runos_machine_engine *engine = context;
    lib_atomic_i32_store_explicit(&engine->button, APP_RUNOS_MACHINE_BUTTON_OFF, LIB_MEMORY_ORDER_RELEASE);
    engine->failure[0] = 0;
    lib_atomic_i32_store_explicit(&engine->started, 0, LIB_MEMORY_ORDER_RELEASE);
    app_runos_machine_reset_epoch(engine);
    lib_status status = app_runos_machine_reset_devices(engine);
    if (status != LIB_STATUS_OK) return app_runos_machine_failed(engine, "PCI reset", status, LIB_NULL);
    engine->halted = LIB_FALSE;
    status = x86_core_base_machine_reset(engine->core);
    if (status != LIB_STATUS_OK) return app_runos_machine_failed(engine, "reset", status, LIB_NULL);
    return LIB_TRUE;
}

static void app_runos_machine_request_wake(void *context)
{
    app_runos_machine_engine *engine = context;
    /* The finite wait also polls control if this notification is lost. */
    (void)lib_win32_set_event(engine->wake);
    x86_core_base_machine_yield_budget(engine->core);
}

lib_bool app_runos_machine_request_power_button(app_runos_machine_engine *engine)
{
    lib_i32 state = APP_RUNOS_MACHINE_BUTTON_READY;
    if (lib_atomic_i32_compare_exchange_strong_explicit(&engine->button, &state,
        APP_RUNOS_MACHINE_BUTTON_PENDING, LIB_MEMORY_ORDER_ACQ_REL, LIB_MEMORY_ORDER_ACQUIRE))
        app_runos_machine_request_wake(engine);
    return state != APP_RUNOS_MACHINE_BUTTON_OFF;
}

void app_runos_machine_request_viewport(app_runos_machine_engine *engine, lib_u32 size)
{
    const lib_u32 previous = lib_atomic_u32_load_explicit(&engine->viewport, LIB_MEMORY_ORDER_ACQUIRE);
    if (previous == size) return;
    lib_atomic_u32_store_explicit(&engine->viewport, size, LIB_MEMORY_ORDER_RELEASE);
    app_runos_machine_request_wake(engine);
}

static void app_runos_machine_request_stop(void *context)
{
    app_runos_machine_engine *engine = context;
    lib_atomic_i32_store_explicit(&engine->stop, 1, LIB_MEMORY_ORDER_RELEASE);
    app_runos_machine_request_wake(context);
}

static void app_runos_machine_set_heartbeat(void *context, lib_bool enabled)
{
    app_runos_machine_engine *engine = context;
    /* Keep sub-frame timer delivery independent of other active host
     * applications. A guest reset replaces the epoch, not this request. */
    if (enabled && !engine->timer_period)
        engine->timer_period = timeBeginPeriod(APP_RUNOS_MACHINE_TIMER_PERIOD_MS) == TIMERR_NOERROR;
    else if (!enabled && engine->timer_period) {
        (void)timeEndPeriod(APP_RUNOS_MACHINE_TIMER_PERIOD_MS);
        engine->timer_period = LIB_FALSE;
    }
    app_runos_machine_heartbeat_set(&engine->clock, enabled);
    const lib_status status = x86_core_base_machine_set_session_active(engine->core, enabled);
    if (engine->clock.status == LIB_STATUS_OK) engine->clock.status = status;
}

static void app_runos_machine_set_callback(void *context, emulator_machine_executor_callback callback,
    void *callback_context)
{
    app_runos_machine_engine *engine = context;
    engine->callback = callback;
    engine->callback_context = callback_context;
}

static lib_bool app_runos_machine_run(void *context)
{
    app_runos_machine_engine *engine = context;
    /* Emulator owns the stop decision. A late edge from a previous reset
     * can yield this slice, but cannot stop the next generation. */
    if (lib_atomic_i32_exchange_explicit(&engine->stop, 0, LIB_MEMORY_ORDER_ACQ_REL))
        return LIB_TRUE;

    /* Consume the latest session request at a Machine boundary. Only
     * this thread changes device state and drives the interrupt line. */
    if (lib_atomic_i32_load_explicit(&engine->button, LIB_MEMORY_ORDER_ACQUIRE) == APP_RUNOS_MACHINE_BUTTON_PENDING) {
        app_runos_board_power_button(engine->power);
        lib_atomic_i32_store_explicit(&engine->button, APP_RUNOS_MACHINE_BUTTON_SENT, LIB_MEMORY_ORDER_RELEASE);
        engine->halted = LIB_FALSE;
    }
    const lib_u32 size = lib_atomic_u32_load_explicit(&engine->viewport, LIB_MEMORY_ORDER_ACQUIRE);
    if (app_runos_machine_viewport_ready(&engine->clock, size != engine->display.viewport)) {
        app_runos_board_display_viewport(&engine->display, size);
        engine->halted = LIB_FALSE;
    }
    app_runos_machine_gpu_resume(engine);
    /* Both the halted and busy VP must wake for the next display edge. */
    const lib_bool vsync = (engine->display.control.mask & APP_RUNOS_BOARD_VSYNC) != 0;
    lib_u32 delay = app_runos_machine_frame_wait_us(&engine->clock, vsync);
    if (engine->halted) {
        if (!app_runos_machine_wait_halted(engine, delay))
            return app_runos_machine_failed(engine, "halt wait", (int)GetLastError(), LIB_NULL);
        engine->halted = LIB_FALSE;
    } else {
        x86_core_base_machine_run_result result = {0};
        /* A DMA write needs one real VP slice before completion. Wake a
         * blocked VP at that same deadline, even without a display edge. */
        const lib_bool writing = engine->ide.write_phase == APP_RUNOS_BOARD_WRITE_SLICE;
        if (writing) delay = 100u;
        else if (engine->clock.motion_frames && delay > 1000u) delay = 1000u;
        /* Amortize partition clock transitions until the next edge.
         * Core still caps individual VP entries at 1 ms. DMA, input
         * and stop yield early. Retain polling without a wake timer. */
        const lib_bool armed = engine->timer && delay;
        const lib_u32 budget_us = app_runos_machine_budget_us(&engine->clock, delay, armed, writing);
        const x86_core_base_machine_run_budget slice = {
            .ticks = budget_us * (APP_RUNOS_BOARD_TICKS_PER_SECOND / 1000000u)
        };
        if (armed) {
            const lib_u32 wake = app_runos_machine_retrace_wake_us(&engine->clock, delay, vsync && !writing);
            if (!app_runos_machine_arm_deadline(engine, wake))
                return app_runos_machine_failed(engine, "timer", (int)GetLastError(), LIB_NULL);
            SetThreadpoolWait(engine->listener, engine->timer, LIB_NULL);
        }
        /* Routed links share the auto-reset wake event, including during HLT. */
        const lib_win32_handle network = engine->net[0].link.service ? engine->wake : LIB_NULL;
        const lib_win32_handle device = engine->device_listener
            ? app_runos_machine_slice_event(&engine->gpu, budget_us, delay, network) : LIB_NULL;
        if (device) SetThreadpoolWait(engine->device_listener, device, LIB_NULL);
        const lib_status status = x86_core_base_machine_run(engine->core, slice, &result);
        if (device) app_runos_machine_drain_wait(engine->device_listener);
        if (armed) app_runos_machine_drain_wait(engine->listener);
        if (status != LIB_STATUS_OK) return app_runos_machine_failed(engine, "execution", status, &result);
        if (engine->power && engine->power->shutdown)
            return emulator_machine_stop(engine->host);
        /* CF9 is the only Machine stop producer here. Core has already
         * cold-reset the board. Start the new clock without resetting twice. */
        if (result.reason == X86_CORE_BASE_MACHINE_STOP_REQUESTED) {
            lib_atomic_i32_store_explicit(&engine->button, APP_RUNOS_MACHINE_BUTTON_OFF, LIB_MEMORY_ORDER_RELEASE);
            const lib_status pci = app_runos_machine_reset_devices(engine);
            if (pci != LIB_STATUS_OK) return app_runos_machine_failed(engine, "CF9 PCI", pci, &result);
            app_runos_machine_reset_epoch(engine);
            app_runos_machine_heartbeat_set(&engine->clock, LIB_TRUE);
            if (engine->clock.status != LIB_STATUS_OK)
                return app_runos_machine_failed(engine, "CF9 clock", engine->clock.status, &result);
            return LIB_TRUE;
        }
        if (result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET &&
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT) {
            return app_runos_machine_failed(engine, "execution", status, &result);
        }
        engine->halted = result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
            result.ticks == 0u;
        /* Re-arm after guest acknowledgement so cancelling shutdown permits another press. */
        const lib_i32 button = lib_atomic_i32_load_explicit(&engine->button, LIB_MEMORY_ORDER_RELAXED);
        if (!engine->power || !app_runos_board_power_button_enabled(engine->power)) {
            if (button != APP_RUNOS_MACHINE_BUTTON_OFF)
                lib_atomic_i32_store_explicit(&engine->button, APP_RUNOS_MACHINE_BUTTON_OFF, LIB_MEMORY_ORDER_RELEASE);
        } else if (button == APP_RUNOS_MACHINE_BUTTON_OFF || (button == APP_RUNOS_MACHINE_BUTTON_SENT && !app_runos_board_power_button_pending(engine->power))) {
            lib_atomic_i32_store_explicit(&engine->button, APP_RUNOS_MACHINE_BUTTON_READY, LIB_MEMORY_ORDER_RELEASE);
        }
        if (!lib_atomic_i32_load_explicit(&engine->started, LIB_MEMORY_ORDER_RELAXED))
            lib_atomic_i32_store_explicit(&engine->started, 1, LIB_MEMORY_ORDER_RELEASE);
    }
    const lib_status settled = app_runos_machine_settle(engine);
    if (settled != LIB_STATUS_OK) return app_runos_machine_failed(engine, "settle", settled, LIB_NULL);
    for (unsigned i = 0; i < engine->adapters; ++i) {
        app_runos_board_net *net = &engine->net[i];
        if (net->pending) {
            app_runos_board_net_service(net);
            engine->halted = LIB_FALSE;
        }
        if (net->link.service) {
            const int received = net->link.service(net->link.context);
            if (received < 0) return app_runos_machine_failed(engine, "network", received, LIB_NULL);
            if (received) engine->halted = LIB_FALSE;
        }
    }
    if (engine->display.control.queued || engine->gpu.submitted)
        app_runos_machine_gpu_service(engine);
    if (app_runos_board_ide_service(&engine->ide, engine->board)) engine->halted = LIB_FALSE;
    app_runos_board_scsi *scsi = engine->scsi;
    if (scsi && app_runos_board_scsi_service(scsi)) engine->halted = LIB_FALSE;
    if (engine->usb && app_runos_board_ohci_service(engine->usb, engine->clock.target_ticks))
        engine->halted = LIB_FALSE;
    engine->callback(engine->callback_context);
    return LIB_TRUE;
}

static void app_runos_machine_deliver(void *context, const kvm_types_input_event *event)
{
    app_runos_machine_engine *engine = context;
    /* Input can arm a new device deadline after heartbeat settlement. */
    engine->clock.device_budget_us = 0u;
    if (engine->clock.status == LIB_STATUS_OK)
        engine->clock.status = app_runos_board_input(engine->board, event);
    if (event->type == KVM_TYPES_EVENT_KEY && app_runos_board_display_active(&engine->display))
        app_runos_machine_key_activity(&engine->clock,
            (engine->display.control.mask & APP_RUNOS_BOARD_VSYNC) != 0);
    /* The first capture may precede the guest processing IRQ12. */
    if (event->type == KVM_TYPES_EVENT_MOUSE && event->data.mouse.relative)
        engine->clock.motion_frames = 2u;
}

emulator_machine_driver app_runos_machine_driver(app_runos_machine_engine *engine)
{
    if (engine->power) {
        engine->power->sample_ticks = app_runos_machine_sample_ticks;
        engine->power->clock = &engine->clock;
    }
    lib_atomic_i32_initialize(&engine->button, APP_RUNOS_MACHINE_BUTTON_OFF);
    lib_atomic_u32_initialize(&engine->viewport, 0);
    lib_atomic_i32_initialize(&engine->started, 0);
    return (emulator_machine_driver){
        .context = engine,
        .reset = app_runos_machine_reset,
        .run = app_runos_machine_run,
        .request_stop = app_runos_machine_request_stop,
        .request_wake = app_runos_machine_request_wake,
        .set_heartbeat = app_runos_machine_set_heartbeat,
        .set_executor_callback = app_runos_machine_set_callback,
        .deliver_input = app_runos_machine_deliver,
        .copy_frame = app_runos_machine_capture
    };
}
