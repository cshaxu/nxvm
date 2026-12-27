#include "lib/base/process_interface.h"
#include "lib/ini/ini_interface.h"
#include "lib/storage/mode_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"

#include "nxvm-product/composition/ini_interface.h"
#include "lib/storage/file_interface.h"

#define NXVM_PRODUCT_COMPOSITION_INI_MAX_BYTES (64u * 1024u)

static lib_bool nxvm_product_composition_ini_copy(lib_u8 *destination, lib_size capacity,
    const lib_u8 *source)
{
    const lib_size length = lib_text_length((const char *)source);
    if (length >= capacity) return LIB_FALSE;
    lib_memory_copy(destination, source, length + 1u);
    return LIB_TRUE;
}

lib_bool nxvm_product_composition_ini_join(lib_u8 *destination, lib_size capacity,
    const lib_u8 *directory, const lib_u8 *value)
{
    const lib_size length = lib_text_length((const char *)directory);
    const lib_bool separate = length && directory[length - 1u] != '/' && directory[length - 1u] != '\\';
    const lib_size prefix = length + separate;
    const lib_size bytes = lib_text_length((const char *)value) + 1u;
    if (prefix >= capacity || bytes > capacity - prefix) return LIB_FALSE;
    lib_memory_copy(destination, directory, length);
    if (separate) destination[length] = '/';
    lib_memory_copy(destination + prefix, value, bytes);
    return LIB_TRUE;
}

static lib_bool nxvm_product_composition_ini_memory(const lib_u8 *value, lib_size *out_bytes)
{
    lib_u64 kib = 0u;
    const lib_u8 *cursor = value;
    if (*value == '\0') return LIB_FALSE;
    while (*cursor != '\0') {
        if (*cursor < '0' || *cursor > '9' || kib > ((lib_u64)-1 - 9u) / 10u)
            return LIB_FALSE;
        kib = kib * 10u + (lib_u64)(*cursor++ - '0');
    }
    if (kib > (lib_u64)(lib_size)-1 / 1024u) return LIB_FALSE;
    *out_bytes = (lib_size)kib * 1024u;
    return LIB_TRUE;
}

static lib_bool nxvm_product_composition_ini_medium(nxvm_product_composition_request *request,
    const lib_u8 *key, const char *anchor, lib_u8 *value)
{
    lib_u8 *separator;
    const lib_u8 *path;
    const lib_u8 *mode;
    lib_u8 (*paths)[NXVM_PRODUCT_COMPOSITION_REQUEST_PATH_MAX];
    lib_storage_medium_mode *modes;
    lib_size *count;
    static const struct {
        const char *key;
        lib_bool floppy;
        lib_size slot;
    } media[] = {
        {"floppy0", LIB_TRUE, 0u}, {"floppy1", LIB_TRUE, 1u},
        {"fixed_disk0", LIB_FALSE, 0u}, {"fixed_disk1", LIB_FALSE, 1u}
    };
    const lib_size keys = sizeof(media) / sizeof(media[0]);
    lib_size index = 0u;

    while (index < keys && lib_text_compare((const char *)key, media[index].key) != 0)
        ++index;
    if (index == keys) return LIB_FALSE;
    const lib_bool floppy = media[index].floppy;
    const lib_size slot = media[index].slot;

    separator = LIB_NULL;
    for (lib_u8 *scan = value; *scan != '\0'; ++scan)
        if (*scan == '|') separator = scan;
    if (separator == LIB_NULL) return LIB_FALSE;
    *separator = '\0';
    path = (const lib_u8 *)lib_ini_trim((char *)value);
    mode = (const lib_u8 *)lib_ini_trim((char *)separator + 1);
    paths = floppy ? request->floppy : request->fixed_disk;
    modes = floppy ? request->floppy_mode : request->fixed_disk_mode;
    count = floppy ? &request->floppy_count : &request->fixed_disk_count;
    /* Preserve drive-relative media names such as C:disk.img. */
    if (slot != *count || !path[0] ||
        !nxvm_product_composition_ini_copy(paths[slot], sizeof(paths[slot]), path) ||
        (anchor[0] && path[1] != ':' &&
            !lib_base_process_resolve((char *)paths[slot], sizeof(paths[slot]), anchor)) ||
        !lib_storage_mode_parse((const char *)mode, LIB_FALSE, &modes[slot])) return LIB_FALSE;
    *count = slot + 1u;
    return LIB_TRUE;
}

