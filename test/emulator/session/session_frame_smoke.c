#include "../../kvm/session/probe_interface.h"
#include "lib/types/test_interface.h"
#include "kvm/types/frame_interface.h"
#include "emulator/session/session_interface.h"
#include "emulator/session/presentation_interface.h"

static kvm_types_window_frame emulator_session_test_published;
static lib_bool emulator_session_test_publication_ready, emulator_session_test_advance_after_stamp;
static lib_u32 emulator_session_test_current_run = 7u, emulator_session_test_published_run = 7u, emulator_session_test_copies, emulator_session_test_deliveries;
static lib_u32 emulator_session_test_delivered_sequence;
static lib_bool emulator_session_test_delivered_graphics, emulator_session_test_delivered_status;
#include "../machine/input_probe_interface.h"
static emulator_machine *emulator_session_test_machine;
static void emulator_session_test_generation(lib_u32 run)
{
    emulator_session_test_current_run = run;
    emulator_machine_test_stage(emulator_session_test_machine, EMULATOR_MACHINE_RUNNING, run);
}
lib_bool emulator_session_presentation_observe(emulator_session_presentation *presentation, lib_u32 run_generation,
    lib_u32 *out_sequence, lib_bool *out_graphics)
{
    lib_test_assert(presentation == (emulator_session_presentation *)&emulator_session_test_published);
    ++emulator_session_test_copies;
    if (!emulator_session_test_publication_ready || run_generation != emulator_session_test_published_run) return LIB_FALSE;
    *out_sequence = emulator_session_test_published.sequence;
    *out_graphics = emulator_session_test_published.graphics != LIB_NULL;
    return LIB_TRUE;
}

/* Run the production completion consumer with publication independently ahead
 * of its queued notification. No timing guess or second reducer is involved. */
#include "emulator/session/session.c"

lib_status emulator_session_presentation_create(const emulator_session_presentation_options *options,
    emulator_session_presentation_event_sink sink, void *context, emulator_session_presentation **out_presentation)
{
    (void)options; (void)sink; (void)context; (void)out_presentation;
    lib_test_assert(LIB_FALSE); /* Invalid session options must fail before UI creation. */
    return LIB_STATUS_INTERNAL_ERROR;
}
lib_status emulator_session_presentation_destroy(emulator_session_presentation *presentation)
{ lib_test_assert(presentation == LIB_NULL); return LIB_STATUS_OK; }

static kvm_session *emulator_session_test_kvm;

kvm_session *emulator_session_presentation_kvm(const emulator_session_presentation *presentation)
{
    (void)presentation;
    return emulator_session_test_kvm;
}

void emulator_session_presentation_set_run_generation(emulator_session_presentation *presentation, lib_u32 run)
{
    (void)presentation;
    lib_test_assert(run == emulator_session_test_current_run);
    if (emulator_session_test_advance_after_stamp) emulator_session_test_generation(emulator_session_test_current_run + 1u);
}
lib_status emulator_session_presentation_apply_action(emulator_session_presentation *presentation, kvm_session_surface_action action, emulator_session_machine_state state)
{ (void)presentation; (void)action; (void)state; return LIB_STATUS_OK; }
lib_status emulator_session_presentation_set_state(emulator_session_presentation *presentation, emulator_session_machine_state state)
{ (void)presentation; (void)state; return LIB_STATUS_OK; }
lib_status emulator_session_presentation_write_monitor(emulator_session_presentation *presentation, const char *text)
{ (void)presentation; (void)text; return LIB_STATUS_OK; }
lib_status emulator_session_presentation_request_monitor_line(emulator_session_presentation *presentation)
{ (void)presentation; return LIB_STATUS_OK; }
lib_status emulator_session_presentation_cancel_monitor_line(emulator_session_presentation *presentation, lib_bool *out_completed)
{ (void)presentation; *out_completed = LIB_FALSE; return LIB_STATUS_OK; }
lib_status emulator_session_presentation_publish_frame(emulator_session_presentation *presentation, lib_bool graphics, lib_u32 sequence,
    lib_bool window, lib_bool console)
{
    lib_test_assert(presentation == (emulator_session_presentation *)&emulator_session_test_published);
    const kvm_types_window_frame *frame = &emulator_session_test_published;
    lib_test_assert(graphics == (frame->graphics != LIB_NULL));
    /* An old Window can remain actual until its queued destruction completion;
     * graphics, however, must never publish before Window creation completes. */
    lib_test_assert(console && (!frame->graphics || window));
    if (frame->graphics) {
        /* Delayed notification A receives full B, including A's earlier pixels. */
        lib_test_assert(frame->graphics->width == 4 && frame->graphics->height == 4);
        lib_test_assert(frame->graphics->pixels[0] == 0x123456 && frame->graphics->pixels[15] == 0xabcdef);
    }
    ++emulator_session_test_deliveries;
    emulator_session_test_delivered_sequence = sequence;
    emulator_session_test_delivered_graphics = frame->graphics != LIB_NULL;
    emulator_session_test_delivered_status = graphics && console;
    return LIB_STATUS_OK;
}

