#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "machine/driver.h"
#include "core/machine_interface.h"
#include "lib/storage/file_interface.h"

#define APP_NES_TEST_MACHINE_TITLE_IMAGE_PAYLOAD (16u + 131072u + 131072u)
#define APP_NES_TEST_MACHINE_TITLE_IMAGE_BYTES (APP_NES_TEST_MACHINE_TITLE_IMAGE_PAYLOAD + 128u)

static lib_u8 app_nes_test_machine_image[APP_NES_TEST_MACHINE_TITLE_IMAGE_BYTES];
static void app_nes_test_machine_write_image(void)
{
    lib_storage_file_writer *writer = LIB_NULL;

    lib_test_assert(lib_storage_file_writer_open("title.nes", LIB_STORAGE_FILE_WRITER_TRUNCATE,
        &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write(writer, app_nes_test_machine_image, sizeof(app_nes_test_machine_image)) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
}

static void app_nes_test_machine_write_truncated_image(void)
{
    lib_storage_file_writer *writer = LIB_NULL;

    lib_test_assert(lib_storage_file_writer_open("title.nes", LIB_STORAGE_FILE_WRITER_TRUNCATE,
        &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write(writer, app_nes_test_machine_image, APP_NES_TEST_MACHINE_TITLE_IMAGE_PAYLOAD + 1u) ==
        LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
}

static void app_nes_test_machine_make_image(void)
{
    lib_memory_set(app_nes_test_machine_image, 0, sizeof(app_nes_test_machine_image));
    app_nes_test_machine_image[0] = 'N'; app_nes_test_machine_image[1] = 'E'; app_nes_test_machine_image[2] = 'S'; app_nes_test_machine_image[3] = 0x1au;
    app_nes_test_machine_image[4] = 8u; app_nes_test_machine_image[5] = 16u; app_nes_test_machine_image[6] = 0x41u;
    app_nes_test_machine_image[16u + 131072u - 4u] = 0u;
    app_nes_test_machine_image[16u + 131072u - 3u] = 0x80u;
    lib_memory_copy(app_nes_test_machine_image + APP_NES_TEST_MACHINE_TITLE_IMAGE_PAYLOAD, "Super Mario Bros II\r\n\x1a", 22u);
}

int main(void)
{
    app_nes_machine_driver *driver = LIB_NULL;
    app_nes_core_machine *accepted;
    app_nes_core_machine_battery cartridge;

    app_nes_test_machine_make_image();
    app_nes_test_machine_write_image();
    lib_test_assert(app_nes_machine_driver_create(&driver, &(app_nes_machine_driver_options) { 0 }) == LIB_STATUS_OK);
    lib_test_assert(app_nes_machine_driver_set_media(driver, "title.nes", LIB_STORAGE_MEDIUM_READONLY));
    accepted = driver->machine;
    lib_test_assert(app_nes_core_machine_battery_capture(accepted, &cartridge) == LIB_STATUS_OK);
    lib_test_assert(cartridge.mapper == 4u);
    app_nes_test_machine_write_truncated_image();
    lib_test_assert(!app_nes_machine_driver_set_media(driver, "title.nes", LIB_STORAGE_MEDIUM_READONLY));
    lib_test_assert(driver->machine == accepted);
    lib_test_assert(app_nes_machine_driver_destroy(driver) == LIB_STATUS_OK);
    return 0;
}
