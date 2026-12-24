#include "../keyboard_character_interface.h"
#include "lib/types/os_scalar_interface.h"

#ifdef _WIN32
#include "lib/types/os_input_interface.h"
static lib_win32_uint lib_base_win32_test_fixture_scan(lib_win32_uint key, lib_win32_uint kind)
{
    (void)kind;
    switch (key) {
    case 'A': return 0x1e; case 'B': return 0x30;
    case LIB_WIN32_KEY_RETURN: return 0x1c;
    case LIB_WIN32_KEY_CONTROL: return 0x1d;
    case LIB_WIN32_KEY_ALT: return 0x38;
    case LIB_WIN32_KEY_SHIFT: return 0x2a;
    default: return 0;
    }
}
static lib_win32_short lib_base_win32_test_fixture_scalar(lib_win32_wchar scalar)
{ return scalar == 'a' ? 'A' : scalar == 'A' ? 0x141 : -1; }
#undef lib_win32_map_virtual_key
#define lib_win32_map_virtual_key lib_base_win32_test_fixture_scan
#undef lib_win32_key_scan
#define lib_win32_key_scan lib_base_win32_test_fixture_scalar
#include "lib/base/win32/input.c"

int main(void)
{
    /* PC set-1 identities distinguish physical sides and keypad keys without
       requiring a consumer to interpret a native virtual-key value. */
    const struct {
        lib_u16 scan, native_key;
        lib_bool extended;
        lib_key key;
    } physical[] = {
        { 0x2au, LIB_WIN32_KEY_LEFT_SHIFT, LIB_FALSE, LIB_KEY_SHIFT },
        { 0x36u, LIB_WIN32_KEY_RIGHT_SHIFT, LIB_FALSE, LIB_KEY_SHIFT },
        { 0x1du, LIB_WIN32_KEY_CONTROL, LIB_FALSE, LIB_KEY_CONTROL },
        { 0x1du, LIB_WIN32_KEY_CONTROL, LIB_TRUE, LIB_KEY_CONTROL },
        { 0x1du, LIB_WIN32_KEY_RIGHT_CONTROL, LIB_TRUE, LIB_KEY_CONTROL },
        { 0x38u, LIB_WIN32_KEY_ALT, LIB_FALSE, LIB_KEY_ALT },
        { 0x38u, LIB_WIN32_KEY_ALT, LIB_TRUE, LIB_KEY_ALT },
        { 0x1cu, LIB_WIN32_KEY_RETURN, LIB_FALSE, LIB_KEY_ENTER },
        { 0x1cu, LIB_WIN32_KEY_RETURN, LIB_TRUE, LIB_KEY_ENTER },
        { 0x47u, LIB_WIN32_KEY_NUMPAD_0 + 7u, LIB_FALSE, LIB_KEY_KEYPAD_7 },
        { 0x47u, LIB_WIN32_KEY_HOME, LIB_TRUE, LIB_KEY_HOME },
        { 0x46u, LIB_WIN32_KEY_BREAK, LIB_TRUE, LIB_KEY_BREAK },
        { 0x45u, LIB_WIN32_KEY_PAUSE, LIB_FALSE, LIB_KEY_PAUSE },
        { 0x37u, LIB_WIN32_KEY_SNAPSHOT, LIB_TRUE, LIB_KEY_PRINT_SCREEN }
    };
    for (lib_size i = 0; i < sizeof(physical) / sizeof(physical[0]); ++i) {
        lib_base_keyboard_decoder decoder = { 0 };
        lib_base_keyboard_record native = {
            .kind = LIB_BASE_KEYBOARD_COMBINED, .scan = physical[i].scan,
            .key = physical[i].native_key,
            .flags = physical[i].extended ? LIB_KEY_FLAG_EXTENDED : 0u,
            .pressed = LIB_TRUE, .repeat_count = 3u
        };
        lib_key_event neutral;
        lib_test_assert(lib_base_keyboard_decode(&decoder, &native, &neutral) ==
            LIB_BASE_KEYBOARD_EMITTED);
        lib_test_assert(neutral.key == physical[i].key && neutral.scalar == 0u &&
            neutral.scan_code == physical[i].scan &&
            neutral.flags == native.flags && neutral.repeat_count == 3u);
        native.pressed = LIB_FALSE;
        lib_test_assert(lib_base_keyboard_decode(&decoder, &native, &neutral) ==
            LIB_BASE_KEYBOARD_EMITTED);
        lib_test_assert(!neutral.pressed && neutral.repeat_count == 3u);
    }
    lib_base_keyboard_decoder decoder = {0};
    lib_key_event input;
    const lib_key_record console = {
        .virtual_key = LIB_WIN32_KEY_CONTROL, .scan_code = 0xe01d,
        .control_state = LIB_KEY_STATE_RIGHT_CONTROL | LIB_KEY_STATE_LEFT_ALT |
            LIB_KEY_STATE_EXTENDED | LIB_KEY_STATE_NUM_LOCK | LIB_KEY_STATE_CAPS_LOCK,
        .pressed = LIB_TRUE, .utf16 = 0x3000
    };
    lib_base_keyboard_decode_console(&decoder, &console, &input);
    lib_test_assert(input.key == LIB_KEY_CONTROL && input.scan_code == 0x1d &&
        input.modifiers == (LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT) &&
        input.flags == LIB_KEY_FLAG_EXTENDED && !input.scalar && input.repeat_count == 0 &&
        input.source_scan_code == 0xe01d && input.control_state == console.control_state);
    lib_base_keyboard_record record = {.kind=LIB_BASE_KEYBOARD_TRANSITION,
        .key=LIB_WIN32_KEY_RETURN, .pressed=LIB_TRUE, .repeat_count=1};
    lib_test_assert(lib_base_keyboard_decode(&decoder,&record,&input)==LIB_BASE_KEYBOARD_EMITTED);
    lib_test_assert(input.key==LIB_KEY_ENTER && input.scan_code==0x1c);
    record.pressed=LIB_FALSE;
    lib_test_assert(lib_base_keyboard_decode(&decoder,&record,&input)==LIB_BASE_KEYBOARD_EMITTED);
    lib_test_assert(!input.pressed);
    record=(lib_base_keyboard_record){.kind=LIB_BASE_KEYBOARD_TRANSITION,
        .scan=0xe04d,.key=LIB_WIN32_KEY_RIGHT,.flags=LIB_KEY_FLAG_EXTENDED,.pressed=LIB_TRUE};
    lib_test_assert(lib_base_keyboard_decode(&decoder,&record,&input)==LIB_BASE_KEYBOARD_EMITTED);
    lib_test_assert(input.key==LIB_KEY_RIGHT && input.scan_code==0x4d &&
        input.flags == LIB_KEY_FLAG_EXTENDED);
    record.scan=0x4d;
    lib_test_assert(lib_base_keyboard_decode(&decoder,&record,&input)==LIB_BASE_KEYBOARD_EMITTED);
    lib_test_assert(input.scan_code==0x4d);
    record=(lib_base_keyboard_record){.kind=LIB_BASE_KEYBOARD_TRANSITION,.key=LIB_WIN32_KEY_PACKET,.pressed=LIB_TRUE};
    lib_test_assert(lib_base_keyboard_decode(&decoder,&record,&input)==LIB_BASE_KEYBOARD_UNMAPPED);
    record.key = 0xffffu;
    record.scan = 0x1cu;
    lib_test_assert(lib_base_keyboard_decode(&decoder,&record,&input)==LIB_BASE_KEYBOARD_UNMAPPED);
    lib_test_assert(!input.key && !input.scan_code);
    record.kind = LIB_BASE_KEYBOARD_COMBINED;
    lib_test_assert(lib_base_keyboard_decode(&decoder,&record,&input)==LIB_BASE_KEYBOARD_CONSUMED);
    record.utf16 = 0xdbffu;
    lib_test_assert(lib_base_keyboard_decode(&decoder,&record,&input)==LIB_BASE_KEYBOARD_CONSUMED);
    record.pressed = LIB_FALSE;
    record.utf16 = 0xdfffu;
    lib_test_assert(lib_base_keyboard_decode(&decoder,&record,&input)==LIB_BASE_KEYBOARD_CONSUMED);
    lib_test_assert(!input.scalar && decoder.pending_high_surrogate==0xdbffu);
    record.pressed = LIB_TRUE;
    lib_test_assert(lib_base_keyboard_decode(&decoder,&record,&input)==LIB_BASE_KEYBOARD_EMITTED);
    lib_test_assert(input.scalar==0x10ffffu && !input.key && !input.scan_code);
    lib_base_test_check_keyboard_characters(decoder);
    return 0;
}
#endif
