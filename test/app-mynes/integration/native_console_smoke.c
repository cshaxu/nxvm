#include "kvm/base/publisher_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include <windows.h>

#include "product/command_interface.h"
#include "emulator/product/monitor_interface.h"
#include "emulator/machine/machine_interface.h"
#include "emulator/session/session_interface.h"
#include "emulator/session/presentation_interface.h"
#include "machine/driver_interface.h"
#include "lib/storage/file_interface.h"

#define APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH "mynes-native-console-fixture.nes"
#define APP_MYNES_TEST_INTEGRATION_CONSOLE_COLUMNS 80
#define APP_MYNES_TEST_INTEGRATION_CONSOLE_ROWS 25

typedef struct app_mynes_test_integration_native_console_fixture
{
    app_mynes_machine_driver *driver;
    emulator_machine *machine;
    emulator_session *session;
    app_mynes_product_command_context command;
    HANDLE session_thread;
    lib_i32 session_result;
} app_mynes_test_integration_native_console_fixture;

typedef struct app_mynes_test_integration_console_image
{
    CHAR_INFO cells[APP_MYNES_TEST_INTEGRATION_CONSOLE_COLUMNS * APP_MYNES_TEST_INTEGRATION_CONSOLE_ROWS];
} app_mynes_test_integration_console_image;

