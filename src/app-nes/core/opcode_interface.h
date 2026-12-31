#ifndef APP_NES_CORE_OPCODE_INTERFACE_H
#define APP_NES_CORE_OPCODE_INTERFACE_H

#include "lib/types/scalar_interface.h"

typedef enum app_nes_core_opcode_address_mode {
    APP_NES_CORE_OPCODE_ADDRESS_IMPLIED,
    APP_NES_CORE_OPCODE_ADDRESS_ACCUMULATOR,
    APP_NES_CORE_OPCODE_ADDRESS_IMMEDIATE,
    APP_NES_CORE_OPCODE_ADDRESS_ZERO_PAGE,
    APP_NES_CORE_OPCODE_ADDRESS_ZERO_PAGE_X,
    APP_NES_CORE_OPCODE_ADDRESS_ZERO_PAGE_Y,
    APP_NES_CORE_OPCODE_ADDRESS_ABSOLUTE,
    APP_NES_CORE_OPCODE_ADDRESS_ABSOLUTE_X,
    APP_NES_CORE_OPCODE_ADDRESS_ABSOLUTE_Y,
    APP_NES_CORE_OPCODE_ADDRESS_INDIRECT,
    APP_NES_CORE_OPCODE_ADDRESS_INDIRECT_X,
    APP_NES_CORE_OPCODE_ADDRESS_INDIRECT_Y,
    APP_NES_CORE_OPCODE_ADDRESS_RELATIVE
} app_nes_core_opcode_address_mode;

typedef struct app_nes_core_opcode_metadata {
    lib_u8 mnemonic[4];
    app_nes_core_opcode_address_mode mode;
    lib_u8 bytes;
} app_nes_core_opcode_metadata;

lib_bool app_nes_core_opcode_describe(lib_u8 opcode, app_nes_core_opcode_metadata *out_metadata);

#endif
