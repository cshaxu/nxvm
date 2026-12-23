#include "kvm/base/publisher_interface.h"
#include "emulator/session/presentation_interface.h"

#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/atomic_interface.h"
#include "lib/console-broker/console_interface.h"
#include "emulator/control/control_interface.h"

typedef struct emulator_presentation_input_context {
    emulator_presentation *ui;
    lib_bool vm_console;
} emulator_presentation_input_context;

struct emulator_presentation {
    emulator_control control;
    kvm_session *kvm;
    emulator_presentation_event_sink event_sink;
    void *event_context;
    const char *running_window_title;
    const char *paused_window_title;
    const char *graphics_console_status_text;
    kvm_publisher *publisher;
    lib_atomic_u32 run_generation;
    enum { CONSOLE_EMPTY, CONSOLE_STATUS, CONSOLE_GUEST } console_surface;
    emulator_presentation_input_context window_input;
    emulator_presentation_input_context console_input;
};

static lib_bool emulator_presentation_emit(emulator_presentation *ui, const emulator_presentation_event *event)
{
    return ui->event_sink(ui->event_context, event);
}

static void emulator_presentation_delivery_failed(void *opaque, lib_u64 source_identity,
    lib_status status)
{
    emulator_presentation *ui = (emulator_presentation *)opaque;
    emulator_presentation_event event = { 0 };
    event.kind = EMULATOR_PRESENTATION_EVENT_KVM_DELIVERY_FAILED;
    event.run_generation = lib_atomic_u32_load_explicit(
        &ui->run_generation, LIB_MEMORY_ORDER_SEQ_CST);
    event.value.delivery_failure.source_identity = source_identity;
    event.value.delivery_failure.status = status;
    (void)emulator_presentation_emit(ui, &event);
}

static lib_bool emulator_presentation_input(void *opaque, const kvm_input_event *input)
{
    emulator_presentation_input_context *context = (emulator_presentation_input_context *)opaque;
    emulator_presentation *ui = context->ui;
    emulator_presentation_event event = { 0 };
    if (input == LIB_NULL) return LIB_FALSE;
    event.from_console = context->vm_console;
    event.kind = EMULATOR_PRESENTATION_EVENT_KVM_INPUT;
    event.run_generation = lib_atomic_u32_load_explicit(
        &ui->run_generation, LIB_MEMORY_ORDER_SEQ_CST);
    event.value.kvm = *input;
    return emulator_presentation_emit(ui, &event);
}

static void emulator_presentation_monitor_receive(void *opaque, const lib_console_event *source)
{
    emulator_presentation *ui = (emulator_presentation *)opaque;
    emulator_presentation_event event = { 0 };
    if (source == LIB_NULL) return;
    if (source->kind == LIB_CONSOLE_EVENT_IO_FAILURE) {
        event.kind = EMULATOR_PRESENTATION_EVENT_CONSOLE_FAILED;
        (void)emulator_presentation_emit(ui, &event);
        return;
    }
    if (source->kind != LIB_CONSOLE_EVENT_COOKED_LINE &&
        source->kind != LIB_CONSOLE_EVENT_REJECTED_LINE) return;
    event.kind = EMULATOR_PRESENTATION_EVENT_MONITOR_LINE;
    event.monitor_line_rejected = source->kind == LIB_CONSOLE_EVENT_REJECTED_LINE;
    event.value.line = source->value.line;
    (void)emulator_presentation_emit(ui, &event);
}

static lib_status emulator_presentation_emit_component(emulator_presentation *ui,
    emulator_presentation_component component, lib_bool exists)
{
    emulator_presentation_event event = { 0 };
    event.kind = EMULATOR_PRESENTATION_EVENT_COMPONENT_COMPLETED;
    event.run_generation = lib_atomic_u32_load_explicit(
        &ui->run_generation, LIB_MEMORY_ORDER_SEQ_CST);
    event.value.component.component = component;
    event.value.component.exists = exists;
    return emulator_presentation_emit(ui, &event) ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}

static lib_status emulator_presentation_emit_broker(emulator_presentation *ui, lib_bool vm_current)
{
    emulator_presentation_event event = { 0 };
    event.kind = EMULATOR_PRESENTATION_EVENT_BROKER_COMPLETED;
    event.run_generation = lib_atomic_u32_load_explicit(
        &ui->run_generation, LIB_MEMORY_ORDER_SEQ_CST);
    event.value.broker_vm_console_current = vm_current;
    return emulator_presentation_emit(ui, &event) ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}

static const char *emulator_presentation_title(const emulator_presentation *ui, emulator_session_machine_state state)
{
    return state == EMULATOR_SESSION_MACHINE_PAUSED ? ui->paused_window_title :
        ui->running_window_title;
}

static void emulator_presentation_bind_input(emulator_presentation_input_context *input,
    kvm_component_options *options)
{
    options->input_sink = emulator_presentation_input;
    options->input_context = input;
    options->failure_sink = emulator_presentation_delivery_failed;
    options->failure_context = input->ui;
}

