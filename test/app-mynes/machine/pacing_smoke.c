#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "machine/driver.h"
#include "core/machine_interface.h"
#include "lib/base/clock_interface.h"
#include "lib/storage/file_interface.h"

#define APP_MYNES_TEST_MACHINE_PACING_CPU_HZ 1789773u
#define APP_MYNES_TEST_MACHINE_PACING_SLICES 128u

static lib_u8 app_mynes_test_machine_fixture[16u + 16384u];

static void app_mynes_test_machine_write_fixture(void)
{
    lib_storage_file_writer *writer = LIB_NULL;

    lib_test_assert(lib_storage_file_writer_open("pacing-fixture.nes",
        LIB_STORAGE_FILE_WRITER_TRUNCATE, &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write(writer, app_mynes_test_machine_fixture, sizeof(app_mynes_test_machine_fixture)) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
}

static void app_mynes_test_machine_make_fixture(void)
{
    lib_memory_set(app_mynes_test_machine_fixture, 0, sizeof(app_mynes_test_machine_fixture));
    app_mynes_test_machine_fixture[0] = 'N'; app_mynes_test_machine_fixture[1] = 'E'; app_mynes_test_machine_fixture[2] = 'S'; app_mynes_test_machine_fixture[3] = 0x1au;
    app_mynes_test_machine_fixture[4] = 1u;
    /* $8000: JMP $8000.  The test needs deterministic guest work only. */
    app_mynes_test_machine_fixture[16u] = 0x4cu; app_mynes_test_machine_fixture[17u] = 0u; app_mynes_test_machine_fixture[18u] = 0x80u;
    app_mynes_test_machine_fixture[16u + 0x3ffcu] = 0u; app_mynes_test_machine_fixture[16u + 0x3ffdu] = 0x80u;
}

int main(void)
{
    app_mynes_machine_driver *driver = LIB_NULL;
    lib_u64 begin;
    lib_u64 end;
    app_mynes_core_observation observation;
    lib_u64 begin_cycles;
    lib_u64 guest_milliseconds;
    lib_u32 slice;

    app_mynes_test_machine_make_fixture();
    app_mynes_test_machine_write_fixture();
    lib_test_assert(app_mynes_machine_driver_create(&driver, &(app_mynes_machine_driver_options) { 0 }) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_machine_driver_set_media(driver, "pacing-fixture.nes",
        LIB_STORAGE_MEDIUM_READONLY));
    lib_test_assert(app_mynes_machine_driver_reset(driver));
    lib_test_assert(driver->audio_needs_clear == LIB_FALSE);
    app_mynes_machine_driver_set_heartbeat(driver, LIB_TRUE);
    lib_test_assert(app_mynes_core_machine_observe(driver->machine, &observation) == LIB_STATUS_OK);
    begin_cycles = observation.cycles;
    lib_test_assert(lib_base_clock_milliseconds(&begin) == LIB_STATUS_OK);
    for (slice = 0u; slice < APP_MYNES_TEST_MACHINE_PACING_SLICES; ++slice) {
        /* A continuous wake stream models active host input/callback traffic.
         * It may shorten response latency, but cannot accelerate the guest. */
        app_mynes_machine_driver_request_wake(driver);
        lib_test_assert(app_mynes_machine_driver_run(driver));
    }
    lib_test_assert(lib_base_clock_milliseconds(&end) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_core_machine_observe(driver->machine, &observation) == LIB_STATUS_OK);
    guest_milliseconds = (observation.cycles - begin_cycles) * 1000u /
        APP_MYNES_TEST_MACHINE_PACING_CPU_HZ;
    lib_test_assert(end >= begin);
    /* Allow one 5 ms host scheduling quantum while rejecting a spin loop. */
    lib_test_assert(end - begin + 5u >= guest_milliseconds);
    /* A physical output can be present yet stopped by the test/RDP host. Core
     * preserves order under that backpressure and remains bounded either way. */
    lib_test_assert(driver->audio_staging_count <= APP_MYNES_MACHINE_DRIVER_AUDIO_STAGING_CAPACITY);
    app_mynes_machine_driver_set_heartbeat(driver, LIB_FALSE);
    lib_test_assert(driver->audio_staging_count == 0u);
    /* Resume starts pacing at the current guest position, not the pre-pause
     * origin. Disable is idempotent and discards the adapter's pending PCM. */
    for (slice = 0u; slice < 2u; ++slice) {
        driver->audio_staging_count = 2u;
        driver->audio_staging_read = 1u;
        driver->audio_staging_write = 3u;
        app_mynes_machine_driver_set_heartbeat(driver, LIB_FALSE);
        lib_test_assert(driver->audio_staging_count == 0u);
        lib_test_assert(driver->audio_staging_read == 0u && driver->audio_staging_write == 0u);
    }
    lib_test_assert(!app_mynes_machine_driver_get_turbo(driver));
    app_mynes_machine_driver_set_turbo(driver, LIB_TRUE);
    lib_test_assert(app_mynes_machine_driver_reset(driver));
    app_mynes_machine_driver_set_heartbeat(driver, LIB_TRUE);
    lib_test_assert(app_mynes_machine_driver_get_turbo(driver) && !driver->pacing_ready);
    lib_test_assert(app_mynes_machine_driver_run(driver));
    lib_test_assert(app_mynes_core_machine_observe(driver->machine, &observation) == LIB_STATUS_OK);
    lib_test_assert(observation.cycles != 0u);
    app_mynes_machine_driver_set_heartbeat(driver, LIB_FALSE);
    app_mynes_machine_driver_set_turbo(driver, LIB_FALSE);
    driver->pacing_origin_cycles = LIB_UINT64_MAX;
    app_mynes_machine_driver_set_heartbeat(driver, LIB_TRUE);
    lib_test_assert(driver->pacing_ready);
    lib_test_assert(app_mynes_core_machine_observe(driver->machine, &observation) == LIB_STATUS_OK);
    lib_test_assert(driver->pacing_origin_cycles == observation.cycles);
    app_mynes_machine_driver_set_heartbeat(driver, LIB_FALSE);
    lib_test_assert(app_mynes_machine_driver_destroy(driver) == LIB_STATUS_OK);
    return 0;
}
