#include "lib/types/scalar_interface.h"
#include "lib/types/test_interface.h"

#include "ibmpc-hardware/chips/pit825x/pit825x_interface.h"

static void ibmpc_hardware_test_chips_pit825x_write_counter(ibmpc_hardware_chips_pit825x_device *pit, lib_u16 control,
    lib_u16 count)
{
    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, control);
    ibmpc_hardware_chips_pit825x_write_register(pit, ((control >> 6) & 0x03u),
        count & 0xffu);
    ibmpc_hardware_chips_pit825x_write_register(pit, ((control >> 6) & 0x03u),
        count >> 8);
}

static lib_u8 ibmpc_hardware_test_chips_pit825x_read_byte(ibmpc_hardware_chips_pit825x_device *pit, lib_u16 port_id)
{
    lib_u8 value = 0u;
    lib_test_assert(ibmpc_hardware_chips_pit825x_read_counter(pit, (lib_u8)port_id, &value) == LIB_STATUS_OK);
    return value;
}

lib_i32 main(void)
{
    ibmpc_hardware_chips_pit825x_device *pit = LIB_NULL;
    lib_u8 status_before;
    lib_u8 status_after;
    lib_i32 failed = 0;

    if (ibmpc_hardware_chips_pit825x_create(IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254, &pit) != LIB_STATUS_OK) return 1;
    ibmpc_hardware_chips_pit825x_reset(pit);
    ibmpc_hardware_chips_pit825x_set_output(pit, 0u, LIB_NULL, LIB_NULL);

    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x0036u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x00e2u);
    status_before = ibmpc_hardware_test_chips_pit825x_read_byte(pit, 0u);
    failed |= status_before != 0xf6u;
    ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 0x0034u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 0x0012u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x00e2u);
    status_after = ibmpc_hardware_test_chips_pit825x_read_byte(pit, 0u);
    failed |= status_after != 0xf6u;
    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x0000u);
    failed |= ibmpc_hardware_test_chips_pit825x_read_byte(pit, 0u) == 0x34u;
    failed |= ibmpc_hardware_test_chips_pit825x_read_byte(pit, 0u) == 0x12u;
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x00e2u);
    status_after = ibmpc_hardware_test_chips_pit825x_read_byte(pit, 0u);
    failed |= status_after != 0xb6u;

    ibmpc_hardware_test_chips_pit825x_write_counter(pit, 0x0074u, 0x5678u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x00d6u);
    failed |= ibmpc_hardware_test_chips_pit825x_read_byte(pit, 0u) != 0x32u;
    failed |= ibmpc_hardware_test_chips_pit825x_read_byte(pit, 0u) != 0x12u;
    failed |= ibmpc_hardware_test_chips_pit825x_read_byte(pit, 1u) != 0x78u;
    failed |= ibmpc_hardware_test_chips_pit825x_read_byte(pit, 1u) != 0x56u;

    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x00c2u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_read_byte(pit, 0u) != 0xb6u;
    failed |= ibmpc_hardware_test_chips_pit825x_read_byte(pit, 0u) != 0x32u;
    failed |= ibmpc_hardware_test_chips_pit825x_read_byte(pit, 0u) != 0x12u;

    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x00d2u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x00d2u);
    failed |= ibmpc_hardware_test_chips_pit825x_read_byte(pit, 0u) != 0x30u;
    failed |= ibmpc_hardware_test_chips_pit825x_read_byte(pit, 0u) != 0x12u;
    failed |= ibmpc_hardware_test_chips_pit825x_read_byte(pit, 0u) != 0x2eu;

    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x0000u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x0000u);
    failed |= ibmpc_hardware_test_chips_pit825x_read_byte(pit, 0u) != 0x2eu;
    failed |= ibmpc_hardware_test_chips_pit825x_read_byte(pit, 0u) != 0x12u;
    failed |= ibmpc_hardware_test_chips_pit825x_read_byte(pit, 0u) != 0x2cu;

    /* The one-byte LSB/MSB forms remain independent on counters 1 and 2. */
    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x0050u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 1u, 0x0034u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0u);
    failed |= ibmpc_hardware_test_chips_pit825x_read_byte(pit, 1u) != 0x34u;
    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x00a0u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 2u, 0x0012u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x0080u);
    failed |= ibmpc_hardware_test_chips_pit825x_read_byte(pit, 2u) != 0x12u;

    ibmpc_hardware_chips_pit825x_reset(pit);
    for (lib_u8 counter = 0u; counter < 3u; ++counter) {
        ibmpc_hardware_chips_pit825x_write_register(pit, 3u, (counter << 6u) | 0x10u);
        ibmpc_hardware_chips_pit825x_write_register(pit, counter, 3u + counter);
    }
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x00e0u);
    for (lib_u8 counter = 0u; counter < 3u; ++counter)
        failed |= ibmpc_hardware_test_chips_pit825x_read_byte(pit, counter) != 3u + counter;
    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x00eeu);
    for (lib_u8 counter = 0u; counter < 3u; ++counter)
        failed |= ibmpc_hardware_test_chips_pit825x_read_byte(pit, counter) != 0x10u;

    ibmpc_hardware_chips_pit825x_destroy(pit);
    if (failed) return 1;
    return 0;
}
