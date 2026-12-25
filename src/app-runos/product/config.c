#include "lib/storage/mode_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "config.h"
#include "../board/media_interface.h"

#include "lib/base/text_interface.h"
#include "lib/types/win32/file_interface.h"
#include "lib/types/win32/process_interface.h"
#include "lib/types/win32/text_interface.h"

#define APP_RUNOS_PRODUCT_CONFIG_LIMIT (64u * 1024u)

static char *app_runos_product_trim(char *text)
{
    while (*text == ' ' || *text == '\t') ++text;
    char *end = text + lib_text_length(text);
    while (end != text && (end[-1] == ' ' || end[-1] == '\t')) --end;
    *end = '\0';
    return text;
}

static lib_bool app_runos_product_boot_order(char *value, app_runos_board_boot_order *order)
{
    static const char *const names[] = {"usb", "cdrom", "fdd", "hdd"};
    unsigned seen = 0;
    for (unsigned i = 0; i < APP_RUNOS_BOARD_BOOT_CLASSES; ++i) {
        char *comma = lib_text_find_character(value, ',');
        if ((comma != LIB_NULL) != (i + 1 < APP_RUNOS_BOARD_BOOT_CLASSES)) return LIB_FALSE;
        if (comma) *comma = '\0';
        const char *token = app_runos_product_trim(value);
        unsigned j = 0;
        while (j < APP_RUNOS_BOARD_BOOT_CLASSES && lib_text_compare(token, names[j])) ++j;
        if (j == APP_RUNOS_BOARD_BOOT_CLASSES || (seen & (1u << j))) return LIB_FALSE;
        seen |= 1u << j;
        order->sequence[i] = (app_runos_board_boot_class)j;
        if (comma) value = comma + 1;
    }
    return LIB_TRUE;
}

static const char *app_runos_product_disk_value(char *document, app_runos_product_config *config)
{
    if (lib_text_compare_n(document, "\xef\xbb\xbf", 3u) == 0) document += 3;
    enum { MEDIA = 1, MACHINE = 2, DISPLAY = 4 };
    lib_u32 section = 0, seen = 0;
    char *sequence = LIB_NULL, *bus = LIB_NULL;
    const char *power = LIB_NULL, *full = LIB_NULL;
    const char *disk = LIB_NULL, *access = LIB_NULL;
    /* Only whole-line comments are legal. Disk names may contain # and ;. */
    for (char *row = lib_text_token(document, "\r\n"); row; row = lib_text_token(LIB_NULL, "\r\n")) {
        char *line = app_runos_product_trim(row);
        if (!*line || *line == ';' || *line == '#') continue;
        if (*line == '[') {
            if (!lib_text_compare(line, "[media]")) section = MEDIA;
            else if (!lib_text_compare(line, "[machine]")) section = MACHINE;
            else if (!lib_text_compare(line, "[display]")) section = DISPLAY;
            else return LIB_NULL;
            if (seen & section) return LIB_NULL;
            seen |= section;
            continue;
        }
        char *equal = lib_text_find_character(line, '=');
        if (!equal) return LIB_NULL;
        *equal = '\0';
        const char *key = app_runos_product_trim(line);
        char *value = app_runos_product_trim(equal + 1);
        if (section == MACHINE && !power && !lib_text_compare(key, "acpi")) power = value;
        else if (section == MACHINE && !sequence && !lib_text_compare(key, "boot_sequence")) sequence = value;
        else if (section == MACHINE && !bus && !lib_text_compare(key, "scsi_controller")) bus = value;
        else if (section == DISPLAY && !full && !lib_text_compare(key, "initial_full_screen")) full = value;
        else if (section != MEDIA) return LIB_NULL;
        else if (!disk && !lib_text_compare(key, "fixed_disk0")) disk = value;
        else if (!access && !lib_text_compare(key, "fixed_disk0_mode")) access = value;
        else return LIB_NULL;
    }
    if (sequence && !app_runos_product_boot_order(sequence, &config->order)) return LIB_NULL;
    if (!bus) return LIB_NULL;
    if (!lib_text_compare(bus, "lsi")) config->controller = APP_RUNOS_PRODUCT_SCSI_LSI;
    else if (!lib_text_compare(bus, "pcscsi")) config->controller = APP_RUNOS_PRODUCT_SCSI_PCSCSI;
    else return LIB_NULL;
    if (power && !lib_text_compare(power, "off")) config->acpi = LIB_FALSE;
    else if (power && lib_text_compare(power, "on")) return LIB_NULL;
    if (full && !lib_text_compare(full, "1")) config->initial_full_screen = LIB_TRUE;
    else if (full && lib_text_compare(full, "0")) return LIB_NULL;
    if (access && (!lib_storage_mode_parse(access, LIB_FALSE, &config->mode) ||
        config->mode == LIB_STORAGE_MEDIUM_READONLY)) return LIB_NULL;
    return disk;
}