static void emulator_session_test_note_viewport(void *context, const kvm_types_window_viewport *viewport)
{
    lib_test_assert(viewport->width == 901u && viewport->height == 680u &&
        viewport->dpi == 144u && viewport->revision == 2u);
    ++*(lib_u32 *)context;
}

static void emulator_session_test_note_reset(void *context, emulator_session_machine_state prior,
    emulator_session_machine_state completed, emulator_session_command_result *out_result)
{
    (void)context;
    (void)out_result;
    lib_test_assert(prior == EMULATOR_SESSION_MACHINE_RUNNING &&
        completed == EMULATOR_SESSION_MACHINE_RESET_COMPLETED);
}

static lib_bool emulator_session_test_input(void *context, const kvm_types_input_event *input)
{
    (void)context; (void)input;
    return LIB_TRUE;
}

static void emulator_session_test_failure(void *context, lib_u64 identity, lib_status status)
{
    (void)context; (void)identity; (void)status;
    lib_test_assert(0);
}

static void emulator_session_test_check_window_control(void)
{
    kvm_session_options options = { .delivery = { .input_sink = emulator_session_test_input,
        .failure_sink = emulator_session_test_failure } };
    lib_test_assert(kvm_session_create(&options, &emulator_session_test_kvm) == LIB_STATUS_OK);
    lib_u64 identity = kvm_session_test_window(emulator_session_test_kvm);
    kvm_types_window_viewport viewport = { 901u, 680u, 144u, 2u };
    kvm_session_test_viewport(viewport);
    lib_u32 calls = 0u;
    emulator_session session = { .command = { .context = &calls, .note_viewport = emulator_session_test_note_viewport } };
    kvm_types_input_event event = { .type = KVM_TYPES_EVENT_WINDOW_VIEWPORT_CHANGED, .origin = { identity + 1u, KVM_TYPES_INPUT_WINDOW } };
    session.state.monitor_actual = EMULATOR_SESSION_MACHINE_RUNNING;
    emulator_session_command_result input_result = {0};
    lib_test_assert(emulator_session_handle_kvm_input(&session, &event, &input_result) && calls == 0u);
    event.origin.identity = identity;
    lib_test_assert(emulator_session_handle_kvm_input(&session, &event, &input_result) && calls == 1u);
    kvm_session_test_viewport(viewport);
    session.command.note_runtime = emulator_session_test_note_reset;
    emulator_session_command_result result = {0};
    emulator_session_complete_runtime(&session, EMULATOR_SESSION_MACHINE_RESET_COMPLETED, &result);
    lib_test_assert(!result.exit_requested && emulator_session_apply_result(&session, &result));
    lib_test_assert(emulator_session_handle_kvm_input(&session, &event, &input_result) && calls == 2u);
    event = (kvm_types_input_event){ .type = KVM_TYPES_EVENT_HOTKEY,
        .data.hotkey.identifier = KVM_TYPES_RELEASE_MOUSE };
    lib_test_assert(emulator_session_handle_kvm_input(&session, &event, &input_result));
    kvm_session_test_fill_controls();
    lib_test_assert(!emulator_session_handle_kvm_input(&session, &event, &input_result));
}

