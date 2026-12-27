#include "kvm/base/publisher_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/atomic_interface.h"
#include "lib/types/test_interface.h"
#include <windows.h>

#include "product/command_interface.h"
#include "emulator/product/monitor_interface.h"
#include "emulator/machine/machine_interface.h"
#include "emulator/session/session_interface.h"
#include "emulator/session/presentation_interface.h"
#include "machine/driver_interface.h"
#include "lib/base/sync_interface.h"
#include "lib/storage/file_interface.h"

#define APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH "mynes-native-window-fixture.nes"

typedef struct app_mynes_test_integration_native_window_fixture
{
    app_mynes_machine_driver *driver;
    emulator_machine *machine;
    emulator_session *session;
    app_mynes_product_command_context command;
    HANDLE session_thread;
    lib_i32 session_result;
    lib_base_sync_event *runtime_processed;
    lib_atomic_i32 expected_runtime;
    lib_atomic_i32 observed_runtime;
} app_mynes_test_integration_native_window_fixture;

#define APP_MYNES_TEST_INTEGRATION_NATIVE_WINDOW_RUNTIME_NONE (-1)

static app_mynes_test_integration_native_window_fixture *app_mynes_test_integration_native_window_runtime_observer;

static void app_mynes_test_integration_write_fixture(void)
{
    lib_u8 bytes[16u + 16384u];
    lib_storage_file_writer *writer = LIB_NULL;
    /* NROM-128 with CHR RAM.  Its all-background image changes colour when
       the standard K=A binding reaches the controller shift register. */
    static const lib_u8 program[] = {
        0x78u,
        0xa9u, 0u, 0x8du, 0u, 0x20u,
        0xa9u, 0x3fu, 0x8du, 6u, 0x20u,
        0xa9u, 0u, 0x8du, 6u, 0x20u,
        0xa9u, 0x0fu, 0x8du, 7u, 0x20u,
        0xa9u, 0x21u, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 6u, 0x20u,
        0xa9u, 0u, 0x8du, 6u, 0x20u,
        0xa9u, 0xffu, 0x8du, 7u, 0x20u,
        0xa9u, 0xffu, 0x8du, 7u, 0x20u,
        0xa9u, 0xffu, 0x8du, 7u, 0x20u,
        0xa9u, 0xffu, 0x8du, 7u, 0x20u,
        0xa9u, 0xffu, 0x8du, 7u, 0x20u,
        0xa9u, 0xffu, 0x8du, 7u, 0x20u,
        0xa9u, 0xffu, 0x8du, 7u, 0x20u,
        0xa9u, 0xffu, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 7u, 0x20u,
        0xa9u, 0x0au, 0x8du, 1u, 0x20u,
        0xa9u, 1u, 0x8du, 0x16u, 0x40u,
        0xa9u, 0u, 0x8du, 0x16u, 0x40u,
        0xadu, 0x16u, 0x40u, 0x29u, 1u, 0xf0u, 4u,
        0xa9u, 0x2au, 0xd0u, 2u, 0xa9u, 0x21u,
        0x85u, 0u,
        0xa9u, 0x3fu, 0x8du, 6u, 0x20u,
        0xa9u, 1u, 0x8du, 6u, 0x20u,
        0xa5u, 0u, 0x8du, 7u, 0x20u,
        0x4cu, 0x79u, 0x80u};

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
    app_mynes_test_integration_native_window_fixture *fixture = opaque;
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
    app_mynes_test_integration_native_window_fixture *fixture = opaque;
    (void)sequence;
    (void)graphics;
    lib_test_assert(emulator_session_enqueue_frame_completed(fixture->session, generation));
}

static void app_mynes_test_integration_note_runtime(void *opaque, emulator_session_machine_state prior,
                         emulator_session_machine_state completed,
                         emulator_session_command_result *out_result)
{
    app_mynes_test_integration_native_window_fixture *fixture = app_mynes_test_integration_native_window_runtime_observer;

    app_mynes_product_command_note_runtime(opaque, prior, completed, out_result);
    if (fixture != NULL) {
        lib_atomic_i32_store_explicit(&fixture->observed_runtime, (lib_i32)completed,
                                      LIB_MEMORY_ORDER_SEQ_CST);
        if (lib_atomic_i32_load_explicit(&fixture->expected_runtime,
                                      LIB_MEMORY_ORDER_SEQ_CST) ==
            lib_atomic_i32_load_explicit(&fixture->observed_runtime,
                                         LIB_MEMORY_ORDER_SEQ_CST))
    {
        lib_atomic_i32_store_explicit(&fixture->expected_runtime,
                                      APP_MYNES_TEST_INTEGRATION_NATIVE_WINDOW_RUNTIME_NONE,
                                      LIB_MEMORY_ORDER_SEQ_CST);
        lib_test_assert(lib_base_sync_event_signal(fixture->runtime_processed) == LIB_STATUS_OK);
    }
}

}

