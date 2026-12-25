#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"

#include "../core/machine_fixture_interface.h"
#include "machine/driver.h"

#define APP_MYNES_TEST_MACHINE_IMAGE_BYTES (16u + 131072u + 131072u)

static void app_mynes_test_machine_write_image(const char *path, lib_u8 distinguishing_byte)
{
    lib_u8 image[APP_MYNES_TEST_MACHINE_IMAGE_BYTES];
    lib_c_file *file;

    lib_memory_set(image, 0, sizeof(image));
    image[0] = 'N'; image[1] = 'E'; image[2] = 'S'; image[3] = 0x1au;
    image[4] = 8u; image[5] = 16u; image[6] = 0x43u; image[8] = 1u;
    image[16u] = distinguishing_byte;
    image[16u + 131072u - 4u] = 0u;
    image[16u + 131072u - 3u] = 0x80u;
    file = lib_c_fopen(path, "wb");
    lib_test_assert(file != LIB_NULL);
    lib_test_assert(lib_c_fwrite(image, 1u, sizeof(image), file) == sizeof(image));
    lib_test_assert(lib_c_fclose(file) == 0);
}

static app_mynes_machine_driver *app_mynes_test_machine_load_driver(const char *path)
{
    app_mynes_machine_driver *driver = LIB_NULL;

    lib_test_assert(app_mynes_machine_driver_create(&driver, &(app_mynes_machine_driver_options) { 0 }) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_machine_driver_set_media(driver, path, LIB_STORAGE_MEDIUM_READONLY));
    app_mynes_test_core_bus_write(driver->machine, 0xa001u, 0x80u);
    return driver;
}

static lib_bool app_mynes_test_machine_battery_dirty(const app_mynes_machine_driver *driver)
{
    app_mynes_core_machine_battery battery;
    lib_test_assert(app_mynes_core_machine_battery_capture(driver->machine, &battery) == LIB_STATUS_OK);
    return battery.dirty;
}

static lib_u8 app_mynes_test_machine_ram_at(app_mynes_machine_driver *driver)
{
    return app_mynes_test_core_bus_read(driver->machine, 0x6000u);
}

static void app_mynes_test_machine_write_damaged_save(const char *path)
{
    lib_c_file *file = lib_c_fopen(path, "wb");
    lib_test_assert(file != LIB_NULL);
    lib_test_assert(lib_c_fwrite("bad", 1u, 3u, file) == 3u);
    lib_test_assert(lib_c_fclose(file) == 0);
}

int main(void)
{
    const char *rom_a = "mynes-battery-persistence-a.nes";
    const char *rom_b = "mynes-battery-persistence-b.nes";
    const char *save = "mynes-battery-persistence.sav";
    app_mynes_machine_driver *driver;

    (void)lib_c_remove(rom_a); (void)lib_c_remove(rom_b); (void)lib_c_remove(save);
    app_mynes_test_machine_write_image(rom_a, 0x11u);
    app_mynes_test_machine_write_image(rom_b, 0x22u);
    driver = app_mynes_test_machine_load_driver(rom_a);
    lib_test_assert(app_mynes_machine_driver_save_battery_ram(driver, save) == LIB_STATUS_OK);
    app_mynes_test_core_bus_write(driver->machine, 0x6000u, 0x5au);
    lib_test_assert(app_mynes_machine_driver_save_battery_ram(driver, "missing-battery-directory/save.sav") != LIB_STATUS_OK);
    lib_test_assert(app_mynes_test_machine_battery_dirty(driver) && app_mynes_test_machine_ram_at(driver) == 0x5au);
    lib_test_assert(app_mynes_machine_driver_save_battery_ram(driver, save) == LIB_STATUS_OK);
    lib_test_assert(!app_mynes_test_machine_battery_dirty(driver));
    app_mynes_test_core_bus_write(driver->machine, 0x6000u, 0x3cu);
    lib_test_assert(lib_c_remove(save) == 0);
    lib_test_assert(app_mynes_machine_driver_load_battery_ram(driver, save) != LIB_STATUS_OK);
    lib_test_assert(app_mynes_test_machine_ram_at(driver) == 0x3cu);
    app_mynes_test_core_bus_write(driver->machine, 0x6000u, 0x5au);
    lib_test_assert(app_mynes_machine_driver_save_battery_ram(driver, save) == LIB_STATUS_OK);
    app_mynes_test_core_bus_write(driver->machine, 0x6000u, 0x3cu);
    app_mynes_test_machine_write_damaged_save(save);
    lib_test_assert(app_mynes_machine_driver_load_battery_ram(driver, save) != LIB_STATUS_OK);
    lib_test_assert(app_mynes_test_machine_ram_at(driver) == 0x3cu);
    app_mynes_test_core_bus_write(driver->machine, 0x6000u, 0x5au);
    lib_test_assert(app_mynes_machine_driver_save_battery_ram(driver, save) == LIB_STATUS_OK);
    app_mynes_test_core_bus_write(driver->machine, 0x6000u, 0x3cu);
    lib_test_assert(app_mynes_machine_driver_load_battery_ram(driver, save) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_test_machine_ram_at(driver) == 0x5au);
    lib_test_assert(!app_mynes_test_machine_battery_dirty(driver));

    lib_test_assert(app_mynes_machine_driver_set_media(driver, rom_b, LIB_STORAGE_MEDIUM_READONLY));
    app_mynes_test_core_bus_write(driver->machine, 0xa001u, 0x80u);
    lib_test_assert(app_mynes_machine_driver_load_battery_ram(driver, save) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(app_mynes_test_machine_ram_at(driver) == 0u);
    lib_test_assert(app_mynes_machine_driver_destroy(driver) == LIB_STATUS_OK);
    lib_test_assert(lib_c_remove(rom_a) == 0 && lib_c_remove(rom_b) == 0 && lib_c_remove(save) == 0);
    return 0;
}
