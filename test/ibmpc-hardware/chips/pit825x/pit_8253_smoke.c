#include "lib/types/test_interface.h"
#include "ibmpc-hardware/chips/pit825x/pit825x_interface.h"

lib_i32 main(void)
{
    ibmpc_hardware_chips_pit825x_device *pit = LIB_NULL;
    lib_u8 value = 0u;

    lib_test_assert(ibmpc_hardware_chips_pit825x_create(IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253, &pit) == LIB_STATUS_OK);
    ibmpc_hardware_chips_pit825x_reset(pit);
    lib_test_assert(ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x34u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 3u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 0u) == LIB_STATUS_OK);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    /* 8253 ignores the 8254 read-back encoding: neither status nor count latches. */
    lib_test_assert(ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0xc2u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_pit825x_read_counter(pit, 0u, &value) == LIB_STATUS_OK);
    lib_test_assert(value == 3u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    lib_test_assert(ibmpc_hardware_chips_pit825x_read_counter(pit, 0u, &value) == LIB_STATUS_OK);
    lib_test_assert(value == 0u);
    lib_test_assert(ibmpc_hardware_chips_pit825x_read_counter(pit, 0u, &value) == LIB_STATUS_OK);
    lib_test_assert(value == 2u);
    ibmpc_hardware_chips_pit825x_destroy(pit);
    return 0;
}
