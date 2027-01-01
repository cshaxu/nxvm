#include "lib/types/file_interface.h"
#include "exe-nxvm/config_interface.h"
#include "lib/base/process_interface.h"
#include "lib/base/text_interface.h"
#include "lib/ini/ini_interface.h"
#include "lib/storage/file_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"

#define EXE_NXVM_CONFIG_MAX_BYTES (64u * 1024u)

#ifdef _WIN32
#define EXE_NXVM_MODULE_KIND "DLL"
#else
#define EXE_NXVM_MODULE_KIND "shared object"
#endif

static lib_bool exe_nxvm_backend_name(const char *name)
{
    const lib_size length = lib_text_length(name);
#ifdef _WIN32
    if (length <= 4u || !lib_base_text_ascii_equal(name + length - 4u, ".dll"))
        return LIB_FALSE;
#else
    if (length <= 3u || lib_text_compare(name + length - 3u, ".so"))
        return LIB_FALSE;
#endif
    for (const char *p = name; *p; ++p)
        if (lib_text_find_character("\\/:*?\"<>|", *p)) return LIB_FALSE;
    return LIB_TRUE;
}

static const char *exe_nxvm_option(lib_i32 *option, const char *value)
{
    if (*option != -1) return "duplicate option";
    if (!lib_text_compare(value, "0")) *option = 0;
    else if (!lib_text_compare(value, "1")) *option = 1;
    else return "unexpected value";
    return LIB_NULL;
}

static const char *exe_nxvm_setting(exe_nxvm_config *config, const char *key, const char *value)
{
    if (!lib_text_compare(key, "backend")) {
        if (config->backend) return "duplicate option";
        if (!exe_nxvm_backend_name(value)) return "expected a " EXE_NXVM_MODULE_KIND " filename without a path";
        config->backend = value;
        return LIB_NULL;
    }
    if (!lib_text_compare(key, "console_control"))
        return exe_nxvm_option(&config->console_control, value);
    if (!lib_text_compare(key, "initial_full_screen"))
        return exe_nxvm_option(&config->initial_full_screen, value);
    return "unknown option";
}

static lib_status exe_nxvm_append(exe_nxvm_config *config, nxvm_backend_pair pair)
{
    const lib_size count = config->request.count;
    if (count == EXE_NXVM_PAIR_CAPACITY) {
        lib_c_fprintf(lib_c_stderr, "nxvm.ini: [%s]%s%s: limit of %u backend sections and keys exceeded\n",
            pair.section, pair.key ? " " : "", pair.key ? pair.key : "", EXE_NXVM_PAIR_CAPACITY);
        return LIB_STATUS_LIMIT_EXCEEDED;
    }
    /* A key belongs to the most recent section. Only section headers
     * need a search outside the current group. */
    for (lib_size i = count; i; --i) {
        const nxvm_backend_pair *previous = &config->pairs[i - 1u];
        if (pair.key) {
            if (!previous->key) break;
            if (!lib_text_compare(pair.key, previous->key)) return LIB_STATUS_INVALID_ARGUMENT;
        } else if (!previous->key && !lib_text_compare(pair.section, previous->section))
            return LIB_STATUS_INVALID_ARGUMENT;
    }
    config->pairs[count] = pair;
    ++config->request.count;
    return LIB_STATUS_OK;
}

static lib_status exe_nxvm_invalid(const char *section, const char *key,
    const char *value, const char *reason)
{
    lib_c_fprintf(lib_c_stderr, "nxvm.ini: [%s] %s%s%.256s: %s\n",
        section ? section : "missing section", key ? key : "",
        value ? "=" : "", value ? value : "", reason);
    return LIB_STATUS_INVALID_ARGUMENT;
}

static lib_status exe_nxvm_parse(exe_nxvm_config *config)
{
    char *cursor = config->document;
    if (!lib_base_text_utf8_valid(cursor)) {
        lib_c_fprintf(lib_c_stderr, "nxvm.ini: expected UTF-8 text\n");
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (!lib_text_compare_n(cursor, "\xef\xbb\xbf", 3u)) cursor += 3;
    const char *section = LIB_NULL;
    lib_bool host = LIB_FALSE, seen = LIB_FALSE;
    for (;;) {
        const char *key, *value;
        const lib_ini_kind kind = lib_ini_next(&cursor, &key, &value);
        if (kind == LIB_INI_END)
            return config->backend ? LIB_STATUS_OK :
                exe_nxvm_invalid("common", "backend", LIB_NULL, "missing " EXE_NXVM_MODULE_KIND " filename");
        if (kind == LIB_INI_INVALID)
            return exe_nxvm_invalid(section, LIB_NULL, LIB_NULL, "malformed INI entry");
        if (kind == LIB_INI_SECTION) {
            section = key;
            host = !lib_text_compare(section, "common");
            if (host) {
                if (seen) return exe_nxvm_invalid(section, LIB_NULL, LIB_NULL, "duplicate section");
                seen = LIB_TRUE;
                continue;
            }
            key = LIB_NULL;
        } else if (!section) return exe_nxvm_invalid(section, key, value, "expected section first");
        else if (host) {
            const char *reason = exe_nxvm_setting(config, key, value);
            if (reason) return exe_nxvm_invalid(section, key, value, reason);
            continue;
        }
        lib_status status = exe_nxvm_append(config, (nxvm_backend_pair){section, key, value});
        if (status == LIB_STATUS_INVALID_ARGUMENT)
            return exe_nxvm_invalid(section, key, value, "duplicate entry");
        if (status != LIB_STATUS_OK) return status;
    }
}

lib_status exe_nxvm_config_load(exe_nxvm_config *config, lib_i32 argc, char **argv)
{
    static const char filename[] = "nxvm.ini";
    config->document = LIB_NULL;
    config->backend = LIB_NULL;
    lib_status status = lib_base_process_adjacent(config->ini_path,
        sizeof(config->ini_path), filename);
    if (status != LIB_STATUS_OK) {
        lib_c_fprintf(lib_c_stderr, "nxvm.ini: cannot resolve configuration path\n");
        return status;
    }
    const lib_size prefix = lib_text_length(config->ini_path) - (sizeof(filename) - 1u);
    lib_memory_copy(config->directory, config->ini_path, prefix);
    config->directory[prefix] = '\0';
    config->request = (nxvm_backend_request){
        .argc = argc, .argv = argv, .directory = config->directory,
        .pairs = config->pairs
    };
    config->console_control = config->initial_full_screen = -1;
    status = lib_storage_file_read_text(config->ini_path, EXE_NXVM_CONFIG_MAX_BYTES,
        &config->document);
    if (status == LIB_STATUS_OK) return exe_nxvm_parse(config);
    if (status == LIB_STATUS_LIMIT_EXCEEDED)
        lib_c_fprintf(lib_c_stderr, "nxvm.ini: file exceeds %u bytes\n", EXE_NXVM_CONFIG_MAX_BYTES);
    else if (status == LIB_STATUS_INVALID_ARGUMENT)
        lib_c_fprintf(lib_c_stderr, "nxvm.ini: embedded NUL\n");
    else if (status == LIB_STATUS_NO_MEMORY)
        lib_c_fprintf(lib_c_stderr, "nxvm.ini: out of memory\n");
    else
        lib_c_fprintf(lib_c_stderr, "nxvm.ini: invalid or unreadable file\n");
    return status;
}
