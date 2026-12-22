#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"

#include "x86-nxvm/product/ini_interface.h"
#include "lib/storage/file_interface.h"

#define X86_NXVM_PRODUCT_INI_MAX_BYTES (64u * 1024u)

static lib_bool x86_nxvm_product_ini_space(lib_u8 value)
{ return value == ' ' || value == '\t' || value == '\r' || value == '\f'; }

static lib_u8 *x86_nxvm_product_ini_trim(lib_u8 *text)
{
    lib_u8 *end;
    while (*text != '\0' && x86_nxvm_product_ini_space(*text)) ++text;
    end = text + lib_text_length((const char *)text);
    while (end != text && x86_nxvm_product_ini_space(end[-1])) --end;
    *end = '\0';
    return text;
}

static lib_bool x86_nxvm_product_ini_copy(lib_u8 *destination, lib_size capacity,
    const lib_u8 *source)
{
    lib_size length;
    length = lib_text_length((const char *)source);
    if (length >= capacity) return LIB_FALSE;
    lib_memory_copy(destination, source, length + 1u);
    return LIB_TRUE;
}

static lib_bool x86_nxvm_product_ini_absolute(const lib_u8 *path)
{
    return path[0] == '/' || path[0] == '\\' ||
        (path[0] != '\0' && path[1] == ':');
}

static lib_u8 *x86_nxvm_product_ini_last_separator(lib_u8 *path)
{
    lib_u8 *last = LIB_NULL;
    while (*path != '\0') {
        if (*path == '/' || *path == '\\') last = path;
        ++path;
    }
    return last;
}

static lib_bool x86_nxvm_product_ini_path(lib_u8 *destination, lib_size capacity,
    const lib_u8 *directory, const lib_u8 *value)
{
    lib_size directory_length;
    lib_size value_length;
    if (value[0] == '\0') return LIB_FALSE;
    if (x86_nxvm_product_ini_absolute(value)) return x86_nxvm_product_ini_copy(destination, capacity, value);
    directory_length = lib_text_length((const char *)directory);
    value_length = lib_text_length((const char *)value);
    if (directory_length + 1u + value_length >= capacity) return LIB_FALSE;
    lib_memory_copy(destination, directory, directory_length);
    if (directory_length != 0u && directory[directory_length - 1u] != '/' &&
        directory[directory_length - 1u] != '\\') destination[directory_length++] = '/';
    lib_memory_copy(destination + directory_length, value, value_length + 1u);
    return LIB_TRUE;
}

static lib_bool x86_nxvm_product_ini_mode(const lib_u8 *value, lib_storage_medium_mode *out_mode)
{
    if (lib_text_compare((const char *)value, "direct") == 0) *out_mode = LIB_STORAGE_MEDIUM_DIRECT;
    else if (lib_text_compare((const char *)value, "readonly") == 0) *out_mode = LIB_STORAGE_MEDIUM_READONLY;
    else if (lib_text_compare((const char *)value, "overlay") == 0) *out_mode = LIB_STORAGE_MEDIUM_OVERLAY;
    else return LIB_FALSE;
    return LIB_TRUE;
}

static lib_bool x86_nxvm_product_ini_memory(const lib_u8 *value, lib_size *out_bytes)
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

static lib_bool x86_nxvm_product_ini_medium(x86_nxvm_product_request *request,
    const lib_u8 *key, const lib_u8 *directory, lib_u8 *value)
{
    lib_u8 *separator;
    const lib_u8 *path;
    const lib_u8 *mode;
    lib_u8 (*paths)[X86_NXVM_PRODUCT_REQUEST_PATH_MAX];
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
    path = x86_nxvm_product_ini_trim(value);
    mode = x86_nxvm_product_ini_trim(separator + 1u);
    paths = floppy ? request->floppy : request->fixed_disk;
    modes = floppy ? request->floppy_mode : request->fixed_disk_mode;
    count = floppy ? &request->floppy_count : &request->fixed_disk_count;
    if (slot != *count || paths[slot][0] != '\0' || !x86_nxvm_product_ini_path(paths[slot],
            X86_NXVM_PRODUCT_REQUEST_PATH_MAX, directory, path) || !x86_nxvm_product_ini_mode(mode,
            &modes[slot])) return LIB_FALSE;
    *count = slot + 1u;
    return LIB_TRUE;
}

