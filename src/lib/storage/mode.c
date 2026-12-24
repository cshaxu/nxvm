#include "lib/storage/mode_interface.h"
#include "lib/base/text_interface.h"
#include "lib/types/text_interface.h"

lib_bool lib_storage_mode_parse(const char *text, lib_bool ignore_case,
    lib_storage_medium_mode *out_mode)
{
    static const char *const names[] = {
        [LIB_STORAGE_MEDIUM_DIRECT] = "direct",
        [LIB_STORAGE_MEDIUM_READONLY] = "readonly",
        [LIB_STORAGE_MEDIUM_OVERLAY] = "overlay"
    };
    for (lib_size i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        if (ignore_case ? lib_base_text_ascii_equal(text, names[i]) :
                lib_text_compare(text, names[i]) == 0) {
            *out_mode = (lib_storage_medium_mode)i;
            return LIB_TRUE;
        }
    }
    return LIB_FALSE;
}
