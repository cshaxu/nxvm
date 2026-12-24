#include "app-utils/ini_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/text_interface.h"

int main(void)
{
    char input[] = "# ignored=x\r\n [media] \rkey = \" a;#=b \" ; tail\n"
        "key=\r=empty-key\nbare\nlast=\"open#";
    char *cursor = input;
    const char *key, *value;
    lib_test_assert(app_utils_ini_next(&cursor, &key, &value));
    lib_test_assert(!lib_text_compare(key, "[media]") && !value);
    lib_test_assert(app_utils_ini_next(&cursor, &key, &value));
    lib_test_assert(!lib_text_compare(key, "key") && !lib_text_compare(value, " a;#=b "));
    lib_test_assert(app_utils_ini_next(&cursor, &key, &value));
    lib_test_assert(!lib_text_compare(key, "key") && !*value);
    lib_test_assert(app_utils_ini_next(&cursor, &key, &value));
    lib_test_assert(!*key && !lib_text_compare(value, "empty-key"));
    lib_test_assert(app_utils_ini_next(&cursor, &key, &value));
    lib_test_assert(!lib_text_compare(key, "bare") && !value);
    lib_test_assert(app_utils_ini_next(&cursor, &key, &value));
    lib_test_assert(!lib_text_compare(value, "\"open#"));
    lib_test_assert(!app_utils_ini_next(&cursor, &key, &value));
    char trailing[] = "\r\n\t;ignored=1\n\vquoted\f=\t\"\"\r\n#tail";
    cursor = trailing;
    lib_test_assert(app_utils_ini_next(&cursor, &key, &value));
    lib_test_assert(!lib_text_compare(key, "quoted") && !*value);
    lib_test_assert(!app_utils_ini_next(&cursor, &key, &value));
    return 0;
}
