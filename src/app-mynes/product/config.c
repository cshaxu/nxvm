#include "product/config.h"

#include "lib/base/process_interface.h"
#include "lib/storage/file_interface.h"
#include "lib/types/memory_interface.h"

#define APP_CONFIG_TEXT(value) ((const lib_u8 *)(value))

static lib_bool app_config_space(lib_u8 value)
{ return value == ' ' || value == '\t' || value == '\r'; }

static const lib_u8 *app_config_trim_left(const lib_u8 *start, const lib_u8 *end)
{
    while (start != end && app_config_space(*start)) ++start;
    return start;
}

static const lib_u8 *app_config_trim_right(const lib_u8 *start, const lib_u8 *end)
{
    while (end != start && app_config_space(end[-1])) --end;
    return end;
}

static lib_bool app_config_equals(const lib_u8 *start, const lib_u8 *end,
    const lib_u8 *literal)
{
    while (start != end && *literal != '\0') {
        if (*start++ != *literal++) return LIB_FALSE;
    }
    return start == end && *literal == '\0';
}

static lib_bool app_config_copy(lib_u8 *target, lib_size target_capacity,
    const lib_u8 *start, const lib_u8 *end)
{
    lib_size length = (lib_size)(end - start);
    if (length == 0u || length >= target_capacity) return LIB_FALSE;
    lib_memory_copy(target, start, length);
    target[length] = '\0';
    return LIB_TRUE;
}

lib_bool app_config_load_text(const lib_u8 *text, lib_size text_length,
    app_startup_config *out_config)
{
    const lib_u8 *cursor;
    const lib_u8 *limit;
    app_startup_config candidate = {
        .display = EMULATOR_SESSION_DISPLAY_WINDOW,
        .console_control = LIB_TRUE};

    if (text == LIB_NULL || out_config == LIB_NULL) return LIB_FALSE;
    cursor = text;
    limit = text + text_length;
    while (cursor != limit) {
        const lib_u8 *line_end = cursor;
        const lib_u8 *key_start;
        const lib_u8 *key_end;
        const lib_u8 *value_start;
        const lib_u8 *value_end;
        const lib_u8 *equals;
        const lib_u8 *comment;
        const lib_u8 *next_line;

        while (line_end != limit && *line_end != '\n') ++line_end;
        next_line = line_end;
        /* Match SoftPC's fixed-INI behavior: strip either comment marker
         * before interpreting an assignment, and quietly ignore an ordinary
         * non-assignment record. */
        comment = cursor;
        while (comment != line_end && *comment != ';' && *comment != '#') ++comment;
        line_end = comment;
        key_start = app_config_trim_left(cursor, line_end);
        key_end = app_config_trim_right(key_start, line_end);
        if (key_start != key_end) {
            equals = key_start;
            while (equals != key_end && *equals != '=') ++equals;
            if (equals != key_end) {
                value_start = app_config_trim_left(equals + 1, key_end);
                value_end = app_config_trim_right(value_start, key_end);
                key_end = app_config_trim_right(key_start, equals);
                if (value_end > value_start + 1u && *value_start == '"' &&
                    value_end[-1] == '"') {
                    ++value_start;
                    --value_end;
                }
                if (app_config_equals(key_start, key_end, APP_CONFIG_TEXT("rom"))) {
                    if (!app_config_copy(candidate.rom_path,
                            sizeof(candidate.rom_path), value_start, value_end)) return LIB_FALSE;
                } else if (app_config_equals(key_start, key_end, APP_CONFIG_TEXT("display"))) {
                    if (app_config_equals(value_start, value_end, APP_CONFIG_TEXT("window")))
                        candidate.display = EMULATOR_SESSION_DISPLAY_WINDOW;
                    else if (app_config_equals(value_start, value_end, APP_CONFIG_TEXT("console")))
                        candidate.display = EMULATOR_SESSION_DISPLAY_CONSOLE;
                    else return LIB_FALSE;
                } else if (app_config_equals(key_start, key_end,
                           APP_CONFIG_TEXT("console_control"))) {
                    if (value_end == value_start + 1u && value_start[0] == '0')
                        candidate.console_control = LIB_FALSE;
                    else if (value_end == value_start + 1u && value_start[0] == '1')
                        candidate.console_control = LIB_TRUE;
                    else return LIB_FALSE;
                } else return LIB_FALSE;
            }
        }
        cursor = next_line == limit ? limit : next_line + 1;
    }
    *out_config = candidate;
    return LIB_TRUE;
}

static lib_bool app_config_path(lib_u8 *path)
{
    lib_size length;

    if (base_process_executable_directory((char *)path, APP_CONFIG_PATH_CAPACITY) != LIB_STATUS_OK)
        return LIB_FALSE;
    for (length = 0u; path[length] != 0u; ++length) { }
    if (length != 0u && path[length - 1u] != '/' && path[length - 1u] != '\\') {
        if (length + 1u + sizeof("mynes.ini") > APP_CONFIG_PATH_CAPACITY) return LIB_FALSE;
        path[length++] = '\\';
    }
    if (length + sizeof("mynes.ini") > APP_CONFIG_PATH_CAPACITY) return LIB_FALSE;
    lib_memory_copy(path + length, "mynes.ini", sizeof("mynes.ini"));
    return LIB_TRUE;
}

lib_bool app_config_parse(lib_i32 argc, char **argv, app_startup_config *out_config)
{
    lib_u8 path[APP_CONFIG_PATH_CAPACITY];
    void *bytes = LIB_NULL;
    lib_size byte_count;
    lib_status status;

    if (out_config == LIB_NULL || argc != 1 || argv == LIB_NULL || !app_config_path(path))
        return LIB_FALSE;
    status = lib_storage_file_read_owned((const char *)path, 16384u, &bytes, &byte_count);
    if (status != LIB_STATUS_OK) return LIB_FALSE;
    {
        lib_bool result = app_config_load_text((const lib_u8 *)bytes, byte_count, out_config);
        lib_release(bytes);
        return result;
    }
}
