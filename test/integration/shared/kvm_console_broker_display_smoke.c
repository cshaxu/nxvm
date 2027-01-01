#include "../../../tools/test-launcher/private_console_interface.h"
#include "lib/types/test_interface.h"
#include "kvm/console/console_interface.h"
#include "../../lib/console-broker/display_interface.h"

static lib_bool shared_integration_test_restore_input(void *context, const kvm_types_input_event *event)
{
    lib_u32 *count = context;
    if (event->type == KVM_TYPES_EVENT_KEY) {
        lib_test_assert(*count < 2 && event->data.key.repeat_count == 3 &&
            event->data.key.key == ' ' && !event->data.key.scalar &&
            event->data.key.utf16 == (*count ? 0x3000 : 0x20));
        ++*count;
    }
    return LIB_TRUE;
}

static void shared_integration_test_restore_failure(void *context, lib_u64 source, lib_status status)
{ (void)context; (void)source; (void)status; lib_test_assert(0); }

int main(int argc, char **argv)
{
    if (!test_private_console(argc, argv)) return 125;
    lib_console *cooked;
    kvm_console *console;
    kvm_base_frame_exchange *frames;
    lib_u32 records = 0;
    kvm_console_options options = {0};
    kvm_base_component_delivery callbacks = {
        .input_sink = shared_integration_test_restore_input, .input_context = &records, .failure_sink = shared_integration_test_restore_failure
    };
    lib_test_assert(lib_console_create(&cooked) == LIB_STATUS_OK);
    lib_console_broker *broker = lib_console_broker_test_display_monitor(cooked);
    lib_test_assert(kvm_console_create(&options, &callbacks, &console) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_frame_exchange_create(sizeof(kvm_types_text_frame),
        kvm_base_console_frame_retire, &frames) == LIB_STATUS_OK);
    kvm_types_text_frame *frame = kvm_base_frame_exchange_writer(frames);
    lib_test_assert(kvm_base_console_frame_prepare(frame, 80u, 25u, 80u, LIB_TRUE) == LIB_STATUS_OK);
    frame->cursor_mode=KVM_TYPES_CURSOR_HOST;
    frame->cursor_column=7; frame->cursor_row=8;
    frame->cursor[0] = (kvm_types_text_cursor_span){ 14, 2u };
    for (lib_u32 i=0;i<256u;++i) frame->font->characters.primary[i]=(lib_u16)i;
    for (lib_u32 i=0;i<2000u;++i) {
        frame->cells[i] = kvm_base_text_glyph('A' + i % 26u, 0x1eu);
    }
    lib_test_assert(kvm_base_console_frame_commit(frames) == LIB_STATUS_OK);
    lib_console *raw=kvm_console_get_console(console);
    lib_test_assert(lib_console_broker_replace(broker,cooked,raw,LIB_CONSOLE_RAW_EVENTS)==LIB_STATUS_OK);
    lib_console_broker_test_display_key(broker, 0x20);
    lib_console_broker_test_display_key(broker, 0x3000);
    lib_test_assert(records == 2);
    lib_test_assert(kvm_console_publish_frame(console,frames)==LIB_STATUS_OK);
    for (lib_u32 round=0;round<3u;++round) {
        lib_console_broker_test_display_frame(broker);
        lib_test_assert(lib_console_broker_replace(broker,raw,cooked,LIB_CONSOLE_COOKED_LINES)==LIB_STATUS_OK);
        lib_console_broker_test_display_restored();
        if (round!=2u)
            lib_test_assert(lib_console_broker_replace(broker,cooked,raw,LIB_CONSOLE_RAW_EVENTS)==LIB_STATUS_OK);
        /* No producer commit or notification after the first publication. */
    }
    lib_test_assert(lib_console_broker_destroy(broker)==LIB_STATUS_OK);
    lib_test_assert(kvm_console_destroy(console)==LIB_STATUS_OK);
    kvm_base_frame_exchange_destroy(frames);
    lib_console_release(cooked);
    lib_console_test_display_shutdown();
    return 0;
}
