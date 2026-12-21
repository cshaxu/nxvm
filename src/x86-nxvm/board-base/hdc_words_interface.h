#ifndef X86_NXVM_BOARD_BASE_HDC_WORDS_INTERFACE_H
#define X86_NXVM_BOARD_BASE_HDC_WORDS_INTERFACE_H

#include "x86-nxvm/board-base/hdc_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

lib_bool x86_nxvm_board_hdc_read_words(void *context, lib_u8 *destination, lib_u32 count);

#ifdef __cplusplus
}
#endif
#endif
