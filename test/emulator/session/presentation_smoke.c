#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "kvm/base/publisher_interface.h"
#include "emulator/session/presentation_interface.h"
#include "lib/console-broker/console_interface.h"
#include "lib/base/sync_interface.h"
#include "kvm/window/window_interface.h"
#include "kvm/console/console_interface.h"

static lib_u32 unfreezes, freezes, console_frames, window_frames;
static lib_u32 received, received_run;
static lib_status publish_status = LIB_STATUS_OK;
static lib_status control_status = LIB_STATUS_OK;
static const char *monitor_text;
static lib_console_event_sink monitor_sink;
static void *monitor_context;
static lib_bool capture_event;
static emulator_presentation_event captured_event;
static kvm_text_frame last_console;
static emulator_presentation *tracked_ui;
static kvm_publisher publisher;
static lib_u32 released_ui, destroy_failure, broker_destroys, window_destroys, console_destroys;
static lib_u32 creation_failure, allocated_objects, released_objects, released_monitors;
static void *allocate_ui(lib_size count, lib_size size)
{
    if (creation_failure == 1u) return LIB_NULL;
    void *memory = lib_allocate_zero(count, size);
    if (memory != LIB_NULL) ++allocated_objects;
    return memory;
}
static lib_status create_monitor(lib_console **out)
{
    if (creation_failure == 2u) { *out = LIB_NULL; return LIB_STATUS_IO_ERROR; }
    return lib_console_create(out);
}
static void bind_monitor_sink(lib_console *console, lib_console_event_sink sink,
    void *context)
{
    lib_console_set_event_sink(console, sink, context);
    monitor_sink = sink;
    monitor_context = context;
}
static void release_monitor(lib_console *console)
{ if (console != LIB_NULL) ++released_monitors; lib_console_release(console); }
static void counted_release(void *memory)
{
    if (memory == tracked_ui) ++released_ui;
    if (memory != LIB_NULL) ++released_objects;
    lib_release(memory);
}
#define lib_release counted_release
#define lib_allocate_zero allocate_ui
#include "emulator/session/presentation.c"
#undef lib_release
#undef lib_allocate_zero

lib_status emulator_control_initialize(emulator_control *control, lib_console_event_sink sink,
    void *context)
{
    lib_status status = create_monitor(&control->monitor);
    if (status == LIB_STATUS_OK) bind_monitor_sink(control->monitor, sink, context);
    return status;
}
void emulator_control_dispose(emulator_control *control)
{
    bind_monitor_sink(control->monitor, LIB_NULL, LIB_NULL);
    release_monitor(control->monitor);
}
lib_status emulator_control_request_line(emulator_control *control, console_broker *broker)
{ return console_broker_request_cooked_line(broker, control->monitor); }
lib_status emulator_control_cancel_line(emulator_control *control, console_broker *broker,
    lib_bool *completed)
{ return console_broker_cancel_cooked_line(broker, control->monitor, completed); }
lib_status kvm_window_request_ack(kvm_window *window)
{ return window ? LIB_STATUS_OK : LIB_STATUS_INVALID_ARGUMENT; }
lib_status kvm_console_request_ack(kvm_console *console)
{ return console ? LIB_STATUS_OK : LIB_STATUS_INVALID_ARGUMENT; }

struct kvm_window { kvm_window_options options; kvm_component_delivery delivery; lib_bool initial_frozen; };
struct kvm_console { lib_console *object; kvm_component_delivery delivery; };
struct console_broker { lib_console *current; };
static struct kvm_window window_fake;
static struct kvm_console console_fake;
static struct console_broker broker_fake;

lib_status emulator_control_write(emulator_control *control, const char *text)
{
    lib_test_assert(control->monitor != LIB_NULL);
    if (broker_fake.current != control->monitor) return LIB_STATUS_INVALID_STATE;
    monitor_text = text;
    return control_status;
}

lib_status kvm_window_create(const kvm_window_options *options,
    const kvm_component_delivery *delivery, const char *initial_title, lib_bool initial_frozen, kvm_window **out)
{
    kvm_input_event event = { .type = KVM_EVENT_KEY, .origin = { 17u, KVM_INPUT_WINDOW } };
    lib_test_assert(initial_title != LIB_NULL);
    window_fake.options = *options;
    window_fake.delivery = *delivery;
    window_fake.initial_frozen = initial_frozen;
    lib_test_assert(options->component.hotkeys.entries[0].key == 'W');
    lib_test_assert(delivery->input_sink(delivery->input_context, &event));
    *out = &window_fake;
    return LIB_STATUS_OK;
}
lib_status kvm_window_destroy(kvm_window *window)
{
    if (!window) return LIB_STATUS_OK;
    lib_test_assert(window == &window_fake); ++window_destroys;
    return destroy_failure == 2u ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}
