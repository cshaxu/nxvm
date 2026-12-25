#ifndef MYPC110_PRODUCT_FIXTURE_INTERFACE_H
#define MYPC110_PRODUCT_FIXTURE_INTERFACE_H

#include "app-mypc110/pc110_plan_interface.h"

/* The fixture owns one binding for the lifetime of each test process. */
app_mypc110_product_context *test_product_initialize(void);
const void *test_card_pending(lib_u32 slot);
lib_bool test_card_active(lib_u32 slot);
void test_close_pending(void);
void test_audio_native_delivery(void);

#endif
