#ifndef DLL_NES_CORE_OPCODE_INTERFACE_H
#define DLL_NES_CORE_OPCODE_INTERFACE_H

#include "lib/types/scalar_interface.h"

typedef enum dll_nes_core_opcode_address_mode {
    DLL_NES_CORE_OPCODE_ADDRESS_IMPLIED,
    DLL_NES_CORE_OPCODE_ADDRESS_ACCUMULATOR,
    DLL_NES_CORE_OPCODE_ADDRESS_IMMEDIATE,
    DLL_NES_CORE_OPCODE_ADDRESS_ZERO_PAGE,
    DLL_NES_CORE_OPCODE_ADDRESS_ZERO_PAGE_X,
    DLL_NES_CORE_OPCODE_ADDRESS_ZERO_PAGE_Y,
    DLL_NES_CORE_OPCODE_ADDRESS_ABSOLUTE,
    DLL_NES_CORE_OPCODE_ADDRESS_ABSOLUTE_X,
    DLL_NES_CORE_OPCODE_ADDRESS_ABSOLUTE_Y,
    DLL_NES_CORE_OPCODE_ADDRESS_INDIRECT,
    DLL_NES_CORE_OPCODE_ADDRESS_INDIRECT_X,
    DLL_NES_CORE_OPCODE_ADDRESS_INDIRECT_Y,
    DLL_NES_CORE_OPCODE_ADDRESS_RELATIVE
} dll_nes_core_opcode_address_mode;

typedef struct dll_nes_core_opcode_metadata {
    lib_u8 mnemonic[4];
    dll_nes_core_opcode_address_mode mode;
    lib_u8 bytes;
} dll_nes_core_opcode_metadata;

lib_bool dll_nes_core_opcode_describe(lib_u8 opcode, dll_nes_core_opcode_metadata *out_metadata);

#endif
