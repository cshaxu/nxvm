#include "../board/input_interface.h"
#include "lib/types/atomic_interface.h"
#include "x86-core-base/machine/yield_interface.h"
#include "../board/power_interface.h"
#include "../board/resources_interface.h"
#include "lib/types/file_interface.h"
#include "driver_interface.h"

/* The timer and GPU only wake the executor. The heartbeat and GPU
 * query still decide which guest interrupts are due. */
static void CALLBACK dll_runos_machine_yield_slice(PTP_CALLBACK_INSTANCE instance, void *context,
    PTP_WAIT listener, TP_WAIT_RESULT result)
{
    (void)instance;
    (void)listener;
    (void)result;
    dll_runos_machine_engine *engine = context;
    x86_core_base_machine_yield_budget(engine->core);
}

void dll_runos_machine_wake_destroy(dll_runos_machine_engine *engine)
{
    dll_runos_machine_gpu_destroy(&engine->gpu);
    kvm_base_window_frame_release(&engine->history.previous);
    if (engine->render_listener) CloseThreadpoolWait(engine->render_listener);
    if (engine->listener) CloseThreadpoolWait(engine->listener);
    if (engine->timer) lib_win32_close_handle(engine->timer);
    if (engine->wake) lib_win32_close_handle(engine->wake);
}

lib_status dll_runos_machine_wake_create(dll_runos_machine_engine *engine)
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
        engine->listener = CreateThreadpoolWait(dll_runos_machine_yield_slice, engine, LIB_NULL);
        engine->render_listener = CreateThreadpoolWait(dll_runos_machine_yield_slice, engine, LIB_NULL);
        if (engine->listener && engine->render_listener) return LIB_STATUS_OK;
    }
    dll_runos_machine_wake_destroy(engine);
    return LIB_STATUS_IO_ERROR;
}

static lib_bool dll_runos_machine_arm_deadline(dll_runos_machine_engine *engine, lib_u32 delay_us)
{
    /* Both wait paths arm before listening. SetWaitableTimer replaces
     * the private one-shot and clears any previous signal. */
    LARGE_INTEGER due;
    due.QuadPart = -(lib_i64)delay_us * 10;
    return SetWaitableTimer(engine->timer, &due, 0, LIB_NULL, LIB_NULL, FALSE) != FALSE;
}

static void dll_runos_machine_drain_wait(PTP_WAIT listener)
{
    SetThreadpoolWait(listener, LIB_NULL, LIB_NULL);
    WaitForThreadpoolWaitCallbacks(listener, TRUE);
}

static lib_bool dll_runos_machine_wait_halted(dll_runos_machine_engine *engine, lib_u32 delay)
{
    if (!engine->timer)
        return lib_win32_wait_for_single_object(engine->wake, (delay + 999u) / 1000u) != LIB_WIN32_WAIT_FAILED;
    /* The VP listener has drained. Wait directly, giving control priority
     * when both objects are ready. Rearming clears any late timer signal. */
    if (!dll_runos_machine_arm_deadline(engine, delay)) return LIB_FALSE;
    const lib_win32_handle events[] = {engine->wake, engine->timer, engine->gpu.ready};
    const lib_bool rendering = engine->gpu.submitted && engine->gpu.ready;
    return lib_win32_wait_for_multiple_objects(rendering ? 3u : 2u, events, FALSE, DLL_RUNOS_MACHINE_MAX_WAIT_MS)
        != LIB_WIN32_WAIT_FAILED;
}

static lib_bool dll_runos_machine_failed(dll_runos_machine_engine *engine, const char *stage, int status,
    const x86_core_base_machine_run_result *vp)
{
    const dll_runos_board_display *display = &engine->display;
    (void)lib_c_snprintf(engine->failure, sizeof(engine->failure),
        "%s status %d VP %d detail %08X linear %08X BAR0 %08X/%d mode %08X armed %d IDE %02X faults %u clock %d",
        stage, status, vp ? (int)vp->reason : 0, vp ? vp->detail : 0u, vp ? vp->linear_pc : 0u,
        display->pci.bars[0].base, display->pci.bars[0].enabled, ibmpc_hardware_chips_svga_read(&display->chip, 0),
        display->armed, engine->ide.primary.status, engine->ide.faults, engine->clock.status);
    return LIB_FALSE;
}

enum { DLL_RUNOS_MACHINE_BUTTON_OFF, DLL_RUNOS_MACHINE_BUTTON_READY, DLL_RUNOS_MACHINE_BUTTON_PENDING, DLL_RUNOS_MACHINE_BUTTON_SENT };