static DWORD WINAPI app_mynes_test_integration_run_session(void *opaque)
{
    app_mynes_test_integration_native_window_fixture *fixture = opaque;
    fixture->session_result = emulator_session_run(fixture->session);
    return 0u;
}

static HWND app_mynes_test_integration_window_handle;

static BOOL CALLBACK app_mynes_test_integration_find_mynes_window(HWND window, LPARAM unused)
{
    wchar_t name[64];
    DWORD process = 0u;
    (void)unused;
    GetWindowThreadProcessId(window, &process);
    GetClassNameW(window, name, (int)(sizeof(name) / sizeof(name[0])));
    if (process == GetCurrentProcessId() && wcscmp(name, L"LibKvmWindow") == 0)
        app_mynes_test_integration_window_handle = window;
    return TRUE;
}

static HWND app_mynes_test_integration_wait_for_window(void)
{
    DWORD started = GetTickCount();
    do
    {
        app_mynes_test_integration_window_handle = NULL;
        EnumWindows(app_mynes_test_integration_find_mynes_window, 0);
        if (app_mynes_test_integration_window_handle != NULL)
            return app_mynes_test_integration_window_handle;
        Sleep(10u);
    } while (GetTickCount() - started < 3000u);
    return NULL;
}

static void app_mynes_test_integration_assert_no_window(void)
{
    app_mynes_test_integration_window_handle = NULL;
    EnumWindows(app_mynes_test_integration_find_mynes_window, 0);
    lib_test_assert(app_mynes_test_integration_window_handle == NULL);
}

static void app_mynes_test_integration_expect_runtime(app_mynes_test_integration_native_window_fixture *fixture,
                           emulator_session_machine_state expected)
{
    lib_test_assert(lib_base_sync_event_reset(fixture->runtime_processed) == LIB_STATUS_OK);
    lib_atomic_i32_store_explicit(&fixture->expected_runtime, (lib_i32)expected,
                                  LIB_MEMORY_ORDER_SEQ_CST);
}

static void app_mynes_test_integration_wait_for_runtime(app_mynes_test_integration_native_window_fixture *fixture,
                             emulator_session_machine_state expected,
                             emulator_machine_state machine_expected)
{
    lib_test_assert(lib_base_sync_event_wait(fixture->runtime_processed, 3000u) ==
           LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_atomic_i32_load_explicit(&fixture->observed_runtime,
                                        LIB_MEMORY_ORDER_SEQ_CST) == (lib_i32)expected);
    lib_test_assert(emulator_machine_state_get(fixture->machine) == machine_expected);
}

static COLORREF app_mynes_test_integration_wait_for_pixel(HWND window, COLORREF previous)
{
    DWORD started = GetTickCount();
    do
    {
        RECT client;
        HDC dc = GetDC(window);
        COLORREF pixel = CLR_INVALID;
        if (dc != NULL && GetClientRect(window, &client))
            pixel = GetPixel(dc, (client.right - client.left) / 2,
                             (client.bottom - client.top) / 2);
        if (dc != NULL)
            ReleaseDC(window, dc);
        /* A newly created native client area is black before its first Core
         * frame is painted.  It proves only window creation, not gameplay
         * presentation, so wait for the fixture's nonblack first frame. */
        if (pixel != CLR_INVALID && pixel != previous &&
            (previous != CLR_INVALID || pixel != RGB(0u, 0u, 0u)))
            return pixel;
        Sleep(10u);
    } while (GetTickCount() - started < 3000u);
    return CLR_INVALID;
}

static void app_mynes_test_integration_wait_for_title(HWND window, const char *expected)
{
    DWORD started = GetTickCount();
    do
    {
        char title[128];
        GetWindowTextA(window, title, (int)sizeof(title));
        if (lib_text_compare(title, expected) == 0)
            return;
        Sleep(10u);
    } while (GetTickCount() - started < 3000u);
    lib_test_assert(!"Window did not reach its expected title");
}

