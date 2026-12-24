#include "lib/types/test_interface.h"
#include "kvm/types/frame_interface.h"
#include "emulator/session/session_interface.h"
#include "emulator/session/presentation_interface.h"

static kvm_window_frame published;
static lib_bool publication_ready, advance_after_stamp;
static lib_u32 current_run = 7u, published_run = 7u, copies, deliveries;
static lib_u32 delivered_sequence;
static lib_bool delivered_graphics, delivered_status;
static lib_u32 fake_run(const emulator_machine *machine)
{ (void)machine; return current_run; }
lib_bool emulator_presentation_observe(emulator_presentation *ui, lib_u32 run,
    lib_u32 *sequence, lib_bool *graphics)
{
    lib_test_assert(ui == (emulator_presentation *)&published);
    ++copies;
    if (!publication_ready || run != published_run) return LIB_FALSE;
    *sequence = published.sequence;
    *graphics = published.graphics != LIB_NULL;
    return LIB_TRUE;
}

/* Run the production completion consumer with publication independently ahead
 * of its queued notification. No timing guess or second reducer is involved. */
#define emulator_machine_run_generation fake_run
#include "emulator/session/session.c"
#undef emulator_machine_run_generation

lib_status emulator_presentation_create(const emulator_presentation_options *options,
    emulator_presentation_event_sink sink, void *context, emulator_presentation **out)
{
    (void)options; (void)sink; (void)context; (void)out;
    lib_test_assert(LIB_FALSE); /* Invalid session options must fail before UI creation. */
    return LIB_STATUS_INTERNAL_ERROR;
}
lib_status emulator_presentation_destroy(emulator_presentation *ui)
{ lib_test_assert(ui == LIB_NULL); return LIB_STATUS_OK; }

kvm_session *emulator_presentation_kvm(const emulator_presentation *ui)
{ return (kvm_session *)ui; }

const kvm_session_selection *kvm_session_get_selection(const kvm_session *ui)
{
    static kvm_session_selection selection;
    (void)ui;
    return &selection;
}

static lib_status hotkey_status;

lib_status kvm_session_handle_hotkey(kvm_session *ui,
    const kvm_input_event *event, lib_bool *handled)
{
    (void)ui;
    (void)event;
    *handled = LIB_TRUE;
    return hotkey_status;
}

void emulator_presentation_set_run_generation(emulator_presentation *ui, lib_u32 run)
{
    (void)ui;
    lib_test_assert(run == current_run);
    if (advance_after_stamp) ++current_run;
}
lib_status emulator_presentation_apply_action(emulator_presentation *ui, kvm_surface_action action, emulator_session_machine_state state)
{ (void)ui; (void)action; (void)state; return LIB_STATUS_OK; }
lib_status emulator_presentation_set_state(emulator_presentation *ui, emulator_session_machine_state state)
{ (void)ui; (void)state; return LIB_STATUS_OK; }
lib_status emulator_presentation_write_monitor(emulator_presentation *ui, const char *text)
{ (void)ui; (void)text; return LIB_STATUS_OK; }
lib_status emulator_presentation_request_monitor_line(emulator_presentation *ui)
{ (void)ui; return LIB_STATUS_OK; }
lib_status emulator_presentation_cancel_monitor_line(emulator_presentation *ui, lib_bool *out_completed)
{ (void)ui; *out_completed = LIB_FALSE; return LIB_STATUS_OK; }
lib_status emulator_presentation_publish_frame(emulator_presentation *ui, lib_bool graphics, lib_u32 sequence,
    lib_bool window, lib_bool console)
{
    lib_test_assert(ui == (emulator_presentation *)&published);
    const kvm_window_frame *frame = &published;
    lib_test_assert(graphics == (frame->graphics != LIB_NULL));
    /* An old Window can remain actual until its queued destruction completion;
     * graphics, however, must never publish before Window creation completes. */
    lib_test_assert(console && (!frame->graphics || window));
    if (frame->graphics) {
        /* Delayed notification A receives full B, including A's earlier pixels. */
        lib_test_assert(frame->graphics->width == 4 && frame->graphics->height == 4);
        lib_test_assert(frame->graphics->pixels[0] == 0x123456 && frame->graphics->pixels[15] == 0xabcdef);
    }
    ++deliveries;
    delivered_sequence = sequence;
    delivered_graphics = frame->graphics != LIB_NULL;
    delivered_status = graphics && console;
    return LIB_STATUS_OK;
}
lib_bool kvm_session_take_viewport(kvm_session *ui, lib_u64 source_identity,
    kvm_window_viewport *out_viewport)
{
    (void)ui;
    if (source_identity != 17u) return LIB_FALSE;
    *out_viewport = (kvm_window_viewport){ 901u, 680u, 144u, 2u };
    return LIB_TRUE;
}

