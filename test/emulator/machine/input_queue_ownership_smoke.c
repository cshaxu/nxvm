#include "lib/types/test_interface.h"
#include "emulator/machine/input_queue.h"

#include "../../lib/base/sync_probe_interface.h"
static emulator_machine_input_queue *emulator_machine_test_close_before_push;
static void emulator_machine_test_lock_queue(void)
{
    if (emulator_machine_test_close_before_push != LIB_NULL) {
        emulator_machine_input_queue *queue = emulator_machine_test_close_before_push;
        emulator_machine_test_close_before_push = LIB_NULL;
        emulator_machine_input_queue_admit(queue, LIB_FALSE);
    }
}
#include "emulator/machine/input_queue.c"

int main(void)
{
    emulator_machine_input_queue queue = { 0 };
    kvm_types_input_event input = { 0 }, output;
    lib_u32 i;
    lib_base_test_sync.fail_mutex_at = 1;
    lib_base_test_sync.mutex_failure = LIB_STATUS_NO_MEMORY;
    lib_test_assert(emulator_machine_input_queue_initialize(&queue) == LIB_STATUS_NO_MEMORY);
    emulator_machine_input_queue_dispose(&queue);
    lib_base_test_sync.before_lock = emulator_machine_test_lock_queue;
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
