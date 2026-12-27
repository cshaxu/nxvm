#include "lib/types/test_interface.h"
#include "../../kvm/fixtures/window_frame_interface.h"
#include "../../kvm/window/retirement_interface.h"

int main(void)
{
    kvm_base_frame_exchange *frames;
    lib_test_assert(kvm_base_frame_exchange_create(sizeof(kvm_types_window_frame_storage),
        kvm_base_window_frame_retire, &frames) == LIB_STATUS_OK);
    static kvm_types_window_frame_storage frame;
    for (lib_i32 scenario = 0; scenario != 24; ++scenario) {
        kvm_window *window = kvm_window_test_start(scenario, frames);
        if (!window) continue;
        lib_test_assert(kvm_base_window_frame_prepare_text(&frame, 80u, 50u, 80u, LIB_TRUE) == LIB_STATUS_OK); frame.data.text->text_columns = 80u; frame.data.text->text_rows = 25u;
        frame.data.text->cursor_mode=KVM_TYPES_CURSOR_HOST; frame.data.text->font_height=16; frame.data.text->cursor[0] = (kvm_types_text_cursor_span){ 14, 2u };
        lib_test_assert(kvm_fixtures_test_window_frame(window, frames, &frame.frame) == LIB_STATUS_OK);
        kvm_window_test_retire(window);
        lib_test_assert(kvm_fixtures_test_window_frame(window, frames, &frame.frame) == LIB_STATUS_INVALID_STATE);
        lib_test_assert(kvm_window_destroy(window)==
            (scenario==21 ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK));
        kvm_window_test_closed();
    }
    kvm_window_test_delayed_destroy();
    kvm_window_test_text_raster();
    kvm_base_frame_exchange_destroy(frames);
    kvm_base_window_frame_release(&frame);
    return 0;
}
