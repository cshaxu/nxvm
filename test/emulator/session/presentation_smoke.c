#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "kvm/base/publisher_interface.h"
#include "emulator/session/presentation_interface.h"
#include "lib/console-broker/console_interface.h"
#include "lib/base/sync_interface.h"
#include "../../lib/console/probe_interface.h"
#include "../../lib/types/allocation_interface.h"
#include "../../kvm/session/probe_interface.h"
#include "emulator/session/presentation.c"

static lib_u32 emulator_session_test_received, emulator_session_test_received_run;
static lib_bool emulator_session_test_capture_event;
static emulator_session_presentation_event emulator_session_test_captured_event;
static kvm_types_text_frame emulator_session_test_last_console;
static kvm_base_publisher emulator_session_test_publisher;
static void emulator_session_test_validate_window_frame(void *opaque, const void *value)
{
    const kvm_types_window_frame *frame = value;
    lib_bool *valid = opaque;
    *valid = frame->text != LIB_NULL || frame->graphics != LIB_NULL;
}
static void emulator_session_test_copy_console_frame(void *opaque, const void *value)
{
    kvm_types_text_frame *destination = opaque;
    const kvm_types_text_frame *frame = value;
    lib_test_assert(kvm_base_text_frame_validate(frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_console_frame_prepare(destination, frame->text_columns,
        frame->text_rows, frame->stride, frame->font != LIB_NULL) == LIB_STATUS_OK);
    kvm_types_text_cell *cells = destination->cells;
    lib_size capacity = destination->capacity;
    kvm_types_text_font *font = destination->font;
    *destination = *frame;
    destination->font = font;
    destination->cells = cells;
    destination->capacity = capacity;
    if (frame->font) *font = *frame->font;
    lib_memory_copy(cells, frame->cells, capacity * sizeof(*cells));
}
static lib_bool emulator_session_test_receive(void *context, const emulator_session_presentation_event *event)
{
    (void)context;
    if (event->kind != EMULATOR_SESSION_PRESENTATION_EVENT_KVM_INPUT &&
        event->kind != EMULATOR_SESSION_PRESENTATION_EVENT_KVM_DELIVERY_FAILED)
        lib_test_assert(event->run_generation == 0u);
    else lib_test_assert(event->run_generation == 11u || event->run_generation == 12u ||
        event->run_generation == LIB_UINT32_MAX);
    if (emulator_session_test_capture_event) emulator_session_test_captured_event = *event;
    emulator_session_test_received_run = event->run_generation;
    ++emulator_session_test_received;
    return LIB_TRUE;
}
static void emulator_session_test_input_worker(void *context, const lib_base_sync_task *task)
{
    const kvm_base_component_delivery *options = context;
    kvm_types_input_event input = { 0 };
    (void)task;
    input.origin.source = options == &kvm_console_test_delivery ? KVM_TYPES_INPUT_CONSOLE : KVM_TYPES_INPUT_WINDOW;
    input.type = KVM_TYPES_EVENT_KEY;
    for (lib_u32 i = 0u; i < 10000u; ++i)
        lib_test_assert(options->input_sink(options->input_context, &input));
    options->failure_sink(options->failure_context, 1u, LIB_STATUS_IO_ERROR);
}

static void emulator_session_test_check_destroy(const emulator_session_presentation_options *options, lib_u32 failure, lib_bool raw)
{
    emulator_session_presentation *presentation;
    lib_test_assert(emulator_session_presentation_create(options, emulator_session_test_receive, LIB_NULL, &presentation) == LIB_STATUS_OK);
    emulator_session_presentation_set_run_generation(presentation, 11u);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_CREATE_WINDOW,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_CREATE_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    if (raw) lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_ATTACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_size live = lib_types_test_live();
    lib_u32 brokers = lib_console_test_probe.destroys;
    lib_u32 windows = kvm_window_test_probe.joined, consoles = kvm_console_test_joined;
    if (failure == 1u) lib_console_test_probe.destroy_status = LIB_STATUS_IO_ERROR;
    if (failure == 2u) kvm_window_test_probe.join_status = LIB_STATUS_IO_ERROR;
    if (failure == 3u) kvm_console_test_join_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(emulator_session_presentation_destroy(presentation) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_types_test_live() + 1u == live && lib_console_test_probe.destroys == brokers + 1u);
    lib_test_assert(kvm_window_test_probe.joined == windows + 1u && kvm_console_test_joined == consoles + 1u);
    lib_console_test_probe.destroy_status = kvm_window_test_probe.join_status = kvm_console_test_join_status = LIB_STATUS_OK;
}

static lib_status emulator_session_test_fill(void *context, kvm_types_window_frame_storage *storage, lib_bool *out_produced)
{
    *out_produced = kvm_base_window_frame_copy(storage, context);
    return *out_produced ? LIB_STATUS_OK : LIB_STATUS_NO_MEMORY;
}

static lib_status emulator_session_test_publish_ui(emulator_session_presentation *presentation, const kvm_types_window_frame *frame,
    const kvm_types_console_character_map *characters, lib_u32 sequence,
    lib_bool window, lib_bool console)
{
    kvm_types_frame_output output = kvm_base_publisher_output(&emulator_session_test_publisher);
    const kvm_types_window_frame *published;
    if (frame->text) frame->text->font->characters = *characters;
    emulator_session_test_publisher.published_frame_sequence = sequence - 1u;
    lib_test_assert(output.capture(output.context, 11u, emulator_session_test_fill, (void *)frame, &published) == LIB_STATUS_OK);
    lib_u32 wc = kvm_window_test_probe.frames, cc = kvm_console_test_frames;
    lib_status status = emulator_session_presentation_publish_frame(presentation, frame->graphics != LIB_NULL, sequence,
        window, console);
    if (wc != kvm_window_test_probe.frames) {
        lib_bool valid = LIB_FALSE;
        lib_test_assert(kvm_base_frame_exchange_observe_latest(emulator_session_test_publisher.frames,
            emulator_session_test_validate_window_frame, &valid) && valid);
    }
    if (cc != kvm_console_test_frames)
        lib_test_assert(kvm_base_frame_exchange_observe_latest(emulator_session_test_publisher.console_frames,
            emulator_session_test_copy_console_frame, &emulator_session_test_last_console));
    return status;
}

static void emulator_session_test_check_initial_fullscreen_failure(emulator_session_presentation_options *options)
{
    emulator_session_presentation *presentation;
    options->kvm.display = KVM_TYPES_SESSION_WINDOW;
    options->kvm.window.full_screen = LIB_TRUE;
    lib_test_assert(emulator_session_presentation_create(options, emulator_session_test_receive, LIB_NULL, &presentation) == LIB_STATUS_OK);
    lib_test_assert(*kvm_session_get_selection(presentation->kvm) == KVM_TYPES_SESSION_WINDOW);
    emulator_session_presentation_set_run_generation(presentation, 11u);
    lib_u32 prior = emulator_session_test_received, destroyed = kvm_window_test_probe.joined;
    emulator_session_test_capture_event = LIB_TRUE;
    kvm_window_test_probe.start_status = LIB_STATUS_IO_ERROR;
    lib_u32 requests = kvm_window_test_probe.toggles;
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_CREATE_WINDOW,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_IO_ERROR);
    lib_test_assert(kvm_window_test_probe.fullscreen);
    lib_test_assert(kvm_window_test_probe.toggles == requests);
    lib_test_assert(emulator_session_test_received == prior + 1u);
    lib_test_assert(emulator_session_test_captured_event.kind == EMULATOR_SESSION_PRESENTATION_EVENT_KVM_INPUT);
    lib_test_assert(emulator_session_test_captured_event.run_generation == 11u);
    lib_test_assert(emulator_session_test_captured_event.value.kvm.origin.identity == kvm_window_test_probe.identity);
    kvm_window_test_probe.start_status = LIB_STATUS_OK;
    lib_test_assert(emulator_session_presentation_destroy(presentation) == LIB_STATUS_OK && kvm_window_test_probe.joined == destroyed);
}

