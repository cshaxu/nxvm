#include "emulator/session/event_queue.h"
#include "lib/types/memory_interface.h"
#include "lib/base/keyboard_interface.h"

#define EMULATOR_SESSION_EVENT_QUEUE_INITIAL_CAPACITY 64u

enum { EMULATOR_SESSION_FAULT_KVM, EMULATOR_SESSION_FAULT_CONTROL, EMULATOR_SESSION_NO_FAULT };

static lib_size emulator_session_queue_first_fault(const emulator_session_queue *queue)
{
    if (queue->fault_pending[EMULATOR_SESSION_FAULT_KVM]) return EMULATOR_SESSION_FAULT_KVM;
    if (queue->fault_pending[EMULATOR_SESSION_FAULT_CONTROL]) return EMULATOR_SESSION_FAULT_CONTROL;
    return EMULATOR_SESSION_NO_FAULT;
}

emulator_session_event_kind emulator_session_queue_pending_failure(emulator_session_queue *queue)
{
    lib_base_sync_mutex_lock(queue->lock);
    lib_size slot = emulator_session_queue_first_fault(queue);
    emulator_session_event_kind kind = slot == EMULATOR_SESSION_NO_FAULT ?
        EMULATOR_SESSION_EVENT_COUNT : queue->faults[slot].kind;
    lib_base_sync_mutex_unlock(queue->lock);
    return kind;
}

/* Admission and failure capture share the lock so later arrivals cannot
 * overtake an undeliverable event. Each class retains its first error. */
static void emulator_session_queue_latch_failure(emulator_session_queue *queue,
    const emulator_session_event *event)
{
    lib_size slot = event->kind == EMULATOR_SESSION_EVENT_KVM_INPUT ?
        EMULATOR_SESSION_FAULT_KVM : EMULATOR_SESSION_FAULT_CONTROL;
    if (!queue->fault_pending[slot]) {
        emulator_session_event *fault = &queue->faults[slot];
        if (emulator_session_queue_first_fault(queue) == EMULATOR_SESSION_NO_FAULT)
            queue->fault_prefix = queue->count;
        fault->run_generation = event->run_generation;
        if (slot == EMULATOR_SESSION_FAULT_KVM) {
            fault->kind = EMULATOR_SESSION_EVENT_KVM_DELIVERY_FAILED;
            fault->value.delivery_failure.source_identity = event->value.kvm.origin.identity;
            fault->value.delivery_failure.status = LIB_STATUS_NO_MEMORY;
        } else {
            fault->kind = EMULATOR_SESSION_EVENT_QUEUE_DELIVERY_FAILED;
            fault->value.queue_delivery_status = LIB_STATUS_NO_MEMORY;
        }
        queue->fault_pending[slot] = LIB_TRUE;
    }
}

lib_bool emulator_session_queue_push(emulator_session_queue *queue,
    const emulator_session_event *event)
{
    emulator_session_event *expanded;
    lib_size index;
    lib_bool accepted = LIB_FALSE;
    lib_base_sync_mutex_lock(queue->lock);
    /* A live Window owns only mouse input. Serialize cutover with the
     * completion fact so a delayed Console release cannot follow it. */
    if (event->kind == EMULATOR_SESSION_EVENT_KVM_INPUT &&
        event->value.kvm.type == KVM_TYPES_EVENT_MOUSE &&
        (event->value.kvm.origin.source == KVM_TYPES_INPUT_WINDOW) != queue->window_live) {
        accepted = LIB_TRUE;
        goto done;
    }
    if (queue->count == queue->capacity) {
        lib_size next_capacity = queue->capacity * 2u;
        if (next_capacity <= queue->capacity ||
            next_capacity > LIB_SIZE_MAX / sizeof(*expanded)) goto notify;
        expanded = lib_allocate_zero(next_capacity, sizeof(*expanded));
        if (expanded == LIB_NULL) goto notify;
        for (index = 0u; index < queue->count; ++index)
            expanded[index] = queue->events[(queue->first + index) % queue->capacity];
        lib_release(queue->events);
        queue->events = expanded;
        queue->first = 0u;
        queue->capacity = next_capacity;
    }
    queue->events[(queue->first + queue->count) % queue->capacity] = *event;
    if (event->kind == EMULATOR_SESSION_EVENT_COMPONENT_COMPLETED &&
        event->value.component.component == EMULATOR_SESSION_PRESENTATION_COMPONENT_WINDOW)
        queue->window_live = event->value.component.exists;
    ++queue->count;
    accepted = LIB_TRUE;
notify:
    if (!accepted) emulator_session_queue_latch_failure(queue, event);
    lib_base_sync_condition_notify(queue->available);
done:
    lib_base_sync_mutex_unlock(queue->lock);
    return accepted;
}

