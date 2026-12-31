#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "x86-core-soft/cpu/cpu_interface.h"

/* Preserve each manual ledger's JSON format. Collect ModR/M bits in their
 * wire order while scanning, so no second 256 x 256 pass is needed. */
typedef struct x86_core_soft_test_cpu_decoder_row {
    lib_u8 opcode;
    lib_u8 mask[32];
} x86_core_soft_test_cpu_decoder_row;

static lib_u32 x86_core_soft_test_cpu_decoder_scan(
    x86_core_soft_test_cpu_decoder_row *row, lib_u8 opcode, lib_bool escaped)
{
    lib_u8 bytes[15] = {0x0fu};
    lib_u32 accepted = 0u;
    bytes[escaped ? 1u : 0u] = opcode;
    *row = (x86_core_soft_test_cpu_decoder_row){.opcode = opcode};
    for (lib_u32 modrm = 0u; modrm < 256u; ++modrm) {
        x86_core_soft_cpu_instruction_lexeme lexeme;
        bytes[escaped ? 2u : 1u] = (lib_u8)modrm;
        if (!x86_core_soft_cpu_instruction_lexeme_scan(bytes, sizeof(bytes),
                PROJECT_TEST_DECODER_PROFILE, LIB_FALSE, &lexeme) ||
            !lexeme.available || lexeme.byte_count == 0u) continue;
        row->mask[modrm >> 3u] |= 1u << (modrm & 7u);
        ++accepted;
    }
    return accepted;
}

static lib_bool x86_core_soft_test_cpu_decoder_write(lib_c_file *file,
    const x86_core_soft_test_cpu_decoder_row *rows, lib_u32 count)
{
    static const char digits[] = "0123456789ABCDEF";
    for (lib_u32 index = 0u; index < count; ++index) {
        char hex[65];
        for (lib_u32 byte = 0u; byte < 32u; ++byte) {
            const lib_u8 bits = rows[index].mask[byte];
            hex[2u * byte] = digits[bits >> 4u];
            hex[2u * byte + 1u] = digits[bits & 15u];
        }
        hex[64] = '\0';
        if (lib_c_fprintf(file, "%s\n    \"%02X\":\"%s\"",
                index ? "," : "", rows[index].opcode, hex) < 0) return LIB_FALSE;
    }
    return LIB_TRUE;
}

lib_i32 main(void)
{
    const lib_bool i286 = PROJECT_TEST_DECODER_PROFILE == X86_CORE_BASE_CPU_PROFILE_80286;
    const lib_bool i386 = PROJECT_TEST_DECODER_PROFILE == X86_CORE_BASE_CPU_PROFILE_80386;
    const lib_u32 model = i386 ? 386u : i286 ? 286u : 186u;
    x86_core_soft_test_cpu_decoder_row rows[256];
    lib_u32 pairs = 0u, count = 0u;
    for (lib_u32 op = 0u; op < 256u; ++op) {
        const lib_u32 accepted = x86_core_soft_test_cpu_decoder_scan(&rows[count], (lib_u8)op, LIB_FALSE);
        pairs += accepted;
        if (accepted) ++count;
    }
    lib_c_file *file = lib_c_fopen(PROJECT_TEST_DECODER_PATH, "wb");
    if (file == LIB_NULL) return 1;
    if (lib_c_fprintf(file,
            "{\n  \"schema\": \"nxvm.80%u-decoder-inventory.v1\",\n"
            "  \"lexeme_opcode_modrm_candidates\": %u,\n"
            "  \"lexeme_primary_opcode_count\": %u,\n", model, pairs, count) < 0) goto fail;
    if (!i386) {
        if (lib_c_fprintf(file, "  \"lexeme_primary_opcodes\": [") < 0) goto fail;
        for (lib_u32 i = 0u; i < count; ++i)
            if (lib_c_fprintf(file, "%s\"%02X\"", i ? "," : "", rows[i].opcode) < 0) goto fail;
        if (lib_c_fprintf(file, "],\n") < 0) goto fail;
    }
    if (lib_c_fprintf(file, "  \"accepted_modrm_masks\": {") < 0 ||
        !x86_core_soft_test_cpu_decoder_write(file, rows, count)) goto fail;
    if (i286 || i386) {
        static const lib_u8 codes[] = {0u, 1u, 2u, 3u, 6u};
        lib_u32 escaped = 0u;
        for (lib_u32 i = 0u; i < (i286 ? sizeof(codes) : 256u); ++i) {
            const lib_u8 op = i286 ? codes[i] : (lib_u8)i;
            if (x86_core_soft_test_cpu_decoder_scan(&rows[escaped], op, LIB_TRUE) || i286)
                ++escaped;
        }
        if (lib_c_fprintf(file, "\n  },\n  \"accepted_0f_modrm_masks\": {") < 0 ||
            !x86_core_soft_test_cpu_decoder_write(file, rows, escaped)) goto fail;
    }
    if (lib_c_fprintf(file, "\n  }%s\n}\n",
            i386 ? "" : ",\n  \"semantic_only_prefixes\": [\"F0\"]") < 0) goto fail;
    if (lib_c_fclose(file) != 0) return 1;
    lib_c_printf("I%u-DECODER-LEXEME:%u:%u\n", model, pairs, count);
    if (i386) return pairs != 62957u || count != 253u;
    if (i286) return pairs != 61739u || count != 249u;
    return pairs != 61466u || count != 247u;

fail:
    lib_c_fclose(file);
    return 1;
}
