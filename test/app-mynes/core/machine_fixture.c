#include "lib/types/memory_interface.h"
#include "machine_fixture_interface.h"

#include "core/bus.h"
#include "lib/types/test_interface.h"

void app_mynes_test_core_bus_write(app_mynes_core_machine *machine, lib_u16 address, lib_u8 value)
{
    lib_test_assert(app_mynes_core_bus_write(machine, address, value) == LIB_STATUS_OK);
}

lib_u8 app_mynes_test_core_bus_read(app_mynes_core_machine *machine, lib_u16 address)
{
    lib_u8 value;
    lib_test_assert(app_mynes_core_bus_read(machine, address, &value) == LIB_STATUS_OK);
    return value;
}

lib_u8 app_mynes_test_core_live_buttons(const app_mynes_core_machine *machine)
{
    return machine->controller.live;
}

lib_u8 app_mynes_test_core_latch_buttons(app_mynes_core_machine *machine)
{
    app_mynes_core_controller_write_strobe(&machine->controller, 1u);
    app_mynes_core_controller_write_strobe(&machine->controller, 0u);
    return machine->controller.captured;
}

lib_u8 app_mynes_test_core_read_button(app_mynes_core_machine *machine)
{
    return app_mynes_core_controller_read(&machine->controller);
}

app_mynes_core_machine *app_mynes_test_core_create_video_source(void)
{
    app_mynes_core_machine *machine = lib_allocate_zero(1u, sizeof(*machine));
    lib_test_assert(machine != LIB_NULL);
    machine->ppu.frame_ready = LIB_TRUE;
    return machine;
}

lib_u16 *app_mynes_test_core_begin_frame(app_mynes_core_machine *machine)
{
    ++machine->ppu.frame_revision;
    return machine->ppu.completed;
}

app_mynes_test_core_counters app_mynes_test_core_read_counters(const app_mynes_core_machine *machine)
{
    return (app_mynes_test_core_counters){
        .frames = machine->ppu.frame_revision,
        .samples = machine->apu.sample_count,
        .dropped = machine->apu.dropped_samples,
        .captured = machine->controller.captured,
        .strobe = machine->controller.strobe
    };
}

lib_u32 app_mynes_test_core_mapper(const app_mynes_core_machine *machine)
{
    return machine->cartridge->mapper;
}

void app_mynes_test_core_check_visual_rom(const app_mynes_core_machine *machine)
{
    lib_test_assert(machine->ppu.palette[1] == 0x21u);
    lib_test_assert(machine->cartridge->chr[0] == 0xffu);
    lib_test_assert(machine->ppu.mask == 0x0au);
}

app_mynes_core_observation app_mynes_test_core_state(const app_mynes_core_machine *machine)
{
    app_mynes_core_observation state;
    lib_test_assert(app_mynes_core_machine_observe(machine, &state) == LIB_STATUS_OK);
    return state;
}

void app_mynes_test_core_check_mmc1(const app_mynes_core_machine *machine)
{
    lib_test_assert(machine->cartridge->mapper == 1u);
    lib_test_assert(machine->cartridge->prg_bytes == 32768u && machine->cartridge->chr_bytes == 32768u);
}