/* A new time origin also invalidates the previous raster comparison. */
static void dll_runos_machine_reset_epoch(dll_runos_machine_engine *engine)
{
    engine->indexed_frame = LIB_FALSE;
    kvm_base_window_frame_release(&engine->history.previous);
    engine->clock = (dll_runos_machine_heartbeat){0};
}

static lib_status dll_runos_machine_reset_devices(dll_runos_machine_engine *engine)
{
    dll_runos_board_display_reset(&engine->display);
    if (engine->scsi) dll_runos_board_scsi_reset(engine->scsi);
    for (unsigned i = 0; i < engine->adapters; ++i) {
        dll_runos_board_net *net = &engine->net[i];
        if (net->link.reset && !net->link.reset(net->link.context)) return LIB_STATUS_IO_ERROR;
        dll_runos_board_net_reset(net);
    }
    if (engine->usb) dll_runos_board_ohci_reset(engine->usb);
    dll_runos_board_ide_reset(&engine->ide);
    return dll_runos_board_pci_reset(&engine->pci);
}

static lib_bool dll_runos_machine_reset(void *context)
{
    dll_runos_machine_engine *engine = context;
    lib_atomic_i32_store_explicit(&engine->button, DLL_RUNOS_MACHINE_BUTTON_OFF, LIB_MEMORY_ORDER_RELEASE);
    engine->failure[0] = 0;
    lib_atomic_i32_store_explicit(&engine->started, 0, LIB_MEMORY_ORDER_RELEASE);
    dll_runos_machine_reset_epoch(engine);
    lib_status status = dll_runos_machine_reset_devices(engine);
    if (status != LIB_STATUS_OK) return dll_runos_machine_failed(engine, "PCI reset", status, LIB_NULL);
    engine->halted = LIB_FALSE;
    status = x86_core_base_machine_reset(engine->core);
    if (status != LIB_STATUS_OK) return dll_runos_machine_failed(engine, "reset", status, LIB_NULL);
    return LIB_TRUE;
}

static void dll_runos_machine_request_wake(void *context)
{
    dll_runos_machine_engine *engine = context;
    /* The finite wait also polls control if this notification is lost. */
    (void)lib_win32_set_event(engine->wake);
    x86_core_base_machine_yield_budget(engine->core);
}

lib_bool dll_runos_machine_request_power_button(dll_runos_machine_engine *engine)
{
    lib_i32 state = DLL_RUNOS_MACHINE_BUTTON_READY;
    if (lib_atomic_i32_compare_exchange_strong_explicit(&engine->button, &state,
        DLL_RUNOS_MACHINE_BUTTON_PENDING, LIB_MEMORY_ORDER_ACQ_REL, LIB_MEMORY_ORDER_ACQUIRE))
        dll_runos_machine_request_wake(engine);
    return state != DLL_RUNOS_MACHINE_BUTTON_OFF;
}

void dll_runos_machine_request_viewport(dll_runos_machine_engine *engine, lib_u32 size)
{
    const lib_u32 previous = lib_atomic_u32_load_explicit(&engine->viewport, LIB_MEMORY_ORDER_ACQUIRE);
    if (previous == size) return;
    lib_atomic_u32_store_explicit(&engine->viewport, size, LIB_MEMORY_ORDER_RELEASE);
    dll_runos_machine_request_wake(engine);
}

static void dll_runos_machine_request_stop(void *context)
{
    dll_runos_machine_engine *engine = context;
    lib_atomic_i32_store_explicit(&engine->stop, 1, LIB_MEMORY_ORDER_RELEASE);
    dll_runos_machine_request_wake(context);
}

static void dll_runos_machine_set_heartbeat(void *context, lib_bool enabled)
{
    dll_runos_machine_engine *engine = context;
    dll_runos_machine_heartbeat_set(&engine->clock, enabled);
    const lib_status status = x86_core_base_machine_set_session_active(engine->core, enabled);
    if (engine->clock.status == LIB_STATUS_OK) engine->clock.status = status;
}

static void dll_runos_machine_set_callback(void *context, emulator_machine_executor_callback callback,
    void *callback_context)
{
    dll_runos_machine_engine *engine = context;
    engine->callback = callback;
    engine->callback_context = callback_context;
}

