#ifndef APP_MYNES_CORE_OPCODE_INTERFACE_H
#define APP_MYNES_CORE_OPCODE_INTERFACE_H

#include "lib/types/scalar_interface.h"

typedef enum app_mynes_core_opcode_address_mode {
    APP_MYNES_CORE_OPCODE_ADDRESS_IMPLIED,
    APP_MYNES_CORE_OPCODE_ADDRESS_ACCUMULATOR,
    APP_MYNES_CORE_OPCODE_ADDRESS_IMMEDIATE,
    APP_MYNES_CORE_OPCODE_ADDRESS_ZERO_PAGE,
    APP_MYNES_CORE_OPCODE_ADDRESS_ZERO_PAGE_X,
    APP_MYNES_CORE_OPCODE_ADDRESS_ZERO_PAGE_Y,
    APP_MYNES_CORE_OPCODE_ADDRESS_ABSOLUTE,
    APP_MYNES_CORE_OPCODE_ADDRESS_ABSOLUTE_X,
    APP_MYNES_CORE_OPCODE_ADDRESS_ABSOLUTE_Y,
    APP_MYNES_CORE_OPCODE_ADDRESS_INDIRECT,
    APP_MYNES_CORE_OPCODE_ADDRESS_INDIRECT_X,
    APP_MYNES_CORE_OPCODE_ADDRESS_INDIRECT_Y,
    APP_MYNES_CORE_OPCODE_ADDRESS_RELATIVE
} app_mynes_core_opcode_address_mode;

typedef struct app_mynes_core_opcode_metadata {
    lib_u8 mnemonic[4];
    app_mynes_core_opcode_address_mode mode;
    lib_u8 bytes;
} app_mynes_core_opcode_metadata;

lib_bool app_mynes_core_opcode_describe(lib_u8 opcode, app_mynes_core_opcode_metadata *out_metadata);

#endif