int main(void)
{
    emulator_session_test_check_window_control();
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
    session.machine = emulator_session_test_machine = emulator_machine_test_parked();
    emulator_session_test_generation(7u);
    session.presentation = (emulator_session_presentation *)&emulator_session_test_published;
    emulator_session_state_initialize(&session.state, &(kvm_types_session_selection){ KVM_TYPES_SESSION_CONSOLE }, 0);
    emulator_session_state_note_runtime(&session.state, EMULATOR_SESSION_MACHINE_RUNNING);
    emulator_session_state_note_vm_console(&session.state, 1);
    emulator_session_state_note_current_console(&session.state, 1);
    lib_test_assert(emulator_session_state_note_frame(&session.state, 1u, 0));

    emulator_session_test_publication_ready = LIB_TRUE;
    lib_u32 pixels[16] = {0};
    kvm_types_window_graphics_frame image = { 4u, 4u, 4u, 16u, pixels };
    emulator_session_test_published = (kvm_types_window_frame){ .sequence = 3u, .graphics = &image };
    pixels[0] = 0x123456; /* A changed the first corner. */
    pixels[15] = 0xabcdef; /* B changed the opposite corner. */
    event.kind = EMULATOR_SESSION_EVENT_FRAME_COMPLETED;
    event.run_generation = 7u;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(emulator_session_test_copies == 1u && session.state.observed_frame_sequence == 3u);
    lib_test_assert(session.state.graphics_actual);
    lib_test_assert(session.state.in_flight == KVM_SESSION_SURFACE_CREATE_WINDOW);
    lib_test_assert(emulator_session_test_deliveries == 0u); /* Wait for component completion before publishing. */
    event.kind = EMULATOR_SESSION_EVENT_COMPONENT_COMPLETED;
    event.value.component.component = EMULATOR_SESSION_PRESENTATION_COMPONENT_WINDOW;
    event.run_generation = 6u; /* Pending host work predates run 7. */
    event.value.component.exists = 1;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(emulator_session_test_deliveries == 1u && emulator_session_test_delivered_sequence == 3u &&
        emulator_session_test_delivered_graphics && emulator_session_test_delivered_status);
    event.run_generation = emulator_session_test_current_run;

    event.kind = EMULATOR_SESSION_EVENT_FRAME_COMPLETED;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(emulator_session_test_delivered_sequence == 3u); /* Reobserving never regresses content. */
    emulator_session_test_publication_ready = LIB_FALSE;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(session.state.observed_frame_sequence == 3u &&
        session.state.graphics_actual);
    emulator_session_test_publication_ready = LIB_TRUE;
    emulator_session_test_published_run = 8u; /* Reset advanced between notification and snapshot. */
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(session.state.observed_frame_sequence == 3u);
    /* A new publication after tagging input waits for its own run. */
    emulator_session_test_advance_after_stamp = LIB_TRUE;
    emulator_session_test_published.sequence = 4u;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(emulator_session_test_current_run == 8u && session.state.observed_frame_sequence == 3u);
    emulator_session_test_advance_after_stamp = LIB_FALSE;
    { lib_u32 prior = emulator_session_test_copies;
      lib_test_assert(emulator_session_process_completed(&session, &event));
      lib_test_assert(emulator_session_test_copies == prior); } /* Old-run event rejected before snapshot access. */
    event.run_generation = emulator_session_test_current_run;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(session.state.observed_frame_sequence == 4u && emulator_session_test_delivered_sequence == 4u);
    event.run_generation = emulator_session_test_published_run = 7u;
    emulator_session_test_generation(7u);
    kvm_types_text_frame text = { .text_columns = 80u, .text_rows = 50u, .stride = 80u };
    emulator_session_test_published = (kvm_types_window_frame){ .text = &text };
    emulator_session_test_published.sequence = 5u;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(session.state.observed_frame_sequence == 5u &&
        !session.state.graphics_actual);
    lib_test_assert(session.state.in_flight == KVM_SESSION_SURFACE_DESTROY_WINDOW);
    lib_test_assert(session.state.window_actual && emulator_session_test_delivered_sequence == 5u);
    event.kind = EMULATOR_SESSION_EVENT_COMPONENT_COMPLETED;
    event.value.component.component = EMULATOR_SESSION_PRESENTATION_COMPONENT_WINDOW;
    event.value.component.exists = 0;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(emulator_session_test_delivered_sequence == 5u && !emulator_session_test_delivered_graphics && !emulator_session_test_delivered_status);
    /* First consumption may already be near wrap; zero is never a frame. */
    {
        emulator_session_state state;
        emulator_session_state_initialize(&state, &(kvm_types_session_selection){ KVM_TYPES_SESSION_WINDOW }, 1);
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
    emulator_session_test_published.sequence = 1u;
    event.kind = EMULATOR_SESSION_EVENT_FRAME_COMPLETED;
    lib_u32 before = emulator_session_test_copies;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(emulator_session_test_copies == before + 1u && session.state.observed_frame_sequence == 1u);
    lib_test_assert(session.state.observed_frame_sequence == 1u && emulator_session_test_delivered_sequence == 1u);
    /* Repeated wake hints always inspect the same latest publication. */
    for (lib_u32 i = 0u; i < 4u; ++i) {
        lib_test_assert(emulator_session_process_completed(&session, &event));
        lib_test_assert(emulator_session_test_copies == before + 2u + i && session.state.observed_frame_sequence == 1u);
    }
    before = emulator_session_test_copies;
    emulator_session_test_generation(emulator_session_test_published_run = 8u);
    emulator_session_test_published.sequence = 2u;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(emulator_session_test_copies == before); /* Old run cannot cross the wrap boundary. */
    emulator_session_state_note_runtime(&session.state, EMULATOR_SESSION_MACHINE_STOPPED);
    emulator_session_state_note_runtime(&session.state, EMULATOR_SESSION_MACHINE_RUNNING);
    event.run_generation = emulator_session_test_current_run;
    lib_test_assert(emulator_session_process_completed(&session, &event));
    lib_test_assert(emulator_session_test_copies == before + 1u && session.state.observed_frame_sequence == 2u);
    lib_test_assert(kvm_session_destroy(emulator_session_test_kvm) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_destroy(session.machine) == LIB_STATUS_OK);
    return 0;
}
