#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "kvm/base/publisher_interface.h"
#include "emulator/session/presentation_interface.h"
#include "lib/console-broker/console_interface.h"
#include "lib/base/sync_interface.h"
#include "kvm/window/window_interface.h"
#include "kvm/console/console_interface.h"

static lib_u32 emulator_session_test_unfreezes, emulator_session_test_freezes, emulator_session_test_console_frames, emulator_session_test_window_frames;
static lib_u32 emulator_session_test_received, emulator_session_test_received_run;
static lib_status emulator_session_test_publish_status = LIB_STATUS_OK;
static lib_status emulator_session_test_control_status = LIB_STATUS_OK;
static const char *emulator_session_test_monitor_text;
static lib_console_event_sink emulator_session_test_monitor_sink;
static void *emulator_session_test_monitor_context;
static lib_bool emulator_session_test_capture_event;
static emulator_session_presentation_event emulator_session_test_captured_event;
static kvm_types_text_frame emulator_session_test_last_console;
static emulator_session_presentation *emulator_session_test_tracked_ui;
static kvm_base_publisher emulator_session_test_publisher;
static lib_u32 emulator_session_test_released_ui, emulator_session_test_destroy_failure, emulator_session_test_broker_destroys, emulator_session_test_window_destroys, emulator_session_test_console_destroys;
static lib_u32 emulator_session_test_creation_failure, emulator_session_test_allocated_objects, emulator_session_test_released_objects, emulator_session_test_released_monitors;
static void *emulator_session_test_allocate_ui(lib_size count, lib_size size)
{
    if (emulator_session_test_creation_failure == 1u) return LIB_NULL;
    void *memory = lib_allocate_zero(count, size);
    if (memory != LIB_NULL) ++emulator_session_test_allocated_objects;
    return memory;
}
static lib_status emulator_session_test_create_monitor(lib_console **out)
{
    if (emulator_session_test_creation_failure == 2u) { *out = LIB_NULL; return LIB_STATUS_IO_ERROR; }
    return lib_console_create(out);
}
static void emulator_session_test_bind_monitor_sink(lib_console *console, lib_console_event_sink sink,
    void *context)
{
    lib_console_set_event_sink(console, sink, context);
    emulator_session_test_monitor_sink = sink;
    emulator_session_test_monitor_context = context;
}
static void emulator_session_test_release_monitor(lib_console *console)
{ if (console != LIB_NULL) ++emulator_session_test_released_monitors; lib_console_release(console); }
static void emulator_session_test_counted_release(void *memory)
{
    if (memory == emulator_session_test_tracked_ui) ++emulator_session_test_released_ui;
    if (memory != LIB_NULL) ++emulator_session_test_released_objects;
    lib_release(memory);
}
#define lib_release emulator_session_test_counted_release
#define lib_allocate_zero emulator_session_test_allocate_ui
#include "emulator/session/presentation.c"
#undef lib_release
#undef lib_allocate_zero

lib_status emulator_control_initialize(emulator_control *control, lib_console_event_sink sink,
    void *context)
{
    lib_status status = emulator_session_test_create_monitor(&control->monitor);
    if (status == LIB_STATUS_OK) emulator_session_test_bind_monitor_sink(control->monitor, sink, context);
    return status;
}
void emulator_control_dispose(emulator_control *control)
{
    emulator_session_test_bind_monitor_sink(control->monitor, LIB_NULL, LIB_NULL);
    emulator_session_test_release_monitor(control->monitor);
}
lib_status emulator_control_request_line(emulator_control *control, lib_console_broker *broker)
{ return lib_console_broker_request_cooked_line(broker, control->monitor); }
lib_status emulator_control_cancel_line(emulator_control *control, lib_console_broker *broker,
    lib_bool *completed)
{ return lib_console_broker_cancel_cooked_line(broker, control->monitor, completed); }
lib_status kvm_window_request_ack(kvm_window *window)
{ return window ? LIB_STATUS_OK : LIB_STATUS_INVALID_ARGUMENT; }
lib_status kvm_console_request_ack(kvm_console *console)
{ return console ? LIB_STATUS_OK : LIB_STATUS_INVALID_ARGUMENT; }

