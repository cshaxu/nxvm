#ifndef IBMPC_HARDWARE_BOARD_BASE_BASE_HDC_WORDS_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_BASE_BASE_HDC_WORDS_INTERFACE_H

#include "ibmpc-hardware/board-base/hdc_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

lib_bool ibmpc_hardware_board_base_hdc_read_words(void *context, lib_u8 *destination, lib_u32 count);

#ifdef __cplusplus
}
#endif
#endif
