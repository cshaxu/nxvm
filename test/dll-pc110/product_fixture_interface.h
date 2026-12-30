#ifndef DLL_PC110_TEST_PRODUCT_FIXTURE_INTERFACE_H
#define DLL_PC110_TEST_PRODUCT_FIXTURE_INTERFACE_H

#include "dll-pc110/pc110_plan_interface.h"

/* The fixture owns one binding for the lifetime of each test process. */
dll_pc110_product_context *dll_pc110_test_product_initialize(void);
const void *dll_pc110_test_card_pending(lib_u32 slot);
lib_bool dll_pc110_test_card_active(lib_u32 slot);
void dll_pc110_test_close_pending(void);
void dll_pc110_test_audio_native_delivery(void);

#endif
