#include "machine_fixture.h"

#include "core/bus.h"
#include "lib/types/test.h"

void test_core_bus_write(core_machine *machine, lib_u16 address, lib_u8 value)
{
    lib_test_assert(core_bus_write(machine, address, value) == LIB_STATUS_OK);
}

lib_u8 test_core_bus_read(core_machine *machine, lib_u16 address)
{
    lib_u8 value;
    lib_test_assert(core_bus_read(machine, address, &value) == LIB_STATUS_OK);
    return value;
}

lib_u8 test_core_live_buttons(const core_machine *machine)
{
    return machine->controller.live;
}

lib_u8 test_core_latch_buttons(core_machine *machine)
{
    core_controller_write_strobe(&machine->controller, 1u);
    core_controller_write_strobe(&machine->controller, 0u);
    return machine->controller.captured;
}

lib_u8 test_core_read_button(core_machine *machine)
{
    return core_controller_read(&machine->controller);
}

core_machine *test_core_create_video_source(void)
{
    core_machine *machine = lib_allocate_zero(1u, sizeof(*machine));
    lib_test_assert(machine != LIB_NULL);
    machine->ppu.frame_ready = LIB_TRUE;
    return machine;
}

lib_u16 *test_core_begin_frame(core_machine *machine)
{
    ++machine->ppu.frame_revision;
    return machine->ppu.completed;
}