static void note_viewport(void *context, const kvm_window_viewport *viewport)
{
    lib_test_assert(viewport->width == 901u && viewport->height == 680u &&
        viewport->dpi == 144u && viewport->revision == 2u);
    ++*(lib_u32 *)context;
}

static void note_reset(void *context, emulator_session_machine_state prior,
    emulator_session_machine_state completed, emulator_session_command_result *result)
{
    (void)context;
    (void)result;
    lib_test_assert(prior == EMULATOR_SESSION_MACHINE_RUNNING &&
        completed == EMULATOR_SESSION_MACHINE_RESET_COMPLETED);
}

static void check_window_control(void)
{
    lib_u32 calls = 0u;
    emulator_session session = { .command = { .context = &calls, .note_viewport = note_viewport } };
    kvm_input_event event = { .type = KVM_EVENT_WINDOW_VIEWPORT_CHANGED, .origin = { 16u, KVM_INPUT_WINDOW } };
    session.state.monitor_actual = EMULATOR_SESSION_MACHINE_RUNNING;
    emulator_session_command_result input_result = {0};
    lib_test_assert(emulator_session_handle_kvm_input(&session, &event, &input_result) && calls == 0u);
    event.origin.identity = 17u;
    lib_test_assert(emulator_session_handle_kvm_input(&session, &event, &input_result) && calls == 1u);
    session.command.note_runtime = note_reset;
    emulator_session_command_result result = {0};
    emulator_session_complete_runtime(&session, EMULATOR_SESSION_MACHINE_RESET_COMPLETED, &result);
    lib_test_assert(!result.exit_requested && emulator_session_apply_result(&session, &result));
    lib_test_assert(emulator_session_handle_kvm_input(&session, &event, &input_result) && calls == 2u);
    event.type = KVM_EVENT_HOTKEY;
    lib_test_assert(emulator_session_handle_kvm_input(&session, &event, &input_result));
    hotkey_status = LIB_STATUS_LIMIT_EXCEEDED;
    lib_test_assert(!emulator_session_handle_kvm_input(&session, &event, &input_result));
}

