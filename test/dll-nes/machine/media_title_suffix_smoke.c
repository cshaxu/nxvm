#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "machine/driver.h"
#include "core/machine_interface.h"
#include "lib/storage/file_interface.h"

#define DLL_NES_TEST_MACHINE_TITLE_IMAGE_PAYLOAD (16u + 131072u + 131072u)
#define DLL_NES_TEST_MACHINE_TITLE_IMAGE_BYTES (DLL_NES_TEST_MACHINE_TITLE_IMAGE_PAYLOAD + 128u)

static lib_u8 dll_nes_test_machine_image[DLL_NES_TEST_MACHINE_TITLE_IMAGE_BYTES];
static void dll_nes_test_machine_write_image(void)
{
    lib_storage_file_writer *writer = LIB_NULL;

    lib_test_assert(lib_storage_file_writer_open("title.nes", LIB_STORAGE_FILE_WRITER_TRUNCATE,
        &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write(writer, dll_nes_test_machine_image, sizeof(dll_nes_test_machine_image)) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
}

static void dll_nes_test_machine_write_truncated_image(void)
{
    lib_storage_file_writer *writer = LIB_NULL;

    lib_test_assert(lib_storage_file_writer_open("title.nes", LIB_STORAGE_FILE_WRITER_TRUNCATE,
        &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write(writer, dll_nes_test_machine_image, DLL_NES_TEST_MACHINE_TITLE_IMAGE_PAYLOAD + 1u) ==
        LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
}

static void dll_nes_test_machine_make_image(void)
{
    lib_memory_set(dll_nes_test_machine_image, 0, sizeof(dll_nes_test_machine_image));
    dll_nes_test_machine_image[0] = 'N'; dll_nes_test_machine_image[1] = 'E'; dll_nes_test_machine_image[2] = 'S'; dll_nes_test_machine_image[3] = 0x1au;
    dll_nes_test_machine_image[4] = 8u; dll_nes_test_machine_image[5] = 16u; dll_nes_test_machine_image[6] = 0x41u;
    dll_nes_test_machine_image[16u + 131072u - 4u] = 0u;
    dll_nes_test_machine_image[16u + 131072u - 3u] = 0x80u;
    lib_memory_copy(dll_nes_test_machine_image + DLL_NES_TEST_MACHINE_TITLE_IMAGE_PAYLOAD, "Super Mario Bros II\r\n\x1a", 22u);
}

int main(void)
{
    dll_nes_machine_driver *driver = LIB_NULL;
    dll_nes_core_machine *accepted;
    dll_nes_core_machine_battery cartridge;

    dll_nes_test_machine_make_image();
    dll_nes_test_machine_write_image();
    lib_test_assert(dll_nes_machine_driver_create(&driver, &(dll_nes_machine_driver_options) { 0 }) == LIB_STATUS_OK);
    lib_test_assert(dll_nes_machine_driver_set_media(driver, "title.nes", LIB_STORAGE_MEDIUM_READONLY));
    accepted = driver->machine;
    lib_test_assert(dll_nes_core_machine_battery_capture(accepted, &cartridge) == LIB_STATUS_OK);
    lib_test_assert(cartridge.mapper == 4u);
    dll_nes_test_machine_write_truncated_image();
    lib_test_assert(!dll_nes_machine_driver_set_media(driver, "title.nes", LIB_STORAGE_MEDIUM_READONLY));
    lib_test_assert(driver->machine == accepted);
    lib_test_assert(dll_nes_machine_driver_destroy(driver) == LIB_STATUS_OK);
    return 0;
}