struct kvm_window { kvm_window_options options; kvm_base_component_delivery delivery; lib_bool initial_frozen; };
struct kvm_console { lib_console *object; kvm_base_component_delivery delivery; };
struct lib_console_broker { lib_console *current; };
static struct kvm_window emulator_session_test_window_fake;
static struct kvm_console emulator_session_test_console_fake;
static struct lib_console_broker emulator_session_test_broker_fake;

lib_status emulator_control_write(emulator_control *control, const char *text)
{
    lib_test_assert(control->monitor != LIB_NULL);
    if (emulator_session_test_broker_fake.current != control->monitor) return LIB_STATUS_INVALID_STATE;
    emulator_session_test_monitor_text = text;
    return emulator_session_test_control_status;
}

lib_status kvm_window_create(const kvm_window_options *options,
    const kvm_base_component_delivery *delivery, const char *initial_title, lib_bool initial_frozen, kvm_window **out)
{
    kvm_types_input_event event = { .type = KVM_TYPES_EVENT_KEY, .origin = { 17u, KVM_TYPES_INPUT_WINDOW } };
    lib_test_assert(initial_title != LIB_NULL);
    emulator_session_test_window_fake.options = *options;
    emulator_session_test_window_fake.delivery = *delivery;
    emulator_session_test_window_fake.initial_frozen = initial_frozen;
    lib_test_assert(options->component.hotkeys.entries[0].key == 'W');
    lib_test_assert(delivery->input_sink(delivery->input_context, &event));
    *out = &emulator_session_test_window_fake;
    return LIB_STATUS_OK;
}
lib_status kvm_window_destroy(kvm_window *window)
{
    if (!window) return LIB_STATUS_OK;
    lib_test_assert(window == &emulator_session_test_window_fake); ++emulator_session_test_window_destroys;
    return emulator_session_test_destroy_failure == 2u ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}
lib_status kvm_window_set_title(kvm_window *window, const char *title)
{ lib_test_assert(window == &emulator_session_test_window_fake && title != LIB_NULL); return LIB_STATUS_OK; }
lib_status kvm_window_set_frozen(kvm_window *window, lib_bool frozen)
{
    lib_test_assert(window == &emulator_session_test_window_fake);
    if (frozen) ++emulator_session_test_freezes;
    else ++emulator_session_test_unfreezes;
    return LIB_STATUS_OK;
}
lib_bool kvm_window_take_viewport(kvm_window *window, lib_u64 source_identity,
    kvm_types_window_viewport *out_viewport)
{
    if (!window || source_identity != 17u) return LIB_FALSE;
    lib_test_assert(window == &emulator_session_test_window_fake);
    out_viewport->revision = 5u;
    return LIB_TRUE;
}
static lib_u32 emulator_session_test_fullscreen_requests;
lib_u64 kvm_window_source_identity(const kvm_window *window)
{ lib_test_assert(window == &emulator_session_test_window_fake); return 17u; }
static lib_bool emulator_session_test_last_fullscreen;
lib_status kvm_window_set_fullscreen(kvm_window *window, lib_bool fullscreen)
{
    lib_test_assert(window == &emulator_session_test_window_fake);
    emulator_session_test_last_fullscreen = fullscreen;
    ++emulator_session_test_fullscreen_requests;
    return emulator_session_test_control_status;
}
lib_status kvm_window_release_mouse(kvm_window *window)
{ lib_test_assert(window == &emulator_session_test_window_fake); return emulator_session_test_control_status; }

