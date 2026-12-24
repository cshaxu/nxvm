#include "lib/types/test_interface.h"
#include "lib/console/console_interface.h"
#include "lib/console/binding_interface.h"
#include "lib/base/sync_interface.h"

typedef struct gate_probe {
    lib_console *console;
    base_sync_event *entered;
    base_sync_event *detaching;
    base_sync_event *detached, *delivered;
} gate_probe;

static void gate_sink(void *opaque, const lib_console_event *event)
{
    gate_probe *probe = (gate_probe *)opaque;
    lib_test_assert(probe != LIB_NULL && event != LIB_NULL);
    base_sync_event_signal(probe->entered);
    lib_test_assert(base_sync_event_wait(probe->detaching, 5000) == BASE_SYNC_WAIT_SIGNALED);
    /* Hold the callback open after the caller announces detach.
       The white-box test independently verifies actual lock entry. */
    lib_test_assert(base_sync_event_wait(probe->detached, 20) == BASE_SYNC_WAIT_TIMED_OUT);
}

static void gate_deliver(void *opaque, const base_sync_task *task)
{
    (void)task;
    gate_probe *probe = (gate_probe *)opaque;
    lib_console_event event = { 0 };
    event.kind = LIB_CONSOLE_EVENT_RAW_KEY;
    event.binding_generation = 1u;
    event.value.raw_key.virtual_key = 'A';
    event.value.raw_key.pressed = LIB_TRUE;
    lib_test_assert(lib_console_deliver_event(probe->console, &event) == LIB_STATUS_OK);
    base_sync_event_signal(probe->delivered);
}

int main(void)
{
    gate_probe probe = { 0 };
    base_sync_task *delivery_thread;
    lib_console_event event = { 0 };

    lib_test_assert(lib_console_create(&probe.console) == LIB_STATUS_OK);
    lib_console_set_generation(probe.console, 1u);
    lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_MANUAL_RESET, &probe.entered) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_MANUAL_RESET, &probe.detaching) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_MANUAL_RESET, &probe.detached) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_MANUAL_RESET, &probe.delivered) == LIB_STATUS_OK);
    lib_console_set_event_sink(probe.console, gate_sink, &probe);
    lib_test_assert(base_sync_task_create(gate_deliver, &probe, &delivery_thread) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_wait(probe.entered, 5000) == BASE_SYNC_WAIT_SIGNALED);
    base_sync_event_signal(probe.detaching);
    lib_console_set_event_sink(probe.console, LIB_NULL, LIB_NULL);
    base_sync_event_signal(probe.detached);
    lib_test_assert(base_sync_event_wait(probe.delivered, 5000) == BASE_SYNC_WAIT_SIGNALED);
    event.kind = LIB_CONSOLE_EVENT_RAW_KEY;
    event.binding_generation = 1u;
    lib_test_assert(lib_console_deliver_event(probe.console, &event) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(base_sync_task_destroy(delivery_thread) == LIB_STATUS_OK);
    base_sync_event_destroy(probe.delivered);
    base_sync_event_destroy(probe.detached);
    base_sync_event_destroy(probe.entered);
    base_sync_event_destroy(probe.detaching);
    lib_console_release(probe.console);
    return 0;
}
