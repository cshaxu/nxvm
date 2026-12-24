#ifndef NXVM_HARDWARE_CHIPS_HDC_HDC_WORDS_INTERFACE_H
#define NXVM_HARDWARE_CHIPS_HDC_HDC_WORDS_INTERFACE_H

#include "nxvm-hardware/chips/hdc/hdc_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

lib_bool nxvm_hardware_chips_hdc_read_words(nxvm_hardware_chips_hdc_device *hdc, lib_u8 *destination, lib_u32 count);

#ifdef __cplusplus
}
#endif
#endif