static void emulator_session_test_check_monitor(emulator_session_presentation *presentation)
{
    emulator_session_test_capture_event = LIB_TRUE;
    lib_console_event incoming = { .kind = LIB_CONSOLE_EVENT_COOKED_LINE };
    incoming.value.line.length = 3u;
    lib_memory_copy(incoming.value.line.text, "abc", 4u);
    for (lib_u32 rejected = 0u; rejected < 2u; ++rejected) {
        incoming.kind = rejected ? LIB_CONSOLE_EVENT_REJECTED_LINE : LIB_CONSOLE_EVENT_COOKED_LINE;
        lib_console_test_send(incoming);
        lib_test_assert(emulator_session_test_captured_event.kind == EMULATOR_SESSION_PRESENTATION_EVENT_MONITOR_LINE &&
            emulator_session_test_captured_event.monitor_line_rejected == rejected && emulator_session_test_captured_event.value.line.length == 3u &&
            lib_text_compare(emulator_session_test_captured_event.value.line.text, "abc") == 0);
    }
    lib_u32 before_raw = emulator_session_test_received;
    incoming.kind = LIB_CONSOLE_EVENT_RAW_KEY;
    lib_console_test_send(incoming);
    lib_test_assert(emulator_session_test_received == before_raw);
    incoming.kind = LIB_CONSOLE_EVENT_IO_FAILURE;
    lib_console_test_send(incoming);
    lib_test_assert(emulator_session_test_captured_event.kind == EMULATOR_SESSION_PRESENTATION_EVENT_CONSOLE_FAILED);
    emulator_session_test_capture_event = LIB_FALSE;
    lib_bool line_completed = LIB_TRUE;
    lib_test_assert(emulator_session_presentation_write_monitor(LIB_NULL, "hello") == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(emulator_session_presentation_write_monitor(presentation, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(emulator_session_presentation_write_monitor(presentation, "hello") == LIB_STATUS_OK);
    lib_test_assert(lib_text_compare(lib_console_test_probe.text, "hello") == 0);
    lib_test_assert(emulator_session_presentation_request_monitor_line(LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(emulator_session_presentation_cancel_monitor_line(LIB_NULL, &line_completed) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(emulator_session_presentation_request_monitor_line(presentation) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_presentation_cancel_monitor_line(presentation, &line_completed) == LIB_STATUS_OK && !line_completed);
    lib_test_assert(emulator_session_presentation_cancel_monitor_line(presentation, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
}

static void emulator_session_test_check_input_handoff(emulator_session_presentation *presentation)
{
    lib_base_sync_task *worker;
    lib_test_assert(kvm_window_test_probe.delivery.input_sink == kvm_console_test_delivery.input_sink &&
        kvm_window_test_probe.delivery.input_context == kvm_console_test_delivery.input_context);
    /* Real concurrent callback/control access uses the one existing atomic. */
    for (lib_i32 source = 0; source < 2; ++source) {
        kvm_base_component_delivery *component = source ? &kvm_console_test_delivery :
            &kvm_window_test_probe.delivery;
        lib_u32 prior = emulator_session_test_received;
        lib_test_assert(lib_base_sync_task_create(emulator_session_test_input_worker, component, &worker) == LIB_STATUS_OK);
        for (lib_u32 i = 0u; i < 10000u; ++i) emulator_session_presentation_set_run_generation(presentation, 11u + i % 2u);
        lib_base_sync_task_destroy(worker);
        lib_test_assert(emulator_session_test_received == prior + 10001u);
    }
    emulator_session_presentation_set_run_generation(presentation, 12u);
    emulator_session_test_input_worker(&kvm_window_test_probe.delivery, LIB_NULL);
    lib_test_assert(emulator_session_test_received_run == 12u);
    emulator_session_presentation_set_run_generation(presentation, LIB_UINT32_MAX);
    emulator_session_test_input_worker(&kvm_window_test_probe.delivery, LIB_NULL);
    lib_test_assert(emulator_session_test_received_run == LIB_UINT32_MAX);
    {
        kvm_types_input_event input = { 0 };
        emulator_session_test_capture_event = LIB_TRUE;
        lib_u32 prior = emulator_session_test_received;
        input.type = KVM_TYPES_EVENT_MOUSE;
        input.origin.source = KVM_TYPES_INPUT_CONSOLE;
        lib_test_assert(kvm_console_test_delivery.input_sink(kvm_console_test_delivery.input_context,
            &input));
        lib_test_assert(emulator_session_test_received == prior + 1u && emulator_session_test_captured_event.value.kvm.origin.source == KVM_TYPES_INPUT_CONSOLE);
        input.origin.source = KVM_TYPES_INPUT_WINDOW;
        lib_test_assert(kvm_window_test_probe.delivery.input_sink(
            kvm_window_test_probe.delivery.input_context, &input));
        lib_test_assert(emulator_session_test_received == prior + 2u && emulator_session_test_captured_event.value.kvm.origin.source == KVM_TYPES_INPUT_WINDOW);
        input.origin.source = KVM_TYPES_INPUT_CONSOLE;
        input.type = KVM_TYPES_EVENT_KEY;
        lib_test_assert(kvm_console_test_delivery.input_sink(kvm_console_test_delivery.input_context,
            &input));
        lib_test_assert(emulator_session_test_received == prior + 3u);
        input.type = KVM_TYPES_EVENT_HOTKEY;
        lib_test_assert(kvm_console_test_delivery.input_sink(kvm_console_test_delivery.input_context,
            &input));
        lib_test_assert(emulator_session_test_received == prior + 4u);
        lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_DESTROY_WINDOW,
            EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
        lib_test_assert(emulator_session_test_received == prior + 6u /* source retired and window destroyed */);
        input.type = KVM_TYPES_EVENT_MOUSE;
        lib_test_assert(kvm_console_test_delivery.input_sink(kvm_console_test_delivery.input_context,
            &input));
        lib_test_assert(emulator_session_test_received == prior + 7u);
    }
}

int main(void)
{
    emulator_session_presentation *presentation = LIB_NULL;
    emulator_session_presentation_options options = { 0 };
    static kvm_types_window_frame_storage frame;
    kvm_types_console_character_map characters = { 0 };
    lib_u32 sequence;
    lib_test_assert(kvm_base_publisher_initialize(&emulator_session_test_publisher) == LIB_STATUS_OK);
    options.publisher = &emulator_session_test_publisher;
    lib_test_assert(emulator_session_presentation_create(LIB_NULL, emulator_session_test_receive, LIB_NULL, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    presentation = (emulator_session_presentation *)&options;
    lib_test_assert(emulator_session_presentation_create(LIB_NULL, emulator_session_test_receive, LIB_NULL, &presentation)
        == LIB_STATUS_INVALID_ARGUMENT && presentation == LIB_NULL);
    presentation = (emulator_session_presentation *)&options;
    lib_test_assert(emulator_session_presentation_create(&options, emulator_session_test_receive, LIB_NULL, &presentation)
        == LIB_STATUS_INVALID_ARGUMENT && presentation == LIB_NULL);
    options.running_window_title = "running";
    options.paused_window_title = "paused";
    options.kvm.window.component.hotkeys.count = options.kvm.console.hotkeys.count = 1u;
    options.kvm.window.component.hotkeys.entries[0].key = 'W';
    options.kvm.console.hotkeys.entries[0].key = 'C';
    options.kvm.window.keep_mouse_capture_on_unfocus = LIB_TRUE;
    options.kvm.window.full_screen = LIB_TRUE;
    options.kvm.window.content_policy = KVM_TYPES_WINDOW_CONTENT_ADAPTIVE;
    options.graphics_console_status_text = "Window active\n\nHotkeys\n\n";
    lib_test_assert(emulator_session_presentation_create(&options, LIB_NULL, LIB_NULL, &presentation)
        == LIB_STATUS_INVALID_ARGUMENT && presentation == LIB_NULL);
    for (lib_u32 failure = 1u; failure <= 3u; ++failure) {
        lib_types_test_memory.fail = failure == 1u;
        if (failure == 2u) lib_console_test_fail_next_create();
        if (failure == 3u) lib_console_test_probe.create_status = LIB_STATUS_IO_ERROR;
        presentation = (emulator_session_presentation *)&options;
        lib_test_assert(emulator_session_presentation_create(&options, emulator_session_test_receive, LIB_NULL, &presentation) ==
            (failure == 1u ? LIB_STATUS_NO_MEMORY : LIB_STATUS_IO_ERROR));
        lib_test_assert(!presentation && !lib_types_test_live());
        lib_console_test_probe.create_status = LIB_STATUS_OK;
    }
    kvm_window_test_probe.emit_on_start = LIB_TRUE;
    lib_test_assert(emulator_session_presentation_create(&options, emulator_session_test_receive, LIB_NULL, &presentation) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_publisher.console_status_source == emulator_session_presentation_produce_console_status);
    lib_test_assert(emulator_session_test_publisher.console_status_context == presentation && emulator_session_test_publisher.fixed_console_status);
    emulator_session_test_check_monitor(presentation);
    emulator_session_presentation_set_run_generation(presentation, 11u);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_CREATE_WINDOW,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_test_probe.key == 'W');
    lib_test_assert(!kvm_window_test_probe.initial_frozen && kvm_window_test_probe.unfreezes == 0u);
    lib_test_assert(kvm_window_test_probe.keep_mouse_capture_on_unfocus);
    lib_test_assert(emulator_session_presentation_set_state(presentation, EMULATOR_SESSION_MACHINE_PAUSED) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_presentation_set_state(presentation, EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_test_probe.freezes == 1u && kvm_window_test_probe.unfreezes == 1u);
    kvm_window_test_probe.join_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_DESTROY_WINDOW,
        EMULATOR_SESSION_MACHINE_PAUSED) == LIB_STATUS_IO_ERROR && kvm_window_test_probe.joined != 0u);
    kvm_window_test_probe.join_status = LIB_STATUS_OK;
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_CREATE_WINDOW,
        EMULATOR_SESSION_MACHINE_PAUSED) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_test_probe.toggles == 0u);
    lib_test_assert(kvm_window_test_probe.fullscreen);
    lib_test_assert(kvm_window_test_probe.initial_frozen && kvm_window_test_probe.unfreezes == 1u);
    lib_test_assert(kvm_window_test_probe.keep_mouse_capture_on_unfocus);
    lib_test_assert(emulator_session_presentation_set_state(presentation, EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_test_probe.unfreezes == 2u);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_CREATE_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_test_key == 'C');
    lib_test_assert(kvm_base_window_frame_prepare_graphics(&frame, 1u, 1u, 1u) == LIB_STATUS_OK);
    sequence = 1u;
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 0) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_test_frames == 0u);
    lib_test_assert(kvm_window_test_probe.frames == 1u);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_ATTACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_presentation_write_monitor(presentation, "inactive") == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_text_compare(lib_console_test_probe.text, "hello") == 0);
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_test_frames == 1u);
    lib_test_assert(kvm_window_test_probe.frames == 1u);
    lib_test_assert(emulator_session_test_last_console.text_columns == 80u);
    lib_test_assert(emulator_session_test_last_console.text_rows == 25u);
    lib_test_assert(emulator_session_test_last_console.text_palette[7] == 0xc0c0c0u &&
        emulator_session_test_last_console.text_palette[0] == 0u);
    for (lib_u32 i = 0; i < 13u; ++i)
        lib_test_assert((lib_u8)kvm_base_text_symbol(emulator_session_test_last_console.cells[i]) == "Window active"[i]);
    for (lib_u32 i = 0; i < 7u; ++i)
        lib_test_assert((lib_u8)kvm_base_text_symbol(emulator_session_test_last_console.cells[80u * 2u + i]) == "Hotkeys"[i]);
    for (lib_size i = 0; i < emulator_session_test_last_console.capacity; ++i) {
        lib_test_assert(kvm_base_text_attribute(emulator_session_test_last_console.cells[i]) == 7u);
        lib_test_assert(kvm_base_text_width(emulator_session_test_last_console.cells[i]) == KVM_TYPES_TEXT_NARROW);
    }
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_test_frames == 1u);
    lib_test_assert(kvm_window_test_probe.frames == 1u);
    sequence = 2u;
    /* Window advances, but its fixed Console explanation is unchanged. */
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_test_frames == 1u);
    lib_test_assert(kvm_window_test_probe.frames == 2u);
    sequence = 3u;
    lib_test_assert(kvm_base_window_frame_prepare_text(&frame, 80u, 50u, 80u, LIB_TRUE) == LIB_STATUS_OK);
    frame.data.text->text_columns = 80u; frame.data.text->text_rows = 50u;
    frame.data.text->cells[3999] = kvm_base_text_glyph('Z', 0);
    characters.primary['T'] = 0x263au;
    characters.secondary['T'] = 0x2665u;
    frame.data.text->cells[0] = kvm_base_text_glyph('T', 0);
    kvm_console_test_block(LIB_TRUE);
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(!presentation->console_text_active);
    kvm_console_test_block(LIB_FALSE);
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(!presentation->console_text_active && (lib_u8)kvm_base_text_symbol(emulator_session_test_last_console.cells[0]) == 'T');
    lib_test_assert(emulator_session_test_last_console.text_rows == 50u &&
        (lib_u8)kvm_base_text_symbol(emulator_session_test_last_console.cells[3999]) == 'Z');
    lib_test_assert(emulator_session_test_last_console.font->characters.primary['T'] == 0x263au &&
        emulator_session_test_last_console.font->characters.secondary['T'] == 0x2665u);
    lib_test_assert(kvm_console_test_frames == 2u);
    lib_test_assert(kvm_window_test_probe.frames == 2u); /* Text bypasses the retiring Window. */
    sequence = 4u;
    frame.data.text->cells[0] = kvm_base_text_glyph('U', 0);
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_test_frames == 3u && (lib_u8)kvm_base_text_symbol(emulator_session_test_last_console.cells[0]) == 'U');
    sequence = 5u;
    kvm_base_window_frame_release(&frame);
    lib_test_assert(kvm_base_window_frame_prepare_graphics(&frame, 1u, 1u, 1u) == LIB_STATUS_OK);
    kvm_console_test_block(LIB_TRUE);
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(!presentation->console_text_active);
    kvm_console_test_block(LIB_FALSE);
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_test_frames == 4u);
    lib_test_assert(kvm_window_test_probe.frames == 3u);
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_test_frames == 4u);
    /* Rebinding retains content in this existing KVM instance. */
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_DETACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_ATTACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_test_frames == 4u);
    /* A fresh Console has no old status; even the same sequence is delivered. */
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_DETACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    kvm_console_test_join_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_DESTROY_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_IO_ERROR && kvm_session_console(presentation->kvm) == LIB_NULL);
    kvm_console_test_join_status = LIB_STATUS_OK;
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_CREATE_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_ATTACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_test_frames == 5u);
    lib_test_assert(kvm_window_test_probe.frames == 3u);
    lib_test_assert(lib_console_test_probe.focuses == 0u);
    /* UI deduplication needs equality only, including wrap and recreation. */
    kvm_base_window_frame_release(&frame);
    lib_test_assert(kvm_base_window_frame_prepare_text(&frame, 80u, 50u, 80u, LIB_TRUE) == LIB_STATUS_OK);
    frame.data.text->text_columns = 80u;
    frame.data.text->text_rows = 25u;
    for (lib_u32 i = 0u; i < 2u; ++i) {
        sequence = i == 0u ? LIB_UINT32_MAX : 1u;
        lib_u32 wc = kvm_window_test_probe.frames, cc = kvm_console_test_frames;
        lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
        lib_test_assert(kvm_window_test_probe.frames == wc);
        lib_test_assert(kvm_console_test_frames == cc + 1u);
        lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
        lib_test_assert(kvm_window_test_probe.frames == wc);
        lib_test_assert(kvm_console_test_frames == cc + 1u);
    }
    lib_test_assert(kvm_window_test_probe.content_policy == KVM_TYPES_WINDOW_CONTENT_ADAPTIVE);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_DESTROY_WINDOW,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_CREATE_WINDOW,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_test_probe.content_policy == KVM_TYPES_WINDOW_CONTENT_ADAPTIVE);
    lib_u32 wc = kvm_window_test_probe.frames;
    /* Select the text destination for the presentation retry below. */
    lib_bool handled;
    kvm_types_input_event toggle = { .type = KVM_TYPES_EVENT_HOTKEY,
        .data.hotkey.identifier = KVM_TYPES_TOGGLE_INTERFACE };
    (void)kvm_session_handle_hotkey(presentation->kvm, &toggle, &handled);
    kvm_window_test_block(LIB_TRUE);
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 0) == LIB_STATUS_INVALID_STATE);
    kvm_window_test_block(LIB_FALSE);
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 0) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 0) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_test_probe.frames == wc + 1u); /* Retry rejected text once on the fresh Window. */
    (void)kvm_session_handle_hotkey(presentation->kvm, &toggle, &handled);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_DESTROY_WINDOW,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_DETACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_PAUSED) == LIB_STATUS_OK);
    lib_test_assert(lib_console_test_probe.focuses == 1u);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_DESTROY_CONSOLE,
        EMULATOR_SESSION_MACHINE_PAUSED) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_CREATE_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_ATTACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    /* The old Window remains actual until its queued destruction completes. */
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, ++sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(lib_console_test_probe.focuses == 1u);
    for (lib_u32 i = 0; i < 2u; ++i)
        lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 0, 1) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, ++sequence, 0, 1) == LIB_STATUS_OK);
    lib_test_assert(lib_console_test_probe.focuses == 2u);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_CREATE_WINDOW,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    emulator_session_test_check_input_handoff(presentation);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_DETACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_PAUSED) == LIB_STATUS_OK);
    lib_bool line_completed;
    lib_console_test_probe.status = LIB_STATUS_IO_ERROR;
    lib_test_assert(emulator_session_presentation_write_monitor(presentation, "hello") == LIB_STATUS_IO_ERROR);
    lib_test_assert(emulator_session_presentation_request_monitor_line(presentation) == LIB_STATUS_IO_ERROR);
    lib_test_assert(emulator_session_presentation_cancel_monitor_line(presentation, &line_completed) == LIB_STATUS_IO_ERROR);
    lib_console_test_probe.status = LIB_STATUS_OK;
    lib_test_assert(emulator_session_presentation_destroy(presentation) == LIB_STATUS_OK);
    for (lib_u32 failure = 1u; failure <= 3u; ++failure)
        for (lib_i32 raw = 0; raw <= 1; ++raw) emulator_session_test_check_destroy(&options, failure, raw);
    emulator_session_test_check_initial_fullscreen_failure(&options);
    lib_test_assert(emulator_session_presentation_destroy(LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(!emulator_session_test_publisher.console_status_source && !emulator_session_test_publisher.console_status_context);
    kvm_base_publisher_dispose(&emulator_session_test_publisher);
    kvm_base_window_frame_release(&frame);
    kvm_base_console_frame_release(&emulator_session_test_last_console);
    return 0;
}
