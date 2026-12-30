#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "machine/driver.h"
#include "core/machine_interface.h"
#include "lib/base/clock_interface.h"
#include "lib/storage/file_interface.h"

#define DLL_NES_TEST_MACHINE_PACING_CPU_HZ 1789773u
#define DLL_NES_TEST_MACHINE_PACING_SLICES 128u

static lib_u8 dll_nes_test_machine_fixture[16u + 16384u];

static void dll_nes_test_machine_write_fixture(void)
{
    lib_storage_file_writer *writer = LIB_NULL;

    lib_test_assert(lib_storage_file_writer_open("pacing-fixture.nes",
        LIB_STORAGE_FILE_WRITER_TRUNCATE, &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write(writer, dll_nes_test_machine_fixture, sizeof(dll_nes_test_machine_fixture)) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
}

static void dll_nes_test_machine_make_fixture(void)
{
    lib_memory_set(dll_nes_test_machine_fixture, 0, sizeof(dll_nes_test_machine_fixture));
    dll_nes_test_machine_fixture[0] = 'N'; dll_nes_test_machine_fixture[1] = 'E'; dll_nes_test_machine_fixture[2] = 'S'; dll_nes_test_machine_fixture[3] = 0x1au;
    dll_nes_test_machine_fixture[4] = 1u;
    /* $8000: JMP $8000.  The test needs deterministic guest work only. */
    dll_nes_test_machine_fixture[16u] = 0x4cu; dll_nes_test_machine_fixture[17u] = 0u; dll_nes_test_machine_fixture[18u] = 0x80u;
    dll_nes_test_machine_fixture[16u + 0x3ffcu] = 0u; dll_nes_test_machine_fixture[16u + 0x3ffdu] = 0x80u;
}

int main(void)
{
    dll_nes_machine_driver *driver = LIB_NULL;
    lib_u64 begin;
    lib_u64 end;
    dll_nes_core_observation observation;
    lib_u64 begin_cycles;
    lib_u64 guest_milliseconds;
    lib_u32 slice;

    dll_nes_test_machine_make_fixture();
    dll_nes_test_machine_write_fixture();
    lib_test_assert(dll_nes_machine_driver_create(&driver, &(dll_nes_machine_driver_options) { 0 }) == LIB_STATUS_OK);
    lib_test_assert(dll_nes_machine_driver_set_media(driver, "pacing-fixture.nes",
        LIB_STORAGE_MEDIUM_READONLY));
    lib_test_assert(dll_nes_machine_driver_reset(driver));
    lib_test_assert(driver->audio_needs_clear == LIB_FALSE);
    dll_nes_machine_driver_set_heartbeat(driver, LIB_TRUE);
    lib_test_assert(dll_nes_core_machine_observe(driver->machine, &observation) == LIB_STATUS_OK);
    begin_cycles = observation.cycles;
    lib_test_assert(lib_base_clock_milliseconds(&begin) == LIB_STATUS_OK);
    for (slice = 0u; slice < DLL_NES_TEST_MACHINE_PACING_SLICES; ++slice) {
        /* A continuous wake stream models active host input/callback traffic.
         * It may shorten response latency, but cannot accelerate the guest. */
        dll_nes_machine_driver_request_wake(driver);
        lib_test_assert(dll_nes_machine_driver_run(driver));
    }
    lib_test_assert(lib_base_clock_milliseconds(&end) == LIB_STATUS_OK);
    lib_test_assert(dll_nes_core_machine_observe(driver->machine, &observation) == LIB_STATUS_OK);
    guest_milliseconds = (observation.cycles - begin_cycles) * 1000u /
        DLL_NES_TEST_MACHINE_PACING_CPU_HZ;
    lib_test_assert(end >= begin);
    /* Allow one 5 ms host scheduling quantum while rejecting a spin loop. */
    lib_test_assert(end - begin + 5u >= guest_milliseconds);
    /* A physical output can be present yet stopped by the test/RDP host. Core
     * preserves order under that backpressure and remains bounded either way. */
    lib_test_assert(driver->audio_staging_count <= DLL_NES_MACHINE_DRIVER_AUDIO_STAGING_CAPACITY);
    dll_nes_machine_driver_set_heartbeat(driver, LIB_FALSE);
    lib_test_assert(driver->audio_staging_count == 0u);
    /* Resume starts pacing at the current guest position, not the pre-pause
     * origin. Disable is idempotent and discards the adapter's pending PCM. */
    for (slice = 0u; slice < 2u; ++slice) {
        driver->audio_staging_count = 2u;
        driver->audio_staging_read = 1u;
        driver->audio_staging_write = 3u;
        dll_nes_machine_driver_set_heartbeat(driver, LIB_FALSE);
        lib_test_assert(driver->audio_staging_count == 0u);
        lib_test_assert(driver->audio_staging_read == 0u && driver->audio_staging_write == 0u);
    }
    lib_test_assert(!dll_nes_machine_driver_get_turbo(driver));
    dll_nes_machine_driver_set_turbo(driver, LIB_TRUE);
    lib_test_assert(dll_nes_machine_driver_reset(driver));
    dll_nes_machine_driver_set_heartbeat(driver, LIB_TRUE);
    lib_test_assert(dll_nes_machine_driver_get_turbo(driver) && !driver->pacing_ready);
    lib_test_assert(dll_nes_machine_driver_run(driver));
    lib_test_assert(dll_nes_core_machine_observe(driver->machine, &observation) == LIB_STATUS_OK);
    lib_test_assert(observation.cycles != 0u);
    dll_nes_machine_driver_set_heartbeat(driver, LIB_FALSE);
    dll_nes_machine_driver_set_turbo(driver, LIB_FALSE);
    driver->pacing_origin_cycles = LIB_UINT64_MAX;
    dll_nes_machine_driver_set_heartbeat(driver, LIB_TRUE);
    lib_test_assert(driver->pacing_ready);
    lib_test_assert(dll_nes_core_machine_observe(driver->machine, &observation) == LIB_STATUS_OK);
    lib_test_assert(driver->pacing_origin_cycles == observation.cycles);
    dll_nes_machine_driver_set_heartbeat(driver, LIB_FALSE);
    lib_test_assert(dll_nes_machine_driver_destroy(driver) == LIB_STATUS_OK);
    return 0;
}
