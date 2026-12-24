#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "x86-debug/xasm32/xasm32_interface.h"
#include "../../lib/types/guard_interface.h"

static void x86_debug_xasm32_test_check_decode(lib_u8 *code, lib_bool flag32, lib_bool valid)
{
    char text[256], before[256];
    lib_size text_bytes = 37u, code_bytes = 19u;
    lib_memory_set(text, 0xa5, sizeof(text));
    lib_memory_copy(before, text, sizeof(text));
    lib_status status = x86_debug_xasm32_disassemble(code, 15u, flag32, text, sizeof(text),
        &text_bytes, &code_bytes);
    if (valid) {
        lib_test_assert(status == LIB_STATUS_OK && code_bytes == 15u);
        lib_test_assert(lib_text_compare(text, "NOP     ") == 0 && text_bytes == 8u);
    } else {
        lib_test_assert(status == LIB_STATUS_UNSUPPORTED);
        lib_test_assert(text_bytes == 37u && code_bytes == 19u);
        lib_test_assert(lib_memory_compare(text, before, sizeof(text)) == 0);
    }
}

static void x86_debug_xasm32_test_scan_map(lib_u8 *code, lib_bool mode, lib_size at)
{
    for (lib_u32 opcode = 0; opcode < 256u; ++opcode) {
        char text[256];
        lib_size text_bytes, code_bytes;
        code[at] = (lib_u8)opcode;
        lib_status status = x86_debug_xasm32_disassemble(code, 15u, mode, text, sizeof(text),
            &text_bytes, &code_bytes);
        lib_test_assert(status == LIB_STATUS_UNSUPPORTED || (status == LIB_STATUS_OK &&
            code_bytes > at && code_bytes <= 15u && text_bytes > 0u && text_bytes == lib_text_length(text)));
    }
}

int main(void)
{
    /* The first illegal instruction byte is an inaccessible page, not padding. */
    lib_size page_bytes;
    lib_u8 *pages = lib_types_test_guard_create(&page_bytes);
    lib_u8 *code = pages + page_bytes - 15u;
    static const lib_u8 prefixes[] = {
        0xf0, 0xf2, 0xf3, 0x2e, 0x36, 0x3e, 0x26, 0x64, 0x65, 0x66, 0x67
    };
    static const struct { lib_u8 bytes[6]; lib_size length; } tails[] = {
        {{0x0f, 0x31}, 2},                 /* extended opcode */
        {{0xb8, 1, 2, 3, 4}, 5},          /* immediate */
        {{0x8b, 0xc0}, 2},                 /* ModRM */
        {{0x8b, 0x04, 0x00}, 3},           /* SIB */
        {{0x8b, 0x85, 1, 2, 3, 4}, 6}     /* displacement */
    };
    for (lib_i32 mode = 0; mode <= 1; ++mode) {
        for (lib_size p = 0; p < sizeof(prefixes); ++p) {
            lib_memory_set(code, prefixes[p], 15u);
            x86_debug_xasm32_test_check_decode(code, mode, LIB_FALSE);
        }
        lib_memory_set(code, 0x66, 14u);
        code[14] = 0x90;
        x86_debug_xasm32_test_check_decode(code, mode, LIB_TRUE);
        code[0] = 0xf1; /* No implemented handler: reject, never call LIB_NULL. */
        x86_debug_xasm32_test_check_decode(code, mode, LIB_FALSE);
        static const lib_u8 unsupported[] = { 0x09, 0x30, 0x32, 0xa2, 0xaa, 0xff };
        code[0] = 0x66;
        code[1] = 0xf1;
        x86_debug_xasm32_test_check_decode(code, mode, LIB_FALSE);
        code[0] = 0x0f;
        for (lib_size i = 0; i < sizeof(unsupported); ++i) {
            code[1] = unsupported[i];
            x86_debug_xasm32_test_check_decode(code, mode, LIB_FALSE);
        }
        static const lib_u8 call[] = { 0x9a, 0x78, 0x56, 0x34, 0x12, 0xbc, 0x9a };
        lib_memory_set(code, 0x2e, 9u);
        if (!mode) code[0] = 0x66;
        lib_memory_copy(code + 9, call, 6u);
        x86_debug_xasm32_test_check_decode(code, mode, LIB_FALSE);
        lib_memory_copy(code + 8, call, sizeof(call));
        char text[32];
        lib_size text_bytes, code_bytes;
        lib_test_assert(x86_debug_xasm32_disassemble(code, 15u, mode, text, sizeof(text),
            &text_bytes, &code_bytes) == LIB_STATUS_OK && code_bytes == 15u &&
            !lib_text_compare(text, "CALL    9ABC:12345678"));
        for (lib_size t = 0; t < sizeof(tails) / sizeof(tails[0]); ++t) {
            lib_size length = tails[t].length;
            /* Address-size override makes SIB/disp32 meaningful in 16-bit mode. */
            for (lib_size available = 1; available < length; ++available) {
                lib_memory_set(code, 0x2e, 15u);
                if (!mode) code[0] = (t >= 2u) ? 0x67 : 0x66;
                lib_memory_copy(code + 15u - available, tails[t].bytes, available);
                x86_debug_xasm32_test_check_decode(code, mode, LIB_FALSE);
            }
        }
        for (lib_size start = 0; start < 15u; ++start) {
            lib_memory_set(code, 0x2e, start);
            lib_memory_set(code + start, 0, 15u - start);
            x86_debug_xasm32_test_scan_map(code, mode, start);
            code[start] = 0x0f;
            if (start == 14u) x86_debug_xasm32_test_check_decode(code, mode, LIB_FALSE);
            else x86_debug_xasm32_test_scan_map(code, mode, start + 1u);
        }
    }
    lib_types_test_guard_destroy(pages, page_bytes);
    return 0;
}
