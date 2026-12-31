#include "lib/types/atomic_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/base/sync_interface.h"
#include "lib/console/binding_interface.h"
#include "lib/console-broker/console_interface.h"
#include "lib/console/backend_interface.h"

typedef struct lib_console_broker_lease {
    lib_console *console;
    lib_console_mode mode;
    lib_u32 generation;
} lib_console_broker_lease;

struct lib_console_broker {
    lib_console_backend *backend;
    lib_base_sync_mutex *transaction_lock;
    lib_console_broker_lease current;
    /* A next-reader failure followed by a failed old-reader restore leaves
       native Console I/O unusable.  Do not masquerade that as a current
       logical Console; all later replacements fail and the app terminates. */
    lib_bool broken;
};

static lib_atomic_flag lib_console_broker_process_claimed = LIB_ATOMIC_FLAG_INITIALIZER;

static void lib_console_broker_attach(lib_console_broker *broker, lib_console_broker_lease lease)
{
    const lib_console_output_binding output = {
        lib_console_backend_write_bound, lib_console_backend_write_text_frame_bound,
        broker->backend, lease.generation
    };
    lib_console_retain(lease.console);
    lib_console_set_output_binding(lease.console, &output);
}

static void lib_console_broker_detach(lib_console *console)
{
    lib_console_set_output_binding(console, LIB_NULL);
    lib_console_release(console);
}

static void lib_console_broker_notify(lib_console_broker_lease lease,
    lib_console_event_kind kind)
{
    /* Control events need no acknowledgement. A sink is optional. */
    (void)lib_console_control(lease.console, lease.generation, kind);
}

static lib_status lib_console_broker_activate_bound(lib_console_broker *broker,
    lib_console_broker_lease lease, lib_bool restore_cooked_request)
{
    lib_console_set_generation(lease.console, lease.generation);
    lib_console_broker_notify(lease, LIB_CONSOLE_EVENT_INPUT_RESET);
    /* Only rollback restores an unfinished cooked line. */
    lib_status status = lib_console_backend_activate(broker->backend,
        lease.console, lease.mode, lease.generation,
        lease.mode == LIB_CONSOLE_RAW_EVENTS || restore_cooked_request);
    if (status != LIB_STATUS_OK) lib_console_set_generation(lease.console, 0u);
    return status;
}

static lib_bool lib_console_broker_valid_target(const lib_console *console, lib_console_mode mode)
{
    return console != LIB_NULL &&
        (mode == LIB_CONSOLE_RAW_EVENTS || mode == LIB_CONSOLE_COOKED_LINES);
}