static lib_status nxvm_product_composition_ini_document(const char *anchor, const lib_u8 *name,
    lib_u8 *document, nxvm_product_composition_request *out_request)
{
    nxvm_product_composition_request request = {0};
    char *cursor = (char *)document;
    const char *section = LIB_NULL;
    const char *key, *value;
    lib_ini_kind kind;
    lib_bool memory_seen = LIB_FALSE;
    lib_bool console_control_seen = LIB_FALSE;

    if (!nxvm_product_composition_ini_copy(request.file_name, sizeof(request.file_name), name))
        return LIB_STATUS_INVALID_ARGUMENT;
    request.floppy_mode[0u] = LIB_STORAGE_MEDIUM_OVERLAY;
    request.floppy_mode[1u] = LIB_STORAGE_MEDIUM_OVERLAY;
    request.fixed_disk_mode[0u] = LIB_STORAGE_MEDIUM_OVERLAY;
    request.fixed_disk_mode[1u] = LIB_STORAGE_MEDIUM_OVERLAY;
    while ((kind = lib_ini_next(&cursor, &key, &value)) != LIB_INI_END) {
        if (kind == LIB_INI_SECTION) {
            section = key;
            continue;
        }
        if (kind != LIB_INI_PAIR || !section) return LIB_STATUS_INVALID_ARGUMENT;
        if (lib_text_compare(section, "machine") == 0 &&
            lib_text_compare(key, "memory_kib") == 0) {
            if (memory_seen || !nxvm_product_composition_ini_memory((const lib_u8 *)value, &request.memory_bytes))
                return LIB_STATUS_INVALID_ARGUMENT;
            memory_seen = LIB_TRUE;
        } else if (lib_text_compare(section, "presentation") == 0 &&
            lib_text_compare(key, "console_control") == 0) {
            if (console_control_seen) return LIB_STATUS_INVALID_ARGUMENT;
            if (lib_text_compare(value, "1") == 0) request.console_control = LIB_TRUE;
            else if (lib_text_compare(value, "0") == 0) request.console_control = LIB_FALSE;
            else return LIB_STATUS_INVALID_ARGUMENT;
            console_control_seen = LIB_TRUE;
        } else if (lib_text_compare(section, "media") != 0 ||
            !nxvm_product_composition_ini_medium(&request, (const lib_u8 *)key, anchor, (lib_u8 *)value)) {
            return LIB_STATUS_INVALID_ARGUMENT;
        }
    }
    if (!section) return LIB_STATUS_INVALID_ARGUMENT;
    *out_request = request;
    return LIB_STATUS_OK;
}

lib_status nxvm_product_composition_ini_parse(const lib_u8 *directory, const lib_u8 *name,
    lib_u8 *document, nxvm_product_composition_request *out_request)
{
    lib_u8 anchor[NXVM_PRODUCT_COMPOSITION_REQUEST_PATH_MAX + 1u];
    if (!out_request) return LIB_STATUS_INVALID_ARGUMENT;
    *out_request = (nxvm_product_composition_request){0};
    if (!directory || !name || !document) return LIB_STATUS_INVALID_ARGUMENT;
    /* An oversized base cannot fit any relative medium. Rooted names still
     * resolve independently, even with a separator-free anchor. */
    if (!nxvm_product_composition_ini_join(anchor, sizeof(anchor), directory, (const lib_u8 *)""))
        return nxvm_product_composition_ini_document(".", name, document, out_request);
    return nxvm_product_composition_ini_document((const char *)anchor, name, document, out_request);
}

lib_status nxvm_product_composition_ini_load(const lib_u8 *path, nxvm_product_composition_request *out_request)
{
    char *document;
    const char *anchor = (const char *)path;
    lib_status status;

    if (out_request == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_request = (nxvm_product_composition_request) {0};
    if (path == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = lib_storage_file_read_text((const char *)path, NXVM_PRODUCT_COMPOSITION_INI_MAX_BYTES, &document);
    if (status == LIB_STATUS_INVALID_ARGUMENT || status == LIB_STATUS_NO_MEMORY) return status;
    if (status != LIB_STATUS_OK) return LIB_STATUS_INTERNAL_ERROR;
    if (!lib_text_find_character(anchor, '/') && !lib_text_find_character(anchor, '\\'))
        anchor = "./";
    status = nxvm_product_composition_ini_document(anchor, path, (lib_u8 *)document, out_request);
    lib_release(document);
    return status;
}
