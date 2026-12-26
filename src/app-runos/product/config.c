#include "lib/storage/file_interface.h"
#include "lib/storage/mode_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "config.h"
#include "../board/media_interface.h"

#include "lib/base/text_interface.h"
#include "lib/types/win32/file_interface.h"
#include "lib/base/process_interface.h"
#include "lib/ini/ini_interface.h"
#include "lib/types/win32/text_interface.h"

#define APP_RUNOS_PRODUCT_CONFIG_LIMIT (64u * 1024u)

static lib_bool app_runos_product_boot_order(char *value, app_runos_board_boot_order *order)
{
    static const char *const names[] = {"usb", "cdrom", "fdd", "hdd"};
    unsigned seen = 0;
    for (unsigned i = 0; i < APP_RUNOS_BOARD_BOOT_CLASSES; ++i) {
        char *comma = lib_text_find_character(value, ',');
        if ((comma != LIB_NULL) != (i + 1 < APP_RUNOS_BOARD_BOOT_CLASSES)) return LIB_FALSE;
        if (comma) *comma = '\0';
        const char *token = lib_ini_trim(value);
        unsigned j = 0;
        while (j < APP_RUNOS_BOARD_BOOT_CLASSES && lib_text_compare(token, names[j])) ++j;
        if (j == APP_RUNOS_BOARD_BOOT_CLASSES || (seen & (1u << j))) return LIB_FALSE;
        seen |= 1u << j;
        order->sequence[i] = (app_runos_board_boot_class)j;
        if (comma) value = comma + 1;
    }
    return LIB_TRUE;
}

static lib_bool app_runos_product_network(app_runos_product_config *config, const char *network)
{
    app_runos_network_options *options = &config->network;
    if (network && !lib_text_compare(network, "none")) return LIB_TRUE;
    options->count = config->acpi ? 1u : 0u;
    if (!network) return LIB_TRUE;
    if (!config->acpi) return LIB_FALSE;
    if (!lib_text_compare(network, "isolated")) return LIB_TRUE;
    options->routed = 1;
    if (!lib_text_compare(network, "nat")) return LIB_TRUE;
    if (lib_text_compare_n(network, "nat:", 4)) return LIB_FALSE;
    network += 4;
    for (unsigned i = 0; i < 2; ++i) {
        lib_size n = 0;
        while (network[n] && network[n] != ',') ++n;
        if (!n || n >= sizeof(options->source[i])) return LIB_FALSE;
        lib_memory_copy(options->source[i], network, n);
        options->count = i + 1;
        if (!network[n]) return !i || lib_text_compare(options->source[0], options->source[1]);
        network += n + 1;
    }
    return LIB_FALSE;
}

static lib_bool app_runos_product_sizes(app_runos_product_config *config, const char *ram, const char *vram)
{
    if (ram) {
        if (!lib_text_compare(ram, "1024")) config->memory_mib = 1024u;
        else if (!lib_text_compare(ram, "4096")) config->memory_mib = 4096u;
        else if (lib_text_compare(ram, "2048")) return LIB_FALSE;
    }
    if (!vram) return LIB_TRUE;
    lib_u32 mib = 0;
    for (; *vram; ++vram) {
        if (*vram < '0' || *vram > '9') return LIB_FALSE;
        mib = mib * 10u + (lib_u32)(*vram - '0');
        if (mib > 256u) return LIB_FALSE;
    }
    config->vram_mib = mib;
    return mib >= 16u;
}

