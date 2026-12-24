#include "kvm/base/publisher_interface.h"
#include "emulator/session/presentation_interface.h"

#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/atomic_interface.h"
#include "lib/console-broker/console_interface.h"
#include "emulator/control/control_interface.h"

struct emulator_session_presentation {
    emulator_control control;
    lib_console_broker *broker;
    kvm_session *kvm;
    emulator_session_presentation_event_sink event_sink;
    void *event_context;
    const char *running_window_title;
    const char *paused_window_title;
    const char *graphics_console_status_text;
    kvm_base_publisher *publisher;
    lib_atomic_u32 run_generation;
    lib_bool console_text_active;
};

static lib_bool emulator_session_presentation_emit(emulator_session_presentation *presentation, const emulator_session_presentation_event *event)
{
    return presentation->event_sink(presentation->event_context, event);
}

static void emulator_session_presentation_delivery_failed(void *opaque, lib_u64 source_identity,
    lib_status status)
{
    emulator_session_presentation *presentation = (emulator_session_presentation *)opaque;
    emulator_session_presentation_event event = { 0 };
    event.kind = EMULATOR_SESSION_PRESENTATION_EVENT_KVM_DELIVERY_FAILED;
    event.run_generation = lib_atomic_u32_load_explicit(
        &presentation->run_generation, LIB_MEMORY_ORDER_SEQ_CST);
    event.value.delivery_failure.source_identity = source_identity;
    event.value.delivery_failure.status = status;
    (void)emulator_session_presentation_emit(presentation, &event);
}

static lib_bool emulator_session_presentation_input(void *opaque, const kvm_types_input_event *input)
{
    emulator_session_presentation *presentation = opaque;
    emulator_session_presentation_event event = { 0 };
    event.kind = EMULATOR_SESSION_PRESENTATION_EVENT_KVM_INPUT;
    event.run_generation = lib_atomic_u32_load_explicit(
        &presentation->run_generation, LIB_MEMORY_ORDER_SEQ_CST);
    event.value.kvm = *input;
    return emulator_session_presentation_emit(presentation, &event);
}

static void emulator_session_presentation_monitor_receive(void *opaque, const lib_console_event *source)
{
    emulator_session_presentation *presentation = (emulator_session_presentation *)opaque;
    emulator_session_presentation_event event = { 0 };
    if (source->kind == LIB_CONSOLE_EVENT_IO_FAILURE) {
        event.kind = EMULATOR_SESSION_PRESENTATION_EVENT_CONSOLE_FAILED;
        (void)emulator_session_presentation_emit(presentation, &event);
        return;
    }
    if (source->kind != LIB_CONSOLE_EVENT_COOKED_LINE &&
        source->kind != LIB_CONSOLE_EVENT_REJECTED_LINE) return;
    event.kind = EMULATOR_SESSION_PRESENTATION_EVENT_MONITOR_LINE;
    event.monitor_line_rejected = source->kind == LIB_CONSOLE_EVENT_REJECTED_LINE;
    event.value.line = source->value.line;
    (void)emulator_session_presentation_emit(presentation, &event);
}

static lib_status emulator_session_presentation_emit_component(emulator_session_presentation *presentation,
    emulator_session_presentation_component component, lib_bool exists)
{
    emulator_session_presentation_event event = { 0 };
    event.kind = EMULATOR_SESSION_PRESENTATION_EVENT_COMPONENT_COMPLETED;
    event.value.component.component = component;
    event.value.component.exists = exists;
    return emulator_session_presentation_emit(presentation, &event) ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}

static lib_status emulator_session_presentation_emit_broker(emulator_session_presentation *presentation, lib_bool vm_current)
{
    emulator_session_presentation_event event = { 0 };
    event.kind = EMULATOR_SESSION_PRESENTATION_EVENT_BROKER_COMPLETED;
    event.value.broker_vm_console_current = vm_current;
    return emulator_session_presentation_emit(presentation, &event) ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}

static const char *emulator_session_presentation_title(const emulator_session_presentation *presentation, emulator_session_machine_state state)
{
    return state == EMULATOR_SESSION_MACHINE_PAUSED ? presentation->paused_window_title :
        presentation->running_window_title;
}

kvm_session *emulator_session_presentation_kvm(const emulator_session_presentation *presentation)
{
    return presentation->kvm;
}