static void app_mynes_test_integration_send_hotkey(HWND window, WPARAM key)
{
    lib_test_assert(PostMessageW(window, WM_KEYDOWN, key, 0));
    lib_test_assert(PostMessageW(window, WM_KEYUP, key, 0));
}

static void app_mynes_test_integration_wait_for_window_retirement(HWND window)
{
    DWORD started = GetTickCount();
    do
    {
        if (!IsWindow(window))
            return;
        Sleep(10u);
    } while (GetTickCount() - started < 3000u);
    lib_test_assert(!"Window close did not retire the native receiver");
}

static void app_mynes_test_integration_submit_line(app_mynes_test_integration_native_window_fixture *fixture, const char *text)
{
    emulator_session_presentation_event event = {0};
    lib_size length = lib_text_length(text);
    lib_test_assert(length < sizeof(event.value.line.text));
    event.kind = EMULATOR_SESSION_PRESENTATION_EVENT_MONITOR_LINE;
    lib_memory_copy(event.value.line.text, text, length);
    event.value.line.length = (lib_u32)length;
    lib_test_assert(emulator_session_enqueue_presentation_event(fixture->session, &event));
}

int main(void)
{
    app_mynes_test_integration_native_window_fixture fixture = {0};
    emulator_machine_driver driver;
    emulator_session_options session_options;
    kvm_base_hotkey_registry hotkeys;
    HWND window;
    COLORREF idle;
    COLORREF active;

    app_mynes_test_integration_write_fixture();
    lib_test_assert(app_mynes_machine_driver_create(&fixture.driver, &(app_mynes_machine_driver_options){0}) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_machine_driver_make_driver(fixture.driver, &driver) == LIB_STATUS_OK);
    kvm_base_publisher publisher;
    lib_test_assert(kvm_base_publisher_initialize(&publisher) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_create(&driver, kvm_base_publisher_output(&publisher), &fixture.machine) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_set_removable_media(fixture.machine, APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH,
                                              LIB_STORAGE_MEDIUM_READONLY));
    app_mynes_product_command_initialize(&fixture.command, fixture.machine, LIB_TRUE);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET,
                                  &fixture.runtime_processed) == LIB_STATUS_OK);
    lib_atomic_i32_initialize(&fixture.expected_runtime,
                              APP_MYNES_TEST_INTEGRATION_NATIVE_WINDOW_RUNTIME_NONE);
    lib_atomic_i32_initialize(&fixture.observed_runtime,
                              APP_MYNES_TEST_INTEGRATION_NATIVE_WINDOW_RUNTIME_NONE);
    session_options = (emulator_session_options){
        .initial_state = EMULATOR_SESSION_MACHINE_STOPPED,
        .console_control = LIB_TRUE,
        .machine = fixture.machine,
        .command = {
            .context = &fixture.command.monitor,
            .open = emulator_product_monitor_provider_open,
            .reject_line = emulator_product_monitor_provider_reject_line,
            .submit_line = app_mynes_product_command_submit_line,
            .handle_window_close = app_mynes_product_command_handle_window_close,
            .handle_hotkey = app_mynes_product_command_handle_hotkey,
            .note_runtime = app_mynes_test_integration_note_runtime}};
    kvm_base_hotkey_registry_initialize(&hotkeys);
    lib_test_assert(kvm_base_hotkey_registry_register(&hotkeys,
        &(kvm_base_hotkey_registration){LIB_KEY_ESCAPE, 0u, "pause-toggle", LIB_FALSE}) == LIB_STATUS_OK);
    session_options.presentation = (emulator_session_presentation_options){
        .publisher = &publisher,
        .kvm = {.window.component.hotkeys = hotkeys, .console.hotkeys = hotkeys},
        .running_window_title = "MyNes native smoke (Running)",
        .paused_window_title = "MyNes native smoke (Paused)",
        .graphics_console_status_text = "NES video requires a window."};
    lib_test_assert(emulator_session_create(&session_options, &fixture.session) == LIB_STATUS_OK);
    emulator_machine_set_state_sink(fixture.machine, app_mynes_test_integration_state_sink, &fixture);
    emulator_machine_set_frame_sink(fixture.machine, app_mynes_test_integration_frame_sink, &fixture);
    app_mynes_test_integration_native_window_runtime_observer = &fixture;
    fixture.session_thread = CreateThread(NULL, 0u, app_mynes_test_integration_run_session, &fixture, 0u, NULL);
    lib_test_assert(fixture.session_thread != NULL);

    /* INIT transitions to STOPPED without a monitor completion notice. */
    app_mynes_test_integration_assert_no_window();
    app_mynes_test_integration_expect_runtime(&fixture, EMULATOR_SESSION_MACHINE_RUNNING);
    app_mynes_test_integration_submit_line(&fixture, "start");
    app_mynes_test_integration_wait_for_runtime(&fixture, EMULATOR_SESSION_MACHINE_RUNNING,
                     EMULATOR_MACHINE_RUNNING);
    window = app_mynes_test_integration_wait_for_window();
    lib_test_assert(window != NULL);
    idle = app_mynes_test_integration_wait_for_pixel(window, CLR_INVALID);
    lib_test_assert(idle != CLR_INVALID && idle != RGB(0u, 0u, 0u));
    app_mynes_test_integration_expect_runtime(&fixture, EMULATOR_SESSION_MACHINE_PAUSED);
    app_mynes_test_integration_send_hotkey(window, VK_ESCAPE);
    app_mynes_test_integration_wait_for_runtime(&fixture, EMULATOR_SESSION_MACHINE_PAUSED,
                     EMULATOR_MACHINE_PAUSED);
    app_mynes_test_integration_wait_for_title(window, "MyNes native smoke (Paused)");
    app_mynes_test_integration_expect_runtime(&fixture, EMULATOR_SESSION_MACHINE_RUNNING);
    app_mynes_test_integration_send_hotkey(window, VK_ESCAPE);
    app_mynes_test_integration_wait_for_runtime(&fixture, EMULATOR_SESSION_MACHINE_RUNNING,
                     EMULATOR_MACHINE_RUNNING);
    app_mynes_test_integration_wait_for_title(window, "MyNes native smoke (Running)");
    app_mynes_test_integration_expect_runtime(&fixture, EMULATOR_SESSION_MACHINE_PAUSED);
    app_mynes_test_integration_send_hotkey(window, VK_ESCAPE);
    app_mynes_test_integration_wait_for_runtime(&fixture, EMULATOR_SESSION_MACHINE_PAUSED,
                     EMULATOR_MACHINE_PAUSED);
    app_mynes_test_integration_wait_for_title(window, "MyNes native smoke (Paused)");
    app_mynes_test_integration_expect_runtime(&fixture, EMULATOR_SESSION_MACHINE_RUNNING);
    app_mynes_test_integration_send_hotkey(window, VK_ESCAPE);
    app_mynes_test_integration_wait_for_runtime(&fixture, EMULATOR_SESSION_MACHINE_RUNNING,
                     EMULATOR_MACHINE_RUNNING);
    app_mynes_test_integration_wait_for_title(window, "MyNes native smoke (Running)");
    lib_test_assert(PostMessageW(window, WM_KEYDOWN, 'K', 0));
    active = app_mynes_test_integration_wait_for_pixel(window, idle);
    lib_test_assert(active != CLR_INVALID && active != idle);
    lib_test_assert(PostMessageW(window, WM_KEYUP, 'K', 0));

    app_mynes_test_integration_expect_runtime(&fixture, EMULATOR_SESSION_MACHINE_PAUSED);
    lib_test_assert(PostMessageW(window, WM_CLOSE, 0u, 0));
    app_mynes_test_integration_wait_for_window_retirement(window);
    app_mynes_test_integration_wait_for_runtime(&fixture, EMULATOR_SESSION_MACHINE_PAUSED,
                     EMULATOR_MACHINE_PAUSED);

    app_mynes_test_integration_submit_line(&fixture, "exit");
    lib_test_assert(WaitForSingleObject(fixture.session_thread, 5000u) == WAIT_OBJECT_0);
    lib_test_assert(fixture.session_result == 1);
    CloseHandle(fixture.session_thread);
    lib_test_assert(emulator_machine_shutdown(fixture.machine) == LIB_STATUS_OK);
    app_mynes_test_integration_native_window_runtime_observer = NULL;
    lib_base_sync_event_destroy(fixture.runtime_processed);
    lib_test_assert(emulator_session_destroy(fixture.session) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_destroy(fixture.machine) == LIB_STATUS_OK);
    kvm_base_publisher_dispose(&publisher);
    lib_test_assert(app_mynes_machine_driver_destroy(fixture.driver) == LIB_STATUS_OK);
    return 0;
}
