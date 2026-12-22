#include "lib/types/memory_interface.h"
#include "rom_fixture_interface.h"
#include "machine/driver.h"
#include "lib/types/test_interface.h"

core_machine *test_driver_core(machine_driver *driver)
{
    return driver->machine;
}

lib_u32 test_driver_audio_queued(const machine_driver *driver)
{
    lib_u32 queued;
    lib_u32 writable;

    lib_test_assert(driver != LIB_NULL);
    if (driver->audio == LIB_NULL) return 0u;
    lib_test_assert(lib_audio_pcm_stream_query(driver->audio, &queued, &writable) == LIB_STATUS_OK);
    return queued;
}

machine_driver *test_conversion_create(core_machine *machine, lib_bool text)
{
    machine_driver *driver = lib_allocate_zero(1u, sizeof(*driver));
    lib_test_assert(driver != LIB_NULL);
    driver->machine = machine;
    driver->text_output = text;
    return driver;
}