lib_status lib_console_broker_create(lib_console *initial_console, lib_console_mode initial_mode,
    lib_console_broker **out_broker)
{
    lib_console_broker *broker;
    lib_status status;
    if (out_broker == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_broker = LIB_NULL;
    if (!lib_console_broker_valid_target(initial_console, initial_mode)) return LIB_STATUS_INVALID_ARGUMENT;
    if (lib_atomic_flag_test_and_set_explicit(&lib_console_broker_process_claimed,
            LIB_MEMORY_ORDER_ACQ_REL)) return LIB_STATUS_INVALID_STATE;
    broker = lib_allocate_zero(1u, sizeof(*broker));
    if (broker == LIB_NULL) {
        lib_atomic_flag_clear_explicit(&lib_console_broker_process_claimed,
            LIB_MEMORY_ORDER_RELEASE);
        return LIB_STATUS_NO_MEMORY;
    }
    status = lib_console_backend_create(&broker->backend);
    if (status == LIB_STATUS_OK) status = lib_base_sync_mutex_create(&broker->transaction_lock);
    if (status == LIB_STATUS_OK) {
        broker->current = (lib_console_broker_lease){ initial_console, initial_mode, 1u };
        lib_console_broker_attach(broker, broker->current);
        lib_console_backend_lock_output(broker->backend);
        status = lib_console_broker_activate_bound(broker, broker->current, LIB_FALSE);
        lib_console_backend_unlock_output(broker->backend);
    }
    if (status != LIB_STATUS_OK) {
        if (broker->current.console != LIB_NULL) {
            (void)lib_console_backend_deactivate(broker->backend, LIB_NULL);
            lib_console_broker_detach(broker->current.console);
        }
        lib_base_sync_mutex_destroy(broker->transaction_lock);
        (void)lib_console_backend_destroy(broker->backend);
        lib_release(broker);
        lib_atomic_flag_clear_explicit(&lib_console_broker_process_claimed,
            LIB_MEMORY_ORDER_RELEASE);
        return status;
    }
    lib_console_broker_notify(broker->current, LIB_CONSOLE_EVENT_ACTIVATED);
    *out_broker = broker;
    return LIB_STATUS_OK;
}

static lib_status lib_console_broker_replace_locked(lib_console_broker *broker,
    lib_console *expected_current, lib_console *next_console,
    lib_console_mode next_mode)
{
    lib_status status;
    const lib_console_broker_lease old = broker->current;
    const lib_console_broker_lease next = { next_console, next_mode, old.generation + 1u };
    lib_bool old_cooked_request = LIB_FALSE;
    if (broker->broken || old.console != expected_current) return LIB_STATUS_INVALID_STATE;
    if (next.generation == 0u) return LIB_STATUS_LIMIT_EXCEEDED;
    status = lib_console_backend_prepare(broker->backend, next.mode);
    if (status != LIB_STATUS_OK) return status;

    lib_console_broker_attach(broker, next);
    lib_console_backend_lock_output(broker->backend);
    status = lib_console_backend_deactivate(broker->backend, &old_cooked_request);
    if (status == LIB_STATUS_OK)
        lib_console_broker_notify(old, LIB_CONSOLE_EVENT_INPUT_RESET);
    lib_console_set_generation(old.console, 0u);
    if (status != LIB_STATUS_OK) {
        broker->broken = LIB_TRUE;
    } else {
        status = lib_console_broker_activate_bound(broker, next, LIB_FALSE);
        if (status == LIB_STATUS_OK) {
            broker->current = next;
        } else {
            lib_status restore = lib_console_broker_activate_bound(broker, old, old_cooked_request);
            if (restore != LIB_STATUS_OK) {
                broker->broken = LIB_TRUE;
                status = restore;
            }
        }
    }
    lib_console_backend_unlock_output(broker->backend);
    /* Detach only after releasing the native gate. An in-flight writer
     * still owns the logical output lock and must finish before release. */
    lib_console_broker_detach(status == LIB_STATUS_OK ? old.console : next.console);
    if (broker->broken)
        lib_console_set_output_binding(old.console, LIB_NULL);
    else
        lib_console_broker_notify(broker->current, LIB_CONSOLE_EVENT_ACTIVATED);
    return status;
}

lib_status lib_console_broker_replace(lib_console_broker *broker,
    lib_console *expected_current, lib_console *next_console,
    lib_console_mode next_mode)
{
    lib_status status;

    if (broker == LIB_NULL || expected_current == LIB_NULL || expected_current == next_console ||
        !lib_console_broker_valid_target(next_console, next_mode)) return LIB_STATUS_INVALID_ARGUMENT;
    lib_base_sync_mutex_lock(broker->transaction_lock);
    status = lib_console_broker_replace_locked(broker, expected_current, next_console, next_mode);
    lib_base_sync_mutex_unlock(broker->transaction_lock);
    return status;
}

static lib_bool lib_console_broker_line_binding_matches_locked(const lib_console_broker *broker,
    const lib_console *expected)
{
    return !broker->broken && broker->current.console == expected &&
        broker->current.mode == LIB_CONSOLE_COOKED_LINES;
}

lib_status lib_console_broker_request_cooked_line(lib_console_broker *broker,
    lib_console *expected_current)
{
    lib_status status;

    if (broker == LIB_NULL || expected_current == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    lib_base_sync_mutex_lock(broker->transaction_lock);
    status = lib_console_broker_line_binding_matches_locked(broker, expected_current) ?
        lib_console_backend_request_cooked_line(broker->backend) : LIB_STATUS_INVALID_STATE;
    lib_base_sync_mutex_unlock(broker->transaction_lock);
    return status;
}

lib_status lib_console_broker_cancel_cooked_line(lib_console_broker *broker,
    lib_console *expected_current, lib_bool *out_completed)
{
    lib_status status;
    if (out_completed == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_completed = LIB_FALSE;
    if (broker == LIB_NULL || expected_current == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    lib_base_sync_mutex_lock(broker->transaction_lock);
    if (lib_console_broker_line_binding_matches_locked(broker, expected_current)) {
        status = lib_console_backend_cancel_cooked_line(broker->backend, out_completed);
        broker->broken = status != LIB_STATUS_OK;
    } else status = LIB_STATUS_INVALID_STATE;
    lib_base_sync_mutex_unlock(broker->transaction_lock);
    return status;
}

lib_status lib_console_broker_destroy(lib_console_broker *broker)
{
    lib_status status;
    lib_status cleanup;
    if (broker == LIB_NULL) return LIB_STATUS_OK;
    lib_base_sync_mutex_lock(broker->transaction_lock);
    const lib_console_broker_lease current = broker->current;
    lib_console_backend_lock_output(broker->backend);
    status = lib_console_backend_deactivate(broker->backend, LIB_NULL);
    /* Every returning deactivate has quiesced its reader, even on I/O error. */
    lib_console_broker_notify(current, LIB_CONSOLE_EVENT_INPUT_RESET);
    lib_console_set_generation(current.console, 0u);
    lib_console_backend_unlock_output(broker->backend);
    lib_base_sync_mutex_unlock(broker->transaction_lock);
    lib_console_broker_detach(current.console);
    lib_base_sync_mutex_destroy(broker->transaction_lock);
    cleanup = lib_console_backend_destroy(broker->backend);
    if (status == LIB_STATUS_OK) status = cleanup;
    lib_release(broker);
    lib_atomic_flag_clear_explicit(&lib_console_broker_process_claimed, LIB_MEMORY_ORDER_RELEASE);
    return status;
}
