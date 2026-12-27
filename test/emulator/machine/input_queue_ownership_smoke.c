#include "lib/types/test_interface.h"
#include "emulator/machine/input_queue.h"

static lib_bool emulator_machine_test_fail_mutex;
static emulator_machine_input_queue *emulator_machine_test_close_before_push;
static void emulator_machine_test_lock_queue(lib_base_sync_mutex *lock)
{
    if (emulator_machine_test_close_before_push != LIB_NULL) {
        emulator_machine_input_queue *queue = emulator_machine_test_close_before_push;
        emulator_machine_test_close_before_push = LIB_NULL;
        emulator_machine_input_queue_admit(queue, LIB_FALSE);
    }
    lib_base_sync_mutex_lock(lock);
}
static lib_status emulator_machine_test_create_mutex(lib_base_sync_mutex **out_mutex)
{
    if (!emulator_machine_test_fail_mutex) return lib_base_sync_mutex_create(out_mutex);
    *out_mutex = LIB_NULL;
    return LIB_STATUS_NO_MEMORY;
}
#define lib_base_sync_mutex_create emulator_machine_test_create_mutex
#define lib_base_sync_mutex_lock emulator_machine_test_lock_queue
#include "emulator/machine/input_queue.c"

int main(void)
{
    emulator_machine_input_queue queue = { 0 };
    kvm_types_input_event input = { 0 }, output;
    lib_u32 i;
    emulator_machine_test_fail_mutex = LIB_TRUE;
    lib_test_assert(emulator_machine_input_queue_initialize(&queue) == LIB_STATUS_NO_MEMORY);
    emulator_machine_input_queue_dispose(&queue);
    emulator_machine_test_fail_mutex = LIB_FALSE;
    lib_test_assert(emulator_machine_input_queue_initialize(&queue) == LIB_STATUS_OK);
    emulator_machine_input_queue_admit(&queue, LIB_TRUE);
    emulator_machine_test_close_before_push = &queue;
    lib_test_assert(emulator_machine_input_queue_push(&queue, &input) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(!emulator_machine_input_queue_pending(&queue));
    emulator_machine_input_queue_admit(&queue, LIB_TRUE);
    for (i = 0; i < 600u; ++i) {
        input.origin = (kvm_types_input_origin){ i + 1u, KVM_TYPES_INPUT_WINDOW };
        lib_test_assert(emulator_machine_input_queue_push(&queue, &input) == LIB_STATUS_OK);
        lib_test_assert(emulator_machine_input_queue_pop(&queue, &output));
        lib_test_assert(output.origin.identity == i + 1u && output.origin.source == KVM_TYPES_INPUT_WINDOW);
    }
    emulator_machine_input_queue_dispose(&queue);
    lib_test_assert(queue.lock == LIB_NULL);
    return 0;
}
