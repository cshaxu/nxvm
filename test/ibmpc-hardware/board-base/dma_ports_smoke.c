#include "x86-core-base/machine/machine_interface.h"
#include "ibmpc-hardware/board-base/dma_bus_interface.h"

static void ibmpc_hardware_test_board_base_capture_byte(void *owner, ibmpc_hardware_board_base_latch *value)
{
    *(lib_u8 *)owner = value->data.byte;
}

static lib_i32 ibmpc_hardware_test_board_base_check_bus(lib_u8 controllers, lib_bool page_ports_plain_scratch)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 2u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086
    };
    const ibmpc_hardware_board_base_dma_channel_provider provider = {LIB_NULL, ibmpc_hardware_test_board_base_capture_byte, LIB_NULL};
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_dma_bus *bus = LIB_NULL;
    ibmpc_hardware_board_base_dma_request_binding request = {0};
    ibmpc_hardware_board_base_dma_request_binding duplicate = {0};
    ibmpc_hardware_board_base_dma_request_binding secondary = {0};
    lib_u32 value = 0u;
    lib_i32 failed = 1;
    lib_u8 owner = 0u;
    lib_u8 secondary_owner = 0u;
    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_dma_initialize(&bus, machine, 0u, LIB_FALSE) != LIB_STATUS_INVALID_ARGUMENT ||
        bus != LIB_NULL ||
        ibmpc_hardware_board_base_dma_initialize(&bus, machine, controllers,
            page_ports_plain_scratch) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_dma_bind_channel(bus, 2u, &provider, &owner, &request) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_dma_bind_channel(bus, 2u, &provider, &owner, &duplicate) != LIB_STATUS_INVALID_STATE ||
        (controllers == 2u && ibmpc_hardware_board_base_dma_bind_channel(bus, 5u, &provider,
            &secondary_owner, &secondary) != LIB_STATUS_OK) ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK) goto done;
    if (x86_core_base_machine_bus_write(machine, 0x81u, 0x12u) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_read(machine, 0x81u, &value) != LIB_STATUS_OK ||
        value != 0x12u ||
        x86_core_base_machine_bus_write(machine, 0x0bu, 0x46u) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0x0au, 2u) != LIB_STATUS_OK) goto done;
    if (controllers == 2u &&
        (x86_core_base_machine_bus_write(machine, 0xd6u, 0xc0u) != LIB_STATUS_OK ||
         x86_core_base_machine_bus_write(machine, 0xd4u, 0u) != LIB_STATUS_OK)) goto done;
    if (x86_core_base_machine_bus_read(machine, 0xd0u, &value) !=
        (controllers == 2u ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED)) goto done;
    ibmpc_hardware_board_base_dma_request_assert(bus, &request);
    if (!ibmpc_hardware_board_base_dma_has_pending_request(bus) ||
        ibmpc_hardware_board_base_dma_get_signals(bus, 0u).requests != 4u) goto done;
    ibmpc_hardware_board_base_dma_request_deassert(bus, &request);
    if (ibmpc_hardware_board_base_dma_has_pending_request(bus)) goto done;
    if (x86_core_base_machine_bus_write(machine, 0x0du, 0u) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_read(machine, 0x81u, &value) != LIB_STATUS_OK ||
        value != 0x12u) goto done;
    if (controllers == 2u && !page_ports_plain_scratch &&
        (x86_core_base_machine_bus_write(machine, 0x89u, 0x34u) != LIB_STATUS_OK ||
         x86_core_base_machine_bus_write(machine, 0xdau, 0u) != LIB_STATUS_OK ||
         x86_core_base_machine_bus_read(machine, 0x89u, &value) != LIB_STATUS_OK ||
         value != 0x34u)) goto done;
    if (page_ports_plain_scratch) {
        const lib_u8 sample = 0x5au;
        for (lib_u16 port = 0x80u; port <= 0x8fu; ++port) {
            if (x86_core_base_machine_bus_write(machine, port, port) != LIB_STATUS_OK ||
                x86_core_base_machine_bus_read(machine, port, &value) != LIB_STATUS_OK ||
                value != port) goto done;
        }
        if (x86_core_base_machine_memory_write(machine, 0x12345u, &sample, 1u) != LIB_STATUS_OK ||
            x86_core_base_machine_bus_write(machine, 0x0cu, 0u) != LIB_STATUS_OK ||
            x86_core_base_machine_bus_write(machine, 0x04u, 0x45u) != LIB_STATUS_OK ||
            x86_core_base_machine_bus_write(machine, 0x04u, 0x23u) != LIB_STATUS_OK ||
            x86_core_base_machine_bus_write(machine, 0x05u, 0u) != LIB_STATUS_OK ||
            x86_core_base_machine_bus_write(machine, 0x05u, 0u) != LIB_STATUS_OK ||
            x86_core_base_machine_bus_write(machine, 0x81u, 1u) != LIB_STATUS_OK ||
            x86_core_base_machine_bus_write(machine, 0x0bu, 0x4au) != LIB_STATUS_OK ||
            x86_core_base_machine_bus_write(machine, 0x0au, 2u) != LIB_STATUS_OK) goto done;
        ibmpc_hardware_board_base_dma_request_assert(bus, &request);
        ibmpc_hardware_board_base_dma_advance_transaction(bus, machine, 16u);
        if (owner != sample) goto done;
        ibmpc_hardware_board_base_dma_request_deassert(bus, &request);
        if (controllers == 2u) {
            const lib_u8 word[] = {0x7bu, 0xa5u};
            if (x86_core_base_machine_memory_write(machine, 0x22468u, word, sizeof(word)) != LIB_STATUS_OK ||
                x86_core_base_machine_bus_write(machine, 0xd8u, 0u) != LIB_STATUS_OK ||
                x86_core_base_machine_bus_write(machine, 0xc4u, 0x34u) != LIB_STATUS_OK ||
                x86_core_base_machine_bus_write(machine, 0xc4u, 0x12u) != LIB_STATUS_OK ||
                x86_core_base_machine_bus_write(machine, 0xc6u, 0u) != LIB_STATUS_OK ||
                x86_core_base_machine_bus_write(machine, 0xc6u, 0u) != LIB_STATUS_OK ||
                x86_core_base_machine_bus_write(machine, 0x8bu, 2u) != LIB_STATUS_OK ||
                x86_core_base_machine_bus_write(machine, 0xd6u, 0x49u) != LIB_STATUS_OK ||
                x86_core_base_machine_bus_write(machine, 0xd4u, 1u) != LIB_STATUS_OK) goto done;
            ibmpc_hardware_board_base_dma_request_assert(bus, &secondary);
            ibmpc_hardware_board_base_dma_advance_transaction(bus, machine, 16u);
            if (secondary_owner != word[0]) goto done;
            ibmpc_hardware_board_base_dma_request_deassert(bus, &secondary);
        }
    }
    ibmpc_hardware_board_base_dma_reset(bus);
    if (x86_core_base_machine_bus_read(machine, 0x81u, &value) != LIB_STATUS_OK ||
        value != 0u || request.core_token == 0u) goto done;
    failed = 0;
done:
    x86_core_base_machine_destroy(machine);
    ibmpc_hardware_board_base_dma_finalize(bus);
    return failed;
}

lib_i32 main(void)
{
    return ibmpc_hardware_test_board_base_check_bus(1u, LIB_FALSE) | ibmpc_hardware_test_board_base_check_bus(2u, LIB_FALSE) |
        ibmpc_hardware_test_board_base_check_bus(2u, LIB_TRUE);
}
