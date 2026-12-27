#include "emulator/machine/input_queue.h"

lib_status emulator_machine_input_queue_initialize(emulator_machine_input_queue *queue)
{
    *queue = (emulator_machine_input_queue) { 0 };
    return lib_base_sync_mutex_create(&queue->lock);
}

void emulator_machine_input_queue_dispose(emulator_machine_input_queue *queue)
{
    lib_base_sync_mutex_destroy(queue->lock);
    queue->lock = LIB_NULL;
}

void emulator_machine_input_queue_admit(emulator_machine_input_queue *queue, lib_bool accepting)
{
    lib_base_sync_mutex_lock(queue->lock);
    queue->accepting = accepting;
    lib_base_sync_mutex_unlock(queue->lock);
}

lib_status emulator_machine_input_queue_push(emulator_machine_input_queue *queue,
    const kvm_types_input_event *event)
{
    lib_size next;
    lib_status status;
    lib_base_sync_mutex_lock(queue->lock);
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
    lib_base_sync_mutex_unlock(queue->lock);
    return status;
}

lib_bool emulator_machine_input_queue_pop(emulator_machine_input_queue *queue,
    kvm_types_input_event *out_event)
{
    lib_bool pending;
    lib_base_sync_mutex_lock(queue->lock);
    pending = queue->tail != queue->head;
    if (pending) {
        *out_event = queue->entries[queue->tail];
        queue->tail = (queue->tail + 1u) % EMULATOR_MACHINE_INPUT_QUEUE_CAPACITY;
    }
    lib_base_sync_mutex_unlock(queue->lock);
    return pending;
}

lib_bool emulator_machine_input_queue_pending(emulator_machine_input_queue *queue)
{
    lib_bool pending;
    lib_base_sync_mutex_lock(queue->lock);
    pending = queue->tail != queue->head;
    lib_base_sync_mutex_unlock(queue->lock);
    return pending;
}

void emulator_machine_input_queue_clear(emulator_machine_input_queue *queue)
{
    lib_base_sync_mutex_lock(queue->lock);
    queue->accepting = LIB_FALSE;
    queue->head = 0u;
    queue->tail = 0u;
    lib_base_sync_mutex_unlock(queue->lock);
}
