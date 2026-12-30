#include "nxvm_storage_interface.h"
#include "lib/types/file_interface.h"
#include "lib/storage/file_interface.h"
#include "lib/storage/mode_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "config.h"
#include "../board/media_interface.h"

#include "lib/types/win32/file_interface.h"
#include "lib/base/process_interface.h"
#include "lib/types/win32/text_interface.h"

static lib_bool dll_runos_product_boot_order(const char *value, dll_runos_board_boot_order *order)
{
    static const char *const names[] = {"usb", "cdrom", "fdd", "hdd"};
    unsigned seen = 0;
    for (unsigned i = 0; i < DLL_RUNOS_BOARD_BOOT_CLASSES; ++i) {
        while (*value && lib_text_find_character(" \t\v\f", *value)) ++value;
        unsigned j = 0;
        while (j < DLL_RUNOS_BOARD_BOOT_CLASSES &&
            lib_text_compare_n(value, names[j], lib_text_length(names[j]))) ++j;
        if (j == DLL_RUNOS_BOARD_BOOT_CLASSES || (seen & (1u << j))) return LIB_FALSE;
        seen |= 1u << j;
        order->sequence[i] = (dll_runos_board_boot_class)j;
        value += lib_text_length(names[j]);
        while (*value && lib_text_find_character(" \t\v\f", *value)) ++value;
        if (i + 1u < DLL_RUNOS_BOARD_BOOT_CLASSES && *value++ != ',') return LIB_FALSE;
    }
    return !*value;
}

static lib_bool dll_runos_product_network(dll_runos_product_config *config, const char *network)
{
    dll_runos_network_options *options = &config->network;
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

/* Board and VRAM allocations use whole MiB. Reject partial units before conversion. */
static lib_bool dll_runos_product_size(const char *text, lib_u32 *mib)
{
    lib_u32 kib = 0;
    for (; *text; ++text) {
        if (*text < '0' || *text > '9') return LIB_FALSE;
        kib = kib * 10u + (lib_u32)(*text - '0');
        if (kib > 4096u * 1024u) return LIB_FALSE;
    }
    if (kib % 1024u) return LIB_FALSE;
    *mib = kib / 1024u;
    return LIB_TRUE;
}

static const char *dll_runos_product_disk_value(const nxvm_backend_request *request, dll_runos_product_config *config)
{
    const char *network = LIB_NULL, *disk = LIB_NULL;
    for (lib_size i = 0; i < request->count; ++i) {
        const nxvm_backend_pair *pair = &request->pairs[i];
        if (lib_text_compare(pair->section, "machine")) {
            lib_c_fprintf(lib_c_stderr, "RunOS: unsupported [%s].\n", pair->section);
            return LIB_NULL;
        }
        const char *key = pair->key, *value = pair->value;
        if (!key) continue;
        if (!lib_text_compare(key, "network")) network = value;
        else if (!lib_text_compare(key, "fixed_disk0")) disk = value;
        else if (!lib_text_compare(key, "memory_kib")) {
            if (!dll_runos_product_size(value, &config->memory_mib)) goto invalid;
            if (config->memory_mib != 1024u && config->memory_mib != 2048u &&
                config->memory_mib != 4096u) goto invalid;
        } else if (!lib_text_compare(key, "vram_kib")) {
            if (!dll_runos_product_size(value, &config->vram_mib) ||
                config->vram_mib < 16u || config->vram_mib > 256u) goto invalid;
        } else if (!lib_text_compare(key, "acpi")) {
            if (!lib_text_compare(value, "0")) config->acpi = LIB_FALSE;
            else if (lib_text_compare(value, "1")) goto invalid;
        } else if (!lib_text_compare(key, "boot_sequence")) {
            if (!dll_runos_product_boot_order(value, &config->order)) goto invalid;
        } else if (!lib_text_compare(key, "scsi_controller")) {
            if (!lib_text_compare(value, "lsi")) config->controller = DLL_RUNOS_PRODUCT_SCSI_LSI;
            else if (!lib_text_compare(value, "pcscsi")) config->controller = DLL_RUNOS_PRODUCT_SCSI_PCSCSI;
            else goto invalid;
        } else if (!lib_text_compare(key, "fixed_disk0_mode")) {
            if (!lib_storage_mode_parse(value, LIB_FALSE, &config->mode) ||
                config->mode == LIB_STORAGE_MEDIUM_READONLY) goto invalid;
        } else goto invalid;
        continue;
invalid:
        lib_c_fprintf(lib_c_stderr, "RunOS: invalid [machine] %s=%.256s.\n", key, value);
        return LIB_NULL;
    }
    /* Network defaults and eligibility depend on the final power setting. */
    if (!config->controller || !disk || !dll_runos_product_network(config, network)) {
        lib_c_fprintf(lib_c_stderr, "RunOS: [machine] %s.\n", !config->controller ?
            "missing scsi_controller" : !disk ? "missing fixed_disk0" : "invalid network for acpi setting");
        return LIB_NULL;
    }
    return disk;
}

lib_status dll_runos_product_config_kit(lib_u8 **out)
{
    char name[3u * 32768u];
    *out = LIB_NULL;
    lib_status status = lib_base_process_adjacent(name, sizeof(name), "runos/runvbe.img");
    if (status != LIB_STATUS_OK) return status;
    /* Only a missing kit is optional. Storage reports all open failures as I/O errors. */
    lib_win32_wchar wide[32768];
    if (!lib_win32_multi_byte_to_wide_char(LIB_WIN32_CP_UTF8, LIB_WIN32_MB_ERR_INVALID_CHARS,
            name, -1, wide, 32768)) return LIB_STATUS_LIMIT_EXCEEDED;
    if (GetFileAttributesW(wide) == INVALID_FILE_ATTRIBUTES)
        return GetLastError() == ERROR_FILE_NOT_FOUND ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
    void *kit;
    lib_size size;
    status = lib_storage_file_read_owned(name, DLL_RUNOS_BOARD_KIT_BYTES, &kit, &size);
    if (status != LIB_STATUS_OK) return status;
    if (size != DLL_RUNOS_BOARD_KIT_BYTES) {
        exe_nxvm_storage_release(kit);
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    *out = kit;
    return LIB_STATUS_OK;
}

lib_status dll_runos_product_config_disk(const nxvm_backend_request *request, char *path,
    lib_size capacity, dll_runos_product_config *config)
{
    *config = (dll_runos_product_config){
        .order = {{DLL_RUNOS_BOARD_BOOT_USB, DLL_RUNOS_BOARD_BOOT_CDROM, DLL_RUNOS_BOARD_BOOT_FDD, DLL_RUNOS_BOARD_BOOT_HDD}},
        .memory_mib = 2048u, .vram_mib = 256u, .acpi = LIB_TRUE, .mode = LIB_STORAGE_MEDIUM_DIRECT
    };
    const char *disk = dll_runos_product_disk_value(request, config);
    if (!disk) return LIB_STATUS_INVALID_ARGUMENT;
    if (*disk == '/' || *disk == '\\') {
        if (disk[1] != *disk) return LIB_STATUS_INVALID_ARGUMENT;
    } else if (*disk && disk[1] == ':' && disk[2] != '/' && disk[2] != '\\') return LIB_STATUS_INVALID_ARGUMENT;
    const lib_size length = lib_text_length(disk);
    if (length >= capacity) return LIB_STATUS_LIMIT_EXCEEDED;
    lib_memory_copy(path, disk, length + 1u);
    return lib_base_process_resolve(path, capacity, request->ini_path) ? LIB_STATUS_OK : LIB_STATUS_LIMIT_EXCEEDED;
}
