#include "app-utils/ini_interface.h"
#include "lib/types/text_interface.h"

static lib_bool app_utils_ini_space(char c)
{
    return c == ' ' || (c >= '\t' && c <= '\r');
}

static char *app_utils_ini_trim(char *start, char *end)
{
    while (start < end && app_utils_ini_space(*start)) ++start;
    while (end > start && app_utils_ini_space(end[-1])) --end;
    if (end - start >= 2 && *start == '"' && end[-1] == '"') {
        ++start;
        --end;
    }
    *end = '\0';
    return start;
}

lib_bool app_utils_ini_next(char **cursor, const char **out_key, const char **out_value)
{
    while (**cursor) {
        char *line = *cursor;
        char *end = line;
        lib_bool quoted = LIB_FALSE;
        while (*end && *end != '\r' && *end != '\n') {
            if (*end == '"') quoted = !quoted;
            if (!quoted && (*end == ';' || *end == '#')) break;
            ++end;
        }
        char *next = end;
        while (*next && *next != '\r' && *next != '\n') ++next;
        *cursor = *next ? next + 1 : next;
        *end = '\0';
        char *equals = lib_text_find_character(line, '=');
        *out_key = app_utils_ini_trim(line, equals ? equals : end);
        *out_value = equals ? app_utils_ini_trim(equals + 1, end) : LIB_NULL;
        if (**out_key || equals) return LIB_TRUE;
    }
    return LIB_FALSE;
}
