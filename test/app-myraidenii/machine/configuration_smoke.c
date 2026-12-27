#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"

#include "lib/storage/file_interface.h"
#include "app-myraidenii/machine/configuration_interface.h"

static const char *app_myraidenii_test_machine_expected = "C:\\images\\first.bin";
static lib_size app_myraidenii_test_machine_bytes;
static lib_u8 app_myraidenii_test_machine_value;

lib_status lib_storage_file_read_owned(const char *path, lib_size maximum,
    void **out_bytes, lib_size *out_byte_count)
{
    lib_test_assert(lib_text_compare(path, app_myraidenii_test_machine_expected) == 0);
    lib_test_assert(maximum == 524288u);
    if (app_myraidenii_test_machine_bytes == 0u) return LIB_STATUS_IO_ERROR;
    *out_bytes = lib_allocate(app_myraidenii_test_machine_bytes);
    lib_test_assert(*out_bytes != LIB_NULL);
    lib_memory_set(*out_bytes, app_myraidenii_test_machine_value, app_myraidenii_test_machine_bytes);
    *out_byte_count = app_myraidenii_test_machine_bytes;
    return LIB_STATUS_OK;
}

int main(void)
{
    const char *paths[APP_MYRAIDENII_MACHINE_IMAGE_COUNT] = {"first.bin"};
    app_myraidenii_machine_images *images = (app_myraidenii_machine_images *)(lib_uptr)1u;

    app_myraidenii_test_machine_bytes = 1u;
    lib_test_assert(app_myraidenii_machine_images_load("C:\\images\\config.ini", paths, &images) ==
        LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(images == LIB_NULL);
    images = (app_myraidenii_machine_images *)(lib_uptr)1u;
    app_myraidenii_test_machine_bytes = 524288u;
    app_myraidenii_test_machine_value = 0u;
    lib_test_assert(app_myraidenii_machine_images_load("C:\\images\\config.ini", paths, &images) ==
        LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(images == LIB_NULL);
    lib_test_assert(app_myraidenii_machine_images_load(LIB_NULL, paths, &images) ==
        LIB_STATUS_INVALID_ARGUMENT);
    /* The read double returns IO_ERROR only after checking the resolved name. */
    static const struct { const char *anchor, *name, *expected; } cases[] = {
        {"C:\\config.ini", "first.bin", "C:\\first.bin"},
        {"/config.ini", "first.bin", "/first.bin"},
        {"\\\\server\\share\\config.ini", "first.bin", "\\\\server\\share\\first.bin"},
        {".\\", "first.bin", ".\\first.bin"},
        {"D:\\config.ini", "C:\\rom.bin", "C:\\rom.bin"},
        {"D:\\config.ini", "C:rom.bin", "C:rom.bin"},
        {"D:\\config.ini", "/rom.bin", "/rom.bin"},
        {"D:\\config.ini", "\\\\server\\share\\rom.bin", "\\\\server\\share\\rom.bin"}
    };
    app_myraidenii_test_machine_bytes = 0u;
    for (lib_size index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        paths[0] = cases[index].name;
        app_myraidenii_test_machine_expected = cases[index].expected;
        lib_test_assert(app_myraidenii_machine_images_load(cases[index].anchor, paths, &images) ==
            LIB_STATUS_IO_ERROR);
        lib_test_assert(images == LIB_NULL);
    }
    char edge[APP_MYRAIDENII_MACHINE_IMAGE_PATH_CAPACITY + 1u];
    lib_memory_set(edge, 'x', sizeof(edge));
    edge[0] = '/';
    edge[sizeof(edge) - 1u] = '\0';
    paths[0] = edge + 1u;
    lib_test_assert(app_myraidenii_machine_images_load("/config.ini", paths, &images) ==
        LIB_STATUS_LIMIT_EXCEEDED);
    edge[sizeof(edge) - 2u] = '\0';
    app_myraidenii_test_machine_expected = edge;
    lib_test_assert(app_myraidenii_machine_images_load("/config.ini", paths, &images) ==
        LIB_STATUS_IO_ERROR);
    lib_test_assert(images == LIB_NULL);
    return 0;
}
