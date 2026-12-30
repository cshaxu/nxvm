#include "core/opcode_interface.h"

#define DLL_NES_CORE_OPCODE_TEXT(value) ((const lib_u8 *)(value))

typedef struct dll_nes_core_opcode_info {
    const lib_u8 *mnemonic;
    const lib_u8 *mode;
    lib_u8 bytes;
} dll_nes_core_opcode_info;

/* This is the one immutable representation of MyNes's accepted RP2A03
 * opcode profile. CPU dispatch and copied App disassembly both consult it. */
static const dll_nes_core_opcode_info dll_nes_core_opcode_table[256] = {
    [0x00u] = { DLL_NES_CORE_OPCODE_TEXT("BRK"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u }, [0x01u] = { DLL_NES_CORE_OPCODE_TEXT("ORA"), DLL_NES_CORE_OPCODE_TEXT("indx"), 2u },
    [0x05u] = { DLL_NES_CORE_OPCODE_TEXT("ORA"), DLL_NES_CORE_OPCODE_TEXT("zp"), 2u }, [0x06u] = { DLL_NES_CORE_OPCODE_TEXT("ASL"), DLL_NES_CORE_OPCODE_TEXT("zp"), 2u },
    [0x08u] = { DLL_NES_CORE_OPCODE_TEXT("PHP"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u }, [0x09u] = { DLL_NES_CORE_OPCODE_TEXT("ORA"), DLL_NES_CORE_OPCODE_TEXT("imm"), 2u },
    [0x0au] = { DLL_NES_CORE_OPCODE_TEXT("ASL"), DLL_NES_CORE_OPCODE_TEXT("acc"), 1u }, [0x0du] = { DLL_NES_CORE_OPCODE_TEXT("ORA"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u },
    [0x0eu] = { DLL_NES_CORE_OPCODE_TEXT("ASL"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u }, [0x10u] = { DLL_NES_CORE_OPCODE_TEXT("BPL"), DLL_NES_CORE_OPCODE_TEXT("rel"), 2u },
    [0x11u] = { DLL_NES_CORE_OPCODE_TEXT("ORA"), DLL_NES_CORE_OPCODE_TEXT("indy"), 2u }, [0x15u] = { DLL_NES_CORE_OPCODE_TEXT("ORA"), DLL_NES_CORE_OPCODE_TEXT("zpx"), 2u },
    [0x16u] = { DLL_NES_CORE_OPCODE_TEXT("ASL"), DLL_NES_CORE_OPCODE_TEXT("zpx"), 2u }, [0x18u] = { DLL_NES_CORE_OPCODE_TEXT("CLC"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u },
    [0x19u] = { DLL_NES_CORE_OPCODE_TEXT("ORA"), DLL_NES_CORE_OPCODE_TEXT("absy"), 3u }, [0x1du] = { DLL_NES_CORE_OPCODE_TEXT("ORA"), DLL_NES_CORE_OPCODE_TEXT("absx"), 3u },
    [0x1eu] = { DLL_NES_CORE_OPCODE_TEXT("ASL"), DLL_NES_CORE_OPCODE_TEXT("absx"), 3u }, [0x20u] = { DLL_NES_CORE_OPCODE_TEXT("JSR"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u },
    [0x21u] = { DLL_NES_CORE_OPCODE_TEXT("AND"), DLL_NES_CORE_OPCODE_TEXT("indx"), 2u }, [0x24u] = { DLL_NES_CORE_OPCODE_TEXT("BIT"), DLL_NES_CORE_OPCODE_TEXT("zp"), 2u },
    [0x25u] = { DLL_NES_CORE_OPCODE_TEXT("AND"), DLL_NES_CORE_OPCODE_TEXT("zp"), 2u }, [0x26u] = { DLL_NES_CORE_OPCODE_TEXT("ROL"), DLL_NES_CORE_OPCODE_TEXT("zp"), 2u },
    [0x28u] = { DLL_NES_CORE_OPCODE_TEXT("PLP"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u }, [0x29u] = { DLL_NES_CORE_OPCODE_TEXT("AND"), DLL_NES_CORE_OPCODE_TEXT("imm"), 2u },
    [0x2au] = { DLL_NES_CORE_OPCODE_TEXT("ROL"), DLL_NES_CORE_OPCODE_TEXT("acc"), 1u }, [0x2cu] = { DLL_NES_CORE_OPCODE_TEXT("BIT"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u },
    [0x2du] = { DLL_NES_CORE_OPCODE_TEXT("AND"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u }, [0x2eu] = { DLL_NES_CORE_OPCODE_TEXT("ROL"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u },
    [0x30u] = { DLL_NES_CORE_OPCODE_TEXT("BMI"), DLL_NES_CORE_OPCODE_TEXT("rel"), 2u }, [0x31u] = { DLL_NES_CORE_OPCODE_TEXT("AND"), DLL_NES_CORE_OPCODE_TEXT("indy"), 2u },
    [0x35u] = { DLL_NES_CORE_OPCODE_TEXT("AND"), DLL_NES_CORE_OPCODE_TEXT("zpx"), 2u }, [0x36u] = { DLL_NES_CORE_OPCODE_TEXT("ROL"), DLL_NES_CORE_OPCODE_TEXT("zpx"), 2u },
    [0x38u] = { DLL_NES_CORE_OPCODE_TEXT("SEC"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u }, [0x39u] = { DLL_NES_CORE_OPCODE_TEXT("AND"), DLL_NES_CORE_OPCODE_TEXT("absy"), 3u },
    [0x3du] = { DLL_NES_CORE_OPCODE_TEXT("AND"), DLL_NES_CORE_OPCODE_TEXT("absx"), 3u }, [0x3eu] = { DLL_NES_CORE_OPCODE_TEXT("ROL"), DLL_NES_CORE_OPCODE_TEXT("absx"), 3u },
    [0x40u] = { DLL_NES_CORE_OPCODE_TEXT("RTI"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u }, [0x41u] = { DLL_NES_CORE_OPCODE_TEXT("EOR"), DLL_NES_CORE_OPCODE_TEXT("indx"), 2u },
    [0x45u] = { DLL_NES_CORE_OPCODE_TEXT("EOR"), DLL_NES_CORE_OPCODE_TEXT("zp"), 2u }, [0x46u] = { DLL_NES_CORE_OPCODE_TEXT("LSR"), DLL_NES_CORE_OPCODE_TEXT("zp"), 2u },
    [0x48u] = { DLL_NES_CORE_OPCODE_TEXT("PHA"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u }, [0x49u] = { DLL_NES_CORE_OPCODE_TEXT("EOR"), DLL_NES_CORE_OPCODE_TEXT("imm"), 2u },
    [0x4au] = { DLL_NES_CORE_OPCODE_TEXT("LSR"), DLL_NES_CORE_OPCODE_TEXT("acc"), 1u }, [0x4cu] = { DLL_NES_CORE_OPCODE_TEXT("JMP"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u },
    [0x4du] = { DLL_NES_CORE_OPCODE_TEXT("EOR"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u }, [0x4eu] = { DLL_NES_CORE_OPCODE_TEXT("LSR"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u },
    [0x50u] = { DLL_NES_CORE_OPCODE_TEXT("BVC"), DLL_NES_CORE_OPCODE_TEXT("rel"), 2u }, [0x51u] = { DLL_NES_CORE_OPCODE_TEXT("EOR"), DLL_NES_CORE_OPCODE_TEXT("indy"), 2u },
    [0x55u] = { DLL_NES_CORE_OPCODE_TEXT("EOR"), DLL_NES_CORE_OPCODE_TEXT("zpx"), 2u }, [0x56u] = { DLL_NES_CORE_OPCODE_TEXT("LSR"), DLL_NES_CORE_OPCODE_TEXT("zpx"), 2u },
    [0x58u] = { DLL_NES_CORE_OPCODE_TEXT("CLI"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u }, [0x59u] = { DLL_NES_CORE_OPCODE_TEXT("EOR"), DLL_NES_CORE_OPCODE_TEXT("absy"), 3u },
    [0x5du] = { DLL_NES_CORE_OPCODE_TEXT("EOR"), DLL_NES_CORE_OPCODE_TEXT("absx"), 3u }, [0x5eu] = { DLL_NES_CORE_OPCODE_TEXT("LSR"), DLL_NES_CORE_OPCODE_TEXT("absx"), 3u },
    [0x60u] = { DLL_NES_CORE_OPCODE_TEXT("RTS"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u }, [0x61u] = { DLL_NES_CORE_OPCODE_TEXT("ADC"), DLL_NES_CORE_OPCODE_TEXT("indx"), 2u },
    [0x65u] = { DLL_NES_CORE_OPCODE_TEXT("ADC"), DLL_NES_CORE_OPCODE_TEXT("zp"), 2u }, [0x66u] = { DLL_NES_CORE_OPCODE_TEXT("ROR"), DLL_NES_CORE_OPCODE_TEXT("zp"), 2u },
    [0x68u] = { DLL_NES_CORE_OPCODE_TEXT("PLA"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u }, [0x69u] = { DLL_NES_CORE_OPCODE_TEXT("ADC"), DLL_NES_CORE_OPCODE_TEXT("imm"), 2u },
    [0x6au] = { DLL_NES_CORE_OPCODE_TEXT("ROR"), DLL_NES_CORE_OPCODE_TEXT("acc"), 1u }, [0x6cu] = { DLL_NES_CORE_OPCODE_TEXT("JMP"), DLL_NES_CORE_OPCODE_TEXT("ind"), 3u },
    [0x6du] = { DLL_NES_CORE_OPCODE_TEXT("ADC"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u }, [0x6eu] = { DLL_NES_CORE_OPCODE_TEXT("ROR"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u },
    [0x70u] = { DLL_NES_CORE_OPCODE_TEXT("BVS"), DLL_NES_CORE_OPCODE_TEXT("rel"), 2u }, [0x71u] = { DLL_NES_CORE_OPCODE_TEXT("ADC"), DLL_NES_CORE_OPCODE_TEXT("indy"), 2u },
    [0x75u] = { DLL_NES_CORE_OPCODE_TEXT("ADC"), DLL_NES_CORE_OPCODE_TEXT("zpx"), 2u }, [0x76u] = { DLL_NES_CORE_OPCODE_TEXT("ROR"), DLL_NES_CORE_OPCODE_TEXT("zpx"), 2u },
    [0x78u] = { DLL_NES_CORE_OPCODE_TEXT("SEI"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u }, [0x79u] = { DLL_NES_CORE_OPCODE_TEXT("ADC"), DLL_NES_CORE_OPCODE_TEXT("absy"), 3u },
    [0x7du] = { DLL_NES_CORE_OPCODE_TEXT("ADC"), DLL_NES_CORE_OPCODE_TEXT("absx"), 3u }, [0x7eu] = { DLL_NES_CORE_OPCODE_TEXT("ROR"), DLL_NES_CORE_OPCODE_TEXT("absx"), 3u },
    [0x81u] = { DLL_NES_CORE_OPCODE_TEXT("STA"), DLL_NES_CORE_OPCODE_TEXT("indx"), 2u }, [0x84u] = { DLL_NES_CORE_OPCODE_TEXT("STY"), DLL_NES_CORE_OPCODE_TEXT("zp"), 2u },
    [0x85u] = { DLL_NES_CORE_OPCODE_TEXT("STA"), DLL_NES_CORE_OPCODE_TEXT("zp"), 2u }, [0x86u] = { DLL_NES_CORE_OPCODE_TEXT("STX"), DLL_NES_CORE_OPCODE_TEXT("zp"), 2u },
    [0x88u] = { DLL_NES_CORE_OPCODE_TEXT("DEY"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u }, [0x8au] = { DLL_NES_CORE_OPCODE_TEXT("TXA"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u },
    [0x8cu] = { DLL_NES_CORE_OPCODE_TEXT("STY"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u }, [0x8du] = { DLL_NES_CORE_OPCODE_TEXT("STA"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u },
    [0x8eu] = { DLL_NES_CORE_OPCODE_TEXT("STX"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u }, [0x90u] = { DLL_NES_CORE_OPCODE_TEXT("BCC"), DLL_NES_CORE_OPCODE_TEXT("rel"), 2u },
    [0x91u] = { DLL_NES_CORE_OPCODE_TEXT("STA"), DLL_NES_CORE_OPCODE_TEXT("indy"), 2u }, [0x94u] = { DLL_NES_CORE_OPCODE_TEXT("STY"), DLL_NES_CORE_OPCODE_TEXT("zpx"), 2u },
    [0x95u] = { DLL_NES_CORE_OPCODE_TEXT("STA"), DLL_NES_CORE_OPCODE_TEXT("zpx"), 2u }, [0x96u] = { DLL_NES_CORE_OPCODE_TEXT("STX"), DLL_NES_CORE_OPCODE_TEXT("zpy"), 2u },
    [0x98u] = { DLL_NES_CORE_OPCODE_TEXT("TYA"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u }, [0x99u] = { DLL_NES_CORE_OPCODE_TEXT("STA"), DLL_NES_CORE_OPCODE_TEXT("absy"), 3u },
    [0x9au] = { DLL_NES_CORE_OPCODE_TEXT("TXS"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u }, [0x9du] = { DLL_NES_CORE_OPCODE_TEXT("STA"), DLL_NES_CORE_OPCODE_TEXT("absx"), 3u },
    [0xa0u] = { DLL_NES_CORE_OPCODE_TEXT("LDY"), DLL_NES_CORE_OPCODE_TEXT("imm"), 2u }, [0xa1u] = { DLL_NES_CORE_OPCODE_TEXT("LDA"), DLL_NES_CORE_OPCODE_TEXT("indx"), 2u },
    [0xa2u] = { DLL_NES_CORE_OPCODE_TEXT("LDX"), DLL_NES_CORE_OPCODE_TEXT("imm"), 2u }, [0xa4u] = { DLL_NES_CORE_OPCODE_TEXT("LDY"), DLL_NES_CORE_OPCODE_TEXT("zp"), 2u },
    [0xa5u] = { DLL_NES_CORE_OPCODE_TEXT("LDA"), DLL_NES_CORE_OPCODE_TEXT("zp"), 2u }, [0xa6u] = { DLL_NES_CORE_OPCODE_TEXT("LDX"), DLL_NES_CORE_OPCODE_TEXT("zp"), 2u },
    [0xa8u] = { DLL_NES_CORE_OPCODE_TEXT("TAY"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u }, [0xa9u] = { DLL_NES_CORE_OPCODE_TEXT("LDA"), DLL_NES_CORE_OPCODE_TEXT("imm"), 2u },
    [0xaau] = { DLL_NES_CORE_OPCODE_TEXT("TAX"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u }, [0xacu] = { DLL_NES_CORE_OPCODE_TEXT("LDY"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u },
    [0xadu] = { DLL_NES_CORE_OPCODE_TEXT("LDA"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u }, [0xaeu] = { DLL_NES_CORE_OPCODE_TEXT("LDX"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u },
    [0xb0u] = { DLL_NES_CORE_OPCODE_TEXT("BCS"), DLL_NES_CORE_OPCODE_TEXT("rel"), 2u }, [0xb1u] = { DLL_NES_CORE_OPCODE_TEXT("LDA"), DLL_NES_CORE_OPCODE_TEXT("indy"), 2u },
    [0xb4u] = { DLL_NES_CORE_OPCODE_TEXT("LDY"), DLL_NES_CORE_OPCODE_TEXT("zpx"), 2u }, [0xb5u] = { DLL_NES_CORE_OPCODE_TEXT("LDA"), DLL_NES_CORE_OPCODE_TEXT("zpx"), 2u },
    [0xb6u] = { DLL_NES_CORE_OPCODE_TEXT("LDX"), DLL_NES_CORE_OPCODE_TEXT("zpy"), 2u }, [0xb8u] = { DLL_NES_CORE_OPCODE_TEXT("CLV"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u },
    [0xb9u] = { DLL_NES_CORE_OPCODE_TEXT("LDA"), DLL_NES_CORE_OPCODE_TEXT("absy"), 3u }, [0xbau] = { DLL_NES_CORE_OPCODE_TEXT("TSX"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u },
    [0xbcu] = { DLL_NES_CORE_OPCODE_TEXT("LDY"), DLL_NES_CORE_OPCODE_TEXT("absx"), 3u }, [0xbdu] = { DLL_NES_CORE_OPCODE_TEXT("LDA"), DLL_NES_CORE_OPCODE_TEXT("absx"), 3u },
    [0xbeu] = { DLL_NES_CORE_OPCODE_TEXT("LDX"), DLL_NES_CORE_OPCODE_TEXT("absy"), 3u }, [0xc0u] = { DLL_NES_CORE_OPCODE_TEXT("CPY"), DLL_NES_CORE_OPCODE_TEXT("imm"), 2u },
    [0xc1u] = { DLL_NES_CORE_OPCODE_TEXT("CMP"), DLL_NES_CORE_OPCODE_TEXT("indx"), 2u }, [0xc4u] = { DLL_NES_CORE_OPCODE_TEXT("CPY"), DLL_NES_CORE_OPCODE_TEXT("zp"), 2u },
    [0xc5u] = { DLL_NES_CORE_OPCODE_TEXT("CMP"), DLL_NES_CORE_OPCODE_TEXT("zp"), 2u }, [0xc6u] = { DLL_NES_CORE_OPCODE_TEXT("DEC"), DLL_NES_CORE_OPCODE_TEXT("zp"), 2u },
    [0xc8u] = { DLL_NES_CORE_OPCODE_TEXT("INY"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u }, [0xc9u] = { DLL_NES_CORE_OPCODE_TEXT("CMP"), DLL_NES_CORE_OPCODE_TEXT("imm"), 2u },
    [0xcau] = { DLL_NES_CORE_OPCODE_TEXT("DEX"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u }, [0xccu] = { DLL_NES_CORE_OPCODE_TEXT("CPY"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u },
    [0xcdu] = { DLL_NES_CORE_OPCODE_TEXT("CMP"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u }, [0xceu] = { DLL_NES_CORE_OPCODE_TEXT("DEC"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u },
    [0xd0u] = { DLL_NES_CORE_OPCODE_TEXT("BNE"), DLL_NES_CORE_OPCODE_TEXT("rel"), 2u }, [0xd1u] = { DLL_NES_CORE_OPCODE_TEXT("CMP"), DLL_NES_CORE_OPCODE_TEXT("indy"), 2u },
    [0xd5u] = { DLL_NES_CORE_OPCODE_TEXT("CMP"), DLL_NES_CORE_OPCODE_TEXT("zpx"), 2u }, [0xd6u] = { DLL_NES_CORE_OPCODE_TEXT("DEC"), DLL_NES_CORE_OPCODE_TEXT("zpx"), 2u },
    [0xd8u] = { DLL_NES_CORE_OPCODE_TEXT("CLD"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u }, [0xd9u] = { DLL_NES_CORE_OPCODE_TEXT("CMP"), DLL_NES_CORE_OPCODE_TEXT("absy"), 3u },
    [0xddu] = { DLL_NES_CORE_OPCODE_TEXT("CMP"), DLL_NES_CORE_OPCODE_TEXT("absx"), 3u }, [0xdeu] = { DLL_NES_CORE_OPCODE_TEXT("DEC"), DLL_NES_CORE_OPCODE_TEXT("absx"), 3u },
    [0xe0u] = { DLL_NES_CORE_OPCODE_TEXT("CPX"), DLL_NES_CORE_OPCODE_TEXT("imm"), 2u }, [0xe1u] = { DLL_NES_CORE_OPCODE_TEXT("SBC"), DLL_NES_CORE_OPCODE_TEXT("indx"), 2u },
    [0xe4u] = { DLL_NES_CORE_OPCODE_TEXT("CPX"), DLL_NES_CORE_OPCODE_TEXT("zp"), 2u }, [0xe5u] = { DLL_NES_CORE_OPCODE_TEXT("SBC"), DLL_NES_CORE_OPCODE_TEXT("zp"), 2u },
    [0xe6u] = { DLL_NES_CORE_OPCODE_TEXT("INC"), DLL_NES_CORE_OPCODE_TEXT("zp"), 2u }, [0xe8u] = { DLL_NES_CORE_OPCODE_TEXT("INX"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u },
    [0xe9u] = { DLL_NES_CORE_OPCODE_TEXT("SBC"), DLL_NES_CORE_OPCODE_TEXT("imm"), 2u }, [0xeau] = { DLL_NES_CORE_OPCODE_TEXT("NOP"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u },
    [0xecu] = { DLL_NES_CORE_OPCODE_TEXT("CPX"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u }, [0xedu] = { DLL_NES_CORE_OPCODE_TEXT("SBC"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u },
    [0xeeu] = { DLL_NES_CORE_OPCODE_TEXT("INC"), DLL_NES_CORE_OPCODE_TEXT("abs"), 3u }, [0xf0u] = { DLL_NES_CORE_OPCODE_TEXT("BEQ"), DLL_NES_CORE_OPCODE_TEXT("rel"), 2u },
    [0xf1u] = { DLL_NES_CORE_OPCODE_TEXT("SBC"), DLL_NES_CORE_OPCODE_TEXT("indy"), 2u }, [0xf5u] = { DLL_NES_CORE_OPCODE_TEXT("SBC"), DLL_NES_CORE_OPCODE_TEXT("zpx"), 2u },
    [0xf6u] = { DLL_NES_CORE_OPCODE_TEXT("INC"), DLL_NES_CORE_OPCODE_TEXT("zpx"), 2u }, [0xf8u] = { DLL_NES_CORE_OPCODE_TEXT("SED"), DLL_NES_CORE_OPCODE_TEXT("imp"), 1u },
    [0xf9u] = { DLL_NES_CORE_OPCODE_TEXT("SBC"), DLL_NES_CORE_OPCODE_TEXT("absy"), 3u }, [0xfdu] = { DLL_NES_CORE_OPCODE_TEXT("SBC"), DLL_NES_CORE_OPCODE_TEXT("absx"), 3u },
    [0xfeu] = { DLL_NES_CORE_OPCODE_TEXT("INC"), DLL_NES_CORE_OPCODE_TEXT("absx"), 3u }
};


static lib_bool dll_nes_core_opcode_text_equal(const lib_u8 *left, const char *right)
{
    while (*right != '\0') {
        if (*left != (lib_u8)*right) return LIB_FALSE;
        ++left;
        ++right;
    }
    return *left == 0u;
}

static dll_nes_core_opcode_address_mode dll_nes_core_opcode_mode_from_text(const lib_u8 *mode)
{
    if (dll_nes_core_opcode_text_equal(mode, "imp")) return DLL_NES_CORE_OPCODE_ADDRESS_IMPLIED;
    if (dll_nes_core_opcode_text_equal(mode, "acc")) return DLL_NES_CORE_OPCODE_ADDRESS_ACCUMULATOR;
    if (dll_nes_core_opcode_text_equal(mode, "imm")) return DLL_NES_CORE_OPCODE_ADDRESS_IMMEDIATE;
    if (dll_nes_core_opcode_text_equal(mode, "zp")) return DLL_NES_CORE_OPCODE_ADDRESS_ZERO_PAGE;
    if (dll_nes_core_opcode_text_equal(mode, "zpx")) return DLL_NES_CORE_OPCODE_ADDRESS_ZERO_PAGE_X;
    if (dll_nes_core_opcode_text_equal(mode, "zpy")) return DLL_NES_CORE_OPCODE_ADDRESS_ZERO_PAGE_Y;
    if (dll_nes_core_opcode_text_equal(mode, "abs")) return DLL_NES_CORE_OPCODE_ADDRESS_ABSOLUTE;
    if (dll_nes_core_opcode_text_equal(mode, "absx")) return DLL_NES_CORE_OPCODE_ADDRESS_ABSOLUTE_X;
    if (dll_nes_core_opcode_text_equal(mode, "absy")) return DLL_NES_CORE_OPCODE_ADDRESS_ABSOLUTE_Y;
    if (dll_nes_core_opcode_text_equal(mode, "ind")) return DLL_NES_CORE_OPCODE_ADDRESS_INDIRECT;
    if (dll_nes_core_opcode_text_equal(mode, "indx")) return DLL_NES_CORE_OPCODE_ADDRESS_INDIRECT_X;
    if (dll_nes_core_opcode_text_equal(mode, "indy")) return DLL_NES_CORE_OPCODE_ADDRESS_INDIRECT_Y;
    return DLL_NES_CORE_OPCODE_ADDRESS_RELATIVE;
}

lib_bool dll_nes_core_opcode_describe(lib_u8 opcode, dll_nes_core_opcode_metadata *out_metadata)
{
    const dll_nes_core_opcode_info *info = &dll_nes_core_opcode_table[opcode];

    if (out_metadata == LIB_NULL || info->mnemonic == LIB_NULL) return LIB_FALSE;
    out_metadata->mnemonic[0] = (lib_u8)info->mnemonic[0];
    out_metadata->mnemonic[1] = (lib_u8)info->mnemonic[1];
    out_metadata->mnemonic[2] = (lib_u8)info->mnemonic[2];
    out_metadata->mnemonic[3] = '\0';
    out_metadata->mode = dll_nes_core_opcode_mode_from_text(info->mode);
    out_metadata->bytes = info->bytes;
    return LIB_TRUE;
}
