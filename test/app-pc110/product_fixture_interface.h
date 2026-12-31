#ifndef APP_PC110_TEST_PRODUCT_FIXTURE_INTERFACE_H
#define APP_PC110_TEST_PRODUCT_FIXTURE_INTERFACE_H

#include "app-pc110/pc110_plan_interface.h"

/* The fixture owns one binding for the lifetime of each test process. */
app_pc110_product_context *app_pc110_test_product_initialize(void);
const void *app_pc110_test_card_pending(lib_u32 slot);
lib_bool app_pc110_test_card_active(lib_u32 slot);
void app_pc110_test_close_pending(void);
void app_pc110_test_audio_native_delivery(void);

#endif
