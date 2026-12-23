#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "machine/driver.h"
#include "core/machine_interface.h"
#include "lib/storage/file_interface.h"

#define TITLE_IMAGE_PAYLOAD (16u + 131072u + 131072u)
#define TITLE_IMAGE_BYTES (TITLE_IMAGE_PAYLOAD + 128u)

static lib_u8 image[TITLE_IMAGE_BYTES];
static void write_image(void)
{
    lib_storage_file_writer *writer = LIB_NULL;

    lib_test_assert(lib_storage_file_writer_open("title.nes", LIB_STORAGE_FILE_WRITER_TRUNCATE,
        &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write(writer, image, sizeof(image)) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
}

static void write_truncated_image(void)
{
    lib_storage_file_writer *writer = LIB_NULL;

    lib_test_assert(lib_storage_file_writer_open("title.nes", LIB_STORAGE_FILE_WRITER_TRUNCATE,
        &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write(writer, image, TITLE_IMAGE_PAYLOAD + 1u) ==
        LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
}

static void make_image(void)
{
    lib_memory_set(image, 0, sizeof(image));
    image[0] = 'N'; image[1] = 'E'; image[2] = 'S'; image[3] = 0x1au;
    image[4] = 8u; image[5] = 16u; image[6] = 0x41u;
    image[16u + 131072u - 4u] = 0u;
    image[16u + 131072u - 3u] = 0x80u;
    lib_memory_copy(image + TITLE_IMAGE_PAYLOAD, "Super Mario Bros II\r\n\x1a", 22u);
}

int main(void)
{
    machine_driver *driver = LIB_NULL;
    core_machine *accepted;
    core_machine_battery cartridge;

    make_image();
    write_image();
    lib_test_assert(machine_driver_create(&driver, &(machine_driver_options) { 0 }) == LIB_STATUS_OK);
    lib_test_assert(machine_driver_set_media(driver, "title.nes", LIB_STORAGE_MEDIUM_READONLY));
    accepted = driver->machine;
    lib_test_assert(core_machine_battery_capture(accepted, &cartridge) == LIB_STATUS_OK);
    lib_test_assert(cartridge.mapper == 4u);
    write_truncated_image();
    lib_test_assert(!machine_driver_set_media(driver, "title.nes", LIB_STORAGE_MEDIUM_READONLY));
    lib_test_assert(driver->machine == accepted);
    lib_test_assert(machine_driver_destroy(driver) == LIB_STATUS_OK);
    return 0;
}
