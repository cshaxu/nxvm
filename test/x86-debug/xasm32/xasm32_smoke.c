#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "x86-debug/xasm32/xasm32_interface.h"

/* Golden digest includes far CALL length and unsupported opcode rejection. Hash bytes and
 * lengths, never pointer values or host-width representations. */
static lib_u32 x86_debug_xasm32_test_dispatch_digest(void)
{
    static const lib_u8 addressing[] = {0x00, 0x04, 0x05, 0x44, 0x85, 0xc0, 0xdb, 0xff};
    static const lib_u8 prefixes[] = {0, 0x66, 0x67};
    lib_u32 hash = 2166136261u;
    lib_u8 code[16];
    char statement[X86_DEBUG_XASM32_MAX_STATEMENT_BYTES + 1u];
    for (lib_u32 opcode = 0; opcode < 256; ++opcode) {
        for (lib_u32 map = 0; map < 2; ++map) {
            for (lib_u32 prefix = 0; prefix < sizeof(prefixes); ++prefix) {
                for (lib_u32 addr = 0; addr < sizeof(addressing); ++addr) {
                    for (lib_i32 mode = 0; mode < 2; ++mode) {
                        lib_size length = 0, text_length = 0, at = 0;
                        lib_status status;
                        lib_memory_set(code, 0xa5, sizeof(code));
                        if (prefix) code[at++] = prefixes[prefix];
                        if (map) code[at++] = 0x0f;
                        code[at++] = (lib_u8)opcode;
                        code[at] = addressing[addr];
                        status = x86_debug_xasm32_disassemble(code, sizeof(code), mode, statement,
                            sizeof(statement), &text_length, &length);
                        if (status != LIB_STATUS_OK && status != LIB_STATUS_UNSUPPORTED)
                            return 0;
                        hash = (hash ^ (status == LIB_STATUS_OK)) * 16777619u;
                        hash = (hash ^ (lib_u32)length) * 16777619u;
                        hash = (hash ^ (lib_u32)text_length) * 16777619u;
                        if (status == LIB_STATUS_OK) {
                            for (lib_size i = 0; i < text_length; ++i)
                                hash = (hash ^ (lib_u8)statement[i]) * 16777619u;
                        }
                    }
                }
            }
        }
    }
    return hash;
}

int main(void)
{
    lib_u8 code[16] = {0};
    char statement[X86_DEBUG_XASM32_MAX_STATEMENT_BYTES + 1u] = {0};
    lib_size length;
    lib_size statement_length;
    lib_size paragraph_length;

    static const lib_u8 far_call[] = { 0x9a, 0x78, 0x56, 0x34, 0x12, 0xbc, 0x9a };
    for (lib_i32 mode = 0; mode <= 1; ++mode) {
        for (lib_size prefix = 0; prefix <= 1; ++prefix) {
            lib_bool wide = mode != (lib_i32)prefix;
            lib_size call_length = wide ? 7u : 5u;
            lib_memory_set(code, 0x90, sizeof(code));
            if (prefix) code[0] = 0x66;
            lib_memory_copy(code + prefix, far_call, call_length);
            if (x86_debug_xasm32_disassemble(code, sizeof(code), mode, statement,
                    sizeof(statement), &statement_length, &length) != LIB_STATUS_OK ||
                length != prefix + call_length || code[length] != 0x90 ||
                lib_text_compare(statement, wide ? "CALL    9ABC:12345678" : "CALL    1234:5678"))
                return 21;
        }
    }
    if (x86_debug_xasm32_test_dispatch_digest() != 0x98a69630u) return 19;

    if (x86_debug_xasm32_assemble("nop", 3u, LIB_TRUE, code, sizeof(code),
        &length) != LIB_STATUS_OK || length != 1u || code[0] != 0x90u) return 11;
    if (x86_debug_xasm32_disassemble(code, sizeof(code), LIB_TRUE, statement, sizeof(statement),
        &statement_length, &length) != LIB_STATUS_OK ||
        statement_length != lib_text_length(statement) || statement_length <= 1u ||
        length != 1u) return 12;

    if (x86_debug_xasm32_assemble_paragraph("nop\nnop", 7u, LIB_TRUE, code, sizeof(code),
        &paragraph_length) != LIB_STATUS_OK ||
        paragraph_length != 2u || code[0] != 0x90u || code[1] != 0x90u) return 13;

    static const struct {
        const char *statement;
        lib_bool default32;
        lib_u8 length;
        lib_u8 expected[6];
    } moves[] = {
        { "mov ax,1234", LIB_FALSE, 3, { 0xb8, 0x34, 0x12 } },
        { "mov eax,12345678", LIB_FALSE, 6, { 0x66, 0xb8, 0x78, 0x56, 0x34, 0x12 } },
        { "mov ax,ds:[bx+si]", LIB_FALSE, 2, { 0x8b, 0x00 } },
        { "mov ax,ds:[bx+si]", LIB_TRUE, 4, { 0x67, 0x66, 0x8b, 0x00 } },
        { "mov al,12", LIB_TRUE, 2, { 0xb0, 0x12 } },
        { "mov ax,1234", LIB_TRUE, 4, { 0x66, 0xb8, 0x34, 0x12 } },
        { "mov eax,12345678", LIB_TRUE, 5, { 0xb8, 0x78, 0x56, 0x34, 0x12 } },
        { "mov dr0,eax", LIB_TRUE, 4, { 0x67, 0x0f, 0x23, 0xc0 } },
        { "mov eax,dr0", LIB_TRUE, 4, { 0x67, 0x0f, 0x21, 0xc0 } },
        { "mov tr6,eax", LIB_TRUE, 4, { 0x67, 0x0f, 0x26, 0xf0 } },
        { "mov eax,tr6", LIB_TRUE, 4, { 0x67, 0x0f, 0x24, 0xf0 } }
    };
    for (lib_size i = 0; i < sizeof(moves) / sizeof(moves[0]); ++i) {
        if (x86_debug_xasm32_assemble(moves[i].statement, lib_text_length(moves[i].statement),
            moves[i].default32, code, sizeof(code), &length) != LIB_STATUS_OK ||
            length != moves[i].length ||
            lib_memory_compare(code, moves[i].expected, length) != 0) return 14;
    }

    /* Cover every ModRM/SIB path; non-SIB addressing must not use SIB state. */
    lib_u32 addressing_hash = 2166136261u;
    code[0] = 0x8bu; /* MOV r32,r/m32 */
    for (lib_u32 modrm = 0; modrm < 256; ++modrm) {
        lib_u32 mod = modrm >> 6, rm = modrm & 7;
        lib_bool has_sib = mod != 3 && rm == 4;
        code[1] = (lib_u8)modrm;
        for (lib_u32 sib = 0; sib < (has_sib ? 256u : 1u); ++sib) {
            lib_size expected = 2u + (has_sib ? 1u : 0u);
            lib_memory_set(code + 2, 0, sizeof(code) - 2);
            code[2] = (lib_u8)sib;
            if (mod == 1) ++expected;
            if (mod == 2 || (mod == 0 && (rm == 5 ||
                    (has_sib && (sib & 7) == 5)))) expected += 4;
            if (x86_debug_xasm32_disassemble(code, sizeof(code), LIB_TRUE, statement,
                sizeof(statement), &statement_length, &length) !=
                    LIB_STATUS_OK || length != expected) return 18;
            for (lib_size i = 0; i < statement_length; ++i)
                addressing_hash = (addressing_hash ^ (lib_u8)statement[i]) * 16777619u;
        }
    }
    return addressing_hash == 0x3313823bu ? 0 : 20;
}
