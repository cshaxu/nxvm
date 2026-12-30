#include "lib/types/memory_interface.h"
#include "rom_fixture_interface.h"
#include "machine/driver.h"
#include "lib/types/test_interface.h"

dll_nes_core_machine *dll_nes_test_machine_driver_core(dll_nes_machine_driver *driver)
{
    return driver->machine;
}

lib_u32 dll_nes_test_machine_driver_audio_queued(const dll_nes_machine_driver *driver)
{
    lib_u32 queued;
    lib_u32 writable;

    lib_test_assert(driver != LIB_NULL);
    if (driver->audio == LIB_NULL) return 0u;
    lib_test_assert(lib_audio_pcm_stream_query(driver->audio, &queued, &writable) == LIB_STATUS_OK);
    return queued;
}

dll_nes_machine_driver *dll_nes_test_machine_conversion_create(dll_nes_core_machine *machine, lib_bool text)
{
    dll_nes_machine_driver *driver = lib_allocate_zero(1u, sizeof(*driver));
    lib_test_assert(driver != LIB_NULL);
    driver->machine = machine;
    driver->text_output = text;
    return driver;
}