lib_status emulator_session_presentation_create(const emulator_session_presentation_options *options,
    emulator_session_presentation_event_sink event_sink, void *event_context, emulator_session_presentation **out_presentation)
{
    emulator_session_presentation *presentation;
    lib_status status;
    if (out_presentation == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_presentation = LIB_NULL;
    if (options == LIB_NULL || event_sink == LIB_NULL ||
        options->running_window_title == LIB_NULL || options->paused_window_title == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    presentation = lib_allocate_zero(1u, sizeof(*presentation));
    if (presentation == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    lib_atomic_u32_initialize(&presentation->run_generation, 0u);
    presentation->event_context = event_context;
    presentation->event_sink = event_sink;
    presentation->running_window_title = options->running_window_title;
    presentation->paused_window_title = options->paused_window_title;
    presentation->graphics_console_status_text = options->graphics_console_status_text;
    presentation->publisher = options->publisher;
    kvm_session_options settings = options->kvm;
    settings.delivery = (kvm_base_component_delivery) {
        .input_sink = emulator_session_presentation_input, .input_context = presentation,
        .failure_sink = emulator_session_presentation_delivery_failed, .failure_context = presentation
    };
    status = kvm_session_create(&settings, &presentation->kvm);
    if (status == LIB_STATUS_OK) {
        kvm_session_bind_publisher(presentation->kvm, options->publisher);
        status = emulator_control_initialize(&presentation->control, emulator_session_presentation_monitor_receive, presentation);
    }
    if (status == LIB_STATUS_OK)
        status = lib_console_broker_create(emulator_control_console(&presentation->control), LIB_CONSOLE_COOKED_LINES,
            &presentation->broker);
    if (status != LIB_STATUS_OK) {
        if (emulator_control_console(&presentation->control)) emulator_control_dispose(&presentation->control);
        kvm_session_destroy(presentation->kvm);
        lib_release(presentation);
        return status;
    }
    kvm_base_publisher_set_console_status_source(presentation->publisher,
        emulator_session_presentation_produce_console_status, presentation, LIB_TRUE);
    *out_presentation = presentation;
    return LIB_STATUS_OK;
}

lib_status emulator_session_presentation_destroy(emulator_session_presentation *presentation)
{
    if (presentation == LIB_NULL) return LIB_STATUS_OK;
    kvm_base_publisher_set_console_status_source(presentation->publisher, LIB_NULL, LIB_NULL, LIB_FALSE);
    lib_status status = lib_console_broker_destroy(presentation->broker);
    lib_status cleanup = kvm_session_destroy(presentation->kvm);
    emulator_control_dispose(&presentation->control);
    lib_release(presentation);
    return status == LIB_STATUS_OK ? cleanup : status;
}

void emulator_session_presentation_set_run_generation(emulator_session_presentation *presentation, lib_u32 run_generation)
{
    if (presentation != LIB_NULL) lib_atomic_u32_store_explicit(&presentation->run_generation,
        run_generation, LIB_MEMORY_ORDER_SEQ_CST);
}

lib_status emulator_session_presentation_apply_action(emulator_session_presentation *presentation, kvm_session_surface_action action,
    emulator_session_machine_state state)
{
    lib_status status;
    emulator_session_presentation_component component;
    if (presentation == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    switch (action) {
    case KVM_SESSION_SURFACE_NONE: return LIB_STATUS_OK;
    case KVM_SESSION_SURFACE_CREATE_WINDOW:
        status = kvm_session_create_window(presentation->kvm, emulator_session_presentation_title(presentation, state),
            state != EMULATOR_SESSION_MACHINE_RUNNING);
        component = EMULATOR_SESSION_PRESENTATION_COMPONENT_WINDOW;
        break;
    case KVM_SESSION_SURFACE_CREATE_CONSOLE:
        status = kvm_session_create_console(presentation->kvm);
        component = EMULATOR_SESSION_PRESENTATION_COMPONENT_VM_CONSOLE;
        break;
    case KVM_SESSION_SURFACE_ATTACH_CONSOLE:
    case KVM_SESSION_SURFACE_DETACH_CONSOLE: {
        lib_bool raw = action == KVM_SESSION_SURFACE_ATTACH_CONSOLE;
        lib_console *vm = kvm_session_console(presentation->kvm);
        lib_console *monitor = emulator_control_console(&presentation->control);
        if (!vm) return LIB_STATUS_INVALID_STATE;
        status = lib_console_broker_replace(presentation->broker,
            raw ? monitor : vm, raw ? vm : monitor,
            raw ? LIB_CONSOLE_RAW_EVENTS : LIB_CONSOLE_COOKED_LINES);
        if (status != LIB_STATUS_OK) return status;
        if (!raw && state != EMULATOR_SESSION_MACHINE_RUNNING) lib_console_request_focus();
        return emulator_session_presentation_emit_broker(presentation, raw);
    }
    case KVM_SESSION_SURFACE_DESTROY_CONSOLE:
        status = kvm_session_destroy_console(presentation->kvm);
        presentation->console_text_active = LIB_FALSE;
        component = EMULATOR_SESSION_PRESENTATION_COMPONENT_VM_CONSOLE;
        break;
    case KVM_SESSION_SURFACE_DESTROY_WINDOW:
        status = kvm_session_destroy_window(presentation->kvm);
        component = EMULATOR_SESSION_PRESENTATION_COMPONENT_WINDOW;
        break;
    default: return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (status != LIB_STATUS_OK) return status;
    return emulator_session_presentation_emit_component(presentation, component,
        action == KVM_SESSION_SURFACE_CREATE_WINDOW || action == KVM_SESSION_SURFACE_CREATE_CONSOLE);
}

lib_status emulator_session_presentation_set_state(emulator_session_presentation *presentation, emulator_session_machine_state state)
{
    lib_status status;
    if (presentation == LIB_NULL) return LIB_STATUS_OK;
    status = kvm_session_set_title(presentation->kvm, emulator_session_presentation_title(presentation, state));
    if (status == LIB_STATUS_OK &&
        (state == EMULATOR_SESSION_MACHINE_RUNNING || state == EMULATOR_SESSION_MACHINE_PAUSED))
        status = kvm_session_set_frozen(presentation->kvm, state == EMULATOR_SESSION_MACHINE_PAUSED);
    return status;
}

lib_status emulator_session_presentation_produce_console_status(void *context, kvm_types_text_frame *frame)
{
    const emulator_session_presentation *presentation = context;
    const char *text = presentation->graphics_console_status_text;
    lib_size index;
    lib_size row = 0u, column = 0u;
    lib_status status = kvm_base_console_frame_prepare(frame, 80u, 25u, 80u, LIB_FALSE);
    if (status != LIB_STATUS_OK) return status;
    frame->cursor_mode = KVM_TYPES_CURSOR_DISABLED;
    frame->font_height = 0u;
    lib_memory_set(frame->text_palette, 0, sizeof(frame->text_palette));
    frame->cursor_column = -1;
    frame->cursor_row = -1;
    frame->text_palette[7] = 0xc0c0c0u;
    for (index = 0u; index < frame->capacity; ++index)
        frame->cells[index] = kvm_base_text_character(' ', 7u, KVM_TYPES_TEXT_NARROW);
    for (index = 0u; text != LIB_NULL && text[index] != '\0'; ++index) {
        if (text[index] == '\r') continue;
        if (text[index] == '\n') { ++row; column = 0u; continue; }
        if (row < frame->text_rows && column < frame->text_columns)
            frame->cells[row * frame->stride + column] = kvm_base_text_character(
                text[index] >= 32 && text[index] < 127 ? (lib_u8)text[index] : 32u, 7u, KVM_TYPES_TEXT_NARROW);
        ++column;
    }
    return LIB_STATUS_OK;
}

lib_bool emulator_session_presentation_observe(emulator_session_presentation *presentation, lib_u32 run_generation,
    lib_u32 *out_sequence, lib_bool *out_graphics)
{
    return kvm_base_publisher_read_presentation(presentation->publisher, run_generation,
        out_sequence, out_graphics);
}

lib_status emulator_session_presentation_publish_frame(emulator_session_presentation *presentation, lib_bool graphics, lib_u32 sequence,
    lib_bool window_actual, lib_bool vm_console_current)
{
    if (presentation == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_status status = kvm_session_publish_frame(presentation->kvm, (kvm_session_frame_publication) {
        .sequence = sequence, .graphics = graphics, .console_current = vm_console_current
    });
    if (status == LIB_STATUS_OK && vm_console_current) {
        /* A retiring Window owns focus until its completion arrives. */
        lib_bool text = !graphics && !window_actual;
        if (text && !presentation->console_text_active) lib_console_request_focus();
        presentation->console_text_active = text;
    }
    return status;
}

lib_status emulator_session_presentation_write_monitor(emulator_session_presentation *presentation, const char *text)
{
    return presentation == LIB_NULL || text == LIB_NULL ? LIB_STATUS_INVALID_ARGUMENT :
        emulator_control_write(&presentation->control, text);
}

lib_status emulator_session_presentation_request_monitor_line(emulator_session_presentation *presentation)
{
    return presentation == LIB_NULL ? LIB_STATUS_INVALID_ARGUMENT :
        emulator_control_request_line(&presentation->control, presentation->broker);
}

lib_status emulator_session_presentation_cancel_monitor_line(emulator_session_presentation *presentation, lib_bool *out_completed)
{
    return presentation == LIB_NULL ? LIB_STATUS_INVALID_ARGUMENT :
        emulator_control_cancel_line(&presentation->control, presentation->broker, out_completed);
}
