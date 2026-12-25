#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "video_rom_fixture.h"
#include "lib/storage/file_interface.h"

static lib_bool app_mynes_test_integration_frame_produced;

#define APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH "mynes-ppu-timing-rom-fixture.nes"
#define APP_MYNES_TEST_INTEGRATION_LIGHT_GREEN 0x64b0ffu
#define APP_MYNES_TEST_INTEGRATION_BLACK 0x000000u

/* Produce a minimal, self-owned NROM-128 image. Tile zero is 10110010 on
 * every row; tile one is its inverse. The first two nametable entries are
 * zero and one, so fine X exercises both the left edge and a tile crossing. */
static void app_mynes_test_integration_write_fixture(lib_u8 fine_x)
{
    lib_u8 bytes[16u + 16384u];
    lib_u8 program[512];
    lib_storage_file_writer *writer = LIB_NULL;
    lib_u32 size = 0u;
    lib_u32 index;
    lib_u32 loop;

    app_mynes_test_integration_emit(program, &size, 0x78u);
    app_mynes_test_integration_load_store(program, &size, 0u, 0x2000u);
    app_mynes_test_integration_ppu_address(program, &size, 0x3f00u);
    app_mynes_test_integration_load_store(program, &size, 0x0fu, 0x2007u);
    app_mynes_test_integration_load_store(program, &size, 0x21u, 0x2007u);
    app_mynes_test_integration_ppu_address(program, &size, 0x0000u);
    for (index = 0u; index < 8u; ++index) app_mynes_test_integration_load_store(program, &size, 0xb2u, 0x2007u);
    for (index = 0u; index < 8u; ++index) app_mynes_test_integration_load_store(program, &size, 0u, 0x2007u);
    app_mynes_test_integration_ppu_address(program, &size, 0x0010u);
    for (index = 0u; index < 8u; ++index) app_mynes_test_integration_load_store(program, &size, 0x4du, 0x2007u);
    for (index = 0u; index < 8u; ++index) app_mynes_test_integration_load_store(program, &size, 0u, 0x2007u);
    app_mynes_test_integration_ppu_address(program, &size, 0x2000u);
    app_mynes_test_integration_load_store(program, &size, 0u, 0x2007u);
    app_mynes_test_integration_load_store(program, &size, 1u, 0x2007u);
    app_mynes_test_integration_load_store(program, &size, fine_x, 0x2005u);
    app_mynes_test_integration_load_store(program, &size, 0u, 0x2005u);
    app_mynes_test_integration_load_store(program, &size, 0x0au, 0x2001u);
    loop = size;
    app_mynes_test_integration_emit(program, &size, 0x4cu); app_mynes_test_integration_emit(program, &size, (lib_u8)loop);
    app_mynes_test_integration_emit(program, &size, (lib_u8)(0x80u + (loop >> 8u)));

    lib_memory_set(bytes, 0, sizeof(bytes));
    bytes[0] = 'N'; bytes[1] = 'E'; bytes[2] = 'S'; bytes[3] = 0x1au;
    bytes[4] = 1u;
    lib_memory_copy(bytes + 16u, program, size);
    bytes[16u + 0x3ffcu] = 0u; bytes[16u + 0x3ffdu] = 0x80u;
    lib_test_assert(lib_storage_file_writer_open(APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH, LIB_STORAGE_FILE_WRITER_TRUNCATE,
        &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write(writer, bytes, sizeof(bytes)) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
}

static lib_u8 app_mynes_test_integration_expected_bit(lib_u8 fine_x, lib_u32 x)
{
    static const lib_u8 patterns[] = { 0xb2u, 0x4du, 0xb2u, 0xb2u };
    lib_u32 source = x + fine_x;
    lib_u8 pattern = patterns[source >> 3u];
    return (lib_u8)((pattern >> (7u - (source & 7u))) & 1u);
}

static void app_mynes_test_integration_prove_fine_x(lib_u8 fine_x)
{
    app_mynes_machine_driver *driver = LIB_NULL;
    static kvm_types_window_frame_storage frame;
    lib_u32 x;

    app_mynes_test_integration_write_fixture(fine_x);
    lib_test_assert(app_mynes_machine_driver_create(&driver, &(app_mynes_machine_driver_options) { 0 }) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_machine_driver_set_media(driver, APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH, LIB_STORAGE_MEDIUM_READONLY));
    app_mynes_test_integration_run_fresh_frames(driver, 3u);
    lib_test_assert(app_mynes_machine_driver_copy_frame(driver, &frame, &app_mynes_test_integration_frame_produced) == LIB_STATUS_OK && frame.frame.graphics);
    for (x = 0u; x < 24u; ++x)
        lib_test_assert(app_mynes_test_integration_rgb_at(&frame, x, 1u) ==
            (app_mynes_test_integration_expected_bit(fine_x, x) ? APP_MYNES_TEST_INTEGRATION_LIGHT_GREEN : APP_MYNES_TEST_INTEGRATION_BLACK));
    lib_test_assert(app_mynes_machine_driver_destroy(driver) == LIB_STATUS_OK);
}

int main(void)
{
    lib_u8 fine_x;
    for (fine_x = 0u; fine_x < 8u; ++fine_x) app_mynes_test_integration_prove_fine_x(fine_x);
    return 0;
}
