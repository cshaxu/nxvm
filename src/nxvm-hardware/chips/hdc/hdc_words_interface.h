#ifndef NXVM_CHIPS_HDC_HDC_WORDS_INTERFACE_H
#define NXVM_CHIPS_HDC_HDC_WORDS_INTERFACE_H

#include "nxvm-hardware/chips/hdc/hdc_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

lib_bool x86_hdc_read_words(x86_hdc *hdc, lib_u8 *destination, lib_u32 count);

#ifdef __cplusplus
}
#endif
#endif
