#include "lib/types/test_interface.h"
#include "lib/types/os_scalar_interface.h"
/* Compile the real component bodies against controlled external queries.
 * No KVM interaction, sleeping, or timing-dependent assertion is needed. */
#include "lib/types/os_input_interface.h"
#include "lib/types/scalar_interface.h"

static lib_win32_short lib_base_win32_test_layout_result;
static lib_win32_short lib_base_win32_test_fake_key_scan(lib_win32_wchar scalar)
{ (void)scalar; return lib_base_win32_test_layout_result; }
static lib_win32_uint lib_base_win32_test_fake_scan(lib_win32_uint key, lib_win32_uint kind)
{ (void)kind; return key == 'A' ? 0x1eu : 0u; }

#undef lib_win32_key_scan
#define lib_win32_key_scan lib_base_win32_test_fake_key_scan
#undef lib_win32_map_virtual_key
#define lib_win32_map_virtual_key lib_base_win32_test_fake_scan
#include "lib/base/win32/input.c"

int main(void)
{
    for (lib_u32 raw=0;raw<8;++raw) {
        lib_u16 key;
        lib_u8 modifiers, expected=0;
        if(raw&1u) expected|=LIB_KEY_MODIFIER_SHIFT;
        if(raw&2u) expected|=LIB_KEY_MODIFIER_CONTROL;
        if(raw&4u) expected|=LIB_KEY_MODIFIER_ALT;
        lib_base_win32_test_layout_result=(lib_win32_short)((raw<<8u)|'A');
        lib_test_assert(lib_base_keyboard_platform_map_scalar('a',&key,&modifiers));
        lib_test_assert(key=='A' && modifiers==expected);
        lib_key_event mapped;
        lib_test_assert(lib_base_keyboard_map_scalar('a',&mapped));
        lib_test_assert(mapped.key=='A' && mapped.scan_code==0x1e && mapped.modifiers==expected);
    }
    lib_base_win32_test_layout_result=-1;
    lib_u16 key=99; lib_u8 modifiers=99;
    lib_test_assert(!lib_base_keyboard_platform_map_scalar('a',&key,&modifiers));
    lib_test_assert(key==99 && modifiers==99);
    lib_base_win32_test_layout_result=LIB_WIN32_KEY_OEM_102;
    lib_key_event mapped;
    lib_test_assert(!lib_base_keyboard_map_scalar('<',&mapped));
    return 0;
}
