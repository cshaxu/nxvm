#include "app-utils/ini_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/text_interface.h"

int main(void)
{
    char input[] = "  ; ignored=x\r\n [ media ] \rkey = \" a;#=b \" \n"
        "key=\r#path=disk#1;2.img\n\vquoted\f=\t\"\"\r\n;tail";
    char *cursor = input;
    const char *key, *value;
    lib_test_assert(app_utils_ini_next(&cursor, &key, &value) == APP_UTILS_INI_SECTION);
    lib_test_assert(!lib_text_compare(key, "media") && !value);
    lib_test_assert(app_utils_ini_next(&cursor, &key, &value) == APP_UTILS_INI_PAIR);
    lib_test_assert(!lib_text_compare(key, "key") && !lib_text_compare(value, " a;#=b "));
    lib_test_assert(app_utils_ini_next(&cursor, &key, &value) == APP_UTILS_INI_PAIR);
    lib_test_assert(!lib_text_compare(key, "key") && !*value);
    lib_test_assert(app_utils_ini_next(&cursor, &key, &value) == APP_UTILS_INI_PAIR);
    lib_test_assert(!lib_text_compare(key, "#path") && !lib_text_compare(value, "disk#1;2.img"));
    lib_test_assert(app_utils_ini_next(&cursor, &key, &value) == APP_UTILS_INI_PAIR);
    lib_test_assert(!lib_text_compare(key, "quoted") && !*value);
    lib_test_assert(app_utils_ini_next(&cursor, &key, &value) == APP_UTILS_INI_END);
    lib_test_assert(!key && !value);
    char invalid[] = "bare\n=empty\n[ ]\n[bad\n[bad]tail\nlast=\"open#";
    cursor = invalid;
    for (lib_size i = 0; i < 6u; ++i)
        lib_test_assert(app_utils_ini_next(&cursor, &key, &value) == APP_UTILS_INI_INVALID);
    lib_test_assert(app_utils_ini_next(&cursor, &key, &value) == APP_UTILS_INI_END);
    return 0;
}
