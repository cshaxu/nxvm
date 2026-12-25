#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "core/apu.h"
#include "core/bus.h"
#include "core/machine.h"

static app_mynes_core_machine *app_mynes_test_core_make_machine(void)
{
    lib_u8 image[16u + 16384u];
    app_mynes_core_machine *machine = LIB_NULL;
    app_mynes_core_machine_options options = { 0 };

    lib_memory_set(image, 0, sizeof(image));
    image[0] = 'N'; image[1] = 'E'; image[2] = 'S'; image[3] = 0x1au;
    image[4] = 1u;
    image[16u + 0x3ffcu] = 0u;
    image[16u + 0x3ffdu] = 0x80u;
    lib_test_assert(app_mynes_core_machine_create(&machine, image, sizeof(image), &options) == LIB_STATUS_OK);
    return machine;
}

int main(void)
{
    app_mynes_core_machine *machine = app_mynes_test_core_make_machine();
    app_mynes_core_machine *dmc_machine;
    app_mynes_core_apu apu;
    app_mynes_core_run_result run;
    lib_i32 samples[APP_MYNES_CORE_APU_SAMPLE_CAPACITY];
    lib_u16 address;
    lib_u16 silent_count;
    lib_u8 value;
    lib_u32 index;

    lib_test_assert(app_mynes_core_bus_write(machine, 0x4015u, 1u) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_core_bus_write(machine, 0x4000u, 0x3fu) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_core_bus_write(machine, 0x4002u, 16u) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_core_bus_write(machine, 0x4003u, 0xf8u) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_core_bus_read(machine, 0x4015u, &value) == LIB_STATUS_OK && (value & 1u) != 0u);

    app_mynes_core_apu_reset(&apu);
    for (index = 0u; index < 2000u; ++index) app_mynes_core_apu_tick(&apu);
    silent_count = app_mynes_core_apu_take_samples(&apu, samples, APP_MYNES_CORE_APU_SAMPLE_CAPACITY);
    lib_test_assert(silent_count != 0u);
    for (index = 0u; index < silent_count; ++index) lib_test_assert(samples[index] == 0);
    app_mynes_core_apu_reset(&apu);
    app_mynes_core_apu_cpu_write(&apu, 21u, 1u);
    app_mynes_core_apu_cpu_write(&apu, 0u, 0u);
    app_mynes_core_apu_cpu_write(&apu, 3u, 0xf8u);
    for (index = 0u; index < 7457u; ++index) app_mynes_core_apu_tick(&apu);
    lib_test_assert(!apu.envelope_start[0] && apu.envelope_decay[0] == 15u);
    for (index = 0u; index < 7457u; ++index) app_mynes_core_apu_tick(&apu);
    lib_test_assert(apu.envelope_decay[0] == 14u);
    app_mynes_core_apu_reset(&apu);
    app_mynes_core_apu_cpu_write(&apu, 21u, 1u);
    app_mynes_core_apu_cpu_write(&apu, 2u, 100u);
    app_mynes_core_apu_cpu_write(&apu, 3u, 0u);
    app_mynes_core_apu_cpu_write(&apu, 1u, 0x81u);
    for (index = 0u; index < 14913u; ++index) app_mynes_core_apu_tick(&apu);
    lib_test_assert(apu.pulse_timer[0] == 150u);
    app_mynes_core_apu_reset(&apu);
    app_mynes_core_apu_cpu_write(&apu, 21u, 4u);
    app_mynes_core_apu_cpu_write(&apu, 8u, 1u);
    app_mynes_core_apu_cpu_write(&apu, 11u, 0u);
    for (index = 0u; index < 7457u; ++index) app_mynes_core_apu_tick(&apu);
    lib_test_assert(apu.triangle_linear == 1u);
    for (index = 0u; index < 7457u; ++index) app_mynes_core_apu_tick(&apu);
    lib_test_assert(apu.triangle_linear == 0u);

    for (index = 0u; index < 20000u; ++index) app_mynes_core_apu_tick(&machine->apu);
    lib_test_assert(machine->apu.sample_count == APP_MYNES_CORE_APU_SAMPLE_CAPACITY);
    lib_test_assert(machine->apu.dropped_samples != 0u);
    lib_test_assert(app_mynes_core_apu_take_samples(&machine->apu, samples, APP_MYNES_CORE_APU_SAMPLE_CAPACITY) ==
        APP_MYNES_CORE_APU_SAMPLE_CAPACITY);
    for (index = 0u; index < APP_MYNES_CORE_APU_SAMPLE_CAPACITY; ++index)
        lib_test_assert(samples[index] >= -32768 && samples[index] <= 32767);
    for (index = 1u; index < APP_MYNES_CORE_APU_SAMPLE_CAPACITY; ++index)
        if (samples[index] != samples[0]) break;
    lib_test_assert(index != APP_MYNES_CORE_APU_SAMPLE_CAPACITY);

    lib_test_assert(app_mynes_core_bus_write(machine, 0x4017u, 0u) == LIB_STATUS_OK);
    for (index = 0u; index < 29829u; ++index) app_mynes_core_apu_tick(&machine->apu);
    lib_test_assert(app_mynes_core_apu_irq_asserted(&machine->apu));
    app_mynes_core_machine_refresh_apu_irq(machine);
    lib_test_assert(machine->irq_asserted);
    lib_test_assert(app_mynes_core_bus_read(machine, 0x4015u, &value) == LIB_STATUS_OK && (value & 0x40u) != 0u);
    app_mynes_core_machine_refresh_apu_irq(machine);
    lib_test_assert(!machine->apu_irq_asserted);

    lib_test_assert(app_mynes_core_bus_write(machine, 0x4010u, 0x8fu) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_core_bus_write(machine, 0x4012u, 0u) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_core_bus_write(machine, 0x4013u, 0u) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_core_bus_write(machine, 0x4015u, 0x11u) == LIB_STATUS_OK);
    for (index = 0u; index < 428u; ++index) app_mynes_core_apu_tick(&machine->apu);
    lib_test_assert(app_mynes_core_apu_take_dmc_request(&machine->apu, &address) && address == 0xc000u);
    app_mynes_core_apu_complete_dmc_read(&machine->apu, 1u);
    lib_test_assert(app_mynes_core_apu_irq_asserted(&machine->apu));
    lib_test_assert(app_mynes_core_bus_read(machine, 0x4015u, &value) == LIB_STATUS_OK && (value & 0x80u) != 0u);
    app_mynes_core_machine_destroy(machine);

    dmc_machine = app_mynes_test_core_make_machine();
    lib_test_assert(app_mynes_core_bus_write(dmc_machine, 0x4012u, 0u) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_core_bus_write(dmc_machine, 0x4013u, 0u) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_core_bus_write(dmc_machine, 0x4015u, 0x10u) == LIB_STATUS_OK);
    for (index = 0u; index < 428u; ++index) app_mynes_core_apu_tick(&dmc_machine->apu);
    lib_test_assert(dmc_machine->apu.dmc_dma_requested);
    lib_test_assert(app_mynes_core_machine_run(dmc_machine, 1u, 10u, &run) == LIB_STATUS_OK);
    lib_test_assert(!run.trap_valid);
    lib_test_assert(run.cycles >= 4u);
    lib_test_assert(!dmc_machine->dmc_dma_active && dmc_machine->apu.dmc_bytes_remaining == 0u);
    app_mynes_core_machine_destroy(dmc_machine);
    return 0;
}