static lib_bool dll_runos_machine_run(void *context)
{
    dll_runos_machine_engine *engine = context;
    /* Emulator owns the stop decision. A late edge from a previous reset
     * can yield this slice, but cannot stop the next generation. */
    if (lib_atomic_i32_exchange_explicit(&engine->stop, 0, LIB_MEMORY_ORDER_ACQ_REL))
        return LIB_TRUE;

    /* Consume the latest session request at a Machine boundary. Only
     * this thread changes device state and drives the interrupt line. */
    if (lib_atomic_i32_load_explicit(&engine->button, LIB_MEMORY_ORDER_ACQUIRE) == DLL_RUNOS_MACHINE_BUTTON_PENDING) {
        dll_runos_board_power_button(engine->power);
        lib_atomic_i32_store_explicit(&engine->button, DLL_RUNOS_MACHINE_BUTTON_SENT, LIB_MEMORY_ORDER_RELEASE);
        engine->halted = LIB_FALSE;
    }
    const lib_u32 size = lib_atomic_u32_load_explicit(&engine->viewport, LIB_MEMORY_ORDER_ACQUIRE);
    if (dll_runos_machine_viewport_ready(&engine->clock, size != engine->display.viewport)) {
        dll_runos_board_display_viewport(&engine->display, size);
        engine->halted = LIB_FALSE;
    }
    dll_runos_machine_gpu_resume(engine);
    /* Both the halted and busy VP must wake for the next display edge. */
    lib_u32 delay = dll_runos_machine_frame_wait_us(&engine->clock,
        (engine->display.control.mask & DLL_RUNOS_BOARD_VSYNC) != 0);
    if (engine->halted) {
        if (!dll_runos_machine_wait_halted(engine, delay))
            return dll_runos_machine_failed(engine, "halt wait", (int)GetLastError(), LIB_NULL);
        engine->halted = LIB_FALSE;
    } else {
        x86_core_base_machine_run_result result = {0};
        /* A DMA write needs one real VP slice before completion. Wake a
         * blocked VP at that same deadline, even without a display edge. */
        const lib_bool writing = engine->ide.write_phase == DLL_RUNOS_BOARD_WRITE_SLICE;
        if (writing) delay = 100u;
        else if (engine->clock.motion_frames && delay > 1000u) delay = 1000u;
        /* Amortize partition clock transitions until the next edge.
         * Core still caps individual VP entries at 1 ms. DMA, input
         * and stop yield early. Retain polling without a wake timer. */
        const lib_bool armed = engine->timer && delay;
        const lib_u32 budget_us = dll_runos_machine_budget_us(&engine->clock, delay, armed, writing);
        const x86_core_base_machine_run_budget slice = {
            .ticks = budget_us * (DLL_RUNOS_BOARD_TICKS_PER_SECOND / 1000000u)
        };
        if (armed) {
            if (!dll_runos_machine_arm_deadline(engine, delay))
                return dll_runos_machine_failed(engine, "timer", (int)GetLastError(), LIB_NULL);
            SetThreadpoolWait(engine->listener, engine->timer, LIB_NULL);
        }
        const lib_bool rendering = engine->render_listener && engine->gpu.submitted && engine->gpu.ready;
        if (rendering) SetThreadpoolWait(engine->render_listener, engine->gpu.ready, LIB_NULL);
        const lib_status status = x86_core_base_machine_run(engine->core, slice, &result);
        if (rendering) dll_runos_machine_drain_wait(engine->render_listener);
        if (armed) dll_runos_machine_drain_wait(engine->listener);
        if (status != LIB_STATUS_OK) return dll_runos_machine_failed(engine, "execution", status, &result);
        if (engine->power && engine->power->shutdown)
            return emulator_machine_stop(engine->host);
        /* CF9 is the only Machine stop producer here. Core has already
         * cold-reset the board. Start the new clock without resetting twice. */
        if (result.reason == X86_CORE_BASE_MACHINE_STOP_REQUESTED) {
            lib_atomic_i32_store_explicit(&engine->button, DLL_RUNOS_MACHINE_BUTTON_OFF, LIB_MEMORY_ORDER_RELEASE);
            const lib_status pci = dll_runos_machine_reset_devices(engine);
            if (pci != LIB_STATUS_OK) return dll_runos_machine_failed(engine, "CF9 PCI", pci, &result);
            dll_runos_machine_reset_epoch(engine);
            dll_runos_machine_heartbeat_set(&engine->clock, LIB_TRUE);
            if (engine->clock.status != LIB_STATUS_OK)
                return dll_runos_machine_failed(engine, "CF9 clock", engine->clock.status, &result);
            return LIB_TRUE;
        }
        if (result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET &&
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT) {
            return dll_runos_machine_failed(engine, "execution", status, &result);
        }
        engine->halted = result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
            result.ticks == 0u;
        /* Re-arm after guest acknowledgement so cancelling shutdown permits another press. */
        const lib_i32 button = lib_atomic_i32_load_explicit(&engine->button, LIB_MEMORY_ORDER_RELAXED);
        if (!engine->power || !dll_runos_board_power_button_enabled(engine->power)) {
            if (button != DLL_RUNOS_MACHINE_BUTTON_OFF)
                lib_atomic_i32_store_explicit(&engine->button, DLL_RUNOS_MACHINE_BUTTON_OFF, LIB_MEMORY_ORDER_RELEASE);
        } else if (button == DLL_RUNOS_MACHINE_BUTTON_OFF || (button == DLL_RUNOS_MACHINE_BUTTON_SENT && !dll_runos_board_power_button_pending(engine->power))) {
            lib_atomic_i32_store_explicit(&engine->button, DLL_RUNOS_MACHINE_BUTTON_READY, LIB_MEMORY_ORDER_RELEASE);
        }
        if (!lib_atomic_i32_load_explicit(&engine->started, LIB_MEMORY_ORDER_RELAXED))
            lib_atomic_i32_store_explicit(&engine->started, 1, LIB_MEMORY_ORDER_RELEASE);
    }
    const lib_status settled = dll_runos_machine_settle(engine);
    if (settled != LIB_STATUS_OK) return dll_runos_machine_failed(engine, "settle", settled, LIB_NULL);
    for (unsigned i = 0; i < engine->adapters; ++i) {
        dll_runos_board_net *net = &engine->net[i];
        if (net->pending) {
            dll_runos_board_net_service(net);
            engine->halted = LIB_FALSE;
        }
        if (net->link.service) {
            const int received = net->link.service(net->link.context);
            if (received < 0) return dll_runos_machine_failed(engine, "network", received, LIB_NULL);
            if (received) engine->halted = LIB_FALSE;
        }
    }
    if (engine->display.control.queued || engine->gpu.submitted)
        dll_runos_machine_gpu_service(engine);
    if (dll_runos_board_ide_service(&engine->ide, engine->board)) engine->halted = LIB_FALSE;
    dll_runos_board_scsi *scsi = engine->scsi;
    if (scsi && dll_runos_board_scsi_service(scsi)) engine->halted = LIB_FALSE;
    if (engine->usb && dll_runos_board_ohci_service(engine->usb, engine->clock.target_ticks))
        engine->halted = LIB_FALSE;
    engine->callback(engine->callback_context);
    return LIB_TRUE;
}

