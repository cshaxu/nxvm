#include "lib/types/test_interface.h"
#include "lib/base/text_interface.h"

int main(void)
{
    static const char *invalid[] = { "\x80", "\xbf", "\xc0\xaf",
        "\xc1\xbf", "\xc2", "\xc2\x7f", "\xe0\xa0\xc0", "\xe0\x80\x80",
        "\xed\xa0\x80", "\xf0\x80\x80\x80", "\xf4\x90\x80\x80", "\xf5\x80\x80\x80" };
    for (lib_size i = 0u; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        lib_test_assert(!lib_base_text_utf8_valid(invalid[i]));
    }
    lib_test_assert(lib_base_text_utf8_valid("\x7f\xc2\x80\xdf\xbf\xe0\xa0\x80\xed\x9f\xbf\xee\x80\x80\xef\xbf\xbf\xf0\x90\x80\x80\xf4\x8f\xbf\xbf"));
    lib_test_assert(lib_base_text_utf8_valid("") && !lib_base_text_utf8_valid(LIB_NULL));
    const char span[] = { (char)0xf0, (char)0x90, (char)0x80, (char)0x80 };
    for (lib_size n=1u;n<sizeof(span);++n)
        lib_test_assert(!lib_base_text_utf8_valid_bytes(span,n));
    lib_test_assert(lib_base_text_utf8_valid_bytes(span,sizeof(span)));
    lib_test_assert(lib_base_text_utf8_valid_bytes(LIB_NULL,0u));
    lib_test_assert(!lib_base_text_utf8_valid_bytes(LIB_NULL,1u));
    lib_test_assert(lib_base_text_utf8_valid_bytes("\0x",2u));
    lib_test_assert(lib_base_text_ascii_equal("", ""));
    lib_test_assert(lib_base_text_ascii_equal("dIrEcT9", "DiReCt9"));
    lib_test_assert(!lib_base_text_ascii_equal("dir", "direct"));
    lib_test_assert(!lib_base_text_ascii_equal("direct", "dir"));
    lib_test_assert(!lib_base_text_ascii_equal("[", "{"));
    lib_test_assert(!lib_base_text_ascii_equal("\xc3\x84", "\xc3\xa4"));
    return 0;
}
