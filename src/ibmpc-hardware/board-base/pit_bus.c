#include "ibmpc-hardware/board-base/pit_bus_interface.h"

static lib_status ibmpc_hardware_board_base_pit_read_counter(void *owner, lib_u8 counter,
    lib_u32 *out_value)
{
    lib_u8 value = 0u;
    lib_status status;
    if (owner == LIB_NULL || out_value == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    status = ibmpc_hardware_chips_pit825x_read_counter(owner, counter, &value);
    if (status == LIB_STATUS_OK) *out_value = value;
    return status;
}

static lib_status ibmpc_hardware_board_base_pit_read_0(void *owner, lib_u16 address, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)address; (void)tick;
    return ibmpc_hardware_board_base_pit_read_counter(owner, 0u, out_value);
}

static lib_status ibmpc_hardware_board_base_pit_read_1(void *owner, lib_u16 address, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)address; (void)tick;
    return ibmpc_hardware_board_base_pit_read_counter(owner, 1u, out_value);
}

static lib_status ibmpc_hardware_board_base_pit_read_2(void *owner, lib_u16 address, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)address; (void)tick;
    return ibmpc_hardware_board_base_pit_read_counter(owner, 2u, out_value);
}

static lib_status ibmpc_hardware_board_base_pit_write_0(void *owner, lib_u16 address,
    lib_u8 access_bytes, lib_u32 value)
{
    (void)access_bytes;
    (void)address;
    return ibmpc_hardware_chips_pit825x_write_register(owner, 0u, (lib_u8)value);
}

static lib_status ibmpc_hardware_board_base_pit_write_1(void *owner, lib_u16 address,
    lib_u8 access_bytes, lib_u32 value)
{
    (void)access_bytes;
    (void)address;
    return ibmpc_hardware_chips_pit825x_write_register(owner, 1u, (lib_u8)value);
}

static lib_status ibmpc_hardware_board_base_pit_write_2(void *owner, lib_u16 address,
    lib_u8 access_bytes, lib_u32 value)
{
    (void)access_bytes;
    (void)address;
    return ibmpc_hardware_chips_pit825x_write_register(owner, 2u, (lib_u8)value);
}

static lib_status ibmpc_hardware_board_base_pit_write_3(void *owner, lib_u16 address,
    lib_u8 access_bytes, lib_u32 value)
{
    (void)access_bytes;
    (void)address;
    return ibmpc_hardware_chips_pit825x_write_register(owner, 3u, (lib_u8)value);
}

lib_status ibmpc_hardware_board_base_pit_install_ports(x86_core_base_machine_context *machine,
    ibmpc_hardware_chips_pit825x_device *device, lib_u16 base_port)
{
    const x86_core_base_machine_port_read_provider readers[4] = {
        ibmpc_hardware_board_base_pit_read_0, ibmpc_hardware_board_base_pit_read_1, ibmpc_hardware_board_base_pit_read_2, LIB_NULL
    };
    const x86_core_base_machine_port_write_provider writers[4] = {
        ibmpc_hardware_board_base_pit_write_0, ibmpc_hardware_board_base_pit_write_1, ibmpc_hardware_board_base_pit_write_2, ibmpc_hardware_board_base_pit_write_3
    };
    x86_core_base_machine_port_route routes[4];
    lib_u8 index;

    if (machine == LIB_NULL || device == LIB_NULL || base_port > 0xfffcu)
        return LIB_STATUS_INVALID_ARGUMENT;
    for (index = 0u; index < 4u; ++index) {
        routes[index] = (x86_core_base_machine_port_route) {
            (lib_u16)(base_port + index), readers[index], writers[index],
            device, LIB_FALSE, 0u
        };
    }
    return x86_core_base_machine_install_port_routes(machine, routes, 4u);
}