static void dll_runos_machine_deliver(void *context, const kvm_types_input_event *event)
{
    dll_runos_machine_engine *engine = context;
    /* Input can arm a new device deadline after heartbeat settlement. */
    engine->clock.device_budget_us = 0u;
    if (engine->clock.status == LIB_STATUS_OK)
        engine->clock.status = dll_runos_board_input(engine->board, event);
    if (event->type == KVM_TYPES_EVENT_KEY && dll_runos_board_display_active(&engine->display))
        dll_runos_machine_key_activity(&engine->clock,
            (engine->display.control.mask & DLL_RUNOS_BOARD_VSYNC) != 0);
    /* The first capture may precede the guest processing IRQ12. */
    if (event->type == KVM_TYPES_EVENT_MOUSE && event->data.mouse.relative)
        engine->clock.motion_frames = 2u;
}

emulator_machine_driver dll_runos_machine_driver(dll_runos_machine_engine *engine)
{
    lib_atomic_i32_initialize(&engine->button, DLL_RUNOS_MACHINE_BUTTON_OFF);
    lib_atomic_u32_initialize(&engine->viewport, 0);
    lib_atomic_i32_initialize(&engine->started, 0);
    return (emulator_machine_driver){
        .context = engine,
        .reset = dll_runos_machine_reset,
        .run = dll_runos_machine_run,
        .request_stop = dll_runos_machine_request_stop,
        .request_wake = dll_runos_machine_request_wake,
        .set_heartbeat = dll_runos_machine_set_heartbeat,
        .set_executor_callback = dll_runos_machine_set_callback,
        .deliver_input = dll_runos_machine_deliver,
        .copy_frame = dll_runos_machine_capture
    };
}