lib_bool emulator_session_queue_initialize(emulator_session_queue *queue)
{
    if (lib_base_sync_mutex_create(&queue->lock) != LIB_STATUS_OK) return LIB_FALSE;
    queue->capacity = EMULATOR_SESSION_EVENT_QUEUE_INITIAL_CAPACITY;
    queue->events = lib_allocate_zero(queue->capacity, sizeof(*queue->events));
    if (queue->events == LIB_NULL ||
        lib_base_sync_condition_create(&queue->available) != LIB_STATUS_OK) {
        emulator_session_queue_dispose(queue);
        return LIB_FALSE;
    }
    return LIB_TRUE;
}

void emulator_session_queue_dispose(emulator_session_queue *queue)
{
    lib_base_sync_condition_destroy(queue->available);
    lib_release(queue->events);
    lib_base_sync_mutex_destroy(queue->lock);
    *queue = (emulator_session_queue) { 0 };
}

lib_bool emulator_session_queue_push_kvm_for_run(emulator_session_queue *queue,
    const kvm_types_input_event *event, lib_u32 run_generation)
{
    emulator_session_event copied = { 0 };
    copied.kind = EMULATOR_SESSION_EVENT_KVM_INPUT;
    copied.run_generation = run_generation;
    copied.value.kvm = *event;
    return emulator_session_queue_push(queue, &copied);
}

lib_bool emulator_session_queue_push_monitor_line(emulator_session_queue *queue,
    const lib_console_line *line, lib_bool rejected)
{
    emulator_session_event copied = { 0 };
    copied.kind = EMULATOR_SESSION_EVENT_MONITOR_LINE;
    copied.value.line = *line;
    copied.monitor_line_rejected = rejected;
    return emulator_session_queue_push(queue, &copied);
}

lib_bool emulator_session_queue_push_console_failed(emulator_session_queue *queue)
{
    emulator_session_event event = { 0 };
    event.kind = EMULATOR_SESSION_EVENT_CONSOLE_FAILED;
    return emulator_session_queue_push(queue, &event);
}

lib_bool emulator_session_queue_push_runtime_completed(emulator_session_queue *queue,
    emulator_session_machine_state state, lib_u32 run_generation)
{
    emulator_session_event event = { .kind = EMULATOR_SESSION_EVENT_RUNTIME_COMPLETED, .run_generation = run_generation };
    event.value.runtime_state = state;
    return emulator_session_queue_push(queue, &event);
}

lib_bool emulator_session_queue_push_frame_completed(emulator_session_queue *queue,
    lib_u32 run_generation)
{
    emulator_session_event event = { .kind = EMULATOR_SESSION_EVENT_FRAME_COMPLETED, .run_generation = run_generation };
    return emulator_session_queue_push(queue, &event);
}

lib_bool emulator_session_queue_take(emulator_session_queue *queue,
    lib_bool wait, emulator_session_event *out_event)
{
    lib_size slot;
    lib_base_sync_mutex_lock(queue->lock);
    while (!queue->count && emulator_session_queue_first_fault(queue) == EMULATOR_SESSION_NO_FAULT) {
        if (!wait || !lib_base_sync_condition_wait(queue->available, queue->lock)) {
            lib_base_sync_mutex_unlock(queue->lock);
            return LIB_FALSE;
        }
    }
    slot = emulator_session_queue_first_fault(queue);
    if (slot != EMULATOR_SESSION_NO_FAULT && !queue->fault_prefix) {
        *out_event = queue->faults[slot];
        queue->fault_pending[slot] = LIB_FALSE;
    } else {
        *out_event = queue->events[queue->first];
        queue->first = (queue->first + 1u) % queue->capacity;
        --queue->count;
        if (queue->fault_prefix) --queue->fault_prefix;
    }
    lib_base_sync_mutex_unlock(queue->lock);
    return LIB_TRUE;
}

