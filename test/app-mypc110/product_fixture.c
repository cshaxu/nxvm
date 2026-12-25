#include "lib/types/file_interface.h"
#include "product_fixture_interface.h"
#include "app-mypc110/product_context.h"
#include "app-mypc110/pc110_audio.h"
#include "lib/types/test_interface.h"

static app_mypc110_product_context app_mypc110_test_product;

app_mypc110_product_context *app_mypc110_test_product_initialize(void)
{
    app_mypc110_product_cards_initialize(&app_mypc110_test_product.cards);
    return &app_mypc110_test_product;
}

const void *app_mypc110_test_card_pending(lib_u32 slot)
{
    return app_mypc110_test_product.cards.slot[slot].pending_common;
}

lib_bool app_mypc110_test_card_active(lib_u32 slot)
{
    return app_mypc110_test_product.cards.slot[slot].active_common != LIB_NULL;
}

void app_mypc110_test_close_pending(void)
{
    lib_test_assert(app_mypc110_product_cards_close_pending(&app_mypc110_test_product.cards) == LIB_STATUS_OK);
}

void app_mypc110_test_audio_native_delivery(void)
{
    app_mypc110_es488 device = {0};
    app_mypc110_audio audio;
    app_mypc110_opl2 opl2 = {0};
    lib_audio_pcm_progress progress = {0};
    device.samples[0] = 0x40u;
    device.sample_periods[0] = 3300u;
    device.sample_count = 1u;
    lib_test_assert(app_mypc110_audio_open(&audio, &device, &opl2) == LIB_STATUS_OK);
    if (audio.stream != LIB_NULL) {
        lib_test_assert(app_mypc110_audio_pump(&audio, 3300u) == LIB_STATUS_OK);
        lib_test_assert(lib_audio_pcm_stream_flush(audio.stream) == LIB_STATUS_OK);
        lib_test_assert(lib_audio_pcm_stream_progress(audio.stream, &progress) == LIB_STATUS_OK);
        lib_test_assert(progress.accepted_frames == 4u && progress.submitted_frames == 4u);
        lib_c_printf("PC110:AUDIO-NATIVE-SUBMISSION:OK\n");
    } else {
        lib_c_printf("PC110:AUDIO-NATIVE-SUBMISSION:UNAVAILABLE\n");
    }
    lib_test_assert(app_mypc110_audio_close(&audio) == LIB_STATUS_OK);
}
