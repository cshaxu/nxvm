#include "lib/types/test_interface.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/os_input_interface.h"
static lib_u32 lib_window_win32_test_pressed;
static lib_win32_key_state lib_window_win32_test_fake_key_state(lib_i32 key)
{
    lib_u32 bit = key == LIB_WIN32_KEY_CONTROL ? 1u : key == LIB_WIN32_KEY_ALT ? 2u : key == LIB_WIN32_KEY_SHIFT ? 4u : 0u;
    return (lib_win32_key_state)((lib_window_win32_test_pressed & bit) != 0u ? 0x8000u : 0u);
}

#undef lib_win32_get_key_state
#define lib_win32_get_key_state lib_window_win32_test_fake_key_state
#include "lib/window/win32/input.c"
#define LIB_WINDOW_WIN32_TEST_CHECK(expression) do { if (!(expression)) return __LINE__; } while (0)

int main(void)
{
    for (lib_window_win32_test_pressed = LIB_FALSE; lib_window_win32_test_pressed != 8u; ++lib_window_win32_test_pressed) {
        lib_u8 expected = 0u;
        if ((lib_window_win32_test_pressed & 1u) != 0u) expected |= LIB_KEY_MODIFIER_CONTROL;
        if ((lib_window_win32_test_pressed & 2u) != 0u) expected |= LIB_KEY_MODIFIER_ALT;
        if ((lib_window_win32_test_pressed & 4u) != 0u) expected |= LIB_KEY_MODIFIER_SHIFT;
        LIB_WINDOW_WIN32_TEST_CHECK(lib_window_win32_modifiers_from_key_state() == expected);
    }
    return 0;
}
