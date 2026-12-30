#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/chips/rtc146818/rtc146818_interface.h"

static lib_bool ibmpc_hardware_test_board_base_initialize_pic(x86_core_base_machine_context *port)
{
    return x86_core_base_machine_bus_write(port, 0x0020u, 0x11u) == LIB_STATUS_OK &&
        x86_core_base_machine_bus_write(port, 0x0021u, 0x08u) == LIB_STATUS_OK &&
        x86_core_base_machine_bus_write(port, 0x0021u, 0x04u) == LIB_STATUS_OK &&
        x86_core_base_machine_bus_write(port, 0x0021u, 0x01u) == LIB_STATUS_OK &&
        x86_core_base_machine_bus_write(port, 0x00a0u, 0x11u) == LIB_STATUS_OK &&
        x86_core_base_machine_bus_write(port, 0x00a1u, 0x70u) == LIB_STATUS_OK &&
        x86_core_base_machine_bus_write(port, 0x00a1u, 0x02u) == LIB_STATUS_OK &&
        x86_core_base_machine_bus_write(port, 0x00a1u, 0x01u) == LIB_STATUS_OK;
}

static void ibmpc_hardware_test_board_base_rtc_output(void *context, lib_bool asserted)
{
    ibmpc_hardware_board_base_pic_irq_source *source = context;
    if (asserted) ibmpc_hardware_board_base_pic_irq_source_assert(source);
    else ibmpc_hardware_board_base_pic_irq_source_deassert(source);
}

lib_i32 main(void)
{
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_machine_context *port;
    ibmpc_hardware_board_base_pic_bus *master = LIB_NULL;
    ibmpc_hardware_board_base_pic_bus *slave = LIB_NULL;
    ibmpc_hardware_chips_rtc146818_device *rtc = LIB_NULL;
    ibmpc_hardware_board_base_pic_irq_source *irq_source = LIB_NULL;
    ibmpc_hardware_chips_rtc146818_config config = {50000u, 0u, 0u, LIB_FALSE};
    lib_i32 failed = 0;

    const x86_core_base_machine_executor_config executor_config = {
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .memory_bytes = (2u * 1024u * 1024u)
    };
    if (x86_core_base_machine_neutral_create(&executor_config, &machine) != LIB_STATUS_OK)
        return 1;
    port = machine;
    if (ibmpc_hardware_board_base_pic_initialize(&master, &slave, machine,
            IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK) {
        ibmpc_hardware_board_base_pic_finalize(master, slave);
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    if (!ibmpc_hardware_test_board_base_initialize_pic(port) ||
        ibmpc_hardware_board_base_pic_irq_source_bind(&irq_source, master, slave, 8u) !=
            LIB_STATUS_OK ||
        ibmpc_hardware_chips_rtc146818_create(&config, ibmpc_hardware_test_board_base_rtc_output, irq_source, &rtc) != LIB_STATUS_OK) {
        ibmpc_hardware_board_base_pic_finalize(master, slave);
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B,
        IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_24H | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_UIE);
    ibmpc_hardware_chips_rtc146818_advance(rtc, 50000u);
    ibmpc_hardware_board_base_pic_refresh(master, slave);
    if (!ibmpc_hardware_board_base_pic_scan_interrupt(master, slave) ||
        ibmpc_hardware_board_base_pic_get_interrupt(master, slave) != 0x70u) {
        failed = 1;
    }
    if ((ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_C) &
        (IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_IRQF | IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_UF)) !=
        (IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_IRQF | IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_UF)) {
        failed = 1;
    }
    ibmpc_hardware_board_base_pic_refresh(master, slave);
    if (ibmpc_hardware_board_base_pic_scan_interrupt(master, slave)) failed = 1;
    ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_BOARD_BASE_RTC_EQUIPMENT, 0x5au);
    ibmpc_hardware_chips_rtc146818_reset(rtc);
    if (ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_BOARD_BASE_RTC_EQUIPMENT) != 0x5au) failed = 1;
    ibmpc_hardware_chips_rtc146818_destroy(rtc);
    ibmpc_hardware_board_base_pic_finalize(master, slave);
    x86_core_base_machine_destroy(machine);
    if (failed) return 1;
    lib_c_printf("%s\n", "CORE-RTC:OK");
    return 0;
}