lib_status kvm_window_set_title(kvm_window *window, const char *title)
{ lib_test_assert(window == &window_fake && title != LIB_NULL); return LIB_STATUS_OK; }
lib_status kvm_window_set_frozen(kvm_window *window, lib_bool frozen)
{
    lib_test_assert(window == &window_fake);
    if (frozen) ++freezes;
    else ++unfreezes;
    return LIB_STATUS_OK;
}
lib_bool kvm_window_take_viewport(kvm_window *window, lib_u64 source_identity,
    kvm_window_viewport *out_viewport)
{
    if (!window || source_identity != 17u) return LIB_FALSE;
    lib_test_assert(window == &window_fake);
    out_viewport->revision = 5u;
    return LIB_TRUE;
}
static lib_u32 fullscreen_requests;
lib_u64 kvm_window_source_identity(const kvm_window *window)
{ lib_test_assert(window == &window_fake); return 17u; }
static lib_bool last_fullscreen;
lib_status kvm_window_set_fullscreen(kvm_window *window, lib_bool fullscreen)
{
    lib_test_assert(window == &window_fake);
    last_fullscreen = fullscreen;
    ++fullscreen_requests;
    return control_status;
}
lib_status kvm_window_release_mouse(kvm_window *window)
{ lib_test_assert(window == &window_fake); return control_status; }

