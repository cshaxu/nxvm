#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "x86-debug/xasm32/xasm32_interface.h"
#include "x86-debug/xasm32/aasm32.c"

static lib_bool x86_debug_xasm32_test_assembly_writes_are_bounded(void)
{
    aasm32_context context;
    aasm32_context *aasmContext = &context;
    const lib_u8 widths[] = {1u, 2u, 4u};
    for (lib_size w = 0; w < sizeof(widths); ++w) {
        for (lib_u8 position = 0; position <= 15u; ++position) {
            lib_u8 expected[15];
            lib_memory_set(&context, 0, sizeof(context));
            lib_memory_set(acode, 0xa5, sizeof(acode));
            lib_memory_set(expected, 0xa5, sizeof(expected));
            iop = position;
            if (widths[w] == 1u) _c_setbyte(aasmContext, 0x12);
            if (widths[w] == 2u) _c_setword(aasmContext, 0x1234);
            if (widths[w] == 4u) _c_setdword(aasmContext, 0x12345678);
            if (position + widths[w] > 15u) {
                if (!flagError || iop != position) return LIB_FALSE;
            } else {
                static const lib_u8 bytes[][4] = {
                    {0x12}, {0x34, 0x12}, {0x78, 0x56, 0x34, 0x12}
                };
                if (flagError || iop != position + widths[w]) return LIB_FALSE;
                lib_memory_copy(expected + position, bytes[w], widths[w]);
            }
            if (lib_memory_compare(expected, acode, sizeof(expected))) return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

static lib_bool x86_debug_xasm32_test_xasm_output_is_unchanged(const lib_u8 *code,
    lib_size code_bytes, lib_u8 expected, lib_size output_bytes,
    lib_size expected_bytes)
{
    lib_size index;

    if (output_bytes != expected_bytes) return LIB_FALSE;
    for (index = 0u; index < code_bytes; ++index) {
        if (code[index] != expected) return LIB_FALSE;
    }
    return LIB_TRUE;
}

int main(void)
{
    if (!x86_debug_xasm32_test_assembly_writes_are_bounded()) return 10;
    char exact_statement[X86_DEBUG_XASM32_MAX_STATEMENT_BYTES];
    char overlong_statement[X86_DEBUG_XASM32_MAX_STATEMENT_BYTES + 1u];
    char statement[8];
    lib_u8 code[X86_DEBUG_XASM32_MAX_CODE_BYTES];
    lib_size result_bytes = 37u;
    lib_size instruction_bytes = 19u;

    const char *invalid[] = { "mov eax,123456789", "mov al,fg" };
    for (lib_size i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        lib_memory_set(code, 0xa5, sizeof(code));
        if (x86_debug_xasm32_assemble(invalid[i], lib_text_length(invalid[i]), LIB_TRUE, code,
            sizeof(code), &result_bytes) != LIB_STATUS_UNSUPPORTED ||
            !x86_debug_xasm32_test_xasm_output_is_unchanged(code, sizeof(code), 0xa5u, result_bytes, 37u)) return 21;
    }

    lib_memory_set(exact_statement, ' ', sizeof(exact_statement));
    exact_statement[0] = 'n';
    exact_statement[1] = 'o';
    exact_statement[2] = 'p';
    if (x86_debug_xasm32_assemble(exact_statement, sizeof(exact_statement), LIB_TRUE, code,
        sizeof(code), &result_bytes) != LIB_STATUS_OK ||
        result_bytes != 1u || code[0] != 0x90u) return 11;

    lib_memory_set(code, 0xa5, sizeof(code));
    result_bytes = 37u;
    if (x86_debug_xasm32_assemble("nop", 3u, LIB_TRUE, code, 0u,
        &result_bytes) != LIB_STATUS_INVALID_ARGUMENT ||
        !x86_debug_xasm32_test_xasm_output_is_unchanged(code, sizeof(code), 0xa5u, result_bytes, 37u)) {
        return 12;
    }

    lib_memory_set(overlong_statement, ' ', sizeof(overlong_statement));
    lib_memory_set(code, 0xa5, sizeof(code));
    result_bytes = 37u;
    if (x86_debug_xasm32_assemble(overlong_statement, sizeof(overlong_statement), LIB_TRUE, code,
        sizeof(code), &result_bytes) != LIB_STATUS_INVALID_ARGUMENT ||
        !x86_debug_xasm32_test_xasm_output_is_unchanged(code, sizeof(code), 0xa5u, result_bytes, 37u)) {
        return 13;
    }

    lib_memory_set(code, 0xa5, sizeof(code));
    result_bytes = 37u;
    if (x86_debug_xasm32_assemble_paragraph("nop\nnop", 7u, LIB_TRUE, code, 1u,
        &result_bytes) != LIB_STATUS_LIMIT_EXCEEDED ||
        !x86_debug_xasm32_test_xasm_output_is_unchanged(code, sizeof(code), 0xa5u, result_bytes, 37u)) {
        return 14;
    }

    code[0] = 0x90u;
    lib_memory_set(statement, 0xa5, sizeof(statement));
    result_bytes = 37u;
    if (x86_debug_xasm32_disassemble(code, sizeof(code), LIB_TRUE, statement, 1u, &result_bytes,
        &instruction_bytes) != LIB_STATUS_LIMIT_EXCEEDED ||
        statement[0] != (char)0xa5 || result_bytes != 37u || instruction_bytes != 19u) return 15;

    lib_memory_set(code, 0xa5, sizeof(code));
    result_bytes = 37u;
    if (x86_debug_xasm32_assemble("?", 1u, LIB_TRUE, code, sizeof(code),
        &result_bytes) != LIB_STATUS_UNSUPPORTED ||
        !x86_debug_xasm32_test_xasm_output_is_unchanged(code, sizeof(code), 0xa5u, result_bytes, 37u)) {
        return 16;
    }

    {
        const char *invalid[] = {
            "nop\n?", "?\nnop", "x\t\nnop", "nop\nx ; comment",
            "jmp short $(missing)",
            "$(same):\nnop\n$(same):",
            "bad short $(target)\n$(target):"
        };
        const char *valid[] = {
            "jmp short $(target)\n$(target):",
            "$(target):\njmp short $(target)"
        };
        /* Existing paragraph labels emit a NOP marker; references target the
         * instruction after that marker. Preserve that established encoding. */
        const lib_u8 expected[][3] = {{0xeb, 0x01, 0x90}, {0x90, 0xeb, 0xfe}};
        for (lib_i32 mode = 0; mode <= 1; ++mode) {
            for (lib_size i = 0; i < sizeof(invalid) / sizeof(*invalid); ++i) {
                lib_memory_set(code, 0xa5, sizeof(code));
                result_bytes = 37u;
                if (x86_debug_xasm32_assemble_paragraph(invalid[i], lib_text_length(invalid[i]),
                    mode, code, sizeof(code), &result_bytes) != LIB_STATUS_UNSUPPORTED ||
                    !x86_debug_xasm32_test_xasm_output_is_unchanged(code, sizeof(code), 0xa5u, result_bytes, 37u)) return 17;
            }
            for (lib_size i = 0; i < sizeof(valid) / sizeof(*valid); ++i) {
                if (x86_debug_xasm32_assemble_paragraph(valid[i], lib_text_length(valid[i]), mode,
                    code, sizeof(code), &result_bytes) != LIB_STATUS_OK ||
                    result_bytes != 3u || lib_memory_compare(code, expected[i], 3u)) return 18;
            }
        }
    }
    return 0;
}