static void app_mynes_test_integration_write_fixture(void)
{
    lib_u8 bytes[16u + 16384u];
    lib_storage_file_writer *writer = LIB_NULL;
    static const lib_u8 program[] = {
        0x78u, 0xa9u, 0u, 0x8du, 0u, 0x20u,
        0xa9u, 0x3fu, 0x8du, 6u, 0x20u, 0xa9u, 0u, 0x8du, 6u, 0x20u,
        0xa9u, 0x0fu, 0x8du, 7u, 0x20u, 0xa9u, 0x21u, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 6u, 0x20u, 0xa9u, 0u, 0x8du, 6u, 0x20u,
        0xa9u, 0xffu, 0x8du, 7u, 0x20u, 0xa9u, 0xffu, 0x8du, 7u, 0x20u,
        0xa9u, 0xffu, 0x8du, 7u, 0x20u, 0xa9u, 0xffu, 0x8du, 7u, 0x20u,
        0xa9u, 0xffu, 0x8du, 7u, 0x20u, 0xa9u, 0xffu, 0x8du, 7u, 0x20u,
        0xa9u, 0xffu, 0x8du, 7u, 0x20u, 0xa9u, 0xffu, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 7u, 0x20u, 0xa9u, 0u, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 7u, 0x20u, 0xa9u, 0u, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 7u, 0x20u, 0xa9u, 0u, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 7u, 0x20u, 0xa9u, 0u, 0x8du, 7u, 0x20u,
        0xa9u, 0x0au, 0x8du, 1u, 0x20u,
        0xa9u, 1u, 0x8du, 0x16u, 0x40u, 0xa9u, 0u, 0x8du, 0x16u, 0x40u,
        0xadu, 0x16u, 0x40u, 0x29u, 1u, 0xf0u, 4u,
        0xa9u, 0x2au, 0xd0u, 2u, 0xa9u, 0x21u, 0x85u, 0u,
        0xa9u, 0x3fu, 0x8du, 6u, 0x20u, 0xa9u, 1u, 0x8du, 6u, 0x20u,
        0xa5u, 0u, 0x8du, 7u, 0x20u, 0x4cu, 0x79u, 0x80u};

    lib_memory_set(bytes, 0, sizeof(bytes));
    bytes[0] = 'N';
    bytes[1] = 'E';
    bytes[2] = 'S';
    bytes[3] = 0x1au;
    bytes[4] = 1u;
    lib_memory_copy(bytes + 16u, program, sizeof(program));
    bytes[16u + 0x3ffcu] = 0u;
    bytes[16u + 0x3ffdu] = 0x80u;
    lib_test_assert(lib_storage_file_writer_open(APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH,
                                        LIB_STORAGE_FILE_WRITER_TRUNCATE, &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write(writer, bytes, sizeof(bytes)) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
}

static void app_mynes_test_integration_state_sink(void *opaque, emulator_machine_state state, lib_u32 generation)
{
    app_mynes_test_integration_native_console_fixture *fixture = opaque;
    emulator_session_machine_state session_state = EMULATOR_SESSION_MACHINE_ERROR;

    switch (state)
    {
    case EMULATOR_MACHINE_STOPPED:
        session_state = EMULATOR_SESSION_MACHINE_STOPPED;
        break;
    case EMULATOR_MACHINE_RUNNING:
        session_state = EMULATOR_SESSION_MACHINE_RUNNING;
        break;
    case EMULATOR_MACHINE_PAUSED:
        session_state = EMULATOR_SESSION_MACHINE_PAUSED;
        break;
    case EMULATOR_MACHINE_RESET_COMPLETED:
        session_state = EMULATOR_SESSION_MACHINE_RESET_COMPLETED;
        break;
    case EMULATOR_MACHINE_STARTING:
        session_state = EMULATOR_SESSION_MACHINE_INIT;
        break;
    case EMULATOR_MACHINE_ERROR:
        break;
    }
    lib_test_assert(emulator_session_enqueue_runtime_completed(fixture->session, session_state,
                                                    generation));
}

static void app_mynes_test_integration_frame_sink(void *opaque, lib_u32 sequence, lib_bool graphics,
                       lib_u32 generation)
{
    app_mynes_test_integration_native_console_fixture *fixture = opaque;
    (void)sequence;
    (void)graphics;
    lib_test_assert(emulator_session_enqueue_frame_completed(fixture->session, generation));
}

static DWORD WINAPI app_mynes_test_integration_run_session(void *opaque)
{
    app_mynes_test_integration_native_console_fixture *fixture = opaque;
    fixture->session_result = emulator_session_run(fixture->session);
    return 0u;
}

static void app_mynes_test_integration_wait_for_machine_state(emulator_machine *machine,
                                   emulator_machine_state expected)
{
    DWORD started = GetTickCount();
    do
    {
        if (emulator_machine_state_get(machine) == expected)
            return;
        Sleep(10u);
    } while (GetTickCount() - started < 10000u);
    lib_test_assert(!"machine did not reach the expected lifecycle state");
}

static void app_mynes_test_integration_submit_line(app_mynes_test_integration_native_console_fixture *fixture, const char *text)
{
    emulator_session_presentation_event event = {0};
    lib_size length = lib_text_length(text);
    lib_test_assert(length < sizeof(event.value.line.text));
    event.kind = EMULATOR_SESSION_PRESENTATION_EVENT_MONITOR_LINE;
    lib_memory_copy(event.value.line.text, text, length);
    event.value.line.length = (lib_u32)length;
    lib_test_assert(emulator_session_enqueue_presentation_event(fixture->session, &event));
}

static void app_mynes_test_integration_send_key_state(HANDLE input, WORD key, BOOL pressed)
{
    INPUT_RECORD record = {0};
    DWORD written = 0u;

    record.EventType = KEY_EVENT;
    record.Event.KeyEvent.bKeyDown = pressed;
    record.Event.KeyEvent.wRepeatCount = 1u;
    record.Event.KeyEvent.wVirtualKeyCode = key;
    record.Event.KeyEvent.wVirtualScanCode = (WORD)MapVirtualKeyW(key,
                                                                  MAPVK_VK_TO_VSC);
    record.Event.KeyEvent.uChar.UnicodeChar = (WCHAR)key;
    lib_test_assert(WriteConsoleInputW(input, &record, 1u, &written));
    lib_test_assert(written == 1u);
}

static void app_mynes_test_integration_pause_with_escape(HANDLE input, emulator_machine *machine)
{
    DWORD started = GetTickCount();

    do
    {
        if (emulator_machine_state_get(machine) == EMULATOR_MACHINE_PAUSED)
            return;
        /* Resume reports RUNNING before the raw Console reader has completed
         * its broker takeover. Retry the physical Esc cycle until that reader
         * owns input, rather than assuming an arbitrary scheduling delay. */
        app_mynes_test_integration_send_key_state(input, VK_ESCAPE, FALSE);
        app_mynes_test_integration_send_key_state(input, VK_ESCAPE, TRUE);
        Sleep(100u);
    } while (GetTickCount() - started < 10000u);
    lib_test_assert(!"Esc did not pause the native Console");
}

static void app_mynes_test_integration_capture_console(HANDLE output, app_mynes_test_integration_console_image *image)
{
    COORD size = {APP_MYNES_TEST_INTEGRATION_CONSOLE_COLUMNS, APP_MYNES_TEST_INTEGRATION_CONSOLE_ROWS};
    COORD origin = {0, 0};
    SMALL_RECT area = {0, 0, APP_MYNES_TEST_INTEGRATION_CONSOLE_COLUMNS - 1, APP_MYNES_TEST_INTEGRATION_CONSOLE_ROWS - 1};
    lib_test_assert(ReadConsoleOutputW(output, image->cells, size, origin, &area));
}

static lib_bool app_mynes_test_integration_image_differs(const app_mynes_test_integration_console_image *left, const app_mynes_test_integration_console_image *right)
{
    return lib_memory_compare(left->cells, right->cells, sizeof(left->cells)) != 0 ? LIB_TRUE : LIB_FALSE;
}

/* CONOUT$ binds at open time. Wait for raw input and a painted NES
   text surface (hidden cursor) before keeping the active buffer. */
static HANDLE app_mynes_test_integration_wait_for_frame(kvm_base_publisher *publisher, lib_u32 generation, HANDLE input, app_mynes_test_integration_console_image *image)
{
    DWORD started = GetTickCount();
    do
    {
        DWORD mode;
        lib_u32 sequence;
        lib_bool graphics;
        lib_test_assert(GetConsoleMode(input, &mode));
        if (!(mode & (ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT | ENABLE_PROCESSED_INPUT)) &&
            kvm_base_publisher_read_presentation(publisher, generation, &sequence, &graphics) &&
            sequence != 0u && !graphics)
        {
            CONSOLE_CURSOR_INFO cursor;
            HANDLE output = CreateFileA("CONOUT$", GENERIC_READ | GENERIC_WRITE,
                FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0u, NULL);
            lib_test_assert(output != INVALID_HANDLE_VALUE);
            lib_test_assert(GetConsoleCursorInfo(output, &cursor));
            if (!cursor.bVisible)
            {
                app_mynes_test_integration_capture_console(output, image);
                return output;
            }
            CloseHandle(output);
        }
        Sleep(10u);
    } while (GetTickCount() - started < 3000u);
    lib_test_assert(!"raw Console did not display a text frame");
    return INVALID_HANDLE_VALUE;
}

static void app_mynes_test_integration_wait_for_changed_image(HANDLE input, HANDLE output,
                                   const app_mynes_test_integration_console_image *before)
{
    app_mynes_test_integration_console_image after;
    DWORD started = GetTickCount();
    DWORD last_input = started;
    do
    {
        app_mynes_test_integration_capture_console(output, &after);
        if (app_mynes_test_integration_image_differs(before, &after))
            return;
        /* The native reader may complete its raw-input cutover after the first
         * record.  Reissue a physical press cycle until a guest frame consumes
         * it; the 100 ms held interval exceeds the fixture's pad polling loop. */
        if (GetTickCount() - last_input >= 100u)
        {
            app_mynes_test_integration_send_key_state(input, 'K', FALSE);
            app_mynes_test_integration_send_key_state(input, 'K', TRUE);
            last_input = GetTickCount();
        }
        Sleep(10u);
    } while (GetTickCount() - started < 10000u);
    lib_test_assert(!"native Console did not present changed text cells");
}

int main(void)
{
    app_mynes_test_integration_native_console_fixture fixture = {0};
    emulator_machine_driver driver;
    emulator_session_options session_options;
    kvm_base_hotkey_registry hotkeys;
    app_mynes_test_integration_console_image idle;
    HANDLE input;
    HANDLE output;

    (void)FreeConsole();
    lib_test_assert(AllocConsole());
    if (GetConsoleWindow() != NULL)
        ShowWindow(GetConsoleWindow(), SW_HIDE);
    input = CreateFileA("CONIN$", GENERIC_READ | GENERIC_WRITE,
                        FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0u, NULL);
    lib_test_assert(input != INVALID_HANDLE_VALUE);
    app_mynes_test_integration_write_fixture();
    lib_test_assert(app_mynes_machine_driver_create(&fixture.driver, &(app_mynes_machine_driver_options){
                                                   .text_output = LIB_TRUE}) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_machine_driver_make_driver(fixture.driver, &driver) == LIB_STATUS_OK);
    kvm_base_publisher publisher;
    lib_test_assert(kvm_base_publisher_initialize(&publisher) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_create(&driver, kvm_base_publisher_output(&publisher), &fixture.machine) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_set_removable_media(fixture.machine, APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH,
                                              LIB_STORAGE_MEDIUM_READONLY));
    app_mynes_product_command_initialize(&fixture.command, fixture.machine, LIB_TRUE);
    session_options = (emulator_session_options){
        .initial_state = EMULATOR_SESSION_MACHINE_STOPPED,
        .console_control = LIB_TRUE,
        .machine = fixture.machine,
        .command = {
            .context = &fixture.command.monitor,
            .open = emulator_product_monitor_provider_open,
            .reject_line = emulator_product_monitor_provider_reject_line,
            .submit_line = app_mynes_product_command_submit_line,
            .handle_hotkey = app_mynes_product_command_handle_hotkey,
            .note_runtime = app_mynes_product_command_note_runtime}};
    kvm_base_hotkey_registry_initialize(&hotkeys);
    lib_test_assert(kvm_base_hotkey_registry_register(&hotkeys,
        &(kvm_base_hotkey_registration){LIB_KEY_ESCAPE, 0u, "pause-toggle", LIB_FALSE}) == LIB_STATUS_OK);
    session_options.presentation = (emulator_session_presentation_options){
        .publisher = &publisher,
        .kvm = {.window.component.hotkeys = hotkeys, .console.hotkeys = hotkeys},
        .running_window_title = "MyNes native Console smoke (Running)",
        .paused_window_title = "MyNes native Console smoke (Paused)",
        .graphics_console_status_text = "NES video requires a window."};
    lib_test_assert(emulator_session_create(&session_options, &fixture.session) == LIB_STATUS_OK);
    emulator_machine_set_state_sink(fixture.machine, app_mynes_test_integration_state_sink, &fixture);
    emulator_machine_set_frame_sink(fixture.machine, app_mynes_test_integration_frame_sink, &fixture);
    fixture.session_thread = CreateThread(NULL, 0u, app_mynes_test_integration_run_session, &fixture, 0u, NULL);
    lib_test_assert(fixture.session_thread != NULL);

    Sleep(50u);
    lib_test_assert(emulator_machine_state_get(fixture.machine) == EMULATOR_MACHINE_STOPPED);
    app_mynes_test_integration_submit_line(&fixture, "start");
    app_mynes_test_integration_wait_for_machine_state(fixture.machine, EMULATOR_MACHINE_RUNNING);
    output = app_mynes_test_integration_wait_for_frame(&publisher, emulator_machine_run_generation(fixture.machine), input, &idle);
    lib_test_assert(FlushConsoleInputBuffer(input));
    /* Keep K down until a guest frame observes it; an immediate up record
       would let the serial pad poll see only the released state. */
    app_mynes_test_integration_send_key_state(input, 'K', TRUE);
    app_mynes_test_integration_wait_for_changed_image(input, output, &idle);
    app_mynes_test_integration_send_key_state(input, 'K', FALSE);
    /* Retire any repeated held-key records before sending a one-shot hotkey. */
    Sleep(100u);
    lib_test_assert(FlushConsoleInputBuffer(input));
    app_mynes_test_integration_pause_with_escape(input, fixture.machine);
    app_mynes_test_integration_submit_line(&fixture, "resume");
    app_mynes_test_integration_wait_for_machine_state(fixture.machine, EMULATOR_MACHINE_RUNNING);
    app_mynes_test_integration_submit_line(&fixture, "exit");
    lib_test_assert(WaitForSingleObject(fixture.session_thread, 5000u) == WAIT_OBJECT_0);
    lib_test_assert(fixture.session_result == 1);
    CloseHandle(fixture.session_thread);
    lib_test_assert(emulator_machine_shutdown(fixture.machine) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_destroy(fixture.session) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_destroy(fixture.machine) == LIB_STATUS_OK);
    kvm_base_publisher_dispose(&publisher);
    lib_test_assert(app_mynes_machine_driver_destroy(fixture.driver) == LIB_STATUS_OK);
    CloseHandle(input);
    CloseHandle(output);
    lib_test_assert(FreeConsole());
    return 0;
}
