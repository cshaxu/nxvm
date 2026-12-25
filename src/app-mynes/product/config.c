#include "lib/ini/ini_interface.h"
#include "lib/types/text_interface.h"
#include "product/config.h"

#include "lib/base/process_interface.h"
#include "lib/storage/file_interface.h"
#include "lib/types/memory_interface.h"

lib_bool app_mynes_product_config_load_text(char *text, app_mynes_product_startup_config *out_config)
{
    const char *key, *value;
    app_mynes_product_startup_config candidate = {
        .display = KVM_TYPES_SESSION_WINDOW,
        .console_control = LIB_TRUE};

    if (!text || !out_config) return LIB_FALSE;
    lib_ini_kind kind;
    while ((kind = lib_ini_next(&text, &key, &value)) != LIB_INI_END) {
        if (kind == LIB_INI_SECTION) continue;
        if (kind != LIB_INI_PAIR) return LIB_FALSE;
        if (!lib_text_compare(key, "rom")) {
            lib_size length = lib_text_length(value);
            if (!length || length >= sizeof(candidate.rom_path)) return LIB_FALSE;
            lib_memory_copy(candidate.rom_path, value, length + 1u);
        } else if (!lib_text_compare(key, "display")) {
            if (!lib_text_compare(value, "window")) candidate.display = KVM_TYPES_SESSION_WINDOW;
            else if (!lib_text_compare(value, "console")) candidate.display = KVM_TYPES_SESSION_CONSOLE;
            else return LIB_FALSE;
        } else if (!lib_text_compare(key, "console_control")) {
            if (!lib_text_compare(value, "0")) candidate.console_control = LIB_FALSE;
            else if (!lib_text_compare(value, "1")) candidate.console_control = LIB_TRUE;
            else return LIB_FALSE;
        } else return LIB_FALSE;
    }
    *out_config = candidate;
    return LIB_TRUE;
}

lib_bool app_mynes_product_config_parse(lib_i32 argc, char **argv, app_mynes_product_startup_config *out_config)
{
    char path[APP_MYNES_PRODUCT_CONFIG_PATH_CAPACITY];
    char *bytes;
    lib_status status;

    if (out_config == LIB_NULL || argc != 1 || argv == LIB_NULL ||
        lib_base_process_adjacent(path, sizeof(path), "mynes.ini") != LIB_STATUS_OK)
        return LIB_FALSE;
    status = lib_storage_file_read_text(path, 16384u, &bytes);
    if (status != LIB_STATUS_OK) return LIB_FALSE;
    lib_bool result = app_mynes_product_config_load_text(bytes, out_config);
    lib_release(bytes);
    return result;
}
