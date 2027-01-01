#include "board/power_interface.h"
#include "board/resources_interface.h"
#include "lib/types/test_interface.h"

static void app_runos_test_integration_machine_check_ports(x86_core_base_machine_context *core, app_runos_board_power *power,
    const ibmpc_hardware_board_base_profile_binding *device)
{
    lib_u32 value;
    lib_u64 due;
    lib_test_assert(x86_core_base_machine_bus_write(core, APP_RUNOS_BOARD_LPT1, 0xa5u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_bus_read(core, APP_RUNOS_BOARD_LPT1, &value) == LIB_STATUS_OK && value == 0xa5u);
    lib_test_assert(x86_core_base_machine_bus_read(core, APP_RUNOS_BOARD_LPT1 + 1u, &value) == LIB_STATUS_OK && value == 0x7fu);
    /* 8N1 internal loopback, receive IRQ masked at OUT2 until data is ready. */
    lib_test_assert(x86_core_base_machine_bus_write(core, APP_RUNOS_BOARD_COM1 + 3u, 3u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_bus_write(core, APP_RUNOS_BOARD_COM1 + 4u, 0x10u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_bus_write(core, APP_RUNOS_BOARD_COM1 + 1u, 1u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_bus_write(core, APP_RUNOS_BOARD_COM1, 0x5au) == LIB_STATUS_OK);
    lib_test_assert(device->next_deadline(power, 0u, &due) && due > 0u);
    device->advance(power, due, due);
    lib_test_assert(!ibmpc_hardware_board_base_pic_irq_source_is_asserted(power->ports->irq));
    lib_test_assert(x86_core_base_machine_bus_write(core, APP_RUNOS_BOARD_COM1 + 4u, 0x18u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_board_base_pic_irq_source_is_asserted(power->ports->irq));
    lib_test_assert(x86_core_base_machine_bus_read(core, APP_RUNOS_BOARD_COM1, &value) == LIB_STATUS_OK && value == 0x5au);
    lib_test_assert(!ibmpc_hardware_board_base_pic_irq_source_is_asserted(power->ports->irq));
    device->reset(power, IBMPC_HARDWARE_BOARD_BASE_RESET_BEFORE_DEVICES);
}

static lib_status app_runos_test_integration_machine_sample_ticks(const void *context, lib_u64 *ticks)
{
    *ticks = *(const lib_u64 *)context;
    return LIB_STATUS_OK;
}

void app_runos_test_integration_machine_check_power(x86_core_base_machine_context *core)
{
    ibmpc_hardware_board_base_profile_services services = {.core = core};
    lib_test_assert(ibmpc_hardware_board_base_pic_initialize(&services.pic_master,
        &services.pic_slave, core, IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED) == LIB_STATUS_OK);
    /* Isolated PM endpoint with firmware decode already enabled. */
    app_runos_board_ports ports = {.config = {.com1 = LIB_TRUE, .lpt1 = LIB_TRUE}};
    app_runos_board_power power = {.decode = LIB_TRUE, .ports = &ports};
    ibmpc_hardware_board_base_profile_binding device = {0};
    lib_test_assert(app_runos_board_power_bind(&services, &power, &device) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(core) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_reset(core) == LIB_STATUS_OK);
    device.reset(&power, IBMPC_HARDWARE_BOARD_BASE_RESET_BEFORE_DEVICES);
    app_runos_test_integration_machine_check_ports(core, &power, &device);
    lib_u64 due;
    lib_u32 value;
    lib_test_assert(!device.next_deadline(&power, 0u, &due));
    lib_test_assert(x86_core_base_machine_bus_write(core, APP_RUNOS_BOARD_PM_BASE + 2u, 1u) == LIB_STATUS_OK);
    lib_test_assert(device.next_deadline(&power, 0u, &due) && due == 2343484438u);
    lib_u64 sample = 1000000000u;
    power.sample_ticks = app_runos_test_integration_machine_sample_ticks;
    power.clock = &sample;
    lib_test_assert(x86_core_base_machine_bus_read(core, APP_RUNOS_BOARD_PM_BASE + 8u, &value) == LIB_STATUS_OK &&
        value == 3579545u);
    sample = due;
    lib_test_assert(x86_core_base_machine_bus_read(core, APP_RUNOS_BOARD_PM_BASE + 10u, &value) == LIB_STATUS_OK &&
        value == 0x7fu);
    device.advance(&power, due - 1u, due - 1u);
    lib_test_assert(!ibmpc_hardware_board_base_pic_irq_source_is_asserted(power.sci));
    device.advance(&power, 1u, due);
    lib_test_assert(x86_core_base_machine_bus_read(core, APP_RUNOS_BOARD_PM_BASE + 10u, &value) == LIB_STATUS_OK &&
        value == 0x80u);
    lib_test_assert(ibmpc_hardware_board_base_pic_irq_source_is_asserted(power.sci));
    lib_test_assert(!device.next_deadline(&power, due, &due));
    lib_test_assert(!app_runos_board_power_button_enabled(&power));
    app_runos_board_power_button(&power);
    lib_test_assert(app_runos_board_power_button_pending(&power));
    lib_test_assert(x86_core_base_machine_bus_write(core, APP_RUNOS_BOARD_PM_BASE, 1u) == LIB_STATUS_OK);
    lib_test_assert(!ibmpc_hardware_board_base_pic_irq_source_is_asserted(power.sci));
    lib_test_assert(x86_core_base_machine_bus_read(core, APP_RUNOS_BOARD_PM_BASE + 1u, &value) == LIB_STATUS_OK &&
        (value & 255u) == 1u);
    lib_test_assert(x86_core_base_machine_bus_write(core, APP_RUNOS_BOARD_PM_BASE + 3u, 1u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_board_base_pic_irq_source_is_asserted(power.sci));
    lib_test_assert(app_runos_board_power_button_enabled(&power));
    lib_test_assert(device.next_deadline(&power, due, &due) && due == 4686968875ull);
    device.advance(&power, 2343484437ull, due);
    lib_test_assert(x86_core_base_machine_bus_write(core, APP_RUNOS_BOARD_PM_BASE + 1u, 1u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_board_base_pic_irq_source_is_asserted(power.sci));
    lib_test_assert(x86_core_base_machine_bus_write(core, APP_RUNOS_BOARD_PM_BASE + 5u, 0x34u) == LIB_STATUS_OK);
    lib_test_assert(!app_runos_board_power_button_pending(&power));
    lib_test_assert(power.shutdown == APP_RUNOS_BOARD_POWER_S5 && power.control == 0x1401u);
    device.reset(&power, IBMPC_HARDWARE_BOARD_BASE_RESET_BEFORE_DEVICES);
    lib_test_assert(!power.shutdown && power.control == 1u && !power.enabled && !power.status);
    lib_test_assert(!ibmpc_hardware_board_base_pic_irq_source_is_asserted(power.sci));
    lib_test_assert(x86_core_base_machine_bus_write(core, APP_RUNOS_BOARD_PM_BASE + 5u, 0x20u) == LIB_STATUS_OK);
    lib_test_assert(power.shutdown == APP_RUNOS_BOARD_POWER_APM);
    device.finalize(&power);
    ibmpc_hardware_board_base_pic_finalize(services.pic_master, services.pic_slave);
}