lib_status x86_nxvm_product_ini_parse(const lib_u8 *directory, const lib_u8 *name,
    lib_u8 *document, x86_nxvm_product_request *out_request)
{
    x86_nxvm_product_request request = {0};
    lib_u8 *line;
    lib_u8 *cursor;
    lib_u8 section[16] = {0};
    lib_bool memory_seen = LIB_FALSE;
    lib_bool display_seen = LIB_FALSE;
    lib_bool console_control_seen = LIB_FALSE;

    if (out_request == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_request = (x86_nxvm_product_request) {0};
    if (directory == LIB_NULL || name == LIB_NULL || document == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (!x86_nxvm_product_ini_copy(request.file_name, sizeof(request.file_name), name))
        return LIB_STATUS_INVALID_ARGUMENT;
    (void)x86_nxvm_product_ini_copy(request.display, sizeof(request.display),
        (const lib_u8 *)"console");
    request.floppy_mode[0u] = LIB_STORAGE_MEDIUM_OVERLAY;
    request.floppy_mode[1u] = LIB_STORAGE_MEDIUM_OVERLAY;
    request.fixed_disk_mode[0u] = LIB_STORAGE_MEDIUM_OVERLAY;
    request.fixed_disk_mode[1u] = LIB_STORAGE_MEDIUM_OVERLAY;
    cursor = document;
    while (cursor != LIB_NULL && *cursor != '\0') {
        lib_u8 *equals;
        const lib_u8 *key;
        lib_u8 *value;
        line = cursor;
        cursor = (lib_u8 *)lib_text_find_character((const char *)cursor, '\n');
        if (cursor != LIB_NULL) *cursor++ = '\0';
        line = x86_nxvm_product_ini_trim(line);
        if (*line == '\0' || *line == ';' || *line == '#') continue;
        if (line[0] == '[') {
            lib_u8 *close = (lib_u8 *)lib_text_find_character((const char *)line, ']');
            if (close == LIB_NULL || close[1] != '\0') return LIB_STATUS_INVALID_ARGUMENT;
            *close = '\0';
            if (!x86_nxvm_product_ini_copy(section, sizeof(section), line + 1u))
                return LIB_STATUS_INVALID_ARGUMENT;
            continue;
        }
        equals = (lib_u8 *)lib_text_find_character((const char *)line, '=');
        if (equals == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
        *equals = '\0';
        key = x86_nxvm_product_ini_trim(line);
        value = x86_nxvm_product_ini_trim(equals + 1u);
        if (lib_text_compare((const char *)section, "machine") == 0 &&
            lib_text_compare((const char *)key, "memory_kib") == 0) {
            if (memory_seen || !x86_nxvm_product_ini_memory(value, &request.memory_bytes))
                return LIB_STATUS_INVALID_ARGUMENT;
            memory_seen = LIB_TRUE;
        } else if (lib_text_compare((const char *)section, "presentation") == 0 &&
            lib_text_compare((const char *)key, "display") == 0) {
            if (display_seen || (lib_text_compare((const char *)value, "console") != 0 &&
                lib_text_compare((const char *)value, "window") != 0) ||
                !x86_nxvm_product_ini_copy(request.display, sizeof(request.display), value))
                return LIB_STATUS_INVALID_ARGUMENT;
            display_seen = LIB_TRUE;
        } else if (lib_text_compare((const char *)section, "presentation") == 0 &&
            lib_text_compare((const char *)key, "console_control") == 0) {
            if (console_control_seen) return LIB_STATUS_INVALID_ARGUMENT;
            if (lib_text_compare((const char *)value, "1") == 0) request.console_control = LIB_TRUE;
            else if (lib_text_compare((const char *)value, "0") == 0) request.console_control = LIB_FALSE;
            else return LIB_STATUS_INVALID_ARGUMENT;
            console_control_seen = LIB_TRUE;
        } else if (lib_text_compare((const char *)section, "media") != 0 ||
            !x86_nxvm_product_ini_medium(&request, key, directory, value)) {
            return LIB_STATUS_INVALID_ARGUMENT;
        }
    }
    if (section[0] == '\0') return LIB_STATUS_INVALID_ARGUMENT;
    *out_request = request;
    return LIB_STATUS_OK;
}

lib_status x86_nxvm_product_ini_load(const lib_u8 *path, x86_nxvm_product_request *out_request)
{
    void *bytes = LIB_NULL;
    lib_size byte_count = 0u;
    lib_u8 *document;
    lib_u8 directory[X86_NXVM_PRODUCT_REQUEST_PATH_MAX];
    lib_u8 *slash;
    lib_status status;

    if (out_request == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_request = (x86_nxvm_product_request) {0};
    if (path == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = lib_storage_file_read_owned((const char *)path, X86_NXVM_PRODUCT_INI_MAX_BYTES, &bytes,
        &byte_count);
    if (status == LIB_STATUS_NO_MEMORY) return LIB_STATUS_NO_MEMORY;
    if (status != LIB_STATUS_OK) return LIB_STATUS_INTERNAL_ERROR;
    document = lib_allocate(byte_count + 1u);
    if (document == LIB_NULL) {
        lib_release(bytes);
        return LIB_STATUS_NO_MEMORY;
    }
    lib_memory_copy(document, bytes, byte_count);
    document[byte_count] = '\0';
    lib_release(bytes);
    if (!x86_nxvm_product_ini_copy(directory, sizeof(directory), path)) {
        lib_release(document);
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    slash = x86_nxvm_product_ini_last_separator(directory);
    if (slash == LIB_NULL) (void)x86_nxvm_product_ini_copy(directory, sizeof(directory),
        (const lib_u8 *)".");
    else if (slash == directory) slash[1u] = '\0';
    else *slash = '\0';
    status = x86_nxvm_product_ini_parse(directory, path, document, out_request);
    lib_release(document);
    return status;
}