int main(void)
{
    check_window_control();
    static emulator_session session;
    emulator_session_event event = { 0 };
    emulator_session *output = &session;
    emulator_session_options options = { 0 };
    lib_test_assert(emulator_session_create(LIB_NULL, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(emulator_session_create(LIB_NULL, &output)
        == LIB_STATUS_INVALID_ARGUMENT && output == LIB_NULL);
    output = &session;
    lib_test_assert(emulator_session_create(&options, &output)
        == LIB_STATUS_INVALID_ARGUMENT && output == LIB_NULL);
    /* Opaque handles are never dereferenced by the fakes. */
    session.machine = (emulator_machine *)&current_run;
    session.ui = (emulator_presentation *)&published;
    emulator_session_state_initialize(&session.state, &(kvm_session_selection){ KVM_SESSION_CONSOLE }, 0);
    emulator_session_state_note_runtime(&session.state, EMULATOR_SESSION_MACHINE_RUNNING);
    emulator_session_state_note_vm_console(&session.state, 1);
    emulator_session_state_note_current_console(&session.state, 1);
    lib_test_assert(emulator_session_state_note_frame(&session.state, 1u, 0));

    publication_ready = LIB_TRUE;
    lib_u32 pixels[16] = {0};
    kvm_window_graphics_frame image = { 4u, 4u, 4u, 16u, pixels };
    published = (kvm_window_frame){ .sequence = 3u, .graphics = &image };
    pixels[0] = 0x123456; /* A changed the first corner. */
    pixels[15] = 0xabcdef; /* B changed the opposite corner. */
    event.kind = EMULATOR_SESSION_EVENT_FRAME_COMPLETED;
    event.run_generation = 7u;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(copies == 1u && session.state.observed_frame_sequence == 3u);
    lib_test_assert(session.state.graphics_actual);
    lib_test_assert(session.state.in_flight == KVM_SURFACE_CREATE_WINDOW);
    lib_test_assert(deliveries == 0u); /* Wait for component completion before publishing. */
    event.kind = EMULATOR_SESSION_EVENT_COMPONENT_COMPLETED;
    event.value.component.component = EMULATOR_PRESENTATION_COMPONENT_WINDOW;
    event.run_generation = 6u; /* Pending host work predates run 7. */
    event.value.component.exists = 1;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(deliveries == 1u && delivered_sequence == 3u &&
        delivered_graphics && delivered_status);
    event.run_generation = current_run;

    event.kind = EMULATOR_SESSION_EVENT_FRAME_COMPLETED;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(delivered_sequence == 3u); /* Reobserving never regresses content. */
    publication_ready = LIB_FALSE;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(session.state.observed_frame_sequence == 3u &&
        session.state.graphics_actual);
    publication_ready = LIB_TRUE;
    published_run = 8u; /* Reset advanced between notification and snapshot. */
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(session.state.observed_frame_sequence == 3u);
    /* A new publication after tagging input waits for its own run. */
    advance_after_stamp = LIB_TRUE;
    published.sequence = 4u;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(current_run == 8u && session.state.observed_frame_sequence == 3u);
    advance_after_stamp = LIB_FALSE;
    { lib_u32 prior = copies;
      lib_test_assert(emulator_session_process_completed(&session, &event));
      lib_test_assert(copies == prior); } /* Old-run event rejected before snapshot access. */
    event.run_generation = current_run;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(session.state.observed_frame_sequence == 4u && delivered_sequence == 4u);
    event.run_generation = current_run = published_run = 7u;
    kvm_text_frame text = { .text_columns = 80u, .text_rows = 50u, .stride = 80u };
    published = (kvm_window_frame){ .text = &text };
    published.sequence = 5u;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(session.state.observed_frame_sequence == 5u &&
        !session.state.graphics_actual);
    lib_test_assert(session.state.in_flight == KVM_SURFACE_DESTROY_WINDOW);
    lib_test_assert(session.state.window_actual && delivered_sequence == 5u);
    event.kind = EMULATOR_SESSION_EVENT_COMPONENT_COMPLETED;
    event.value.component.component = EMULATOR_PRESENTATION_COMPONENT_WINDOW;
    event.value.component.exists = 0;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(delivered_sequence == 5u && !delivered_graphics && !delivered_status);
    /* First consumption may already be near wrap; zero is never a frame. */
    {
        emulator_session_state state;
        emulator_session_state_initialize(&state, &(kvm_session_selection){ KVM_SESSION_WINDOW }, 1);
        lib_test_assert(!emulator_session_state_note_frame(&state, 0u, 1));
        lib_test_assert(emulator_session_state_note_frame(&state, LIB_UINT32_MAX, 0));
        lib_test_assert(emulator_session_state_note_frame(&state, 1u, 1));
        lib_test_assert(!emulator_session_state_note_frame(&state, LIB_UINT32_MAX, 0));
        lib_test_assert(!emulator_session_state_note_frame(&state, 1u, 0));
        lib_test_assert(!emulator_session_state_note_frame(&state, 0u, 0));
        lib_test_assert(state.observed_frame_sequence == 1u && state.graphics_actual);
        /* Half-range is ambiguous and must not be accepted as newer. */
        lib_test_assert(!emulator_session_state_note_frame(&state, 0x80000001u, 0));
        lib_test_assert(emulator_session_state_note_frame(&state, 0x80000000u, 0));
    }
    session.state.observed_frame_sequence = LIB_UINT32_MAX - 1u;
    published.sequence = 1u;
    event.kind = EMULATOR_SESSION_EVENT_FRAME_COMPLETED;
    lib_u32 before = copies;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(copies == before + 1u && session.state.observed_frame_sequence == 1u);
    lib_test_assert(session.state.observed_frame_sequence == 1u && delivered_sequence == 1u);
    /* Repeated wake hints always inspect the same latest publication. */
    for (lib_u32 i = 0u; i < 4u; ++i) {
        lib_test_assert(emulator_session_process_completed(&session, &event));
        lib_test_assert(copies == before + 2u + i && session.state.observed_frame_sequence == 1u);
    }
    before = copies;
    current_run = published_run = 8u;
    published.sequence = 2u;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(copies == before); /* Old run cannot cross the wrap boundary. */
    emulator_session_state_note_runtime(&session.state, EMULATOR_SESSION_MACHINE_STOPPED);
    emulator_session_state_note_runtime(&session.state, EMULATOR_SESSION_MACHINE_RUNNING);
    event.run_generation = current_run;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(copies == before + 1u && session.state.observed_frame_sequence == 2u);
    return 0;
}
