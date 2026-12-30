#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"

#include "lib/storage/file_interface.h"
#include "dll-raidenii/machine/configuration_interface.h"

static const char *dll_raidenii_test_machine_expected = "C:\\images\\first.bin";
static lib_size dll_raidenii_test_machine_bytes;
static lib_u8 dll_raidenii_test_machine_value;

lib_status lib_storage_file_read_owned(const char *path, lib_size maximum,
    void **out_bytes, lib_size *out_byte_count)
{
    lib_test_assert(lib_text_compare(path, dll_raidenii_test_machine_expected) == 0);
    lib_test_assert(maximum == 524288u);
    if (dll_raidenii_test_machine_bytes == 0u) return LIB_STATUS_IO_ERROR;
    *out_bytes = lib_allocate(dll_raidenii_test_machine_bytes);
    lib_test_assert(*out_bytes != LIB_NULL);
    lib_memory_set(*out_bytes, dll_raidenii_test_machine_value, dll_raidenii_test_machine_bytes);
    *out_byte_count = dll_raidenii_test_machine_bytes;
    return LIB_STATUS_OK;
}

int main(void)
{
    const char *paths[DLL_RAIDENII_MACHINE_IMAGE_COUNT] = {"first.bin"};
    dll_raidenii_machine_images *images = (dll_raidenii_machine_images *)(lib_uptr)1u;

    dll_raidenii_test_machine_bytes = 1u;
    lib_test_assert(dll_raidenii_machine_images_load("C:\\images\\config.ini", paths, &images) ==
        LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(images == LIB_NULL);
    images = (dll_raidenii_machine_images *)(lib_uptr)1u;
    dll_raidenii_test_machine_bytes = 524288u;
    dll_raidenii_test_machine_value = 0u;
    lib_test_assert(dll_raidenii_machine_images_load("C:\\images\\config.ini", paths, &images) ==
        LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(images == LIB_NULL);
    lib_test_assert(dll_raidenii_machine_images_load(LIB_NULL, paths, &images) ==
        LIB_STATUS_INVALID_ARGUMENT);
    /* The read double returns IO_ERROR only after checking the resolved name. */
    static const struct { const char *anchor, *name, *expected; } cases[] = {
        {"C:\\config.ini", "first.bin", "C:\\first.bin"},
        {"/config.ini", "first.bin", "/first.bin"},
        {"\\\\server\\share\\config.ini", "first.bin", "\\\\server\\share\\first.bin"},
        {".\\", "first.bin", ".\\first.bin"},
        {"D:\\config.ini", "C:\\rom.bin", "C:\\rom.bin"},
        {"D:\\config.ini", "/rom.bin", "/rom.bin"},
        {"D:\\config.ini", "\\\\server\\share\\rom.bin", "\\\\server\\share\\rom.bin"}
    };
    dll_raidenii_test_machine_bytes = 0u;
    for (lib_size index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        paths[0] = cases[index].name;
        dll_raidenii_test_machine_expected = cases[index].expected;
        lib_test_assert(dll_raidenii_machine_images_load(cases[index].anchor, paths, &images) ==
            LIB_STATUS_IO_ERROR);
        lib_test_assert(images == LIB_NULL);
    }
    paths[0] = "C:rom.bin";
    lib_test_assert(dll_raidenii_machine_images_load("D:/config.ini", paths, &images) ==
        LIB_STATUS_INVALID_ARGUMENT);
    paths[0] = "c:";
    lib_test_assert(dll_raidenii_machine_images_load("D:/config.ini", paths, &images) ==
        LIB_STATUS_INVALID_ARGUMENT);
    char edge[DLL_RAIDENII_MACHINE_IMAGE_PATH_CAPACITY + 1u];
    lib_memory_set(edge, 'x', sizeof(edge));
    edge[0] = '/';
    edge[sizeof(edge) - 1u] = '\0';
    paths[0] = edge + 1u;
    lib_test_assert(dll_raidenii_machine_images_load("/config.ini", paths, &images) ==
        LIB_STATUS_LIMIT_EXCEEDED);
    edge[sizeof(edge) - 2u] = '\0';
    dll_raidenii_test_machine_expected = edge;
    lib_test_assert(dll_raidenii_machine_images_load("/config.ini", paths, &images) ==
        LIB_STATUS_IO_ERROR);
    lib_test_assert(images == LIB_NULL);
    return 0;
}