lib_bool emulator_session_accept_kvm_event(const emulator_session_event *event,
    lib_u32 current_run_generation, emulator_session_machine_state runtime_state)
{
    const kvm_types_input_event *input;

    if (event->kind != EMULATOR_SESSION_EVENT_KVM_INPUT) return LIB_FALSE;
    input = &event->value.kvm;
    /* Source identity is globally monotonic.  Retirement is not guest input:
       it must always reach the ledger, even when the component belonged to a
       retired run, so a later allocation cannot inherit its held keys. */
    if (input->type == KVM_TYPES_EVENT_SOURCE_RETIRED ||
        input->type == KVM_TYPES_EVENT_INPUT_RESET) return LIB_TRUE;
    if (event->run_generation != 0u && event->run_generation !=
        current_run_generation) return LIB_FALSE;
    if (runtime_state == EMULATOR_SESSION_MACHINE_RUNNING) return LIB_TRUE;
    if (runtime_state != EMULATOR_SESSION_MACHINE_PAUSED) return LIB_FALSE;
    return input->type == KVM_TYPES_EVENT_WINDOW_CLOSE ||
        input->type == KVM_TYPES_EVENT_HOTKEY ||
        (input->type == KVM_TYPES_EVENT_KEY && input->data.key.pressed == 0u);
}

static lib_bool emulator_session_forget_pressed(emulator_session_queue *queue,
    const kvm_types_input_event *event)
{
    lib_size index;
    for (index = 0u; index < queue->pressed_count; ++index) {
        emulator_session_pressed_key *pressed = &queue->pressed[index];
        if (pressed->origin.identity == event->origin.identity &&
            (pressed->key.flags & LIB_KEY_FLAG_EXTENDED) ==
                (event->data.key.flags & LIB_KEY_FLAG_EXTENDED) &&
            ((pressed->key.scan_code != 0u || event->data.key.scan_code != 0u)
                ? pressed->key.scan_code == event->data.key.scan_code
                : pressed->key.key == event->data.key.key)) {
            *pressed = queue->pressed[--queue->pressed_count];
            return LIB_TRUE;
        }
    }
    return LIB_FALSE;
}

static lib_bool emulator_session_remember_pressed(emulator_session_queue *queue,
    const kvm_types_input_event *event)
{
    emulator_session_forget_pressed(queue, event);
    if (queue->pressed_count == EMULATOR_SESSION_EVENT_PRESSED_CAPACITY) return LIB_FALSE;
    /* The ledger holds only the release identity, never native text or repeat state. */
    queue->pressed[queue->pressed_count++] = (emulator_session_pressed_key){
        .origin = event->origin,
        .key = { .key = event->data.key.key, .scan_code = event->data.key.scan_code,
            .flags = event->data.key.flags, .repeat_count = 1u }
    };
    return LIB_TRUE;
}

lib_bool emulator_session_release_mouse(emulator_session_queue *queue,
    emulator_session_machine_state runtime_state, emulator_session_input_sink sink,
    void *sink_context)
{
    if (!queue->mouse_drag.identity) return LIB_TRUE;
    kvm_types_input_event release = { .type = KVM_TYPES_EVENT_MOUSE,
        .origin = queue->mouse_drag, .data.mouse.relative = LIB_TRUE };
    queue->mouse_drag = (kvm_types_input_origin){ 0 };
    return runtime_state != EMULATOR_SESSION_MACHINE_RUNNING || sink(sink_context, &release);
}

static lib_bool emulator_session_release_source(emulator_session_queue *queue,
    lib_u64 source, emulator_session_machine_state runtime_state,
    emulator_session_input_sink sink, void *sink_context)
{
    lib_size index = 0u;
    if (queue->mouse_drag.identity == source &&
        !emulator_session_release_mouse(queue, runtime_state, sink, sink_context))
        return LIB_FALSE;
    while (index < queue->pressed_count) {
        emulator_session_pressed_key *pressed = &queue->pressed[index];
        if (pressed->origin.identity != source) {
            ++index;
            continue;
        }
        /* Source retirement is ledger cleanup.  It can reach the control
           queue after pause, but must not turn into a late guest release in
           the paused or stopped VM. */
        if (runtime_state == EMULATOR_SESSION_MACHINE_RUNNING &&
            !sink(sink_context, &(kvm_types_input_event){ .type = KVM_TYPES_EVENT_KEY,
                .origin = pressed->origin, .data.key = pressed->key })) return LIB_FALSE;
        queue->pressed[index] = queue->pressed[--queue->pressed_count];
    }
    return LIB_TRUE;
}

/* Project a character once. Borrow the source's held keys; only newly
 * introduced keys need a synthetic break. Three modifiers plus one key. */
