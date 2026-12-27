#include "../keyboard_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_input_interface.h"
#include "lib/types/os_window_interface.h"
#include "lib/window/win32/input.h"
/* Execute this message adapter without owning desktop focus. */
/* Modifiers are controlled, not read from the user's live keyboard. */
static lib_u8 lib_window_win32_test_fixture_modifiers(void) { return 0u; }
#define lib_window_win32_modifiers_from_key_state lib_window_win32_test_fixture_modifiers
static void *lib_window_win32_test_window_context;
static lib_u32 lib_window_win32_test_translations;
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_translate_unmapped(const lib_win32_msg *message)
{ lib_test_assert(message->wParam == LIB_WIN32_KEY_PACKET); ++lib_window_win32_test_translations; return LIB_WIN32_TRUE; }
#undef lib_win32_translate_message
#define lib_win32_translate_message lib_window_win32_test_translate_unmapped
static lib_win32_long_ptr LIB_WIN32_WINAPI lib_window_win32_test_context_pointer(lib_win32_hwnd window, lib_i32 index)
{ (void)window; (void)index; return (lib_win32_long_ptr)lib_window_win32_test_window_context; }
#undef lib_win32_get_window_long_ptr_a
#define lib_win32_get_window_long_ptr_a lib_window_win32_test_context_pointer

/* This matcher fixture has no native Window; timer lifecycle is verified by
 * the capture/retirement/modal fixtures, not by creating thread timers here. */
static lib_win32_uint_ptr LIB_WIN32_WINAPI lib_window_win32_test_set_timer(lib_win32_hwnd window, lib_win32_uint_ptr id, lib_win32_uint interval,
    lib_win32_timer_proc callback)
{ (void)window; (void)interval; (void)callback; return id; }
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_kill_timer(lib_win32_hwnd window, lib_win32_uint_ptr id)
{ (void)window; (void)id; return LIB_WIN32_TRUE; }
#undef lib_win32_set_timer
#undef lib_win32_kill_timer
#define lib_win32_set_timer lib_window_win32_test_set_timer
#define lib_win32_kill_timer lib_window_win32_test_kill_timer

#include "lib/window/win32/component.c"

lib_window *lib_window_test_keyboard_attach(const lib_window_callbacks *callbacks, void *logic)
{
    static lib_window native;
    native = (lib_window){.callbacks = callbacks, .context = logic};
    lib_window_win32_test_window_context = &native;
    lib_window_win32_test_translations = 0;
    return &native;
}

void lib_window_test_keyboard_key(lib_bool down, lib_key key, lib_u16 scan, lib_u16 count)
{
    lib_u32 before = lib_window_win32_test_translations;
    lib_window_win32_proc((lib_win32_hwnd)1, down ? LIB_WIN32_WM_KEYDOWN : LIB_WIN32_WM_KEYUP,
        key, ((lib_win32_lparam)scan << 16) | count);
    lib_test_assert(lib_window_win32_test_translations == before);
}

void lib_window_test_keyboard_text(lib_u16 unit, lib_u16 count)
{ lib_window_win32_proc((lib_win32_hwnd)1, LIB_WIN32_WM_CHAR, unit, count); }

void lib_window_test_keyboard_packet(void)
{
    lib_u32 before = lib_window_win32_test_translations;
    lib_window_win32_proc((lib_win32_hwnd)1, LIB_WIN32_WM_KEYDOWN, LIB_WIN32_KEY_PACKET, 0);
    lib_test_assert(lib_window_win32_test_translations == before + 1);
}

void lib_window_test_keyboard_unfocus(lib_bool deactivate)
{ lib_window_win32_proc((lib_win32_hwnd)1, deactivate ? LIB_WIN32_WM_ACTIVATEAPP : LIB_WIN32_WM_KILLFOCUS, 0, 0); }
