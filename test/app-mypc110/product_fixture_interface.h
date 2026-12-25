#ifndef APP_MYPC110_TEST_PRODUCT_FIXTURE_INTERFACE_H
#define APP_MYPC110_TEST_PRODUCT_FIXTURE_INTERFACE_H

#include "app-mypc110/pc110_plan_interface.h"

/* The fixture owns one binding for the lifetime of each test process. */
app_mypc110_product_context *app_mypc110_test_product_initialize(void);
const void *app_mypc110_test_card_pending(lib_u32 slot);
lib_bool app_mypc110_test_card_active(lib_u32 slot);
void app_mypc110_test_close_pending(void);
void app_mypc110_test_audio_native_delivery(void);

#endif
