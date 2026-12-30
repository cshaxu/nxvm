#include "lib/types/test_interface.h"
#include "ibmpc-hardware/chips/pit825x/pit825x_interface.h"

typedef struct {
    lib_u32 edges;
    lib_bool level;
    ibmpc_hardware_chips_pit825x_device *timer;
    lib_u64 callback_deadline;
    lib_u64 projected_deadline;
} ibmpc_hardware_test_chips_pit825x_output_probe;

static void ibmpc_hardware_test_chips_pit825x_output(void *context, lib_bool level)
{
    ibmpc_hardware_test_chips_pit825x_output_probe *probe = context;
    ++probe->edges;
    probe->level = level;
    /* A consumer may observe a deadline while handling an output edge. */
    probe->projected_deadline = 765u;
    if (level && probe->timer != LIB_NULL)
        lib_test_assert(ibmpc_hardware_chips_pit825x_ticks_until_next_output(probe->timer,
            &probe->callback_deadline) == LIB_STATUS_OK);
}

lib_i32 main(void)
{
    ibmpc_hardware_chips_pit825x_device *first = LIB_NULL;
    ibmpc_hardware_chips_pit825x_device *second = LIB_NULL;
    ibmpc_hardware_test_chips_pit825x_output_probe probe = {0};
    lib_u64 deadline = 0u;
    lib_u8 value = 0xa5u;

    lib_test_assert(ibmpc_hardware_chips_pit825x_create(IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(ibmpc_hardware_chips_pit825x_create((ibmpc_hardware_chips_pit825x_personality)2, &first) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(first == LIB_NULL);
    lib_test_assert(ibmpc_hardware_chips_pit825x_create(IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254, &first) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_pit825x_create(IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254, &second) == LIB_STATUS_OK);
    ibmpc_hardware_chips_pit825x_reset(first);
    ibmpc_hardware_chips_pit825x_reset(second);
    lib_test_assert(ibmpc_hardware_chips_pit825x_read_counter(first, 0u, &value) == LIB_STATUS_OK && value == 0xa5u);
    lib_test_assert(ibmpc_hardware_chips_pit825x_read_counter(first, 3u, &value) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(ibmpc_hardware_chips_pit825x_read_counter(first, 0u, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(ibmpc_hardware_chips_pit825x_write_register(first, 4u, 0u) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(ibmpc_hardware_chips_pit825x_ticks_until_output(first, 0u, &deadline) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(ibmpc_hardware_chips_pit825x_ticks_until_output(first, 3u, &deadline) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(ibmpc_hardware_chips_pit825x_ticks_until_next_output(first, &deadline) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(ibmpc_hardware_chips_pit825x_ticks_until_next_output(LIB_NULL, &deadline) == LIB_STATUS_INVALID_ARGUMENT);
    ibmpc_hardware_chips_pit825x_bind_deadline_marker(first, &probe.projected_deadline);
    ibmpc_hardware_chips_pit825x_set_output(first, 0u, ibmpc_hardware_test_chips_pit825x_output, &probe);
    lib_test_assert(probe.edges == 0u);
    lib_test_assert(ibmpc_hardware_chips_pit825x_write_register(first, 3u, 0x10u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_pit825x_write_register(first, 0u, 2u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_pit825x_write_register(first, 3u, 0x50u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_pit825x_write_register(first, 1u, 8u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_pit825x_ticks_until_next_output(first, &deadline) == LIB_STATUS_OK && deadline == 1u);
    ibmpc_hardware_chips_pit825x_advance(first, 1u);
    lib_test_assert(ibmpc_hardware_chips_pit825x_ticks_until_next_output(first, &deadline) == LIB_STATUS_OK && deadline == 2u);
    probe.projected_deadline = 765u;
    lib_test_assert(ibmpc_hardware_chips_pit825x_write_register(first, 3u, 0x00u) == LIB_STATUS_OK);
    lib_test_assert(probe.projected_deadline == 765u);
    lib_test_assert(ibmpc_hardware_chips_pit825x_write_register(first, 3u, 0xc2u) == LIB_STATUS_OK);
    lib_test_assert(probe.projected_deadline == 765u);
    lib_test_assert(ibmpc_hardware_chips_pit825x_ticks_until_next_output(first, &deadline) == LIB_STATUS_OK && deadline == 2u);
    ibmpc_hardware_chips_pit825x_set_gate(first, 0u, LIB_FALSE);
    lib_test_assert(probe.projected_deadline == 0u);
    lib_test_assert(ibmpc_hardware_chips_pit825x_ticks_until_next_output(first, &deadline) == LIB_STATUS_OK && deadline == 8u);
    lib_test_assert(ibmpc_hardware_chips_pit825x_ticks_until_wake(first, 1u, &deadline) == LIB_STATUS_INVALID_STATE);
    probe.projected_deadline = 765u;
    ibmpc_hardware_chips_pit825x_set_output(first, 1u, ibmpc_hardware_test_chips_pit825x_output, &probe);
    lib_test_assert(probe.projected_deadline == 0u);
    lib_test_assert(ibmpc_hardware_chips_pit825x_ticks_until_wake(first, 1u, &deadline) == LIB_STATUS_OK && deadline == 8u);
    ibmpc_hardware_chips_pit825x_set_output(first, 1u, LIB_NULL, LIB_NULL);
    ibmpc_hardware_chips_pit825x_set_gate(first, 0u, LIB_TRUE);
    lib_test_assert(ibmpc_hardware_chips_pit825x_ticks_until_next_output(first, &deadline) == LIB_STATUS_OK && deadline == 2u);
    probe.timer = first;
    ibmpc_hardware_chips_pit825x_advance(first, 3u);
    probe.timer = LIB_NULL;
    lib_test_assert(probe.level == LIB_TRUE && probe.edges == 1u);
    lib_test_assert(probe.callback_deadline == 7u);
    lib_test_assert(probe.projected_deadline == 0u);
    lib_test_assert(ibmpc_hardware_chips_pit825x_ticks_until_next_output(first, &deadline) == LIB_STATUS_OK && deadline == 5u);
    ibmpc_hardware_chips_pit825x_advance(first, 1u);
    lib_test_assert(ibmpc_hardware_chips_pit825x_ticks_until_next_output(first, &deadline) == LIB_STATUS_OK && deadline == 4u);
    lib_test_assert(ibmpc_hardware_chips_pit825x_ticks_until_next_output(second, &deadline) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(ibmpc_hardware_chips_pit825x_get_output(second, 0u) == LIB_FALSE);
    ibmpc_hardware_chips_pit825x_reset(first);
    lib_test_assert(ibmpc_hardware_chips_pit825x_ticks_until_next_output(first, &deadline) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(probe.level == LIB_FALSE && probe.edges == 2u);
    lib_test_assert(probe.projected_deadline == 0u);
    lib_test_assert(ibmpc_hardware_chips_pit825x_write_register(first, 3u, 0x10u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_pit825x_write_register(first, 0u, 2u) == LIB_STATUS_OK);
    ibmpc_hardware_chips_pit825x_advance(first, 3u);
    lib_test_assert(probe.level == LIB_TRUE && probe.edges == 3u);
    ibmpc_hardware_chips_pit825x_destroy(first);
    lib_test_assert(probe.level == LIB_FALSE && probe.edges == 4u);
    ibmpc_hardware_chips_pit825x_bind_deadline_marker(second, &probe.projected_deadline);
    ibmpc_hardware_chips_pit825x_set_output(second, 0u, ibmpc_hardware_test_chips_pit825x_output, &probe);
    lib_test_assert(ibmpc_hardware_chips_pit825x_write_register(second, 3u, 0x36u) == LIB_STATUS_OK);
    lib_test_assert(probe.level == LIB_TRUE && probe.edges == 5u);
    lib_test_assert(probe.projected_deadline == 0u);
    probe.projected_deadline = 765u;
    lib_test_assert(ibmpc_hardware_chips_pit825x_write_register(second, 0u, 1u) == LIB_STATUS_OK);
    lib_test_assert(probe.projected_deadline == 0u);
    ibmpc_hardware_chips_pit825x_bind_deadline_marker(second, LIB_NULL);
    ibmpc_hardware_chips_pit825x_reset(second);
    lib_test_assert(probe.projected_deadline == 765u);
    ibmpc_hardware_chips_pit825x_destroy(second);
    ibmpc_hardware_chips_pit825x_destroy(LIB_NULL);
    return 0;
}
