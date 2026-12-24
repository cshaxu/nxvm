#include "app-utils/ini_interface.h"
#include "lib/types/text_interface.h"

static lib_bool app_utils_ini_space(char c)
{
    return c == ' ' || (c >= '\t' && c <= '\r');
}

char *app_utils_ini_trim(char *field)
{
    while (app_utils_ini_space(*field)) ++field;
    char *end = field + lib_text_length(field);
    while (end > field && app_utils_ini_space(end[-1])) --end;
    *end = '\0';
    return field;
}

app_utils_ini_kind app_utils_ini_next(char **cursor, const char **out_key,
    const char **out_value)
{
    *out_key = LIB_NULL;
    *out_value = LIB_NULL;
    while (**cursor) {
        char *line = *cursor;
        char *end = line;
        while (*end && *end != '\r' && *end != '\n') ++end;
        if (*end) *end++ = '\0';
        *cursor = end;
        line = app_utils_ini_trim(line);
        if (!*line || *line == ';') continue;
        if (*line == '[') {
            char *close = (char *)lib_text_find_character(line, ']');
            if (!close || close[1]) return APP_UTILS_INI_INVALID;
            *close = '\0';
            *out_key = app_utils_ini_trim(line + 1);
            return **out_key ? APP_UTILS_INI_SECTION : APP_UTILS_INI_INVALID;
        }
        char *equals = (char *)lib_text_find_character(line, '=');
        if (!equals || equals == line) return APP_UTILS_INI_INVALID;
        *equals = '\0';
        *out_key = app_utils_ini_trim(line);
        char *value = app_utils_ini_trim(equals + 1);
        if (*value == '"') {
            char *last = value + lib_text_length(value) - 1;
            if (last == value || *last != '"') return APP_UTILS_INI_INVALID;
            *last = '\0';
            ++value;
        }
        *out_value = value;
        return APP_UTILS_INI_PAIR;
    }
    return APP_UTILS_INI_END;
}
