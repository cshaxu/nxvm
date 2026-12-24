#ifndef NXVM_HARDWARE_BOARD_BASE_FDC_OBSERVATION_INTERFACE_H
#define NXVM_HARDWARE_BOARD_BASE_FDC_OBSERVATION_INTERFACE_H
#include "lib/types/scalar_interface.h"


typedef struct nxvm_hardware_board_base_fdc_terminal_observation {
    lib_u64 sequence;
    lib_u8 command;
    lib_u8 drive;
    lib_u8 result[7];
    lib_u8 successful;
} nxvm_hardware_board_base_fdc_terminal_observation;

typedef void (*nxvm_hardware_board_base_fdc_terminal_observation_callback)(void *context,
    const nxvm_hardware_board_base_fdc_terminal_observation *observation);

typedef struct nxvm_hardware_board_base_fdc_terminal_observation_provider {
    nxvm_hardware_board_base_fdc_terminal_observation_callback callback;
    void *context;
} nxvm_hardware_board_base_fdc_terminal_observation_provider;

#endif