#include "emulator/machine/input_queue.h"

lib_status emulator_machine_input_queue_initialize(emulator_machine_input_queue *queue)
{
    if (queue == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *queue = (emulator_machine_input_queue) { 0 };
    return base_sync_mutex_create(&queue->lock);
}

void emulator_machine_input_queue_dispose(emulator_machine_input_queue *queue)
{
    if (queue == LIB_NULL) return;
    base_sync_mutex_destroy(queue->lock);
    queue->lock = LIB_NULL;
}

void emulator_machine_input_queue_admit(emulator_machine_input_queue *queue, lib_bool accepting)
{
    base_sync_mutex_lock(queue->lock);
    queue->accepting = accepting;
    base_sync_mutex_unlock(queue->lock);
}

lib_status emulator_machine_input_queue_push(emulator_machine_input_queue *queue,
    const kvm_input_event *event)
{
    lib_size next;
    lib_status status;
    if (queue == LIB_NULL || event == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    base_sync_mutex_lock(queue->lock);
    next = (queue->head + 1u) % EMULATOR_MACHINE_INPUT_QUEUE_CAPACITY;
    if (!queue->accepting)
        status = LIB_STATUS_INVALID_STATE;
    else if (next == queue->tail)
        status = LIB_STATUS_LIMIT_EXCEEDED;
    else {
        queue->entries[queue->head] = *event;
        queue->head = next;
        status = LIB_STATUS_OK;
    }
    base_sync_mutex_unlock(queue->lock);
    return status;
}

lib_bool emulator_machine_input_queue_pop(emulator_machine_input_queue *queue,
    kvm_input_event *event)
{
    lib_bool pending;
    if (queue == LIB_NULL || event == LIB_NULL) return LIB_FALSE;
    base_sync_mutex_lock(queue->lock);
    pending = queue->tail != queue->head;
    if (pending) {
        *event = queue->entries[queue->tail];
        queue->tail = (queue->tail + 1u) % EMULATOR_MACHINE_INPUT_QUEUE_CAPACITY;
    }
    base_sync_mutex_unlock(queue->lock);
    return pending;
}

lib_bool emulator_machine_input_queue_pending(emulator_machine_input_queue *queue)
{
    lib_bool pending;
    if (queue == LIB_NULL) return LIB_FALSE;
    base_sync_mutex_lock(queue->lock);
    pending = queue->tail != queue->head;
    base_sync_mutex_unlock(queue->lock);
    return pending;
}

void emulator_machine_input_queue_clear(emulator_machine_input_queue *queue)
{
    if (queue == LIB_NULL) return;
    base_sync_mutex_lock(queue->lock);
    queue->head = 0u;
    queue->tail = 0u;
    base_sync_mutex_unlock(queue->lock);
}
