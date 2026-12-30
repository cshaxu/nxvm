#include "lib/types/file_interface.h"
#include "lib/base/process_interface.h"
#include "lib/storage/mode_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"

#include "ibmpc-machine/backend/ini_interface.h"

static lib_bool ibmpc_machine_backend_ini_copy(lib_u8 *destination, lib_size capacity,
    const lib_u8 *source)
{
    const lib_size length = lib_text_length((const char *)source);
    if (length >= capacity) return LIB_FALSE;
    lib_memory_copy(destination, source, length + 1u);
    return LIB_TRUE;
}

lib_bool ibmpc_machine_backend_ini_join(lib_u8 *destination, lib_size capacity,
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

static lib_bool ibmpc_machine_backend_ini_memory(const lib_u8 *value, lib_size *out_bytes)
{
    const lib_size limit = LIB_SIZE_MAX / 1024u;
    lib_size kib = 0u;

    if (!*value) return LIB_FALSE;
    for (; *value; ++value) {
        const lib_u32 digit = (lib_u32)*value - '0';
        if (digit > 9u || kib > (limit - digit) / 10u) return LIB_FALSE;
        kib = kib * 10u + digit;
    }
    *out_bytes = kib * 1024u;
    return LIB_TRUE;
}

/* Every key is unique in the checked host view. Keep the four paths and
 * their optional modes independent of the order in the INI document. */
lib_status ibmpc_machine_backend_ini_set(ibmpc_machine_backend_settings *settings,
    const char *key, const char *value)
{
    static const char *const names[] = {"floppy_disk0", "floppy_disk1", "fixed_disk0", "fixed_disk1"};
    if (!lib_text_compare(key, "memory_kib")) {
        settings->memory = value;
        return LIB_STATUS_OK;
    }
    for (lib_size i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        const lib_size length = lib_text_length(names[i]);
        if (lib_text_compare_n(key, names[i], length)) continue;
        if (!key[length]) settings->path[i] = value;
        else if (!lib_text_compare(key + length, "_mode")) settings->mode[i] = value;
        else return LIB_STATUS_INVALID_ARGUMENT;
        return LIB_STATUS_OK;
    }
    return LIB_STATUS_INVALID_ARGUMENT;
}

lib_status ibmpc_machine_backend_ini_apply(const ibmpc_machine_backend_settings *settings,
    const char *name, const char *anchor, ibmpc_machine_backend_request *out_request)
{
    ibmpc_machine_backend_request request = {0};
    if (!ibmpc_machine_backend_ini_copy(request.file_name, sizeof(request.file_name),
            (const lib_u8 *)name)) return LIB_STATUS_INVALID_ARGUMENT;
    if (settings->memory && !ibmpc_machine_backend_ini_memory((const lib_u8 *)settings->memory,
            &request.memory_bytes)) {
        lib_c_fprintf(lib_c_stderr, "nxvm.ini [%s] memory_kib=%.256s: expected an unsigned KiB count.\n",
            settings->section, settings->memory);
        return LIB_STATUS_INVALID_ARGUMENT;
    }

    for (lib_size i = 0; i < 2u * IBMPC_MACHINE_BACKEND_REQUEST_MEDIA_SLOT_COUNT; ++i) {
        const lib_size slot = i % IBMPC_MACHINE_BACKEND_REQUEST_MEDIA_SLOT_COUNT;
        const lib_bool floppy = i < IBMPC_MACHINE_BACKEND_REQUEST_MEDIA_SLOT_COUNT;
        lib_size *count = floppy ? &request.floppy_count : &request.fixed_disk_count;
        lib_u8 *path = floppy ? request.floppy[slot] : request.fixed_disk[slot];
        lib_storage_medium_mode *mode = floppy ? &request.floppy_mode[slot] : &request.fixed_disk_mode[slot];
        *mode = LIB_STORAGE_MEDIUM_OVERLAY;
        const char *value = settings->path[i];
        const char *drive = floppy ? "floppy_disk" : "fixed_disk";
        if (!value) {
            if (settings->mode[i]) {
                lib_c_fprintf(lib_c_stderr, "nxvm.ini [%s] %s%u_mode=%.256s requires %s%u.\n",
                    settings->section, drive, (unsigned)slot, settings->mode[i], drive, (unsigned)slot);
                return LIB_STATUS_INVALID_ARGUMENT;
            }
            continue;
        }
        if (*count != slot || !*value || lib_text_find_character(value, '|') ||
            !ibmpc_machine_backend_ini_copy(path, IBMPC_MACHINE_BACKEND_REQUEST_PATH_MAX,
                (const lib_u8 *)value) ||
            (value[1] == ':' && value[2] != '/' && value[2] != '\\') ||
            !lib_base_process_resolve((char *)path, IBMPC_MACHINE_BACKEND_REQUEST_PATH_MAX, anchor)) {
            lib_c_fprintf(lib_c_stderr, "nxvm.ini [%s] %s%u=%.256s: invalid path or missing earlier drive.\n",
                settings->section, drive, (unsigned)slot, value);
            return LIB_STATUS_INVALID_ARGUMENT;
        }
        if (settings->mode[i] && !lib_storage_mode_parse(settings->mode[i], LIB_FALSE, mode)) {
            lib_c_fprintf(lib_c_stderr, "nxvm.ini [%s] %s%u_mode=%.256s: invalid storage mode.\n",
                settings->section, drive, (unsigned)slot, settings->mode[i]);
            return LIB_STATUS_INVALID_ARGUMENT;
        }
        ++*count;
    }
    *out_request = request;
    return LIB_STATUS_OK;
}