static lib_status app_runos_product_resolve_disk(char *path, lib_size capacity,
    const lib_win32_wchar *directory, const char *value)
{
    lib_size prefix = 0u;
    if (*value == '/' || *value == '\\') {
        if (value[1] != *value) return LIB_STATUS_INVALID_ARGUMENT;
    } else if (value[1] == ':') {
        if (value[2] != '/' && value[2] != '\\') return LIB_STATUS_INVALID_ARGUMENT;
    } else {
        const lib_i32 bytes = lib_win32_wide_char_to_multi_byte(LIB_WIN32_CP_UTF8,
            LIB_WIN32_WC_ERR_INVALID_CHARS, directory, -1, path, (lib_i32)capacity, LIB_NULL, LIB_NULL);
        if (!bytes) return LIB_STATUS_LIMIT_EXCEEDED;
        prefix = (lib_size)bytes - 1u;
    }
    const lib_size length = lib_text_length(value);
    if (length >= capacity - prefix) return LIB_STATUS_LIMIT_EXCEEDED;
    lib_memory_copy(path + prefix, value, length + 1u);
    return LIB_STATUS_OK;
}

static lib_status app_runos_product_adjacent(lib_win32_wchar *name, const lib_win32_wchar *file_name,
    lib_win32_wchar **start)
{
    const lib_win32_dword count = lib_win32_get_module_file_name_w(LIB_NULL, name, 32768);
    if (!count) return LIB_STATUS_IO_ERROR;
    if (count == 32768u) return LIB_STATUS_LIMIT_EXCEEDED;
    lib_win32_wchar *leaf = wcsrchr(name, L'\\');
    if (!leaf) return LIB_STATUS_IO_ERROR;
    ++leaf;
    const lib_size length = wcslen(file_name) + 1u;
    if ((lib_size)(leaf - name) + length > 32768u) return LIB_STATUS_LIMIT_EXCEEDED;
    lib_memory_copy(leaf, file_name, length * sizeof(*leaf));
    *start = leaf;
    return LIB_STATUS_OK;
}

lib_status app_runos_product_config_kit(lib_u8 **out)
{
    lib_win32_wchar name[32768], *leaf;
    *out = LIB_NULL;
    lib_status status = app_runos_product_adjacent(name, L"runvbe.img", &leaf);
    if (status != LIB_STATUS_OK) return status;
    lib_win32_handle file = lib_win32_create_file_w(name, LIB_WIN32_GENERIC_READ, LIB_WIN32_FILE_SHARE_READ,
        LIB_NULL, LIB_WIN32_OPEN_EXISTING, LIB_WIN32_FILE_ATTRIBUTE_NORMAL, LIB_NULL);
    if (file == LIB_WIN32_INVALID_HANDLE_VALUE)
        return GetLastError() == ERROR_FILE_NOT_FOUND ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
    lib_u8 *kit = lib_allocate(APP_RUNOS_BOARD_KIT_BYTES + 1u);
    lib_win32_dword size;
    if (!kit) status = LIB_STATUS_NO_MEMORY;
    else if (!ReadFile(file, kit, APP_RUNOS_BOARD_KIT_BYTES + 1u, &size, LIB_NULL)) status = LIB_STATUS_IO_ERROR;
    else if (size != APP_RUNOS_BOARD_KIT_BYTES) status = LIB_STATUS_INVALID_ARGUMENT;
    if (!CloseHandle(file)) status = LIB_STATUS_IO_ERROR;
    if (status == LIB_STATUS_OK) *out = kit;
    else lib_release(kit);
    return status;
}

lib_status app_runos_product_config_disk(char *path, lib_size capacity, app_runos_product_config *config)
{
    lib_win32_wchar name[32768], *leaf;
    lib_status status = app_runos_product_adjacent(name, L"runos.ini", &leaf);
    if (status != LIB_STATUS_OK) return status;

    /* Storage collapses missing files and I/O failure. Only a missing INI is optional. */
    *config = (app_runos_product_config){
        .order = {{APP_RUNOS_BOARD_BOOT_USB, APP_RUNOS_BOARD_BOOT_CDROM, APP_RUNOS_BOARD_BOOT_FDD, APP_RUNOS_BOARD_BOOT_HDD}},
        .acpi = LIB_TRUE, .mode = LIB_STORAGE_MEDIUM_DIRECT
    };
    path[0] = '\0';
    lib_win32_handle file = lib_win32_create_file_w(name, LIB_WIN32_GENERIC_READ, LIB_WIN32_FILE_SHARE_READ,
        LIB_NULL, LIB_WIN32_OPEN_EXISTING, LIB_WIN32_FILE_ATTRIBUTE_NORMAL, LIB_NULL);
    if (file == LIB_WIN32_INVALID_HANDLE_VALUE)
        return GetLastError() == ERROR_FILE_NOT_FOUND ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;

    char document[APP_RUNOS_PRODUCT_CONFIG_LIMIT + 1u];
    lib_win32_dword size;
    const lib_win32_bool read_ok = ReadFile(file, document, sizeof(document), &size, LIB_NULL);
    if (!CloseHandle(file) || !read_ok) return LIB_STATUS_IO_ERROR;
    if (size > APP_RUNOS_PRODUCT_CONFIG_LIMIT) return LIB_STATUS_LIMIT_EXCEEDED;
    if (lib_memory_find(document, 0, size) || !lib_base_text_utf8_valid_bytes(document, size))
        return LIB_STATUS_INVALID_ARGUMENT;
    document[size] = '\0';
    const char *disk = app_runos_product_disk_value(document, config);
    if (!disk) return LIB_STATUS_INVALID_ARGUMENT;
    if (!*disk) return LIB_STATUS_OK;
    *leaf = L'\0';
    return app_runos_product_resolve_disk(path, capacity, name, disk);
}