kvm_session *emulator_presentation_kvm(const emulator_presentation *ui)
{
    return ui->kvm;
}

lib_status emulator_presentation_create(const emulator_presentation_options *options,
    emulator_presentation_event_sink event_sink, void *event_context, emulator_presentation **out_ui)
{
    emulator_presentation *ui;
    lib_status status;
    if (out_ui == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_ui = LIB_NULL;
    if (options == LIB_NULL || event_sink == LIB_NULL ||
        options->running_window_title == LIB_NULL || options->paused_window_title == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    ui = lib_allocate_zero(1u, sizeof(*ui));
    if (ui == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    lib_atomic_u32_initialize(&ui->run_generation, 0u);
    ui->window_input.ui = ui;
    ui->console_input.ui = ui;
    ui->console_input.vm_console = LIB_TRUE;
    ui->event_context = event_context;
    ui->event_sink = event_sink;
    ui->running_window_title = options->running_window_title;
    ui->paused_window_title = options->paused_window_title;
    ui->graphics_console_status_text = options->graphics_console_status_text;
    ui->publisher = options->publisher;
    kvm_session_options settings = options->kvm;
    emulator_presentation_bind_input(&ui->window_input, &settings.window_input);
    emulator_presentation_bind_input(&ui->console_input, &settings.console_input);
    status = kvm_session_create(&settings, &ui->kvm);
    if (status == LIB_STATUS_OK) {
        kvm_session_bind_publisher(ui->kvm, options->publisher);
        status = emulator_control_initialize(&ui->control, emulator_presentation_monitor_receive, ui);
    }
    if (status == LIB_STATUS_OK)
        status = console_broker_create(ui->control.monitor, CONSOLE_BROKER_COOKED_LINES,
            &ui->control.broker);
    if (status != LIB_STATUS_OK) {
        if (ui->control.monitor) emulator_control_dispose(&ui->control);
        kvm_session_destroy(ui->kvm);
        lib_release(ui);
        return status;
    }
    kvm_publisher_set_console_status_source(ui->publisher,
        emulator_presentation_produce_console_status, ui, LIB_TRUE);
    *out_ui = ui;
    return LIB_STATUS_OK;
}

lib_status emulator_presentation_destroy(emulator_presentation *ui)
{
    if (ui == LIB_NULL) return LIB_STATUS_OK;
    kvm_publisher_set_console_status_source(ui->publisher, LIB_NULL, LIB_NULL, LIB_FALSE);
    lib_status status = console_broker_destroy(ui->control.broker);
    lib_status cleanup = kvm_session_destroy(ui->kvm);
    emulator_control_dispose(&ui->control);
    lib_release(ui);
    return status == LIB_STATUS_OK ? cleanup : status;
}

void emulator_presentation_set_run_generation(emulator_presentation *ui, lib_u32 run_generation)
{
    if (ui != LIB_NULL) lib_atomic_u32_store_explicit(&ui->run_generation,
        run_generation, LIB_MEMORY_ORDER_SEQ_CST);
}

lib_status emulator_presentation_apply_action(emulator_presentation *ui, emulator_presentation_action action,
    emulator_session_machine_state state)
{
    lib_status status;
    emulator_presentation_component component;
    if (ui == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    switch (action) {
    case EMULATOR_PRESENTATION_ACTION_NONE: return LIB_STATUS_OK;
    case EMULATOR_PRESENTATION_ACTION_CREATE_WINDOW:
        status = kvm_session_create_window(ui->kvm, emulator_presentation_title(ui, state),
            state != EMULATOR_SESSION_MACHINE_RUNNING);
        component = EMULATOR_PRESENTATION_COMPONENT_WINDOW;
        break;
    case EMULATOR_PRESENTATION_ACTION_CREATE_VM_CONSOLE:
        status = kvm_session_create_console(ui->kvm);
        component = EMULATOR_PRESENTATION_COMPONENT_VM_CONSOLE;
        break;
    case EMULATOR_PRESENTATION_ACTION_BIND_VM_CONSOLE:
    case EMULATOR_PRESENTATION_ACTION_BIND_MONITOR: {
        lib_bool raw = action == EMULATOR_PRESENTATION_ACTION_BIND_VM_CONSOLE;
        lib_console *vm = kvm_session_console(ui->kvm);
        if (!vm) return LIB_STATUS_INVALID_STATE;
        status = console_broker_replace(ui->control.broker,
            raw ? ui->control.monitor : vm, raw ? vm : ui->control.monitor,
            raw ? CONSOLE_BROKER_RAW_EVENTS : CONSOLE_BROKER_COOKED_LINES);
        if (status != LIB_STATUS_OK) return status;
        if (!raw && state != EMULATOR_SESSION_MACHINE_RUNNING) console_broker_request_focus();
        return emulator_presentation_emit_broker(ui, raw);
    }
    case EMULATOR_PRESENTATION_ACTION_DESTROY_VM_CONSOLE:
        status = kvm_session_destroy_console(ui->kvm);
        ui->console_surface = CONSOLE_EMPTY;
        component = EMULATOR_PRESENTATION_COMPONENT_VM_CONSOLE;
        break;
    case EMULATOR_PRESENTATION_ACTION_DESTROY_WINDOW:
        status = kvm_session_destroy_window(ui->kvm);
        component = EMULATOR_PRESENTATION_COMPONENT_WINDOW;
        break;
    default: return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (status != LIB_STATUS_OK) return status;
    return emulator_presentation_emit_component(ui, component,
        action == EMULATOR_PRESENTATION_ACTION_CREATE_WINDOW || action == EMULATOR_PRESENTATION_ACTION_CREATE_VM_CONSOLE);
}

lib_status emulator_presentation_set_state(emulator_presentation *ui, emulator_session_machine_state state)
{
    lib_status status;
    if (ui == LIB_NULL) return LIB_STATUS_OK;
    status = kvm_session_set_title(ui->kvm, emulator_presentation_title(ui, state));
    if (status == LIB_STATUS_OK &&
        (state == EMULATOR_SESSION_MACHINE_RUNNING || state == EMULATOR_SESSION_MACHINE_PAUSED))
        status = kvm_session_set_frozen(ui->kvm, state == EMULATOR_SESSION_MACHINE_PAUSED);
    return status;
}

lib_status emulator_presentation_produce_console_status(void *context, kvm_console_text_frame *frame)
{
    const emulator_presentation *ui = context;
    const char *text = ui->graphics_console_status_text;
    lib_size index;
    lib_size row = 0u, column = 0u;
    lib_status status = kvm_console_frame_prepare(frame, 80u, 25u, 80u);
    if (status != LIB_STATUS_OK) return status;
    frame->base.cursor_mode = KVM_CURSOR_DISABLED;
    frame->base.font_height = 0u;
    lib_memory_set(frame->base.text_palette, 0, sizeof(frame->base.text_palette));
    frame->base.cursor_column = -1;
    frame->base.cursor_row = -1;
    frame->base.text_palette[7] = 0xc0c0c0u;
    for (index = 0u; index < frame->base.capacity; ++index)
        frame->base.cells[index] = (kvm_text_cell){ ' ', 0u, 7u, 0u, 0u };
    for (index = 0u; index < 256u; ++index) {
        lib_u16 character = index >= 32u && index < 127u ? (lib_u16)index : ' ';
        frame->characters->primary[index] = character;
        frame->characters->secondary[index] = character;
    }
    for (index = 0u; text != LIB_NULL && text[index] != '\0'; ++index) {
        if (text[index] == '\r') continue;
        if (text[index] == '\n') { ++row; column = 0u; continue; }
        if (row < frame->base.text_rows && column < frame->base.text_columns)
            frame->base.cells[row * frame->base.stride + column].glyph_index = (lib_u8)text[index];
        ++column;
    }
    return LIB_STATUS_OK;
}

lib_bool emulator_presentation_observe(emulator_presentation *ui, lib_u32 run_generation,
    lib_u32 *out_sequence, lib_bool *out_graphics)
{
    return kvm_publisher_read_presentation(ui->publisher, run_generation,
        out_sequence, out_graphics);
}

lib_status emulator_presentation_publish_frame(emulator_presentation *ui, lib_bool graphics, lib_u32 sequence,
    lib_bool window_actual, lib_bool vm_console_current,
    lib_bool console_status_surface)
{
    lib_status status;
    lib_bool show_status;
    if (ui == LIB_NULL || ui->publisher == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (graphics && vm_console_current && !console_status_surface) return LIB_STATUS_UNSUPPORTED;
    show_status = graphics && console_status_surface;
    status = kvm_session_publish_frame(ui->kvm, sequence, window_actual,
        vm_console_current && !(show_status && ui->console_surface == CONSOLE_STATUS));
    if (status == LIB_STATUS_OK && vm_console_current) {
        if (!show_status && !window_actual && ui->console_surface != CONSOLE_GUEST)
            console_broker_request_focus();
        /* A retiring Window still owns focus until its completion arrives. */
        ui->console_surface = show_status ? CONSOLE_STATUS :
            (window_actual ? CONSOLE_EMPTY : CONSOLE_GUEST);
    }
    return status;
}

lib_status emulator_presentation_write_monitor(emulator_presentation *ui, const char *text)
{
    return ui == LIB_NULL || text == LIB_NULL ? LIB_STATUS_INVALID_ARGUMENT :
        emulator_control_write(&ui->control, text);
}

lib_status emulator_presentation_request_monitor_line(emulator_presentation *ui)
{
    return ui == LIB_NULL ? LIB_STATUS_INVALID_ARGUMENT :
        emulator_control_request_line(&ui->control);
}

lib_status emulator_presentation_cancel_monitor_line(emulator_presentation *ui, lib_bool *out_completed)
{
    return ui == LIB_NULL ? LIB_STATUS_INVALID_ARGUMENT :
        emulator_control_cancel_line(&ui->control, out_completed);
}
