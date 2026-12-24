#include "lib/types/test_interface.h"
#include "emulator/machine/input_queue.h"

static lib_bool fail_mutex;
static emulator_machine_input_queue *close_before_push;
static void lock_queue(base_sync_mutex *lock)
{
    if (close_before_push != LIB_NULL) {
        emulator_machine_input_queue *queue = close_before_push;
        close_before_push = LIB_NULL;
        emulator_machine_input_queue_admit(queue, LIB_FALSE);
    }
    base_sync_mutex_lock(lock);
}
static lib_status create_mutex(base_sync_mutex **out)
{
    if (!fail_mutex) return base_sync_mutex_create(out);
    *out = LIB_NULL;
    return LIB_STATUS_NO_MEMORY;
}
#define base_sync_mutex_create create_mutex
#define base_sync_mutex_lock lock_queue
#include "emulator/machine/input_queue.c"

int main(void)
{
    emulator_machine_input_queue queue = { 0 };
    kvm_input_event input = { 0 }, output;
    lib_u32 i;
    fail_mutex = LIB_TRUE;
    lib_test_assert(emulator_machine_input_queue_initialize(&queue) == LIB_STATUS_NO_MEMORY);
    emulator_machine_input_queue_dispose(&queue);
    fail_mutex = LIB_FALSE;
    lib_test_assert(emulator_machine_input_queue_initialize(&queue) == LIB_STATUS_OK);
    emulator_machine_input_queue_admit(&queue, LIB_TRUE);
    close_before_push = &queue;
    lib_test_assert(emulator_machine_input_queue_push(&queue, &input) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(!emulator_machine_input_queue_pending(&queue));
    emulator_machine_input_queue_admit(&queue, LIB_TRUE);
    for (i = 0; i < 600u; ++i) {
        input.origin = (kvm_input_origin){ i + 1u, KVM_INPUT_WINDOW };
        lib_test_assert(emulator_machine_input_queue_push(&queue, &input) == LIB_STATUS_OK);
        lib_test_assert(emulator_machine_input_queue_pop(&queue, &output));
        lib_test_assert(output.origin.identity == i + 1u && output.origin.source == KVM_INPUT_WINDOW);
    }
    emulator_machine_input_queue_dispose(&queue);
    lib_test_assert(queue.lock == LIB_NULL);
    return 0;
}