static void check_hotkeys(emulator_presentation *ui)
{
    lib_bool handled;
    kvm_input_event toggle = { .type = KVM_EVENT_HOTKEY,
        .data.hotkey.identifier = KVM_TOGGLE_INTERFACE };
    kvm_input_event fullscreen = { .type = KVM_EVENT_HOTKEY, .origin = { 17u, KVM_INPUT_WINDOW },
        .data.hotkey.identifier = KVM_TOGGLE_FULLSCREEN };
    lib_test_assert(*kvm_session_get_selection(ui->kvm) == KVM_SESSION_CONSOLE);
    lib_test_assert(kvm_session_handle_hotkey(ui->kvm, &toggle, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(*kvm_session_get_selection(ui->kvm) == KVM_SESSION_WINDOW);
    lib_test_assert(kvm_session_handle_hotkey(ui->kvm, &toggle, &handled) == LIB_STATUS_OK && handled);
    toggle.data.hotkey.identifier[0] = 0;
    lib_test_assert(kvm_session_handle_hotkey(ui->kvm, &toggle, &handled) == LIB_STATUS_OK && !handled);
    lib_test_assert(kvm_session_handle_hotkey(ui->kvm, &fullscreen, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(fullscreen_requests == 0u);
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_CREATE_WINDOW,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    fullscreen.origin.identity = 16u;
    lib_test_assert(kvm_session_handle_hotkey(ui->kvm, &fullscreen, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(fullscreen_requests == 0u);
    fullscreen.origin.identity = 17u;
    lib_test_assert(kvm_session_handle_hotkey(ui->kvm, &fullscreen, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(fullscreen_requests == 1u && last_fullscreen);
    control_status = LIB_STATUS_LIMIT_EXCEEDED;
    lib_test_assert(kvm_session_handle_hotkey(ui->kvm, &fullscreen, &handled) == control_status && handled);
    control_status = LIB_STATUS_OK;
    lib_test_assert(fullscreen_requests == 2u && !last_fullscreen);
    lib_test_assert(*kvm_session_get_selection(ui->kvm) == KVM_SESSION_CONSOLE);
}

static void validate_window_frame(void *opaque, const void *value)
{
    const kvm_window_frame *frame = value;
    lib_bool *valid = opaque;
    *valid = frame->text != LIB_NULL || frame->graphics != LIB_NULL;
}

lib_status kvm_window_publish_frame(kvm_window *window, kvm_frame_exchange *exchange)
{
    lib_bool valid = LIB_FALSE;
    lib_test_assert(window == &window_fake && exchange == publisher.frames &&
        kvm_frame_exchange_observe_latest(exchange, validate_window_frame, &valid) && valid);
    ++window_frames;
    return publish_status;
}
lib_status kvm_console_create(const kvm_console_options *options,
    const kvm_component_delivery *delivery, kvm_console **out)
{
    lib_test_assert(options->hotkeys.entries[0].key == 'C');
    console_fake.delivery = *delivery;
    lib_test_assert(lib_console_create(&console_fake.object) == LIB_STATUS_OK);
    *out = &console_fake;
    return LIB_STATUS_OK;
}
lib_status kvm_console_destroy(kvm_console *console)
{
    if (!console) return LIB_STATUS_OK;
    lib_test_assert(console == &console_fake); ++console_destroys;
    lib_console_release(console->object);
    return destroy_failure == 3u ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}
lib_console *kvm_console_get_console(const kvm_console *console)
{ return console ? console->object : LIB_NULL; }

static void copy_console_frame(void *opaque, const void *value)
{
    kvm_text_frame *destination = opaque;
    const kvm_text_frame *frame = value;
    lib_test_assert(kvm_text_frame_validate(frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_frame_prepare(destination, frame->text_columns,
        frame->text_rows, frame->stride, frame->font != LIB_NULL) == LIB_STATUS_OK);
    kvm_text_cell *cells = destination->cells;
    lib_size capacity = destination->capacity;
    kvm_text_font *font = destination->font;
    *destination = *frame;
    destination->font = font;
    destination->cells = cells;
    destination->capacity = capacity;
    if (frame->font) *font = *frame->font;
    lib_memory_copy(cells, frame->cells, capacity * sizeof(*cells));
}

lib_status kvm_console_publish_frame(kvm_console *console, kvm_frame_exchange *exchange)
{
    lib_test_assert(console == &console_fake && exchange == publisher.console_frames);
    lib_test_assert(kvm_frame_exchange_observe_latest(exchange, copy_console_frame,
        &last_console));
    ++console_frames;
    return publish_status;
}
lib_status console_broker_create(lib_console *initial, lib_console_mode mode,
    console_broker **out)
{ if (creation_failure == 3u) { *out = LIB_NULL; return LIB_STATUS_IO_ERROR; }
  lib_test_assert(mode == LIB_CONSOLE_COOKED_LINES); broker_fake.current = initial;
  *out = &broker_fake; return LIB_STATUS_OK; }
static lib_u32 focus_requests;
void lib_console_request_focus(void) { ++focus_requests; }
lib_status console_broker_replace(console_broker *broker,
    lib_console *expected, lib_console *next, lib_console_mode mode)
{ (void)mode; lib_test_assert(broker->current == expected); broker->current = next; return LIB_STATUS_OK; }
lib_status console_broker_request_cooked_line(console_broker *broker,
    lib_console *expected)
{ return broker->current != expected ? LIB_STATUS_INVALID_STATE : control_status; }
lib_status console_broker_destroy(console_broker *broker)
{ lib_test_assert(broker == &broker_fake); ++broker_destroys;
  return destroy_failure == 1u ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK; }
lib_status console_broker_cancel_cooked_line(console_broker *broker,
    lib_console *expected, lib_bool *out_completed)
{ if (out_completed == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
  if (broker->current != expected) return LIB_STATUS_INVALID_STATE;
  *out_completed = LIB_FALSE; return control_status; }

static lib_bool receive(void *context, const emulator_presentation_event *event)
{
    (void)context;
    if (event->kind != EMULATOR_PRESENTATION_EVENT_KVM_INPUT &&
        event->kind != EMULATOR_PRESENTATION_EVENT_KVM_DELIVERY_FAILED)
        lib_test_assert(event->run_generation == 0u);
    else lib_test_assert(event->run_generation == 11u || event->run_generation == 12u ||
        event->run_generation == LIB_UINT32_MAX);
    if (capture_event) captured_event = *event;
    received_run = event->run_generation;
    ++received;
    return LIB_TRUE;
}
static void input_worker(void *context, const base_sync_task *task)
{
    const kvm_component_delivery *options = context;
    kvm_input_event input = { 0 };
    (void)task;
    input.origin.source = options == &console_fake.delivery ? KVM_INPUT_CONSOLE : KVM_INPUT_WINDOW;
    input.type = KVM_EVENT_KEY;
    for (lib_u32 i = 0u; i < 10000u; ++i)
        lib_test_assert(options->input_sink(options->input_context, &input));
    options->failure_sink(options->failure_context, 1u, LIB_STATUS_IO_ERROR);
}

static void check_destroy(const emulator_presentation_options *options, lib_u32 failure, lib_bool raw)
{
    emulator_presentation *ui;
    lib_test_assert(emulator_presentation_create(options, receive, LIB_NULL, &ui) == LIB_STATUS_OK);
    emulator_presentation_set_run_generation(ui, 11u);
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_CREATE_WINDOW,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_CREATE_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    if (raw) lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_ATTACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    tracked_ui = ui;
    released_ui = broker_destroys = window_destroys = console_destroys = 0u;
    destroy_failure = failure;
    lib_test_assert(emulator_presentation_destroy(ui) == LIB_STATUS_IO_ERROR);
    lib_test_assert(released_ui == 1u && broker_destroys == 1u);
    lib_test_assert(window_destroys == 1u && console_destroys == 1u);
    destroy_failure = 0u;
    tracked_ui = LIB_NULL;
}

static lib_status fill(void *context, kvm_window_frame_storage *storage, lib_bool *produced)
{
    *produced = kvm_window_frame_copy(storage, context);
    return *produced ? LIB_STATUS_OK : LIB_STATUS_NO_MEMORY;
}

static lib_status publish_ui(emulator_presentation *ui, const kvm_window_frame *frame,
    const kvm_console_character_map *characters, lib_u32 sequence,
    lib_bool window, lib_bool console)
{
    kvm_frame_output output = kvm_publisher_output(&publisher);
    const kvm_window_frame *published;
    if (frame->text) frame->text->font->characters = *characters;
    publisher.published_frame_sequence = sequence - 1u;
    lib_test_assert(output.capture(output.context, 11u, fill, (void *)frame, &published) == LIB_STATUS_OK);
    return emulator_presentation_publish_frame(ui, frame->graphics != LIB_NULL, sequence,
        window, console);
}

static void check_initial_fullscreen_failure(emulator_presentation_options *options)
{
    emulator_presentation *ui;
    options->kvm.display = KVM_SESSION_WINDOW;
    options->kvm.full_screen = LIB_TRUE;
    lib_test_assert(emulator_presentation_create(options, receive, LIB_NULL, &ui) == LIB_STATUS_OK);
    lib_test_assert(*kvm_session_get_selection(ui->kvm) == KVM_SESSION_WINDOW);
    emulator_presentation_set_run_generation(ui, 11u);
    lib_u32 prior = received, destroyed = window_destroys;
    capture_event = LIB_TRUE;
    control_status = LIB_STATUS_IO_ERROR;
    last_fullscreen = LIB_FALSE;
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_CREATE_WINDOW,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_IO_ERROR);
    lib_test_assert(last_fullscreen);
    lib_test_assert(received == prior + 1u);
    lib_test_assert(captured_event.kind == EMULATOR_PRESENTATION_EVENT_KVM_INPUT);
    lib_test_assert(captured_event.run_generation == 11u);
    lib_test_assert(captured_event.value.kvm.origin.identity == 17u);
    control_status = LIB_STATUS_OK;
    lib_test_assert(emulator_presentation_destroy(ui) == LIB_STATUS_OK && window_destroys == destroyed + 1u);
}

static void check_monitor(emulator_presentation *ui)
{
    capture_event = LIB_TRUE;
    lib_console_event incoming = { .kind = LIB_CONSOLE_EVENT_COOKED_LINE };
    incoming.value.line.length = 3u;
    lib_memory_copy(incoming.value.line.text, "abc", 4u);
    for (lib_u32 rejected = 0u; rejected < 2u; ++rejected) {
        incoming.kind = rejected ? LIB_CONSOLE_EVENT_REJECTED_LINE : LIB_CONSOLE_EVENT_COOKED_LINE;
        monitor_sink(monitor_context, &incoming);
        lib_test_assert(captured_event.kind == EMULATOR_PRESENTATION_EVENT_MONITOR_LINE &&
            captured_event.monitor_line_rejected == rejected && captured_event.value.line.length == 3u &&
            lib_text_compare(captured_event.value.line.text, "abc") == 0);
    }
    lib_u32 before_raw = received;
    incoming.kind = LIB_CONSOLE_EVENT_RAW_KEY;
    monitor_sink(monitor_context, &incoming);
    lib_test_assert(received == before_raw);
    incoming.kind = LIB_CONSOLE_EVENT_IO_FAILURE;
    monitor_sink(monitor_context, &incoming);
    lib_test_assert(captured_event.kind == EMULATOR_PRESENTATION_EVENT_CONSOLE_FAILED);
    capture_event = LIB_FALSE;
    lib_bool line_completed = LIB_TRUE;
    lib_test_assert(emulator_presentation_write_monitor(LIB_NULL, "hello") == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(emulator_presentation_write_monitor(ui, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(emulator_presentation_write_monitor(ui, "hello") == LIB_STATUS_OK);
    lib_test_assert(lib_text_compare(monitor_text, "hello") == 0);
    lib_test_assert(emulator_presentation_request_monitor_line(LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(emulator_presentation_cancel_monitor_line(LIB_NULL, &line_completed) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(emulator_presentation_request_monitor_line(ui) == LIB_STATUS_OK);
    lib_test_assert(emulator_presentation_cancel_monitor_line(ui, &line_completed) == LIB_STATUS_OK && !line_completed);
    lib_test_assert(emulator_presentation_cancel_monitor_line(ui, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    control_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(emulator_presentation_write_monitor(ui, "hello") == LIB_STATUS_IO_ERROR);
    lib_test_assert(emulator_presentation_request_monitor_line(ui) == LIB_STATUS_IO_ERROR);
    lib_test_assert(emulator_presentation_cancel_monitor_line(ui, &line_completed) == LIB_STATUS_IO_ERROR);
    control_status = LIB_STATUS_OK;
}

static void check_input_handoff(emulator_presentation *ui)
{
    base_sync_task *worker;
    lib_test_assert(window_fake.delivery.input_sink == console_fake.delivery.input_sink &&
        window_fake.delivery.input_context == console_fake.delivery.input_context);
    /* Real concurrent callback/control access uses the one existing atomic. */
    for (lib_i32 source = 0; source < 2; ++source) {
        kvm_component_delivery *component = source ? &console_fake.delivery :
            &window_fake.delivery;
        lib_u32 prior = received;
        lib_test_assert(base_sync_task_create(input_worker, component, &worker) == LIB_STATUS_OK);
        for (lib_u32 i = 0u; i < 10000u; ++i) emulator_presentation_set_run_generation(ui, 11u + i % 2u);
        base_sync_task_destroy(worker);
        lib_test_assert(received == prior + 10001u);
    }
    emulator_presentation_set_run_generation(ui, 12u);
    input_worker(&window_fake.delivery, LIB_NULL);
    lib_test_assert(received_run == 12u);
    emulator_presentation_set_run_generation(ui, LIB_UINT32_MAX);
    input_worker(&window_fake.delivery, LIB_NULL);
    lib_test_assert(received_run == LIB_UINT32_MAX);
    {
        kvm_input_event input = { 0 };
        capture_event = LIB_TRUE;
        lib_u32 prior = received;
        input.type = KVM_EVENT_MOUSE;
        input.origin.source = KVM_INPUT_CONSOLE;
        lib_test_assert(console_fake.delivery.input_sink(console_fake.delivery.input_context,
            &input));
        lib_test_assert(received == prior + 1u && captured_event.value.kvm.origin.source == KVM_INPUT_CONSOLE);
        input.origin.source = KVM_INPUT_WINDOW;
        lib_test_assert(window_fake.delivery.input_sink(
            window_fake.delivery.input_context, &input));
        lib_test_assert(received == prior + 2u && captured_event.value.kvm.origin.source == KVM_INPUT_WINDOW);
        input.origin.source = KVM_INPUT_CONSOLE;
        input.type = KVM_EVENT_KEY;
        lib_test_assert(console_fake.delivery.input_sink(console_fake.delivery.input_context,
            &input));
        lib_test_assert(received == prior + 3u);
        input.type = KVM_EVENT_HOTKEY;
        lib_test_assert(console_fake.delivery.input_sink(console_fake.delivery.input_context,
            &input));
        lib_test_assert(received == prior + 4u);
        lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_DESTROY_WINDOW,
            EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
        lib_test_assert(received == prior + 5u);
        input.type = KVM_EVENT_MOUSE;
        lib_test_assert(console_fake.delivery.input_sink(console_fake.delivery.input_context,
            &input));
        lib_test_assert(received == prior + 6u);
    }
}

int main(void)
{
    emulator_presentation *ui = LIB_NULL;
    emulator_presentation_options options = { 0 };
    static kvm_window_frame_storage frame;
    kvm_console_character_map characters = { 0 };
    lib_u32 sequence;
    lib_test_assert(kvm_publisher_initialize(&publisher) == LIB_STATUS_OK);
    options.publisher = &publisher;
    lib_test_assert(emulator_presentation_create(LIB_NULL, receive, LIB_NULL, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    ui = (emulator_presentation *)&options;
    lib_test_assert(emulator_presentation_create(LIB_NULL, receive, LIB_NULL, &ui)
        == LIB_STATUS_INVALID_ARGUMENT && ui == LIB_NULL);
    ui = (emulator_presentation *)&options;
    lib_test_assert(emulator_presentation_create(&options, receive, LIB_NULL, &ui)
        == LIB_STATUS_INVALID_ARGUMENT && ui == LIB_NULL);
    options.running_window_title = "running";
    options.paused_window_title = "paused";
    options.kvm.window.component.hotkeys.count = options.kvm.console.hotkeys.count = 1u;
    options.kvm.window.component.hotkeys.entries[0].key = 'W';
    options.kvm.console.hotkeys.entries[0].key = 'C';
    options.kvm.window.keep_mouse_capture_on_unfocus = LIB_TRUE;
    options.kvm.window.content_policy = KVM_WINDOW_CONTENT_ADAPTIVE;
    options.graphics_console_status_text = "Window active\n\nHotkeys\n\n";
    lib_test_assert(emulator_presentation_create(&options, LIB_NULL, LIB_NULL, &ui)
        == LIB_STATUS_INVALID_ARGUMENT && ui == LIB_NULL);
    for (creation_failure = 1u; creation_failure <= 3u; ++creation_failure) {
        lib_u32 allocations_before = allocated_objects, releases_before = released_objects;
        lib_u32 monitors_before = released_monitors;
        ui = (emulator_presentation *)&options;
        lib_test_assert(emulator_presentation_create(&options, receive, LIB_NULL, &ui) ==
            (creation_failure == 1u ? LIB_STATUS_NO_MEMORY : LIB_STATUS_IO_ERROR));
        lib_test_assert(ui == LIB_NULL);
        lib_test_assert(allocated_objects - allocations_before == (creation_failure == 1u ? 0u : 1u));
        lib_test_assert(released_objects - releases_before == (creation_failure == 1u ? 0u : 1u));
        lib_test_assert(released_monitors - monitors_before == (creation_failure >= 3u ? 1u : 0u));
    }
    creation_failure = 0u;
    lib_test_assert(emulator_presentation_create(&options, receive, LIB_NULL, &ui) == LIB_STATUS_OK);
    lib_test_assert(publisher.console_status_source == emulator_presentation_produce_console_status);
    lib_test_assert(publisher.console_status_context == ui && publisher.fixed_console_status);
    lib_test_assert(monitor_sink != LIB_NULL && monitor_context == ui);
    check_monitor(ui);
    lib_bool handled;
    const kvm_input_event release = { .type = KVM_EVENT_HOTKEY,
        .data.hotkey.identifier = KVM_RELEASE_MOUSE };
    lib_test_assert(kvm_session_handle_hotkey(ui->kvm, &release, &handled) == LIB_STATUS_OK && handled);
    emulator_presentation_set_run_generation(ui, 11u);
    check_hotkeys(ui);
    lib_test_assert(!window_fake.initial_frozen && unfreezes == 0u);
    lib_test_assert(window_fake.options.keep_mouse_capture_on_unfocus);
    control_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(kvm_session_handle_hotkey(ui->kvm, &release, &handled) == LIB_STATUS_IO_ERROR && handled);
    control_status = LIB_STATUS_OK;
    lib_test_assert(kvm_session_handle_hotkey(ui->kvm, &release, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(emulator_presentation_set_state(ui, EMULATOR_SESSION_MACHINE_PAUSED) == LIB_STATUS_OK);
    lib_test_assert(emulator_presentation_set_state(ui, EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(freezes == 1u && unfreezes == 1u);
    destroy_failure = 2u;
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_DESTROY_WINDOW,
        EMULATOR_SESSION_MACHINE_PAUSED) == LIB_STATUS_IO_ERROR && window_destroys != 0u);
    destroy_failure = 0u;
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_CREATE_WINDOW,
        EMULATOR_SESSION_MACHINE_PAUSED) == LIB_STATUS_OK);
    lib_test_assert(fullscreen_requests == 3u && last_fullscreen);
    lib_test_assert(window_fake.initial_frozen && unfreezes == 1u);
    lib_test_assert(window_fake.options.keep_mouse_capture_on_unfocus);
    lib_test_assert(emulator_presentation_set_state(ui, EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(unfreezes == 2u);
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_CREATE_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_frame_prepare_graphics(&frame, 1u, 1u, 1u) == LIB_STATUS_OK);
    sequence = 1u;
    lib_test_assert(publish_ui(ui, &frame.frame, &characters, sequence, 1, 0) == LIB_STATUS_OK);
    lib_test_assert(console_frames == 0u);
    lib_test_assert(window_frames == 1u);
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_ATTACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_presentation_write_monitor(ui, "inactive") == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_text_compare(monitor_text, "hello") == 0);
    lib_test_assert(publish_ui(ui, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(console_frames == 1u);
    lib_test_assert(window_frames == 1u);
    lib_test_assert(last_console.text_columns == 80u);
    lib_test_assert(last_console.text_rows == 25u);
    lib_test_assert(last_console.text_palette[7] == 0xc0c0c0u &&
        last_console.text_palette[0] == 0u);
    for (lib_u32 i = 0; i < 13u; ++i)
        lib_test_assert((lib_u8)kvm_text_symbol(last_console.cells[i]) == "Window active"[i]);
    for (lib_u32 i = 0; i < 7u; ++i)
        lib_test_assert((lib_u8)kvm_text_symbol(last_console.cells[80u * 2u + i]) == "Hotkeys"[i]);
    for (lib_size i = 0; i < last_console.capacity; ++i) {
        lib_test_assert(kvm_text_attribute(last_console.cells[i]) == 7u);
        lib_test_assert(kvm_text_width(last_console.cells[i]) == KVM_TEXT_NARROW);
    }
    lib_test_assert(publish_ui(ui, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(console_frames == 1u);
    lib_test_assert(window_frames == 1u);
    sequence = 2u;
    /* Window advances, but its fixed Console explanation is unchanged. */
    lib_test_assert(publish_ui(ui, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(console_frames == 1u);
    lib_test_assert(window_frames == 2u);
    sequence = 3u;
    lib_test_assert(kvm_window_frame_prepare_text(&frame, 80u, 50u, 80u, LIB_TRUE) == LIB_STATUS_OK);
    frame.data.text->text_columns = 80u; frame.data.text->text_rows = 50u;
    frame.data.text->cells[3999] = kvm_text_glyph('Z', 0);
    characters.primary['T'] = 0x263au;
    characters.secondary['T'] = 0x2665u;
    frame.data.text->cells[0] = kvm_text_glyph('T', 0);
    publish_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(publish_ui(ui, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_IO_ERROR);
    lib_test_assert(!ui->console_text_active);
    publish_status = LIB_STATUS_OK;
    lib_test_assert(publish_ui(ui, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(!ui->console_text_active && (lib_u8)kvm_text_symbol(last_console.cells[0]) == 'T');
    lib_test_assert(last_console.text_rows == 50u &&
        (lib_u8)kvm_text_symbol(last_console.cells[3999]) == 'Z');
    lib_test_assert(last_console.font->characters.primary['T'] == 0x263au &&
        last_console.font->characters.secondary['T'] == 0x2665u);
    lib_test_assert(console_frames == 3u);
    lib_test_assert(window_frames == 2u); /* Text bypasses the retiring Window. */
    sequence = 4u;
    frame.data.text->cells[0] = kvm_text_glyph('U', 0);
    lib_test_assert(publish_ui(ui, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(console_frames == 4u && (lib_u8)kvm_text_symbol(last_console.cells[0]) == 'U');
    sequence = 5u;
    kvm_window_frame_release(&frame);
    lib_test_assert(kvm_window_frame_prepare_graphics(&frame, 1u, 1u, 1u) == LIB_STATUS_OK);
    publish_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(publish_ui(ui, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_IO_ERROR);
    lib_test_assert(!ui->console_text_active);
    publish_status = LIB_STATUS_OK;
    lib_test_assert(publish_ui(ui, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(console_frames == 6u);
    lib_test_assert(window_frames == 3u);
    lib_test_assert(publish_ui(ui, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(console_frames == 6u);
    /* Rebinding retains content in this existing KVM instance. */
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_DETACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_ATTACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(publish_ui(ui, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(console_frames == 6u);
    /* A fresh Console has no old status; even the same sequence is delivered. */
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_DETACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    destroy_failure = 3u;
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_DESTROY_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_IO_ERROR && kvm_session_console(ui->kvm) == LIB_NULL);
    destroy_failure = 0u;
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_CREATE_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_ATTACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(publish_ui(ui, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(console_frames == 7u);
    lib_test_assert(window_frames == 3u);
    lib_test_assert(focus_requests == 0u);
    /* UI deduplication needs equality only, including wrap and recreation. */
    kvm_window_frame_release(&frame);
    lib_test_assert(kvm_window_frame_prepare_text(&frame, 80u, 50u, 80u, LIB_TRUE) == LIB_STATUS_OK);
    frame.data.text->text_columns = 80u;
    frame.data.text->text_rows = 25u;
    for (lib_u32 i = 0u; i < 2u; ++i) {
        sequence = i == 0u ? LIB_UINT32_MAX : 1u;
        lib_u32 wc = window_frames, cc = console_frames;
        lib_test_assert(publish_ui(ui, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
        lib_test_assert(window_frames == wc);
        lib_test_assert(console_frames == cc + 1u);
        lib_test_assert(publish_ui(ui, &frame.frame, &characters, sequence, 1, 1) == LIB_STATUS_OK);
        lib_test_assert(window_frames == wc);
        lib_test_assert(console_frames == cc + 1u);
    }
    lib_test_assert(window_fake.options.content_policy == KVM_WINDOW_CONTENT_ADAPTIVE);
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_DESTROY_WINDOW,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_CREATE_WINDOW,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    kvm_window_viewport viewport;
    lib_test_assert(window_fake.options.content_policy == KVM_WINDOW_CONTENT_ADAPTIVE);
    lib_test_assert(kvm_session_take_viewport(ui->kvm, 17u, &viewport));
    lib_test_assert(viewport.revision == 5u);
    lib_u32 wc = window_frames;
    kvm_input_event toggle = { .type = KVM_EVENT_HOTKEY,
        .data.hotkey.identifier = KVM_TOGGLE_INTERFACE };
    lib_test_assert(kvm_session_handle_hotkey(ui->kvm, &toggle, &handled) == LIB_STATUS_OK && handled);
    publish_status = LIB_STATUS_UNSUPPORTED;
    lib_test_assert(publish_ui(ui, &frame.frame, &characters, sequence, 1, 0) == LIB_STATUS_UNSUPPORTED);
    publish_status = LIB_STATUS_OK;
    lib_test_assert(publish_ui(ui, &frame.frame, &characters, sequence, 1, 0) == LIB_STATUS_OK);
    lib_test_assert(publish_ui(ui, &frame.frame, &characters, sequence, 1, 0) == LIB_STATUS_OK);
    lib_test_assert(window_frames == wc + 2u); /* Retry rejected text once on the fresh Window. */
    lib_test_assert(kvm_session_handle_hotkey(ui->kvm, &toggle, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_DESTROY_WINDOW,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_DETACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_PAUSED) == LIB_STATUS_OK);
    lib_test_assert(focus_requests == 1u);
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_DESTROY_CONSOLE,
        EMULATOR_SESSION_MACHINE_PAUSED) == LIB_STATUS_OK);
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_CREATE_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_ATTACH_CONSOLE,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    /* The old Window remains actual until its queued destruction completes. */
    lib_test_assert(publish_ui(ui, &frame.frame, &characters, ++sequence, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(focus_requests == 1u);
    for (lib_u32 i = 0; i < 2u; ++i)
        lib_test_assert(publish_ui(ui, &frame.frame, &characters, sequence, 0, 1) == LIB_STATUS_OK);
    lib_test_assert(publish_ui(ui, &frame.frame, &characters, ++sequence, 0, 1) == LIB_STATUS_OK);
    lib_test_assert(focus_requests == 2u);
    lib_test_assert(emulator_presentation_apply_action(ui, KVM_SURFACE_CREATE_WINDOW,
        EMULATOR_SESSION_MACHINE_RUNNING) == LIB_STATUS_OK);
    check_input_handoff(ui);
    lib_test_assert(emulator_presentation_destroy(ui) == LIB_STATUS_OK);
    for (lib_u32 failure = 1u; failure <= 3u; ++failure)
        for (lib_i32 raw = 0; raw <= 1; ++raw) check_destroy(&options, failure, raw);
    check_initial_fullscreen_failure(&options);
    lib_test_assert(emulator_presentation_destroy(LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(!publisher.console_status_source && !publisher.console_status_context);
    kvm_publisher_dispose(&publisher);
    kvm_window_frame_release(&frame);
    kvm_console_frame_release(&last_console);
    return 0;
}
