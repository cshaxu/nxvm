#include "lib/types/test_interface.h"
#include "lib/console/console_interface.h"
#include "lib/console/binding_interface.h"
#include "lib/base/sync_interface.h"

typedef struct lib_console_test_gate_probe {
    lib_console *console;
    lib_base_sync_event *entered;
    lib_base_sync_event *detaching;
    lib_base_sync_event *detached, *delivered;
} lib_console_test_gate_probe;

static void lib_console_test_gate_sink(void *opaque, const lib_console_event *event)
{
    lib_console_test_gate_probe *probe = (lib_console_test_gate_probe *)opaque;
    lib_test_assert(probe != LIB_NULL && event != LIB_NULL);
    lib_base_sync_event_signal(probe->entered);
    lib_test_assert(lib_base_sync_event_wait(probe->detaching, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
    /* Hold the callback open after the caller announces detach.
       The white-box test independently verifies actual lock entry. */
    lib_test_assert(lib_base_sync_event_wait(probe->detached, 20) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
}

static void lib_console_test_gate_deliver(void *opaque, const lib_base_sync_task *task)
{
    (void)task;
    lib_console_test_gate_probe *probe = (lib_console_test_gate_probe *)opaque;
    lib_console_event event = { 0 };
    event.kind = LIB_CONSOLE_EVENT_RAW_KEY;
    event.binding_generation = 1u;
    event.value.raw_key.virtual_key = 'A';
    event.value.raw_key.pressed = LIB_TRUE;
    lib_test_assert(lib_console_deliver_event(probe->console, &event) == LIB_STATUS_OK);
    lib_base_sync_event_signal(probe->delivered);
}

int main(void)
{
    lib_console_test_gate_probe probe = { 0 };
    lib_base_sync_task *delivery_thread;
    lib_console_event event = { 0 };

    lib_test_assert(lib_console_create(&probe.console) == LIB_STATUS_OK);
    lib_console_set_generation(probe.console, 1u);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &probe.entered) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &probe.detaching) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &probe.detached) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &probe.delivered) == LIB_STATUS_OK);
    lib_console_set_event_sink(probe.console, lib_console_test_gate_sink, &probe);
    lib_test_assert(lib_base_sync_task_create(lib_console_test_gate_deliver, &probe, &delivery_thread) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(probe.entered, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_base_sync_event_signal(probe.detaching);
    lib_console_set_event_sink(probe.console, LIB_NULL, LIB_NULL);
    lib_base_sync_event_signal(probe.detached);
    lib_test_assert(lib_base_sync_event_wait(probe.delivered, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
    event.kind = LIB_CONSOLE_EVENT_RAW_KEY;
    event.binding_generation = 1u;
    lib_test_assert(lib_console_deliver_event(probe.console, &event) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_base_sync_task_destroy(delivery_thread) == LIB_STATUS_OK);
    lib_base_sync_event_destroy(probe.delivered);
    lib_base_sync_event_destroy(probe.detached);
    lib_base_sync_event_destroy(probe.entered);
    lib_base_sync_event_destroy(probe.detaching);
    lib_console_release(probe.console);
    return 0;
}