static void emulator_session_test_check_hotkeys(emulator_session_presentation *presentation)
{
    lib_bool handled;
    kvm_types_input_event toggle = { .type = KVM_TYPES_EVENT_HOTKEY,
        .data.hotkey.identifier = KVM_TYPES_TOGGLE_INTERFACE };
    kvm_types_input_event fullscreen = { .type = KVM_TYPES_EVENT_HOTKEY, .origin = { 17u, KVM_TYPES_INPUT_WINDOW },
        .data.hotkey.identifier = KVM_TYPES_TOGGLE_FULLSCREEN };
    lib_test_assert(*kvm_session_get_selection(presentation->kvm) == KVM_TYPES_SESSION_CONSOLE);
    lib_test_assert(kvm_session_handle_hotkey(presentation->kvm, &toggle, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(*kvm_session_get_selection(presentation->kvm) == KVM_TYPES_SESSION_WINDOW);
    lib_test_assert(kvm_session_handle_hotkey(presentation->kvm, &toggle, &handled) == LIB_STATUS_OK && handled);
    kvm_types_input_event unknown = { .type = KVM_TYPES_EVENT_HOTKEY };
    lib_test_assert(kvm_session_handle_hotkey(presentation->kvm, &unknown, &handled) == LIB_STATUS_OK && !handled);
    lib_test_assert(kvm_session_handle_hotkey(presentation->kvm, &fullscreen, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(emulator_session_test_fullscreen_requests == 0u);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_CREATE_WINDOW,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    fullscreen.origin.identity = 16u;
    lib_test_assert(kvm_session_handle_hotkey(presentation->kvm, &fullscreen, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(emulator_session_test_fullscreen_requests == 0u);
    fullscreen.origin.identity = 17u;
    lib_test_assert(kvm_session_handle_hotkey(presentation->kvm, &fullscreen, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(emulator_session_test_fullscreen_requests == 1u && emulator_session_test_last_fullscreen);
    lib_test_assert(*kvm_session_get_selection(presentation->kvm) == KVM_TYPES_SESSION_WINDOW);
    emulator_session_test_control_status = LIB_STATUS_LIMIT_EXCEEDED;
    lib_test_assert(kvm_session_handle_hotkey(presentation->kvm, &fullscreen, &handled) == emulator_session_test_control_status && handled);
    emulator_session_test_control_status = LIB_STATUS_OK;
    lib_test_assert(emulator_session_test_fullscreen_requests == 2u && !emulator_session_test_last_fullscreen);
    lib_test_assert(*kvm_session_get_selection(presentation->kvm) == KVM_TYPES_SESSION_WINDOW);
    /* Explicit interface selection still takes precedence over fullscreen. */
    lib_test_assert(kvm_session_handle_hotkey(presentation->kvm, &toggle, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(*kvm_session_get_selection(presentation->kvm) == KVM_TYPES_SESSION_CONSOLE);
}

static void emulator_session_test_validate_window_frame(void *opaque, const void *value)
{
    const kvm_types_window_frame *frame = value;
    lib_bool *valid = opaque;
    *valid = frame->text != LIB_NULL || frame->graphics != LIB_NULL;
}

lib_status kvm_window_publish_frame(kvm_window *window, kvm_base_frame_exchange *exchange)
{
    lib_bool valid = LIB_FALSE;
    lib_test_assert(window == &emulator_session_test_window_fake && exchange == emulator_session_test_publisher.frames &&
        kvm_base_frame_exchange_observe_latest(exchange, emulator_session_test_validate_window_frame, &valid) && valid);
    ++emulator_session_test_window_frames;
    return emulator_session_test_publish_status;
}
lib_status kvm_console_create(const kvm_console_options *options,
    const kvm_base_component_delivery *delivery, kvm_console **out)
{
    lib_test_assert(options->hotkeys.entries[0].key == 'C');
    emulator_session_test_console_fake.delivery = *delivery;
    lib_test_assert(lib_console_create(&emulator_session_test_console_fake.object) == LIB_STATUS_OK);
    *out = &emulator_session_test_console_fake;
    return LIB_STATUS_OK;
}
lib_status kvm_console_destroy(kvm_console *console)
{
    if (!console) return LIB_STATUS_OK;
    lib_test_assert(console == &emulator_session_test_console_fake); ++emulator_session_test_console_destroys;
    lib_console_release(console->object);
    return emulator_session_test_destroy_failure == 3u ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}
lib_console *kvm_console_get_console(const kvm_console *console)
{ return console ? console->object : LIB_NULL; }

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

lib_status kvm_console_publish_frame(kvm_console *console, kvm_base_frame_exchange *exchange)
{
    lib_test_assert(console == &emulator_session_test_console_fake && exchange == emulator_session_test_publisher.console_frames);
    lib_test_assert(kvm_base_frame_exchange_observe_latest(exchange, emulator_session_test_copy_console_frame,
        &emulator_session_test_last_console));
    ++emulator_session_test_console_frames;
    return emulator_session_test_publish_status;
}
lib_status lib_console_broker_create(lib_console *initial, lib_console_mode mode,
    lib_console_broker **out)
{ if (emulator_session_test_creation_failure == 3u) { *out = LIB_NULL; return LIB_STATUS_IO_ERROR; }
  lib_test_assert(mode == LIB_CONSOLE_COOKED_LINES); emulator_session_test_broker_fake.current = initial;
  *out = &emulator_session_test_broker_fake; return LIB_STATUS_OK; }
static lib_u32 emulator_session_test_focus_requests;
void lib_console_request_focus(void) { ++emulator_session_test_focus_requests; }
lib_status lib_console_broker_replace(lib_console_broker *broker,
    lib_console *expected, lib_console *next, lib_console_mode mode)
{ (void)mode; lib_test_assert(broker->current == expected); broker->current = next; return LIB_STATUS_OK; }
lib_status lib_console_broker_request_cooked_line(lib_console_broker *broker,
    lib_console *expected)
{ return broker->current != expected ? LIB_STATUS_INVALID_STATE : emulator_session_test_control_status; }
lib_status lib_console_broker_destroy(lib_console_broker *broker)
{ lib_test_assert(broker == &emulator_session_test_broker_fake); ++emulator_session_test_broker_destroys;
  return emulator_session_test_destroy_failure == 1u ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK; }
lib_status lib_console_broker_cancel_cooked_line(lib_console_broker *broker,
    lib_console *expected, lib_bool *out_completed)
{ if (out_completed == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
  if (broker->current != expected) return LIB_STATUS_INVALID_STATE;
  *out_completed = LIB_FALSE; return emulator_session_test_control_status; }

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
    input.origin.source = options == &emulator_session_test_console_fake.delivery ? KVM_TYPES_INPUT_CONSOLE : KVM_TYPES_INPUT_WINDOW;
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
    emulator_session_test_tracked_ui = presentation;
    emulator_session_test_released_ui = emulator_session_test_broker_destroys = emulator_session_test_window_destroys = emulator_session_test_console_destroys = 0u;
    emulator_session_test_destroy_failure = failure;
    lib_test_assert(emulator_session_presentation_destroy(presentation) == LIB_STATUS_IO_ERROR);
    lib_test_assert(emulator_session_test_released_ui == 1u && emulator_session_test_broker_destroys == 1u);
    lib_test_assert(emulator_session_test_window_destroys == 1u && emulator_session_test_console_destroys == 1u);
    emulator_session_test_destroy_failure = 0u;
    emulator_session_test_tracked_ui = LIB_NULL;
}

static lib_status emulator_session_test_fill(void *context, kvm_types_window_frame_storage *storage, lib_bool *produced)
{
    *produced = kvm_base_window_frame_copy(storage, context);
    return *produced ? LIB_STATUS_OK : LIB_STATUS_NO_MEMORY;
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
    return emulator_session_presentation_publish_frame(presentation, frame->graphics != LIB_NULL, sequence,
        window, console);
}

static void emulator_session_test_check_initial_fullscreen_failure(emulator_session_presentation_options *options)
{
    emulator_session_presentation *presentation;
    options->kvm.display = KVM_TYPES_SESSION_WINDOW;
    options->kvm.full_screen = LIB_TRUE;
    lib_test_assert(emulator_session_presentation_create(options, emulator_session_test_receive, LIB_NULL, &presentation) == LIB_STATUS_OK);
    lib_test_assert(*kvm_session_get_selection(presentation->kvm) == KVM_TYPES_SESSION_WINDOW);
    emulator_session_presentation_set_run_generation(presentation, 11u);
    lib_u32 prior = emulator_session_test_received, destroyed = emulator_session_test_window_destroys;
    emulator_session_test_capture_event = LIB_TRUE;
    emulator_session_test_control_status = LIB_STATUS_IO_ERROR;
    emulator_session_test_last_fullscreen = LIB_FALSE;
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_CREATE_WINDOW,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_IO_ERROR);
    lib_test_assert(emulator_session_test_last_fullscreen);
    lib_test_assert(emulator_session_test_received == prior + 1u);
    lib_test_assert(emulator_session_test_captured_event.kind == EMULATOR_SESSION_PRESENTATION_EVENT_KVM_INPUT);
    lib_test_assert(emulator_session_test_captured_event.run_generation == 11u);
    lib_test_assert(emulator_session_test_captured_event.value.kvm.origin.identity == 17u);
    emulator_session_test_control_status = LIB_STATUS_OK;
    lib_test_assert(emulator_session_presentation_destroy(presentation) == LIB_STATUS_OK && emulator_session_test_window_destroys == destroyed + 1u);
}

static void emulator_session_test_check_monitor(emulator_session_presentation *presentation)
{
    emulator_session_test_capture_event = LIB_TRUE;
    lib_console_event incoming = { .kind = LIB_CONSOLE_EVENT_COOKED_LINE };
    incoming.value.line.length = 3u;
    lib_memory_copy(incoming.value.line.text, "abc", 4u);
    for (lib_u32 rejected = 0u; rejected < 2u; ++rejected) {
        incoming.kind = rejected ? LIB_CONSOLE_EVENT_REJECTED_LINE : LIB_CONSOLE_EVENT_COOKED_LINE;
        emulator_session_test_monitor_sink(emulator_session_test_monitor_context, &incoming);
        lib_test_assert(emulator_session_test_captured_event.kind == EMULATOR_SESSION_PRESENTATION_EVENT_MONITOR_LINE &&
            emulator_session_test_captured_event.monitor_line_rejected == rejected && emulator_session_test_captured_event.value.line.length == 3u &&
            lib_text_compare(emulator_session_test_captured_event.value.line.text, "abc") == 0);
    }
    lib_u32 before_raw = emulator_session_test_received;
    incoming.kind = LIB_CONSOLE_EVENT_RAW_KEY;
    emulator_session_test_monitor_sink(emulator_session_test_monitor_context, &incoming);
    lib_test_assert(emulator_session_test_received == before_raw);
    incoming.kind = LIB_CONSOLE_EVENT_IO_FAILURE;
    emulator_session_test_monitor_sink(emulator_session_test_monitor_context, &incoming);
    lib_test_assert(emulator_session_test_captured_event.kind == EMULATOR_SESSION_PRESENTATION_EVENT_CONSOLE_FAILED);
    emulator_session_test_capture_event = LIB_FALSE;
    lib_bool line_completed = LIB_TRUE;
    lib_test_assert(emulator_session_presentation_write_monitor(LIB_NULL, "hello") == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(emulator_session_presentation_write_monitor(presentation, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(emulator_session_presentation_write_monitor(presentation, "hello") == LIB_STATUS_OK);
    lib_test_assert(lib_text_compare(emulator_session_test_monitor_text, "hello") == 0);
    lib_test_assert(emulator_session_presentation_request_monitor_line(LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(emulator_session_presentation_cancel_monitor_line(LIB_NULL, &line_completed) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(emulator_session_presentation_request_monitor_line(presentation) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_presentation_cancel_monitor_line(presentation, &line_completed) == LIB_STATUS_OK && !line_completed);
    lib_test_assert(emulator_session_presentation_cancel_monitor_line(presentation, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    emulator_session_test_control_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(emulator_session_presentation_write_monitor(presentation, "hello") == LIB_STATUS_IO_ERROR);
    lib_test_assert(emulator_session_presentation_request_monitor_line(presentation) == LIB_STATUS_IO_ERROR);
    lib_test_assert(emulator_session_presentation_cancel_monitor_line(presentation, &line_completed) == LIB_STATUS_IO_ERROR);
    emulator_session_test_control_status = LIB_STATUS_OK;
}

static void emulator_session_test_check_input_handoff(emulator_session_presentation *presentation)
{
    lib_base_sync_task *worker;
    lib_test_assert(emulator_session_test_window_fake.delivery.input_sink == emulator_session_test_console_fake.delivery.input_sink &&
        emulator_session_test_window_fake.delivery.input_context == emulator_session_test_console_fake.delivery.input_context);
    /* Real concurrent callback/control access uses the one existing atomic. */
    for (lib_i32 source = 0; source < 2; ++source) {
        kvm_base_component_delivery *component = source ? &emulator_session_test_console_fake.delivery :
            &emulator_session_test_window_fake.delivery;
        lib_u32 prior = emulator_session_test_received;
        lib_test_assert(lib_base_sync_task_create(emulator_session_test_input_worker, component, &worker) == LIB_STATUS_OK);
        for (lib_u32 i = 0u; i < 10000u; ++i) emulator_session_presentation_set_run_generation(presentation, 11u + i % 2u);
        lib_base_sync_task_destroy(worker);
        lib_test_assert(emulator_session_test_received == prior + 10001u);
    }
    emulator_session_presentation_set_run_generation(presentation, 12u);
    emulator_session_test_input_worker(&emulator_session_test_window_fake.delivery, LIB_NULL);
    lib_test_assert(emulator_session_test_received_run == 12u);
    emulator_session_presentation_set_run_generation(presentation, LIB_UINT32_MAX);
    emulator_session_test_input_worker(&emulator_session_test_window_fake.delivery, LIB_NULL);
    lib_test_assert(emulator_session_test_received_run == LIB_UINT32_MAX);
    {
        kvm_types_input_event input = { 0 };
        emulator_session_test_capture_event = LIB_TRUE;
        lib_u32 prior = emulator_session_test_received;
        input.type = KVM_TYPES_EVENT_MOUSE;
        input.origin.source = KVM_TYPES_INPUT_CONSOLE;
        lib_test_assert(emulator_session_test_console_fake.delivery.input_sink(emulator_session_test_console_fake.delivery.input_context,
            &input));
        lib_test_assert(emulator_session_test_received == prior + 1u && emulator_session_test_captured_event.value.kvm.origin.source == KVM_TYPES_INPUT_CONSOLE);
        input.origin.source = KVM_TYPES_INPUT_WINDOW;
        lib_test_assert(emulator_session_test_window_fake.delivery.input_sink(
            emulator_session_test_window_fake.delivery.input_context, &input));
        lib_test_assert(emulator_session_test_received == prior + 2u && emulator_session_test_captured_event.value.kvm.origin.source == KVM_TYPES_INPUT_WINDOW);
        input.origin.source = KVM_TYPES_INPUT_CONSOLE;
        input.type = KVM_TYPES_EVENT_KEY;
        lib_test_assert(emulator_session_test_console_fake.delivery.input_sink(emulator_session_test_console_fake.delivery.input_context,
            &input));
        lib_test_assert(emulator_session_test_received == prior + 3u);
        input.type = KVM_TYPES_EVENT_HOTKEY;
        lib_test_assert(emulator_session_test_console_fake.delivery.input_sink(emulator_session_test_console_fake.delivery.input_context,
            &input));
        lib_test_assert(emulator_session_test_received == prior + 4u);
        lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_DESTROY_WINDOW,
            EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
        lib_test_assert(emulator_session_test_received == prior + 5u);
        input.type = KVM_TYPES_EVENT_MOUSE;
        lib_test_assert(emulator_session_test_console_fake.delivery.input_sink(emulator_session_test_console_fake.delivery.input_context,
            &input));
        lib_test_assert(emulator_session_test_received == prior + 6u);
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
    options.kvm.window.content_policy = KVM_TYPES_WINDOW_CONTENT_ADAPTIVE;
    options.graphics_console_status_text = "Window active\n\nHotkeys\n\n";
    lib_test_assert(emulator_session_presentation_create(&options, LIB_NULL, LIB_NULL, &presentation)
        == LIB_STATUS_INVALID_ARGUMENT && presentation == LIB_NULL);
    for (emulator_session_test_creation_failure = 1u; emulator_session_test_creation_failure <= 3u; ++emulator_session_test_creation_failure) {
        lib_u32 allocations_before = emulator_session_test_allocated_objects, releases_before = emulator_session_test_released_objects;
        lib_u32 monitors_before = emulator_session_test_released_monitors;
        presentation = (emulator_session_presentation *)&options;
        lib_test_assert(emulator_session_presentation_create(&options, emulator_session_test_receive, LIB_NULL, &presentation) ==
            (emulator_session_test_creation_failure == 1u ? LIB_STATUS_NO_MEMORY : LIB_STATUS_IO_ERROR));
        lib_test_assert(presentation == LIB_NULL);
        lib_test_assert(emulator_session_test_allocated_objects - allocations_before == (emulator_session_test_creation_failure == 1u ? 0u : 1u));
        lib_test_assert(emulator_session_test_released_objects - releases_before == (emulator_session_test_creation_failure == 1u ? 0u : 1u));
        lib_test_assert(emulator_session_test_released_monitors - monitors_before == (emulator_session_test_creation_failure >= 3u ? 1u : 0u));
    }
    emulator_session_test_creation_failure = 0u;
    lib_test_assert(emulator_session_presentation_create(&options, emulator_session_test_receive, LIB_NULL, &presentation) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_publisher.console_status_source == emulator_session_presentation_produce_console_status);
    lib_test_assert(emulator_session_test_publisher.console_status_context == presentation && emulator_session_test_publisher.fixed_console_status);
    lib_test_assert(emulator_session_test_monitor_sink != LIB_NULL && emulator_session_test_monitor_context == presentation);
    emulator_session_test_check_monitor(presentation);
    lib_bool handled;
    const kvm_types_input_event release = { .type = KVM_TYPES_EVENT_HOTKEY,
        .data.hotkey.identifier = KVM_TYPES_RELEASE_MOUSE };
    lib_test_assert(kvm_session_handle_hotkey(presentation->kvm, &release, &handled) == LIB_STATUS_OK && handled);
    emulator_session_presentation_set_run_generation(presentation, 11u);
    emulator_session_test_check_hotkeys(presentation);
    lib_test_assert(!emulator_session_test_window_fake.initial_frozen && emulator_session_test_unfreezes == 0u);
    lib_test_assert(emulator_session_test_window_fake.options.keep_mouse_capture_on_unfocus);
    emulator_session_test_control_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(kvm_session_handle_hotkey(presentation->kvm, &release, &handled) == LIB_STATUS_IO_ERROR && handled);
    emulator_session_test_control_status = LIB_STATUS_OK;
    lib_test_assert(kvm_session_handle_hotkey(presentation->kvm, &release, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(emulator_session_presentation_set_state(presentation, EMULATOR_SESSION_MACHINE_PAUSED) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_presentation_set_state(presentation, EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_freezes == 1u && emulator_session_test_unfreezes == 1u);
    emulator_session_test_destroy_failure = 2u;
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_DESTROY_WINDOW,
        EMULATOR_SESSION_MACHINE_PAUSED) == LIB_STATUS_IO_ERROR && emulator_session_test_window_destroys != 0u);
    emulator_session_test_destroy_failure = 0u;
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_CREATE_WINDOW,
        EMULATOR_SESSION_MACHINE_PAUSED) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_fullscreen_requests == 3u && emulator_session_test_last_fullscreen);
    lib_test_assert(emulator_session_test_window_fake.initial_frozen && emulator_session_test_unfreezes == 1u);
    lib_test_assert(emulator_session_test_window_fake.options.keep_mouse_capture_on_unfocus);
    lib_test_assert(emulator_session_presentation_set_state(presentation, EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_unfreezes == 2u);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_CREATE_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_window_frame_prepare_graphics(&frame, 1u, 1u, 1u) == LIB_STATUS_OK);
    sequence = 1u;
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 0) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_console_frames == 0u);
    lib_test_assert(emulator_session_test_window_frames == 1u);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_ATTACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_presentation_write_monitor(presentation, "inactive") == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_text_compare(emulator_session_test_monitor_text, "hello") == 0);
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_console_frames == 1u);
    lib_test_assert(emulator_session_test_window_frames == 1u);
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
    lib_test_assert(emulator_session_test_console_frames == 1u);
    lib_test_assert(emulator_session_test_window_frames == 1u);
    sequence = 2u;
    /* Window advances, but its fixed Console explanation is unchanged. */
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_console_frames == 1u);
    lib_test_assert(emulator_session_test_window_frames == 2u);
    sequence = 3u;
    lib_test_assert(kvm_base_window_frame_prepare_text(&frame, 80u, 50u, 80u, LIB_TRUE) == LIB_STATUS_OK);
    frame.data.text->text_columns = 80u; frame.data.text->text_rows = 50u;
    frame.data.text->cells[3999] = kvm_base_text_glyph('Z', 0);
    characters.primary['T'] = 0x263au;
    characters.secondary['T'] = 0x2665u;
    frame.data.text->cells[0] = kvm_base_text_glyph('T', 0);
    emulator_session_test_publish_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_IO_ERROR);
    lib_test_assert(!presentation->console_text_active);
    emulator_session_test_publish_status = LIB_STATUS_OK;
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(!presentation->console_text_active && (lib_u8)kvm_base_text_symbol(emulator_session_test_last_console.cells[0]) == 'T');
    lib_test_assert(emulator_session_test_last_console.text_rows == 50u &&
        (lib_u8)kvm_base_text_symbol(emulator_session_test_last_console.cells[3999]) == 'Z');
    lib_test_assert(emulator_session_test_last_console.font->characters.primary['T'] == 0x263au &&
        emulator_session_test_last_console.font->characters.secondary['T'] == 0x2665u);
    lib_test_assert(emulator_session_test_console_frames == 3u);
    lib_test_assert(emulator_session_test_window_frames == 2u); /* Text bypasses the retiring Window. */
    sequence = 4u;
    frame.data.text->cells[0] = kvm_base_text_glyph('U', 0);
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_console_frames == 4u && (lib_u8)kvm_base_text_symbol(emulator_session_test_last_console.cells[0]) == 'U');
    sequence = 5u;
    kvm_base_window_frame_release(&frame);
    lib_test_assert(kvm_base_window_frame_prepare_graphics(&frame, 1u, 1u, 1u) == LIB_STATUS_OK);
    emulator_session_test_publish_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_IO_ERROR);
    lib_test_assert(!presentation->console_text_active);
    emulator_session_test_publish_status = LIB_STATUS_OK;
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_console_frames == 6u);
    lib_test_assert(emulator_session_test_window_frames == 3u);
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_console_frames == 6u);
    /* Rebinding retains content in this existing KVM instance. */
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_DETACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_ATTACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_console_frames == 6u);
    /* A fresh Console has no old status; even the same sequence is delivered. */
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_DETACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    emulator_session_test_destroy_failure = 3u;
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_DESTROY_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_IO_ERROR && kvm_session_console(presentation->kvm) == LIB_NULL);
    emulator_session_test_destroy_failure = 0u;
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_CREATE_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_ATTACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_console_frames == 7u);
    lib_test_assert(emulator_session_test_window_frames == 3u);
    lib_test_assert(emulator_session_test_focus_requests == 0u);
    /* UI deduplication needs equality only, including wrap and recreation. */
    kvm_base_window_frame_release(&frame);
    lib_test_assert(kvm_base_window_frame_prepare_text(&frame, 80u, 50u, 80u, LIB_TRUE) == LIB_STATUS_OK);
    frame.data.text->text_columns = 80u;
    frame.data.text->text_rows = 25u;
    for (lib_u32 i = 0u; i < 2u; ++i) {
        sequence = i == 0u ? LIB_UINT32_MAX : 1u;
        lib_u32 wc = emulator_session_test_window_frames, cc = emulator_session_test_console_frames;
        lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
        lib_test_assert(emulator_session_test_window_frames == wc);
        lib_test_assert(emulator_session_test_console_frames == cc + 1u);
        lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
        lib_test_assert(emulator_session_test_window_frames == wc);
        lib_test_assert(emulator_session_test_console_frames == cc + 1u);
    }
    lib_test_assert(emulator_session_test_window_fake.options.content_policy == KVM_TYPES_WINDOW_CONTENT_ADAPTIVE);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_DESTROY_WINDOW,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_CREATE_WINDOW,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    kvm_types_window_viewport viewport;
    lib_test_assert(emulator_session_test_window_fake.options.content_policy == KVM_TYPES_WINDOW_CONTENT_ADAPTIVE);
    lib_test_assert(kvm_session_take_viewport(presentation->kvm, 17u, &viewport));
    lib_test_assert(viewport.revision == 5u);
    lib_u32 wc = emulator_session_test_window_frames;
    kvm_types_input_event toggle = { .type = KVM_TYPES_EVENT_HOTKEY,
        .data.hotkey.identifier = KVM_TYPES_TOGGLE_INTERFACE };
    lib_test_assert(kvm_session_handle_hotkey(presentation->kvm, &toggle, &handled) == LIB_STATUS_OK && handled);
    emulator_session_test_publish_status = LIB_STATUS_UNSUPPORTED;
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 0) == LIB_STATUS_UNSUPPORTED);
    emulator_session_test_publish_status = LIB_STATUS_OK;
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 0) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 1, 0) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_window_frames == wc + 2u); /* Retry rejected text once on the fresh Window. */
    lib_test_assert(kvm_session_handle_hotkey(presentation->kvm, &toggle, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_DESTROY_WINDOW,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_DETACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_PAUSED) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_focus_requests == 1u);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_DESTROY_CONSOLE,
        EMULATOR_SESSION_MACHINE_PAUSED) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_CREATE_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_ATTACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    /* The old Window remains actual until its queued destruction completes. */
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, ++sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_focus_requests == 1u);
    for (lib_u32 i = 0; i < 2u; ++i)
        lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, sequence, 0, 1) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_publish_ui(presentation, &frame.frame, &characters, ++sequence, 0, 1) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_focus_requests == 2u);
    lib_test_assert(emulator_session_presentation_apply_action(presentation, KVM_SESSION_SURFACE_CREATE_WINDOW,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    emulator_session_test_check_input_handoff(presentation);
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
