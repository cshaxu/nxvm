#include "core/opcode_interface.h"

#define APP_MYNES_CORE_OPCODE_TEXT(value) ((const lib_u8 *)(value))

typedef struct app_mynes_core_opcode_info {
    const lib_u8 *mnemonic;
    const lib_u8 *mode;
    lib_u8 bytes;
} app_mynes_core_opcode_info;

/* This is the one immutable representation of MyNes's accepted RP2A03
 * opcode profile. CPU dispatch and copied App disassembly both consult it. */
static const app_mynes_core_opcode_info app_mynes_core_opcode_table[256] = {
    [0x00u] = { APP_MYNES_CORE_OPCODE_TEXT("BRK"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u }, [0x01u] = { APP_MYNES_CORE_OPCODE_TEXT("ORA"), APP_MYNES_CORE_OPCODE_TEXT("indx"), 2u },
    [0x05u] = { APP_MYNES_CORE_OPCODE_TEXT("ORA"), APP_MYNES_CORE_OPCODE_TEXT("zp"), 2u }, [0x06u] = { APP_MYNES_CORE_OPCODE_TEXT("ASL"), APP_MYNES_CORE_OPCODE_TEXT("zp"), 2u },
    [0x08u] = { APP_MYNES_CORE_OPCODE_TEXT("PHP"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u }, [0x09u] = { APP_MYNES_CORE_OPCODE_TEXT("ORA"), APP_MYNES_CORE_OPCODE_TEXT("imm"), 2u },
    [0x0au] = { APP_MYNES_CORE_OPCODE_TEXT("ASL"), APP_MYNES_CORE_OPCODE_TEXT("acc"), 1u }, [0x0du] = { APP_MYNES_CORE_OPCODE_TEXT("ORA"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u },
    [0x0eu] = { APP_MYNES_CORE_OPCODE_TEXT("ASL"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u }, [0x10u] = { APP_MYNES_CORE_OPCODE_TEXT("BPL"), APP_MYNES_CORE_OPCODE_TEXT("rel"), 2u },
    [0x11u] = { APP_MYNES_CORE_OPCODE_TEXT("ORA"), APP_MYNES_CORE_OPCODE_TEXT("indy"), 2u }, [0x15u] = { APP_MYNES_CORE_OPCODE_TEXT("ORA"), APP_MYNES_CORE_OPCODE_TEXT("zpx"), 2u },
    [0x16u] = { APP_MYNES_CORE_OPCODE_TEXT("ASL"), APP_MYNES_CORE_OPCODE_TEXT("zpx"), 2u }, [0x18u] = { APP_MYNES_CORE_OPCODE_TEXT("CLC"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u },
    [0x19u] = { APP_MYNES_CORE_OPCODE_TEXT("ORA"), APP_MYNES_CORE_OPCODE_TEXT("absy"), 3u }, [0x1du] = { APP_MYNES_CORE_OPCODE_TEXT("ORA"), APP_MYNES_CORE_OPCODE_TEXT("absx"), 3u },
    [0x1eu] = { APP_MYNES_CORE_OPCODE_TEXT("ASL"), APP_MYNES_CORE_OPCODE_TEXT("absx"), 3u }, [0x20u] = { APP_MYNES_CORE_OPCODE_TEXT("JSR"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u },
    [0x21u] = { APP_MYNES_CORE_OPCODE_TEXT("AND"), APP_MYNES_CORE_OPCODE_TEXT("indx"), 2u }, [0x24u] = { APP_MYNES_CORE_OPCODE_TEXT("BIT"), APP_MYNES_CORE_OPCODE_TEXT("zp"), 2u },
    [0x25u] = { APP_MYNES_CORE_OPCODE_TEXT("AND"), APP_MYNES_CORE_OPCODE_TEXT("zp"), 2u }, [0x26u] = { APP_MYNES_CORE_OPCODE_TEXT("ROL"), APP_MYNES_CORE_OPCODE_TEXT("zp"), 2u },
    [0x28u] = { APP_MYNES_CORE_OPCODE_TEXT("PLP"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u }, [0x29u] = { APP_MYNES_CORE_OPCODE_TEXT("AND"), APP_MYNES_CORE_OPCODE_TEXT("imm"), 2u },
    [0x2au] = { APP_MYNES_CORE_OPCODE_TEXT("ROL"), APP_MYNES_CORE_OPCODE_TEXT("acc"), 1u }, [0x2cu] = { APP_MYNES_CORE_OPCODE_TEXT("BIT"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u },
    [0x2du] = { APP_MYNES_CORE_OPCODE_TEXT("AND"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u }, [0x2eu] = { APP_MYNES_CORE_OPCODE_TEXT("ROL"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u },
    [0x30u] = { APP_MYNES_CORE_OPCODE_TEXT("BMI"), APP_MYNES_CORE_OPCODE_TEXT("rel"), 2u }, [0x31u] = { APP_MYNES_CORE_OPCODE_TEXT("AND"), APP_MYNES_CORE_OPCODE_TEXT("indy"), 2u },
    [0x35u] = { APP_MYNES_CORE_OPCODE_TEXT("AND"), APP_MYNES_CORE_OPCODE_TEXT("zpx"), 2u }, [0x36u] = { APP_MYNES_CORE_OPCODE_TEXT("ROL"), APP_MYNES_CORE_OPCODE_TEXT("zpx"), 2u },
    [0x38u] = { APP_MYNES_CORE_OPCODE_TEXT("SEC"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u }, [0x39u] = { APP_MYNES_CORE_OPCODE_TEXT("AND"), APP_MYNES_CORE_OPCODE_TEXT("absy"), 3u },
    [0x3du] = { APP_MYNES_CORE_OPCODE_TEXT("AND"), APP_MYNES_CORE_OPCODE_TEXT("absx"), 3u }, [0x3eu] = { APP_MYNES_CORE_OPCODE_TEXT("ROL"), APP_MYNES_CORE_OPCODE_TEXT("absx"), 3u },
    [0x40u] = { APP_MYNES_CORE_OPCODE_TEXT("RTI"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u }, [0x41u] = { APP_MYNES_CORE_OPCODE_TEXT("EOR"), APP_MYNES_CORE_OPCODE_TEXT("indx"), 2u },
    [0x45u] = { APP_MYNES_CORE_OPCODE_TEXT("EOR"), APP_MYNES_CORE_OPCODE_TEXT("zp"), 2u }, [0x46u] = { APP_MYNES_CORE_OPCODE_TEXT("LSR"), APP_MYNES_CORE_OPCODE_TEXT("zp"), 2u },
    [0x48u] = { APP_MYNES_CORE_OPCODE_TEXT("PHA"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u }, [0x49u] = { APP_MYNES_CORE_OPCODE_TEXT("EOR"), APP_MYNES_CORE_OPCODE_TEXT("imm"), 2u },
    [0x4au] = { APP_MYNES_CORE_OPCODE_TEXT("LSR"), APP_MYNES_CORE_OPCODE_TEXT("acc"), 1u }, [0x4cu] = { APP_MYNES_CORE_OPCODE_TEXT("JMP"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u },
    [0x4du] = { APP_MYNES_CORE_OPCODE_TEXT("EOR"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u }, [0x4eu] = { APP_MYNES_CORE_OPCODE_TEXT("LSR"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u },
    [0x50u] = { APP_MYNES_CORE_OPCODE_TEXT("BVC"), APP_MYNES_CORE_OPCODE_TEXT("rel"), 2u }, [0x51u] = { APP_MYNES_CORE_OPCODE_TEXT("EOR"), APP_MYNES_CORE_OPCODE_TEXT("indy"), 2u },
    [0x55u] = { APP_MYNES_CORE_OPCODE_TEXT("EOR"), APP_MYNES_CORE_OPCODE_TEXT("zpx"), 2u }, [0x56u] = { APP_MYNES_CORE_OPCODE_TEXT("LSR"), APP_MYNES_CORE_OPCODE_TEXT("zpx"), 2u },
    [0x58u] = { APP_MYNES_CORE_OPCODE_TEXT("CLI"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u }, [0x59u] = { APP_MYNES_CORE_OPCODE_TEXT("EOR"), APP_MYNES_CORE_OPCODE_TEXT("absy"), 3u },
    [0x5du] = { APP_MYNES_CORE_OPCODE_TEXT("EOR"), APP_MYNES_CORE_OPCODE_TEXT("absx"), 3u }, [0x5eu] = { APP_MYNES_CORE_OPCODE_TEXT("LSR"), APP_MYNES_CORE_OPCODE_TEXT("absx"), 3u },
    [0x60u] = { APP_MYNES_CORE_OPCODE_TEXT("RTS"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u }, [0x61u] = { APP_MYNES_CORE_OPCODE_TEXT("ADC"), APP_MYNES_CORE_OPCODE_TEXT("indx"), 2u },
    [0x65u] = { APP_MYNES_CORE_OPCODE_TEXT("ADC"), APP_MYNES_CORE_OPCODE_TEXT("zp"), 2u }, [0x66u] = { APP_MYNES_CORE_OPCODE_TEXT("ROR"), APP_MYNES_CORE_OPCODE_TEXT("zp"), 2u },
    [0x68u] = { APP_MYNES_CORE_OPCODE_TEXT("PLA"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u }, [0x69u] = { APP_MYNES_CORE_OPCODE_TEXT("ADC"), APP_MYNES_CORE_OPCODE_TEXT("imm"), 2u },
    [0x6au] = { APP_MYNES_CORE_OPCODE_TEXT("ROR"), APP_MYNES_CORE_OPCODE_TEXT("acc"), 1u }, [0x6cu] = { APP_MYNES_CORE_OPCODE_TEXT("JMP"), APP_MYNES_CORE_OPCODE_TEXT("ind"), 3u },
    [0x6du] = { APP_MYNES_CORE_OPCODE_TEXT("ADC"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u }, [0x6eu] = { APP_MYNES_CORE_OPCODE_TEXT("ROR"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u },
    [0x70u] = { APP_MYNES_CORE_OPCODE_TEXT("BVS"), APP_MYNES_CORE_OPCODE_TEXT("rel"), 2u }, [0x71u] = { APP_MYNES_CORE_OPCODE_TEXT("ADC"), APP_MYNES_CORE_OPCODE_TEXT("indy"), 2u },
    [0x75u] = { APP_MYNES_CORE_OPCODE_TEXT("ADC"), APP_MYNES_CORE_OPCODE_TEXT("zpx"), 2u }, [0x76u] = { APP_MYNES_CORE_OPCODE_TEXT("ROR"), APP_MYNES_CORE_OPCODE_TEXT("zpx"), 2u },
    [0x78u] = { APP_MYNES_CORE_OPCODE_TEXT("SEI"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u }, [0x79u] = { APP_MYNES_CORE_OPCODE_TEXT("ADC"), APP_MYNES_CORE_OPCODE_TEXT("absy"), 3u },
    [0x7du] = { APP_MYNES_CORE_OPCODE_TEXT("ADC"), APP_MYNES_CORE_OPCODE_TEXT("absx"), 3u }, [0x7eu] = { APP_MYNES_CORE_OPCODE_TEXT("ROR"), APP_MYNES_CORE_OPCODE_TEXT("absx"), 3u },
    [0x81u] = { APP_MYNES_CORE_OPCODE_TEXT("STA"), APP_MYNES_CORE_OPCODE_TEXT("indx"), 2u }, [0x84u] = { APP_MYNES_CORE_OPCODE_TEXT("STY"), APP_MYNES_CORE_OPCODE_TEXT("zp"), 2u },
    [0x85u] = { APP_MYNES_CORE_OPCODE_TEXT("STA"), APP_MYNES_CORE_OPCODE_TEXT("zp"), 2u }, [0x86u] = { APP_MYNES_CORE_OPCODE_TEXT("STX"), APP_MYNES_CORE_OPCODE_TEXT("zp"), 2u },
    [0x88u] = { APP_MYNES_CORE_OPCODE_TEXT("DEY"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u }, [0x8au] = { APP_MYNES_CORE_OPCODE_TEXT("TXA"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u },
    [0x8cu] = { APP_MYNES_CORE_OPCODE_TEXT("STY"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u }, [0x8du] = { APP_MYNES_CORE_OPCODE_TEXT("STA"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u },
    [0x8eu] = { APP_MYNES_CORE_OPCODE_TEXT("STX"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u }, [0x90u] = { APP_MYNES_CORE_OPCODE_TEXT("BCC"), APP_MYNES_CORE_OPCODE_TEXT("rel"), 2u },
    [0x91u] = { APP_MYNES_CORE_OPCODE_TEXT("STA"), APP_MYNES_CORE_OPCODE_TEXT("indy"), 2u }, [0x94u] = { APP_MYNES_CORE_OPCODE_TEXT("STY"), APP_MYNES_CORE_OPCODE_TEXT("zpx"), 2u },
    [0x95u] = { APP_MYNES_CORE_OPCODE_TEXT("STA"), APP_MYNES_CORE_OPCODE_TEXT("zpx"), 2u }, [0x96u] = { APP_MYNES_CORE_OPCODE_TEXT("STX"), APP_MYNES_CORE_OPCODE_TEXT("zpy"), 2u },
    [0x98u] = { APP_MYNES_CORE_OPCODE_TEXT("TYA"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u }, [0x99u] = { APP_MYNES_CORE_OPCODE_TEXT("STA"), APP_MYNES_CORE_OPCODE_TEXT("absy"), 3u },
    [0x9au] = { APP_MYNES_CORE_OPCODE_TEXT("TXS"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u }, [0x9du] = { APP_MYNES_CORE_OPCODE_TEXT("STA"), APP_MYNES_CORE_OPCODE_TEXT("absx"), 3u },
    [0xa0u] = { APP_MYNES_CORE_OPCODE_TEXT("LDY"), APP_MYNES_CORE_OPCODE_TEXT("imm"), 2u }, [0xa1u] = { APP_MYNES_CORE_OPCODE_TEXT("LDA"), APP_MYNES_CORE_OPCODE_TEXT("indx"), 2u },
    [0xa2u] = { APP_MYNES_CORE_OPCODE_TEXT("LDX"), APP_MYNES_CORE_OPCODE_TEXT("imm"), 2u }, [0xa4u] = { APP_MYNES_CORE_OPCODE_TEXT("LDY"), APP_MYNES_CORE_OPCODE_TEXT("zp"), 2u },
    [0xa5u] = { APP_MYNES_CORE_OPCODE_TEXT("LDA"), APP_MYNES_CORE_OPCODE_TEXT("zp"), 2u }, [0xa6u] = { APP_MYNES_CORE_OPCODE_TEXT("LDX"), APP_MYNES_CORE_OPCODE_TEXT("zp"), 2u },
    [0xa8u] = { APP_MYNES_CORE_OPCODE_TEXT("TAY"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u }, [0xa9u] = { APP_MYNES_CORE_OPCODE_TEXT("LDA"), APP_MYNES_CORE_OPCODE_TEXT("imm"), 2u },
    [0xaau] = { APP_MYNES_CORE_OPCODE_TEXT("TAX"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u }, [0xacu] = { APP_MYNES_CORE_OPCODE_TEXT("LDY"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u },
    [0xadu] = { APP_MYNES_CORE_OPCODE_TEXT("LDA"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u }, [0xaeu] = { APP_MYNES_CORE_OPCODE_TEXT("LDX"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u },
    [0xb0u] = { APP_MYNES_CORE_OPCODE_TEXT("BCS"), APP_MYNES_CORE_OPCODE_TEXT("rel"), 2u }, [0xb1u] = { APP_MYNES_CORE_OPCODE_TEXT("LDA"), APP_MYNES_CORE_OPCODE_TEXT("indy"), 2u },
    [0xb4u] = { APP_MYNES_CORE_OPCODE_TEXT("LDY"), APP_MYNES_CORE_OPCODE_TEXT("zpx"), 2u }, [0xb5u] = { APP_MYNES_CORE_OPCODE_TEXT("LDA"), APP_MYNES_CORE_OPCODE_TEXT("zpx"), 2u },
    [0xb6u] = { APP_MYNES_CORE_OPCODE_TEXT("LDX"), APP_MYNES_CORE_OPCODE_TEXT("zpy"), 2u }, [0xb8u] = { APP_MYNES_CORE_OPCODE_TEXT("CLV"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u },
    [0xb9u] = { APP_MYNES_CORE_OPCODE_TEXT("LDA"), APP_MYNES_CORE_OPCODE_TEXT("absy"), 3u }, [0xbau] = { APP_MYNES_CORE_OPCODE_TEXT("TSX"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u },
    [0xbcu] = { APP_MYNES_CORE_OPCODE_TEXT("LDY"), APP_MYNES_CORE_OPCODE_TEXT("absx"), 3u }, [0xbdu] = { APP_MYNES_CORE_OPCODE_TEXT("LDA"), APP_MYNES_CORE_OPCODE_TEXT("absx"), 3u },
    [0xbeu] = { APP_MYNES_CORE_OPCODE_TEXT("LDX"), APP_MYNES_CORE_OPCODE_TEXT("absy"), 3u }, [0xc0u] = { APP_MYNES_CORE_OPCODE_TEXT("CPY"), APP_MYNES_CORE_OPCODE_TEXT("imm"), 2u },
    [0xc1u] = { APP_MYNES_CORE_OPCODE_TEXT("CMP"), APP_MYNES_CORE_OPCODE_TEXT("indx"), 2u }, [0xc4u] = { APP_MYNES_CORE_OPCODE_TEXT("CPY"), APP_MYNES_CORE_OPCODE_TEXT("zp"), 2u },
    [0xc5u] = { APP_MYNES_CORE_OPCODE_TEXT("CMP"), APP_MYNES_CORE_OPCODE_TEXT("zp"), 2u }, [0xc6u] = { APP_MYNES_CORE_OPCODE_TEXT("DEC"), APP_MYNES_CORE_OPCODE_TEXT("zp"), 2u },
    [0xc8u] = { APP_MYNES_CORE_OPCODE_TEXT("INY"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u }, [0xc9u] = { APP_MYNES_CORE_OPCODE_TEXT("CMP"), APP_MYNES_CORE_OPCODE_TEXT("imm"), 2u },
    [0xcau] = { APP_MYNES_CORE_OPCODE_TEXT("DEX"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u }, [0xccu] = { APP_MYNES_CORE_OPCODE_TEXT("CPY"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u },
    [0xcdu] = { APP_MYNES_CORE_OPCODE_TEXT("CMP"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u }, [0xceu] = { APP_MYNES_CORE_OPCODE_TEXT("DEC"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u },
    [0xd0u] = { APP_MYNES_CORE_OPCODE_TEXT("BNE"), APP_MYNES_CORE_OPCODE_TEXT("rel"), 2u }, [0xd1u] = { APP_MYNES_CORE_OPCODE_TEXT("CMP"), APP_MYNES_CORE_OPCODE_TEXT("indy"), 2u },
    [0xd5u] = { APP_MYNES_CORE_OPCODE_TEXT("CMP"), APP_MYNES_CORE_OPCODE_TEXT("zpx"), 2u }, [0xd6u] = { APP_MYNES_CORE_OPCODE_TEXT("DEC"), APP_MYNES_CORE_OPCODE_TEXT("zpx"), 2u },
    [0xd8u] = { APP_MYNES_CORE_OPCODE_TEXT("CLD"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u }, [0xd9u] = { APP_MYNES_CORE_OPCODE_TEXT("CMP"), APP_MYNES_CORE_OPCODE_TEXT("absy"), 3u },
    [0xddu] = { APP_MYNES_CORE_OPCODE_TEXT("CMP"), APP_MYNES_CORE_OPCODE_TEXT("absx"), 3u }, [0xdeu] = { APP_MYNES_CORE_OPCODE_TEXT("DEC"), APP_MYNES_CORE_OPCODE_TEXT("absx"), 3u },
    [0xe0u] = { APP_MYNES_CORE_OPCODE_TEXT("CPX"), APP_MYNES_CORE_OPCODE_TEXT("imm"), 2u }, [0xe1u] = { APP_MYNES_CORE_OPCODE_TEXT("SBC"), APP_MYNES_CORE_OPCODE_TEXT("indx"), 2u },
    [0xe4u] = { APP_MYNES_CORE_OPCODE_TEXT("CPX"), APP_MYNES_CORE_OPCODE_TEXT("zp"), 2u }, [0xe5u] = { APP_MYNES_CORE_OPCODE_TEXT("SBC"), APP_MYNES_CORE_OPCODE_TEXT("zp"), 2u },
    [0xe6u] = { APP_MYNES_CORE_OPCODE_TEXT("INC"), APP_MYNES_CORE_OPCODE_TEXT("zp"), 2u }, [0xe8u] = { APP_MYNES_CORE_OPCODE_TEXT("INX"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u },
    [0xe9u] = { APP_MYNES_CORE_OPCODE_TEXT("SBC"), APP_MYNES_CORE_OPCODE_TEXT("imm"), 2u }, [0xeau] = { APP_MYNES_CORE_OPCODE_TEXT("NOP"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u },
    [0xecu] = { APP_MYNES_CORE_OPCODE_TEXT("CPX"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u }, [0xedu] = { APP_MYNES_CORE_OPCODE_TEXT("SBC"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u },
    [0xeeu] = { APP_MYNES_CORE_OPCODE_TEXT("INC"), APP_MYNES_CORE_OPCODE_TEXT("abs"), 3u }, [0xf0u] = { APP_MYNES_CORE_OPCODE_TEXT("BEQ"), APP_MYNES_CORE_OPCODE_TEXT("rel"), 2u },
    [0xf1u] = { APP_MYNES_CORE_OPCODE_TEXT("SBC"), APP_MYNES_CORE_OPCODE_TEXT("indy"), 2u }, [0xf5u] = { APP_MYNES_CORE_OPCODE_TEXT("SBC"), APP_MYNES_CORE_OPCODE_TEXT("zpx"), 2u },
    [0xf6u] = { APP_MYNES_CORE_OPCODE_TEXT("INC"), APP_MYNES_CORE_OPCODE_TEXT("zpx"), 2u }, [0xf8u] = { APP_MYNES_CORE_OPCODE_TEXT("SED"), APP_MYNES_CORE_OPCODE_TEXT("imp"), 1u },
    [0xf9u] = { APP_MYNES_CORE_OPCODE_TEXT("SBC"), APP_MYNES_CORE_OPCODE_TEXT("absy"), 3u }, [0xfdu] = { APP_MYNES_CORE_OPCODE_TEXT("SBC"), APP_MYNES_CORE_OPCODE_TEXT("absx"), 3u },
    [0xfeu] = { APP_MYNES_CORE_OPCODE_TEXT("INC"), APP_MYNES_CORE_OPCODE_TEXT("absx"), 3u }
};


static lib_bool app_mynes_core_opcode_text_equal(const lib_u8 *left, const char *right)
{
    while (*right != '\0') {
        if (*left != (lib_u8)*right) return LIB_FALSE;
        ++left;
        ++right;
    }
    return *left == 0u;
}

static app_mynes_core_opcode_address_mode app_mynes_core_opcode_mode_from_text(const lib_u8 *mode)
{
    if (app_mynes_core_opcode_text_equal(mode, "imp")) return APP_MYNES_CORE_OPCODE_ADDRESS_IMPLIED;
    if (app_mynes_core_opcode_text_equal(mode, "acc")) return APP_MYNES_CORE_OPCODE_ADDRESS_ACCUMULATOR;
    if (app_mynes_core_opcode_text_equal(mode, "imm")) return APP_MYNES_CORE_OPCODE_ADDRESS_IMMEDIATE;
    if (app_mynes_core_opcode_text_equal(mode, "zp")) return APP_MYNES_CORE_OPCODE_ADDRESS_ZERO_PAGE;
    if (app_mynes_core_opcode_text_equal(mode, "zpx")) return APP_MYNES_CORE_OPCODE_ADDRESS_ZERO_PAGE_X;
    if (app_mynes_core_opcode_text_equal(mode, "zpy")) return APP_MYNES_CORE_OPCODE_ADDRESS_ZERO_PAGE_Y;
    if (app_mynes_core_opcode_text_equal(mode, "abs")) return APP_MYNES_CORE_OPCODE_ADDRESS_ABSOLUTE;
    if (app_mynes_core_opcode_text_equal(mode, "absx")) return APP_MYNES_CORE_OPCODE_ADDRESS_ABSOLUTE_X;
    if (app_mynes_core_opcode_text_equal(mode, "absy")) return APP_MYNES_CORE_OPCODE_ADDRESS_ABSOLUTE_Y;
    if (app_mynes_core_opcode_text_equal(mode, "ind")) return APP_MYNES_CORE_OPCODE_ADDRESS_INDIRECT;
    if (app_mynes_core_opcode_text_equal(mode, "indx")) return APP_MYNES_CORE_OPCODE_ADDRESS_INDIRECT_X;
    if (app_mynes_core_opcode_text_equal(mode, "indy")) return APP_MYNES_CORE_OPCODE_ADDRESS_INDIRECT_Y;
    return APP_MYNES_CORE_OPCODE_ADDRESS_RELATIVE;
}

lib_bool app_mynes_core_opcode_describe(lib_u8 opcode, app_mynes_core_opcode_metadata *out_metadata)
{
    const app_mynes_core_opcode_info *info = &app_mynes_core_opcode_table[opcode];

    if (out_metadata == LIB_NULL || info->mnemonic == LIB_NULL) return LIB_FALSE;
    out_metadata->mnemonic[0] = (lib_u8)info->mnemonic[0];
    out_metadata->mnemonic[1] = (lib_u8)info->mnemonic[1];
    out_metadata->mnemonic[2] = (lib_u8)info->mnemonic[2];
    out_metadata->mnemonic[3] = '\0';
    out_metadata->mode = app_mynes_core_opcode_mode_from_text(info->mode);
    out_metadata->bytes = info->bytes;
    return LIB_TRUE;
}