static const char *app_runos_product_disk_value(char *document, app_runos_product_config *config)
{
    if (lib_text_compare_n(document, "\xef\xbb\xbf", 3u) == 0) document += 3;
    enum { MEDIA = 1, MACHINE = 2, DISPLAY = 4 };
    lib_u32 section = 0, seen = 0;
    const char *network = LIB_NULL, *memory = LIB_NULL, *vram = LIB_NULL;
    const char *sequence = LIB_NULL, *bus = LIB_NULL;
    const char *power = LIB_NULL, *full = LIB_NULL;
    const char *disk = LIB_NULL, *access = LIB_NULL;
    for (;;) {
        const char *key, *value;
        const lib_ini_kind kind = lib_ini_next(&document, &key, &value);
        if (kind == LIB_INI_END) break;
        if (kind == LIB_INI_INVALID) return LIB_NULL;
        if (kind == LIB_INI_SECTION) {
            if (!lib_text_compare(key, "media")) section = MEDIA;
            else if (!lib_text_compare(key, "machine")) section = MACHINE;
            else if (!lib_text_compare(key, "display")) section = DISPLAY;
            else return LIB_NULL;
            if (seen & section) return LIB_NULL;
            seen |= section;
            continue;
        }
        if (section == MACHINE && !network && !lib_text_compare(key, "network")) network = value;
        else if (section == MACHINE && !memory && !lib_text_compare(key, "memory_mib")) memory = value;
        else if (section == MACHINE && !vram && !lib_text_compare(key, "vram_mib")) vram = value;
        else if (section == MACHINE && !power && !lib_text_compare(key, "acpi")) power = value;
        else if (section == MACHINE && !sequence && !lib_text_compare(key, "boot_sequence")) sequence = value;
        else if (section == MACHINE && !bus && !lib_text_compare(key, "scsi_controller")) bus = value;
        else if (section == DISPLAY && !full && !lib_text_compare(key, "initial_full_screen")) full = value;
        else if (section != MEDIA) return LIB_NULL;
        else if (!disk && !lib_text_compare(key, "fixed_disk0")) disk = value;
        else if (!access && !lib_text_compare(key, "fixed_disk0_mode")) access = value;
        else return LIB_NULL;
    }
    if (sequence && !app_runos_product_boot_order((char *)sequence, &config->order)) return LIB_NULL;
    if (!app_runos_product_sizes(config, memory, vram)) return LIB_NULL;
    if (!bus) return LIB_NULL;
    if (!lib_text_compare(bus, "lsi")) config->controller = APP_RUNOS_PRODUCT_SCSI_LSI;
    else if (!lib_text_compare(bus, "pcscsi")) config->controller = APP_RUNOS_PRODUCT_SCSI_PCSCSI;
    else return LIB_NULL;
    if (power && !lib_text_compare(power, "off")) config->acpi = LIB_FALSE;
    else if (power && lib_text_compare(power, "on")) return LIB_NULL;
    if (!app_runos_product_network(config, network)) return LIB_NULL;
    if (full && !lib_text_compare(full, "1")) config->initial_full_screen = LIB_TRUE;
    else if (full && lib_text_compare(full, "0")) return LIB_NULL;
    if (access && (!lib_storage_mode_parse(access, LIB_FALSE, &config->mode) ||
        config->mode == LIB_STORAGE_MEDIUM_READONLY)) return LIB_NULL;
    return disk;
}

lib_status app_runos_product_config_kit(lib_u8 **out)
{
    char name[3u * 32768u];
    *out = LIB_NULL;
    lib_status status = lib_base_process_adjacent(name, sizeof(name), "runvbe.img");
    if (status != LIB_STATUS_OK) return status;
    /* Only a missing kit is optional. Storage reports all open failures as I/O errors. */
    lib_win32_wchar wide[32768];
    if (!lib_win32_multi_byte_to_wide_char(LIB_WIN32_CP_UTF8, LIB_WIN32_MB_ERR_INVALID_CHARS,
            name, -1, wide, 32768)) return LIB_STATUS_LIMIT_EXCEEDED;
    if (GetFileAttributesW(wide) == INVALID_FILE_ATTRIBUTES)
        return GetLastError() == ERROR_FILE_NOT_FOUND ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
    void *kit;
    lib_size size;
    status = lib_storage_file_read_owned(name, APP_RUNOS_BOARD_KIT_BYTES, &kit, &size);
    if (status != LIB_STATUS_OK) return status;
    if (size != APP_RUNOS_BOARD_KIT_BYTES) {
        lib_release(kit);
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    *out = kit;
    return LIB_STATUS_OK;
}

static lib_status app_runos_product_parse(char *document, char *path, lib_size capacity,
    const char *name, app_runos_product_config *config)
{
    if (!lib_base_text_utf8_valid_bytes(document, lib_text_length(document)))
        return LIB_STATUS_INVALID_ARGUMENT;
    const char *disk = app_runos_product_disk_value(document, config);
    if (!disk) return LIB_STATUS_INVALID_ARGUMENT;
    if (!*disk) return LIB_STATUS_OK;
    if (*disk == '/' || *disk == '\\') {
        if (disk[1] != *disk) return LIB_STATUS_INVALID_ARGUMENT;
    } else if (disk[1] == ':' && disk[2] != '/' && disk[2] != '\\') return LIB_STATUS_INVALID_ARGUMENT;
    const lib_size length = lib_text_length(disk);
    if (length >= capacity) return LIB_STATUS_LIMIT_EXCEEDED;
    lib_memory_copy(path, disk, length + 1u);
    return lib_base_process_resolve(path, capacity, name) ? LIB_STATUS_OK : LIB_STATUS_LIMIT_EXCEEDED;
}

lib_status app_runos_product_config_disk(char *path, lib_size capacity, app_runos_product_config *config)
{
    char name[3u * 32768u];
    lib_status status = lib_base_process_adjacent(name, sizeof(name), "runos.ini");
    if (status != LIB_STATUS_OK) return status;
    *config = (app_runos_product_config){
        .order = {{APP_RUNOS_BOARD_BOOT_USB, APP_RUNOS_BOARD_BOOT_CDROM, APP_RUNOS_BOARD_BOOT_FDD, APP_RUNOS_BOARD_BOOT_HDD}},
        .memory_mib = 2048u, .vram_mib = 256u, .acpi = LIB_TRUE, .mode = LIB_STORAGE_MEDIUM_DIRECT
    };
    path[0] = '\0';
    char *document;
    status = lib_storage_file_read_text(name, APP_RUNOS_PRODUCT_CONFIG_LIMIT, &document);
    if (status != LIB_STATUS_OK) return status;
    status = app_runos_product_parse(document, path, capacity, name, config);
    lib_release(document);
    return status;
}