static lib_size emulator_session_character(const emulator_session_queue *queue,
    const kvm_types_input_event *event, lib_key_event *sequence)
{
    lib_key_event chord[] = {
        { .key = LIB_KEY_CONTROL, .scan_code = 0x1du },
        { .key = LIB_KEY_ALT, .scan_code = 0x38u },
        { .key = LIB_KEY_SHIFT, .scan_code = 0x2au },
        { 0 }
    };
    if (!lib_base_keyboard_map_scalar(event->data.key.scalar, &chord[3])) {
        sequence[0] = event->data.key;
        return 1u;
    }
    lib_u8 required = chord[3].modifiers, active = 0u;
    lib_bool held_trigger = LIB_FALSE;
    for (lib_size i = 0; i < queue->pressed_count; ++i) {
        const emulator_session_pressed_key *held = &queue->pressed[i];
        if (held->origin.identity != event->origin.identity) continue;
        for (lib_u32 j = 0; j < 3u; ++j)
            if (held->key.key == chord[j].key) active |= (lib_u8)(1u << j);
        if (held->key.key == chord[3].key) {
            held_trigger = LIB_TRUE;
            chord[3] = held->key;
        }
    }
    lib_u8 introduced = required & ~active;
    lib_size count = 0;
    for (lib_u32 i = 0; i < 3u; ++i) {
        if (!(introduced & (1u << i))) continue;
        active |= (lib_u8)(1u << i);
        chord[i].pressed = LIB_TRUE;
        chord[i].modifiers = active;
        sequence[count++] = chord[i];
    }
    chord[3].pressed = LIB_TRUE;
    chord[3].modifiers = active;
    sequence[count++] = chord[3];
    if (!held_trigger) {
        chord[3].pressed = LIB_FALSE;
        sequence[count++] = chord[3];
    }
    for (lib_u32 i = 3u; i-- != 0u;) {
        if (!(introduced & (1u << i))) continue;
        active &= (lib_u8)~(1u << i);
        chord[i].pressed = LIB_FALSE;
        chord[i].modifiers = active;
        sequence[count++] = chord[i];
    }
    return count;
}

static lib_bool emulator_session_dispatch_key(emulator_session_queue *queue,
    const kvm_types_input_event *event, emulator_session_input_sink sink, void *context)
{
    lib_key_event sequence[8];
    lib_size count = 1;
    if (event->data.key.key) {
        if (!emulator_session_remember_pressed(queue, event)) return LIB_FALSE;
        sequence[0] = event->data.key;
    } else {
        if (!event->data.key.scalar) return LIB_TRUE;
        count = emulator_session_character(queue, event, sequence);
    }
    kvm_types_input_event input = { .type = KVM_TYPES_EVENT_KEY, .origin = event->origin };
    lib_u32 repeats = event->data.key.repeat_count ? event->data.key.repeat_count : 1u;
    do {
        for (lib_size i = 0; i < count; ++i) {
            input.data.key = sequence[i];
            input.data.key.repeat_count = 1u;
            if (!sink(context, &input)) return LIB_FALSE;
        }
    } while (--repeats);
    return LIB_TRUE;
}

lib_bool emulator_session_dispatch_input(emulator_session_queue *queue, const kvm_types_input_event *event,
    emulator_session_machine_state runtime_state, emulator_session_input_sink sink,
    void *sink_context)
{
    if (event->type == KVM_TYPES_EVENT_KEY && !event->data.key.pressed) {
        if (!event->data.key.key || !emulator_session_forget_pressed(queue, event) ||
            runtime_state != EMULATOR_SESSION_MACHINE_RUNNING) return LIB_TRUE;
        kvm_types_input_event release = *event;
        release.data.key.repeat_count = 1u;
        return sink(sink_context, &release);
    }
    if (runtime_state == EMULATOR_SESSION_MACHINE_RUNNING) {
        if (event->type == KVM_TYPES_EVENT_KEY)
            return emulator_session_dispatch_key(queue, event, sink, sink_context);
        if (event->type == KVM_TYPES_EVENT_MOUSE) {
            queue->mouse_drag = event->data.mouse.buttons ? event->origin : (kvm_types_input_origin){ 0 };
            return sink(sink_context, event);
        }
    }
    if (event->type == KVM_TYPES_EVENT_SOURCE_RETIRED ||
        event->type == KVM_TYPES_EVENT_INPUT_RESET)
        return emulator_session_release_source(queue, event->origin.identity,
            runtime_state, sink, sink_context);
    /* Product adapters consume registered hotkeys before this generic input
       ledger.  No identifier or guest protocol belongs in emulator/session. */
    return LIB_TRUE;
}
