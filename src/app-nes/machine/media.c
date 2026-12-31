#include "exe-nxvm/nxvm_storage_interface.h"
#include "core/bytes_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/atomic_interface.h"
#include "machine/driver.h"

#include "lib/storage/file_interface.h"

#define APP_NES_MACHINE_BATTERY_SAVE_HEADER_BYTES 24u
#define APP_NES_MACHINE_BATTERY_SAVE_VERSION 1u

lib_bool app_nes_machine_driver_set_media(void *context, const char *path,
    lib_storage_medium_mode mode)
{
    app_nes_machine_driver *driver = context;
    app_nes_core_machine *candidate = LIB_NULL;
    void *bytes = LIB_NULL;
    lib_size byte_count = 0u;
    lib_status status;

    if (driver == LIB_NULL || mode != LIB_STORAGE_MEDIUM_READONLY) return LIB_FALSE;
    if (path == LIB_NULL) {
        app_nes_core_machine_destroy(driver->machine);
        driver->machine = LIB_NULL;
        driver->published_frame_revision = 0u;
        return LIB_TRUE;
    }
    status = lib_storage_file_read_owned(path, app_nes_core_machine_image_maximum_bytes(),
        &bytes, &byte_count);
    if (status == LIB_STATUS_OK && !app_nes_core_machine_image_normalize_size(bytes, &byte_count))
        status = LIB_STATUS_INVALID_ARGUMENT;
    if (status == LIB_STATUS_OK) {
        app_nes_core_machine_options options = { .initial_ram_byte = driver->initial_ram_byte };
        status = app_nes_core_machine_create(&candidate, bytes, byte_count, &options);
    }
    exe_nxvm_storage_release(bytes);
    if (status != LIB_STATUS_OK) return LIB_FALSE;
    app_nes_core_machine_destroy(driver->machine);
    driver->machine = candidate;
    driver->published_frame_revision = 0u;
    lib_atomic_i32_store_explicit(&driver->debug_stop_requested, 0,
        LIB_MEMORY_ORDER_SEQ_CST);
    return LIB_TRUE;
}

lib_status app_nes_machine_driver_save_battery_ram(app_nes_machine_driver *driver, const char *path)
{
    lib_u8 bytes[APP_NES_MACHINE_BATTERY_SAVE_HEADER_BYTES + APP_NES_CORE_MACHINE_BATTERY_BYTE_CAPACITY] = { 0 };
    app_nes_core_machine_battery battery;
    lib_status status;

    if (driver == LIB_NULL || path == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (driver->machine == LIB_NULL) return LIB_STATUS_OK;
    status = app_nes_core_machine_battery_capture(driver->machine, &battery);
    if (status != LIB_STATUS_OK) return status;
    if (battery.byte_count == 0u || battery.dirty == LIB_FALSE)
        return LIB_STATUS_OK;
    bytes[0] = 'M'; bytes[1] = 'N'; bytes[2] = 'S'; bytes[3] = 'R';
    bytes[4] = APP_NES_MACHINE_BATTERY_SAVE_VERSION;
    bytes[5] = battery.mapper;
    app_nes_core_bytes_write_u64(bytes + 8u, battery.identity);
    app_nes_core_bytes_write_u32(bytes + 16u, (lib_u32)battery.byte_count);
    lib_memory_copy(bytes + APP_NES_MACHINE_BATTERY_SAVE_HEADER_BYTES, battery.bytes,
        battery.byte_count);
    status = lib_storage_file_write_all(path, bytes,
        APP_NES_MACHINE_BATTERY_SAVE_HEADER_BYTES + battery.byte_count);
    if (status == LIB_STATUS_OK)
        status = app_nes_core_machine_battery_mark_clean(driver->machine);
    return status;
}

lib_status app_nes_machine_driver_load_battery_ram(app_nes_machine_driver *driver, const char *path)
{
    void *bytes = LIB_NULL;
    app_nes_core_machine_battery battery;
    lib_size count;
    lib_status status;

    if (driver == LIB_NULL || path == LIB_NULL || driver->machine == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    status = app_nes_core_machine_battery_capture(driver->machine, &battery);
    if (status != LIB_STATUS_OK) return status;
    if (battery.byte_count == 0u) return LIB_STATUS_INVALID_STATE;
    count = battery.byte_count;
    status = lib_storage_file_read_owned(path, APP_NES_MACHINE_BATTERY_SAVE_HEADER_BYTES + count,
        &bytes, &count);
    if (status == LIB_STATUS_OK && (count != APP_NES_MACHINE_BATTERY_SAVE_HEADER_BYTES +
            battery.byte_count ||
        ((const lib_u8 *)bytes)[0] != 'M' || ((const lib_u8 *)bytes)[1] != 'N' ||
        ((const lib_u8 *)bytes)[2] != 'S' || ((const lib_u8 *)bytes)[3] != 'R' ||
        ((const lib_u8 *)bytes)[4] != APP_NES_MACHINE_BATTERY_SAVE_VERSION ||
        ((const lib_u8 *)bytes)[5] != battery.mapper ||
        app_nes_core_bytes_read_u64((const lib_u8 *)bytes + 8u) !=
            battery.identity ||
        app_nes_core_bytes_read_u32((const lib_u8 *)bytes + 16u) !=
            battery.byte_count))
        status = LIB_STATUS_INVALID_ARGUMENT;
    if (status == LIB_STATUS_OK) {
        lib_memory_copy(battery.bytes,
            (const lib_u8 *)bytes + APP_NES_MACHINE_BATTERY_SAVE_HEADER_BYTES, battery.byte_count);
        status = app_nes_core_machine_battery_restore(driver->machine, &battery);
    }
    exe_nxvm_storage_release(bytes);
    return status;
}
