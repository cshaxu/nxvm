#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0a00
#endif
#include "lib/types/file_interface.h"
#include "lib/types/text_interface.h"
#include <windows.h>
#include "lib/base/clock_interface.h"
#include "lib/base/sha256_interface.h"
#include <wchar.h>

/* Exercise the deployed preview in its own console with a disposable DOS 5 disk. */
enum { APP_RUNOS_TEST_INTEGRATION_PRODUCT_COLUMNS = 80, APP_RUNOS_TEST_INTEGRATION_PRODUCT_ROWS = 25 };
static COORD app_runos_test_integration_product_cursor;
static CONSOLE_CURSOR_INFO app_runos_test_integration_product_shape;
static char app_runos_test_integration_product_screen[APP_RUNOS_TEST_INTEGRATION_PRODUCT_ROWS * (APP_RUNOS_TEST_INTEGRATION_PRODUCT_COLUMNS + 1) + 1];

static DWORD app_runos_test_integration_product_capture(void)
{
    CHAR_INFO cells[APP_RUNOS_TEST_INTEGRATION_PRODUCT_ROWS * APP_RUNOS_TEST_INTEGRATION_PRODUCT_COLUMNS];
    SMALL_RECT rect = {0, 0, APP_RUNOS_TEST_INTEGRATION_PRODUCT_COLUMNS - 1, APP_RUNOS_TEST_INTEGRATION_PRODUCT_ROWS - 1};
    const COORD size = {APP_RUNOS_TEST_INTEGRATION_PRODUCT_COLUMNS, APP_RUNOS_TEST_INTEGRATION_PRODUCT_ROWS}, origin = {0, 0};
    /* Raw guest and cooked monitor use separate active screen buffers. */
    HANDLE output = CreateFileW(L"CONOUT$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL, OPEN_EXISTING, 0, NULL);
    if (output == INVALID_HANDLE_VALUE) return GetLastError();
    DWORD error = ReadConsoleOutputW(output, cells, size, origin, &rect) ? ERROR_SUCCESS : GetLastError();
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!error && (!GetConsoleCursorInfo(output, &app_runos_test_integration_product_shape) ||
        !GetConsoleScreenBufferInfo(output, &info))) error = GetLastError();
    if (!error) app_runos_test_integration_product_cursor = info.dwCursorPosition;
    CloseHandle(output);
    if (error) return error;
    if (rect.Right != APP_RUNOS_TEST_INTEGRATION_PRODUCT_COLUMNS - 1 || rect.Bottom != APP_RUNOS_TEST_INTEGRATION_PRODUCT_ROWS - 1) return ERROR_BAD_LENGTH;
    char *p = app_runos_test_integration_product_screen;
    for (int row = 0; row < APP_RUNOS_TEST_INTEGRATION_PRODUCT_ROWS; ++row) {
        for (int col = 0; col < APP_RUNOS_TEST_INTEGRATION_PRODUCT_COLUMNS; ++col) {
            const WCHAR c = cells[row * APP_RUNOS_TEST_INTEGRATION_PRODUCT_COLUMNS + col].Char.UnicodeChar;
            *p++ = c >= 32 && c < 127 ? (char)c : ' ';
        }
        *p++ = '\n';
    }
    *p = 0;
    if (lib_text_find_substring(app_runos_test_integration_product_screen, "[VGA]") || lib_text_find_substring(app_runos_test_integration_product_screen, "Queued"))
        return ERROR_INVALID_DATA;
    return ERROR_SUCCESS;
}

static DWORD app_runos_test_integration_product_expect(HANDLE process, const char *const *sequence)
{
    const ULONGLONG deadline = GetTickCount64() + 10000u;
    do {
        DWORD error = app_runos_test_integration_product_capture();
        if (error) return error;
        const char *match = app_runos_test_integration_product_screen;
        for (const char *const *p = sequence; *p && match; ++p)
            match = lib_text_find_substring(match, *p);
        if (match) return ERROR_SUCCESS;
        if (WaitForSingleObject(process, 20u) != WAIT_TIMEOUT) return ERROR_PROCESS_ABORTED;
    } while (GetTickCount64() < deadline);
    return ERROR_TIMEOUT;
}

static DWORD app_runos_test_integration_product_tap(HANDLE input, WORD key, WORD scan, WCHAR text, DWORD modifiers)
{
    INPUT_RECORD records[2] = {0};
    records[0].EventType = KEY_EVENT;
    KEY_EVENT_RECORD *event = &records[0].Event.KeyEvent;
    event->bKeyDown = TRUE;
    event->wRepeatCount = 1;
    event->wVirtualKeyCode = key;
    event->wVirtualScanCode = scan;
    event->uChar.UnicodeChar = text;
    event->dwControlKeyState = modifiers;
    records[1] = records[0];
    records[1].Event.KeyEvent.bKeyDown = FALSE;
    DWORD written;
    if (!WriteConsoleInputW(input, records, 2, &written)) return GetLastError();
    return written == 2 ? ERROR_SUCCESS : ERROR_WRITE_FAULT;
}

/* DOS has not enabled mouse reporting. Movement must leave the VM running. */
static DWORD app_runos_test_integration_product_move_pointer(HANDLE input)
{
    INPUT_RECORD records[2] = {0};
    for (SHORT i = 0; i < 2; ++i) {
        records[i].EventType = MOUSE_EVENT;
        records[i].Event.MouseEvent.dwEventFlags = MOUSE_MOVED;
        records[i].Event.MouseEvent.dwMousePosition.X = i;
    }
    DWORD written;
    if (!WriteConsoleInputW(input, records, 2, &written)) return GetLastError();
    return written == 2 ? ERROR_SUCCESS : ERROR_WRITE_FAULT;
}

static DWORD app_runos_test_integration_product_scroll_and_clear(HANDLE input, HANDLE process)
{
    /* Scroll the banner off the top. Wait for a fresh prompt on row 25. */
    for (int i = 0; i < 25; ++i) {
        DWORD error = app_runos_test_integration_product_tap(input, VK_RETURN, 0x1c, L'\r', 0);
        if (error) return error;
        Sleep(40u);
    }
    const ULONGLONG end = GetTickCount64() + 12000u;
    do {
        DWORD error = app_runos_test_integration_product_capture();
        if (error) return error;
        if (!lib_text_find_substring(app_runos_test_integration_product_screen, "SeaBIOS") &&
            lib_text_compare_n(app_runos_test_integration_product_screen + 24 * (APP_RUNOS_TEST_INTEGRATION_PRODUCT_COLUMNS + 1), "C>", 2) == 0) break;
        if (GetTickCount64() >= end) return ERROR_TIMEOUT;
        Sleep(30u);
    } while (WaitForSingleObject(process, 0) == WAIT_TIMEOUT);
    lib_c_printf("After scroll\n%s", app_runos_test_integration_product_screen);
    DWORD error = app_runos_test_integration_product_tap(input, 'C', 0x2e, L'c', 0);
    if (!error) error = app_runos_test_integration_product_tap(input, 'L', 0x26, L'l', 0);
    if (!error) error = app_runos_test_integration_product_tap(input, 'S', 0x1f, L's', 0);
    if (!error) error = app_runos_test_integration_product_tap(input, VK_RETURN, 0x1c, L'\r', 0);
    if (error) return error;
    for (int i = 0; i < 400; ++i) {
        Sleep(30u);
        error = app_runos_test_integration_product_capture();
        if (error) return error;
        /* DOS 5 can advance a line after resetting mode 3. */
        const char *prompt = lib_text_find_substring(app_runos_test_integration_product_screen, "C>");
        if ((prompt == app_runos_test_integration_product_screen || prompt == app_runos_test_integration_product_screen + APP_RUNOS_TEST_INTEGRATION_PRODUCT_COLUMNS + 1) &&
            !lib_text_find_substring(prompt + 2, "C>") && app_runos_test_integration_product_shape.bVisible &&
            app_runos_test_integration_product_cursor.X == 2 && app_runos_test_integration_product_cursor.Y == (prompt == app_runos_test_integration_product_screen ? 0 : 1)) return ERROR_SUCCESS;
    }
    return ERROR_TIMEOUT;
}

/* Match only this child, even when another user preview is running. */
static HWND app_runos_test_integration_product_guest_window;
static BOOL CALLBACK app_runos_test_integration_product_find_guest(HWND window, LPARAM pid)
{
    DWORD owner;
    GetWindowThreadProcessId(window, &owner);
    if (owner == (DWORD)pid && IsWindowVisible(window)) {
        WCHAR title[64];
        if (GetWindowTextW(window, title, 64) && lstrcmpW(title, L"Neko's x86 Virtual Machine (Running)") == 0) {
            app_runos_test_integration_product_guest_window = window;
            return FALSE;
        }
    }
    return TRUE;
}

/* Look above the underline. A moving cursor alone cannot satisfy this. */
/* Adaptive keeps the client independent of mode changes. Request the
 * reference extent before checking native pixels and desktop hashes. */
static BOOL app_runos_test_integration_product_client_size(LONG width, LONG height)
{
    RECT client, outer;
    if (!GetClientRect(app_runos_test_integration_product_guest_window, &client)) return FALSE;
    if (client.right == width && client.bottom == height) return TRUE;
    if (!GetWindowRect(app_runos_test_integration_product_guest_window, &outer) ||
        !SetWindowPos(app_runos_test_integration_product_guest_window, NULL, 0, 0,
            outer.right - outer.left + width - client.right,
            outer.bottom - outer.top + height - client.bottom,
            SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE)) return FALSE;
    return GetClientRect(app_runos_test_integration_product_guest_window, &client) &&
        client.right == width && client.bottom == height;
}

static BOOL app_runos_test_integration_product_painted_letter(HDC dc, RECT area, int column, int row)
{
    for (int y = 3; y < 13; ++y)
        for (int x = 0; x < 8; ++x) {
            const COLORREF dot = GetPixel(dc, (column * 8 + x) * area.right / 640,
                (row * 16 + y) * area.bottom / 400);
            if (dot != CLR_INVALID && dot != RGB(0, 0, 0)) return TRUE;
        }
    return FALSE;
}

static DWORD app_runos_test_integration_product_wait_capture(BOOL captured)
{
    DWORD thread = GetWindowThreadProcessId(app_runos_test_integration_product_guest_window, NULL);
    GUITHREADINFO state = {.cbSize = sizeof(state)};
    const ULONGLONG end = GetTickCount64() + 2000u;
    do {
        if (!GetGUIThreadInfo(thread, &state)) return GetLastError();
        if (state.hwndCapture == (captured ? app_runos_test_integration_product_guest_window : NULL)) return ERROR_SUCCESS;
        Sleep(20u);
    } while (GetTickCount64() < end);
    lib_c_fprintf(lib_c_stderr, "Capture timeout: expected %d, actual %p, focus %p\n",
        captured, (void *)state.hwndCapture, (void *)state.hwndFocus);
    return ERROR_TIMEOUT;
}

static DWORD app_runos_test_integration_product_capture_mouse(void)
{
    /* An existing fullscreen capture can satisfy the predicate before a
     * posted click runs. Complete both edges before issuing CAM. */
    HWND window = app_runos_test_integration_product_guest_window;
    DWORD_PTR result;
    if (!SendMessageTimeoutW(window, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(30, 30),
            SMTO_ABORTIFHUNG, 2000u, &result) ||
        !SendMessageTimeoutW(window, WM_LBUTTONUP, 0, MAKELPARAM(30, 30),
            SMTO_ABORTIFHUNG, 2000u, &result)) return ERROR_WRITE_FAULT;
    return app_runos_test_integration_product_wait_capture(TRUE);
}

/* The guest owns this private desktop. Window hotkeys require the
 * keyboard state of its input queue, not Console input records. */
static DWORD app_runos_test_integration_product_window_chord(DWORD key, DWORD scan)
{
    HWND window = app_runos_test_integration_product_guest_window;
    DWORD target = GetWindowThreadProcessId(window, NULL);
    DWORD own = GetCurrentThreadId();
    BYTE saved[256], keys[256] = {0};
    DWORD_PTR result;
    if (!target || !AttachThreadInput(own, target, TRUE)) return ERROR_INVALID_HANDLE;
    const LPARAM down = 1 | (scan << 16);
    BOOL ok = GetKeyboardState(saved);
    if (ok) {
        keys[VK_CONTROL] = keys[VK_MENU] = 0x80;
        ok = SetKeyboardState(keys) &&
            SendMessageTimeoutW(window, WM_KEYDOWN, key, down, SMTO_ABORTIFHUNG, 2000, &result);
        if (!SetKeyboardState(saved)) ok = FALSE;
    }
    if (!AttachThreadInput(own, target, FALSE)) ok = FALSE;
    if (!ok) {
        lib_c_fprintf(lib_c_stderr, "Window chord %c failed\n", (int)key);
        return ERROR_INVALID_DATA;
    }
    /* KVM binds the break to its make. Detach before CAI can retire the Window. */
    return PostMessageW(window, WM_KEYUP, key, down | 0xc0000000u) ? ERROR_SUCCESS : GetLastError();
}

/* Never switch the user's desktop. Deliver focus loss while Shift is
 * held. The next DOS echo must be lowercase without a synthetic key-up. */
static DWORD app_runos_test_integration_product_prepare_capture(void)
{
    DWORD error = app_runos_test_integration_product_capture_mouse();
    if (!error) error = app_runos_test_integration_product_window_chord('M', 0x32);
    if (!error) error = app_runos_test_integration_product_wait_capture(FALSE);
    if (error) return error;
    lib_c_printf("CAM released capture\n");
    return app_runos_test_integration_product_capture_mouse();
}

/* Measure the first observed client paint separately from the bounded
 * control loop. GetTickCount64 is too coarse for a single character. */
static double app_runos_test_integration_product_paint_time_ms(void)
{
    lib_u64 ticks, frequency;
    if (lib_base_clock_monotonic_counter(&ticks, &frequency) != LIB_STATUS_OK) ExitProcess(1);
    return ticks * 1000.0 / frequency;
}

static DWORD app_runos_test_integration_product_window_ver(HDC dc, RECT area, COORD start)
{
    static const WORD scans[] = {0x2f, 0x12, 0x13};
    /* Host-only Windows key must not stop the machine before VER. */
    if (!PostMessageW(app_runos_test_integration_product_guest_window, WM_KEYDOWN, VK_LWIN, 0x015b0001) ||
        !PostMessageW(app_runos_test_integration_product_guest_window, WM_KEYUP, VK_LWIN, 0xc15b0001u))
        return GetLastError();
    if (!PostMessageW(app_runos_test_integration_product_guest_window, WM_KEYDOWN, VK_SHIFT, 0x002a0001)) return GetLastError();
    for (int i = 0; i < 3; ++i) {
        if (i == 1 && !PostMessageW(app_runos_test_integration_product_guest_window, WM_KILLFOCUS, 0, 0)) return GetLastError();
        const double posted = app_runos_test_integration_product_paint_time_ms();
        const LPARAM key = 1 | ((LPARAM)scans[i] << 16);
        const WPARAM letter = (WPARAM)"VER"[i];
        if (!PostMessageW(app_runos_test_integration_product_guest_window, WM_KEYDOWN, letter, key) ||
            !PostMessageW(app_runos_test_integration_product_guest_window, WM_KEYUP, letter, key | 0xc0000000u))
            return GetLastError();
        const ULONGLONG until = GetTickCount64() + 2000u;
        while (!app_runos_test_integration_product_painted_letter(dc, area, start.X + i, start.Y)) {
            if (GetTickCount64() >= until) return ERROR_TIMEOUT;
            Sleep(2u);
        }
        lib_c_printf("Painted letter %d in %.3f ms\n", i, app_runos_test_integration_product_paint_time_ms() - posted);
    }
    /* Painted input proves the queued focus loss has been processed. */
    return app_runos_test_integration_product_wait_capture(TRUE);
}

/* The child shows the window before assigning keyboard focus. */
static BOOL app_runos_test_integration_product_input_ready(HANDLE process)
{
    if (!app_runos_test_integration_product_guest_window)
        EnumWindows(app_runos_test_integration_product_find_guest, GetProcessId(process));
    HWND window = app_runos_test_integration_product_guest_window;
    GUITHREADINFO state = {.cbSize = sizeof(state)};
    return window && GetGUIThreadInfo(GetWindowThreadProcessId(window, NULL), &state) &&
        state.hwndFocus == window;
}

/* The Console can expose its saved prompt before the old Window retires. */
static DWORD app_runos_test_integration_product_retired(HANDLE process, ULONGLONG deadline)
{
    while (IsWindowVisible(app_runos_test_integration_product_guest_window)) {
        if (GetTickCount64() >= deadline) return ERROR_TIMEOUT;
        if (WaitForSingleObject(process, 20u) != WAIT_TIMEOUT) return ERROR_PROCESS_ABORTED;
    }
    app_runos_test_integration_product_guest_window = NULL;
    return ERROR_SUCCESS;
}

static DWORD app_runos_test_integration_product_close_and_resume(HANDLE input, HANDLE process)
{
    const char *paused[] = {"Machine paused.", "> ", NULL};
    if (!PostMessageW(app_runos_test_integration_product_guest_window, WM_CLOSE, 0, 0)) return GetLastError();
    DWORD error = app_runos_test_integration_product_expect(process, paused);
    if (error) return error;
    const ULONGLONG deadline = GetTickCount64() + 5000u;
    error = app_runos_test_integration_product_retired(process, deadline);
    if (error) return error;
    error = app_runos_test_integration_product_tap(input, 'R', 0x13, L'r', 0);
    if (!error) error = app_runos_test_integration_product_tap(input, VK_RETURN, 0x1c, L'\r', 0);
    if (error) return error;
    do {
        if (app_runos_test_integration_product_input_ready(process)) return ERROR_SUCCESS;
    } while (WaitForSingleObject(process, 20u) == WAIT_TIMEOUT && GetTickCount64() < deadline);
    return ERROR_TIMEOUT;
}

static DWORD app_runos_test_integration_product_window_mode(HANDLE process, BOOL fullscreen)
{
    const ULONGLONG deadline = GetTickCount64() + 5000u;
    do {
        if (!app_runos_test_integration_product_input_ready(process)) continue;
        HWND window = app_runos_test_integration_product_guest_window;
        const BOOL popup = (GetWindowLongW(window, GWL_STYLE) & WS_POPUP) != 0;
        if (!fullscreen && !popup) return ERROR_SUCCESS;
        if (!popup || !fullscreen) continue;
        MONITORINFO monitor = {.cbSize = sizeof(monitor)};
        RECT bounds;
        if (!GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &monitor) ||
            !GetWindowRect(window, &bounds)) return GetLastError();
        if (EqualRect(&bounds, &monitor.rcMonitor)) {
            lib_c_printf("Fullscreen %ld x %ld\n", bounds.right, bounds.bottom);
            return app_runos_test_integration_product_wait_capture(TRUE);
        }
    } while (WaitForSingleObject(process, 20u) == WAIT_TIMEOUT && GetTickCount64() < deadline);
    return ERROR_TIMEOUT;
}

static DWORD app_runos_test_integration_product_monitor(HANDLE process)
{
    const char *status[] = {"Neko's x86 Virtual Machine [0.5.623.6]",
        "Copyright (c) 2012-2026 Xu Ha.", "Built on ", "Current Machine: RunOS (x64, WHP)",
        "Type 'help' to view available commands and hotkeys.", ">", NULL};
    DWORD error = app_runos_test_integration_product_expect(process, status);
    if (error) return error;
    const char *screen = app_runos_test_integration_product_screen;
    const char *banner = lib_text_find_substring(screen, "Machine [0.5.623.6]");
    if (lib_text_find_substring(screen, "Machine ") != banner ||
        lib_text_find_substring(banner + 1, "Machine ") ||
        lib_text_find_substring(screen, "While the machine is running:") ||
        lib_text_find_substring(screen, "VHD"))
        return ERROR_INVALID_DATA;
    return ERROR_SUCCESS;
}

static DWORD app_runos_test_integration_product_switch_view(HANDLE input, HANDLE process)
{
    const COORD prompt_end = app_runos_test_integration_product_cursor;
    const DWORD chord = LEFT_CTRL_PRESSED | LEFT_ALT_PRESSED;
    DWORD error = app_runos_test_integration_product_tap(input, 'I', 0x17, 0, chord);
    if (!error) error = app_runos_test_integration_product_monitor(process);
    if (error) return error;

    error = app_runos_test_integration_product_window_mode(process, FALSE);
    if (!error) error = app_runos_test_integration_product_window_chord('F', 0x21);
    if (!error) error = app_runos_test_integration_product_window_mode(process, TRUE);
    if (!error) error = app_runos_test_integration_product_window_chord('I', 0x17);
    const char *prompt_text[] = {"C>", NULL};
    if (!error) error = app_runos_test_integration_product_expect(process, prompt_text);
    if (!error) error = app_runos_test_integration_product_retired(process, GetTickCount64() + 5000u);
    if (!error) error = app_runos_test_integration_product_tap(input, 'F', 0x21, 0, chord);
    if (!error) error = app_runos_test_integration_product_expect(process, prompt_text);
    if (!error) error = app_runos_test_integration_product_tap(input, 'I', 0x17, 0, chord);
    if (!error) error = app_runos_test_integration_product_window_mode(process, TRUE);
    if (!error) error = app_runos_test_integration_product_window_chord('F', 0x21);
    if (!error) error = app_runos_test_integration_product_window_mode(process, FALSE);
    if (error) return error;
    const ULONGLONG deadline = GetTickCount64() + 5000u;
    if (!app_runos_test_integration_product_client_size(640, 400)) return ERROR_INVALID_DATA;
    error = app_runos_test_integration_product_prepare_capture();
    if (error) return error;
    /* Check the painted prompt, not just the creation notification. */
    HDC dc = GetDC(app_runos_test_integration_product_guest_window);
    if (!dc) return ERROR_INVALID_WINDOW_HANDLE;
    RECT area;
    GetClientRect(app_runos_test_integration_product_guest_window, &area);
    int lit = 0;
    for (int y = 0; y < area.bottom / 8; ++y)
        for (int x = 0; x < area.right / 16; ++x) {
            COLORREF pixel = GetPixel(dc, x, y);
            if (pixel != CLR_INVALID && pixel != RGB(0, 0, 0)) ++lit;
        }
    /* The blank cell following C> must contain the mode 3 underline.
     * Allow a blink interval and asynchronous presentation. */
    const int cx = (prompt_end.X * 8 + 4) * area.right / 640;
    const int cy = (prompt_end.Y * 16 + 14) * area.bottom / 400;
    COLORREF pixel;
    do {
        pixel = GetPixel(dc, cx, cy);
        if (pixel != CLR_INVALID && pixel != RGB(0, 0, 0)) break;
        Sleep(25u);
    } while (GetTickCount64() < deadline);
    error = app_runos_test_integration_product_window_ver(dc, area, prompt_end);
    ReleaseDC(app_runos_test_integration_product_guest_window, dc);
    if (error) return error;
    lib_c_printf("Prompt pixels %d\n", lit);
    if (!lit || pixel == CLR_INVALID || pixel == RGB(0, 0, 0)) return ERROR_INVALID_DATA;
    lib_c_printf("Window active\n%s", app_runos_test_integration_product_screen);
    error = app_runos_test_integration_product_close_and_resume(input, process);
    if (!error) error = app_runos_test_integration_product_window_chord('I', 0x17);
    if (error) return error;
    /* Console writes cells and cursor separately. Require both in one observation. */
    const ULONGLONG end = GetTickCount64() + 10000u;
    do {
        error = app_runos_test_integration_product_capture();
        if (error) return error;
        const char *first = lib_text_find_substring(app_runos_test_integration_product_screen, "C>");
        if (first == app_runos_test_integration_product_screen + prompt_end.Y * (APP_RUNOS_TEST_INTEGRATION_PRODUCT_COLUMNS + 1) &&
            !lib_text_compare_n(first, "C>Ver ", 6u) &&
            app_runos_test_integration_product_cursor.X == prompt_end.X + 3 &&
            app_runos_test_integration_product_cursor.Y == prompt_end.Y) {
            lib_c_printf("Console restored\n%s", app_runos_test_integration_product_screen);
            return ERROR_SUCCESS;
        }
        if (WaitForSingleObject(process, 20u) != WAIT_TIMEOUT) return ERROR_PROCESS_ABORTED;
    } while (GetTickCount64() < end);
    return ERROR_TIMEOUT;
}

static BOOL graphics, app_runos_test_integration_product_linear;
static DWORD app_runos_test_integration_product_pointer_button(HANDLE input, DWORD buttons)
{
    INPUT_RECORD event = {.EventType = MOUSE_EVENT};
    event.Event.MouseEvent.dwMousePosition.X = 1;
    event.Event.MouseEvent.dwButtonState = buttons;
    DWORD written;
    if (!WriteConsoleInputW(input, &event, 1, &written)) return GetLastError();
    return written == 1 ? ERROR_SUCCESS : ERROR_WRITE_FAULT;
}

static BOOL app_runos_test_integration_product_painted_bands(HWND window)
{
    RECT area;
    if (!GetClientRect(window, &area)) return FALSE;
    HDC dc = GetDC(window);
    if (!dc) return FALSE;
    COLORREF top = GetPixel(dc, area.right / 2, area.bottom / 6);
    COLORREF mid = GetPixel(dc, area.right / 2, area.bottom / 2);
    COLORREF low = GetPixel(dc, area.right / 2, area.bottom * 5 / 6);
    ReleaseDC(window, dc);
    return top == RGB(170, 0, 0) && mid == RGB(0, 170, 0) && low == RGB(0, 0, 170);
}

static DWORD app_runos_test_integration_product_wait_bands(HANDLE process, double released)
{
    const ULONGLONG deadline = GetTickCount64() + (app_runos_test_integration_product_linear ? 30000u : 12000u);
    HWND exposed = NULL;
    do {
        Sleep(app_runos_test_integration_product_linear ? 20 : 2);
        /* A VGA text handoff can replace the window. Expose each new client once. */
        app_runos_test_integration_product_guest_window = NULL;
        EnumWindows(app_runos_test_integration_product_find_guest, GetProcessId(process));
        if (!app_runos_test_integration_product_guest_window) continue;
        if (app_runos_test_integration_product_guest_window != exposed) {
            if (!app_runos_test_integration_product_client_size(app_runos_test_integration_product_linear ? 800 : 320, app_runos_test_integration_product_linear ? 600 : 200)) continue;
            if (!RedrawWindow(app_runos_test_integration_product_guest_window, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW))
                return GetLastError();
            exposed = app_runos_test_integration_product_guest_window;
        }
        if (app_runos_test_integration_product_painted_bands(app_runos_test_integration_product_guest_window)) {
            if (!app_runos_test_integration_product_linear) lib_c_printf("Mode 13h RGB verified in %.3f ms after release\n", app_runos_test_integration_product_paint_time_ms() - released);
            const char *help[] = {"Neko's x86 Virtual Machine is running in the window.",
                "While the machine is running:", "Ctrl+Alt+I", "Ctrl+Alt+F",
                "Ctrl+Alt+M", "Ctrl+Alt+P", "Ctrl+Alt+D", "Ctrl+Alt+T", NULL};
            DWORD error = app_runos_test_integration_product_expect(process, help);
            if (error) return error;
            if (!PostMessageW(app_runos_test_integration_product_guest_window, WM_KEYDOWN, VK_SPACE, 0x00390001) ||
                !PostMessageW(app_runos_test_integration_product_guest_window, WM_KEYUP, VK_SPACE, 0xc0390001))
                return GetLastError();
            const char *restart[] = {"Enter new date", NULL};
            const char *done[] = {"AUX RELEASED", "C>", NULL};
            return app_runos_test_integration_product_expect(process, app_runos_test_integration_product_linear ? restart : done);
        }
    } while (GetTickCount64() < deadline);
    app_runos_test_integration_product_capture();
    return ERROR_TIMEOUT;
}

static DWORD app_runos_test_integration_product_graphics_test(HANDLE input, HANDLE process)
{
    const char *ready[] = {"AUX READY", NULL}, *moved[] = {"MOVED", NULL};
    const char *down[] = {"DOWN", NULL};
    DWORD error = app_runos_test_integration_product_tap(input, 'G', 0x22, L'g', 0);
    if (!error) error = app_runos_test_integration_product_tap(input, VK_RETURN, 0x1c, L'\r', 0);
    if (app_runos_test_integration_product_linear) return error ? error : app_runos_test_integration_product_wait_bands(process, 0.0);
    if (!error) error = app_runos_test_integration_product_expect(process, ready);
    if (!error) error = app_runos_test_integration_product_move_pointer(input);
    if (!error) error = app_runos_test_integration_product_expect(process, moved);
    if (!error) error = app_runos_test_integration_product_pointer_button(input, FROM_LEFT_1ST_BUTTON_PRESSED);
    if (!error) error = app_runos_test_integration_product_expect(process, down);
    const double released = app_runos_test_integration_product_paint_time_ms();
    if (!error) error = app_runos_test_integration_product_pointer_button(input, 0);
    if (error) return error;
    lib_c_printf("Pointer sequence\n%s", app_runos_test_integration_product_screen);
    return app_runos_test_integration_product_wait_bands(process, released);
}

static DWORD app_runos_test_integration_product_text_test(HANDLE input, HANDLE process)
{
    const char *response[] = {"C>ver", "Version 5.00", "C>", NULL};
    DWORD error = app_runos_test_integration_product_move_pointer(input);
    if (!error) error = app_runos_test_integration_product_tap(input, 'V', 0x2f, L'v', 0);
    if (!error) error = app_runos_test_integration_product_tap(input, 'E', 0x12, L'e', 0);
    if (!error) error = app_runos_test_integration_product_tap(input, 'R', 0x13, L'r', 0);
    if (!error) error = app_runos_test_integration_product_tap(input, VK_RETURN, 0x1c, L'\r', 0);
    if (!error) error = app_runos_test_integration_product_expect(process, response);
    if (error) return error;
    const char *bios = lib_text_find_substring(app_runos_test_integration_product_screen, "SeaBIOS");
    if (!bios || lib_text_find_substring(bios + 1, "SeaBIOS")) return ERROR_INVALID_DATA;
    lib_c_printf("Native guest after ver\n%s", app_runos_test_integration_product_screen);
    error = app_runos_test_integration_product_scroll_and_clear(input, process);
    if (error) return error;
    lib_c_printf("Native guest after cls\n%s", app_runos_test_integration_product_screen);
    const char *after_focus[] = {"C>Ver", "Version 5.00", "C>", NULL};
    error = app_runos_test_integration_product_switch_view(input, process);
    if (!error) error = app_runos_test_integration_product_tap(input, VK_RETURN, 0x1c, L'\r', 0);
    if (!error) error = app_runos_test_integration_product_expect(process, after_focus);
    return error;
}

static BOOL app_runos_test_integration_product_sp2;

/* A private test desktop can be shorter than the native guest.
 * Read every row at 1:1 through visible client bands. */
static BOOL app_runos_test_integration_product_capture_strip(HDC dc, HDC copy, int strip, int height)
{
    const int rows_per_band = GetSystemMetrics(SM_CYSCREEN);
    if (rows_per_band <= 0) return FALSE;
    for (int y = 0; y < height; y += rows_per_band) {
        RECT window;
        POINT origin = {0, y};
        const int count = height - y < rows_per_band ? height - y : rows_per_band;
        if (!GetWindowRect(app_runos_test_integration_product_guest_window, &window) || !ClientToScreen(app_runos_test_integration_product_guest_window, &origin) ||
            !SetWindowPos(app_runos_test_integration_product_guest_window, HWND_TOP, window.left - origin.x, window.top - origin.y,
                0, 0, SWP_NOSIZE | SWP_NOACTIVATE) ||
            !RedrawWindow(app_runos_test_integration_product_guest_window, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW) ||
            !BitBlt(copy, 0, y, strip, count, dc, 0, y, SRCCOPY)) return FALSE;
    }
    return GdiFlush();
}

static BOOL app_runos_test_integration_product_desktop_visible(HDC dc)
{
    enum { strip = 96 };
    /* Hash the dimensions, icons, solid space and Start. Between icons
     * and taskbar only the number of solid background rows varies. */
    static const struct { LONG width, height; BYTE digest[32]; } modes[] = {
        {640, 480, {
            0xb9,0xef,0x0a,0x71,0x4f,0x88,0x3b,0x32,0xe4,0x80,0xfb,0x8f,0x01,0x8b,0x41,0x1d,
            0x19,0x4e,0x70,0x6f,0xeb,0x2a,0x61,0x75,0x11,0x44,0x82,0xc1,0xfc,0xb7,0xcc,0xaa}},
        {800, 600, {
            0x13,0x00,0xe9,0x9d,0xca,0xfc,0x9b,0x57,0x2d,0xb5,0x67,0xec,0x9b,0x9b,0xd9,0x42,
            0xb7,0x24,0xd4,0xaf,0xa2,0xda,0x78,0x75,0xd3,0xa7,0x19,0x3f,0x00,0x9c,0xf3,0x52}},
        {1024, 768, {
            0x5e,0x87,0xb4,0x5b,0xf4,0x4c,0x79,0x9c,0x5f,0x18,0x24,0x97,0x3b,0x6b,0x00,0x42,
            0xed,0xc0,0xb3,0x82,0x3f,0x05,0x46,0x3c,0x77,0xc1,0xdf,0x57,0x3b,0x4a,0x01,0x28}},
        {1280, 1024, {
            0x85,0x7f,0x71,0x7a,0x4d,0x43,0x2f,0xbd,0x3f,0xf2,0x5e,0x02,0xab,0x4f,0xe7,0x88,
            0xfe,0x31,0xb5,0x87,0x78,0x8f,0x6b,0x9f,0x71,0x85,0xc7,0xf2,0xb4,0x02,0xdc,0xcb}},
        {1920, 1080, {
            0xa9,0x91,0x0c,0x02,0xe2,0x6a,0xbd,0x5f,0x5c,0x90,0x33,0x26,0xe8,0x9d,0x70,0xa1,
            0xaf,0x6d,0xfc,0x91,0xd0,0x0e,0x58,0xb0,0xad,0xc7,0xeb,0x2c,0x8a,0xbd,0xc1,0x43}}
    };
    RECT area, frame = {0};
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0) ||
        !AdjustWindowRectEx(&frame, WS_OVERLAPPEDWINDOW, FALSE, 0))
        return FALSE;
    const LONG available_x = area.right - area.left - (frame.right - frame.left);
    const LONG available_y = area.bottom - area.top - (frame.bottom - frame.top);
    unsigned selected = 0;
    for (unsigned i = 1; i < ARRAYSIZE(modes); ++i)
        if (modes[i].width <= available_x && modes[i].height <= available_y) selected = i;
    const LONG width = modes[selected].width, height = modes[selected].height;
    const BYTE *reference = modes[selected].digest;
    if (!app_runos_test_integration_product_client_size(width, height)) return FALSE;
    DWORD size[] = {width, height};
    BITMAPINFO info = {.bmiHeader = {.biSize = sizeof(BITMAPINFOHEADER), .biWidth = strip,
        .biHeight = -height, .biPlanes = 1, .biBitCount = 32}};
    void *pixels = NULL;
    HBITMAP image = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &pixels, NULL, 0);
    HDC copy = CreateCompatibleDC(dc);
    BOOL matched = FALSE;
    if (image && copy) {
        HGDIOBJ old = SelectObject(copy, image);
        lib_base_sha256 *hash;
        lib_u8 digest[LIB_BASE_SHA256_BYTES];
        if (app_runos_test_integration_product_capture_strip(dc, copy, strip, height) &&
            lib_base_sha256_create(&hash) == LIB_STATUS_OK) {
            const lib_bool updated =
                lib_base_sha256_update(hash, (const lib_u8 *)size, sizeof(size)) == LIB_STATUS_OK &&
                lib_base_sha256_update(hash, pixels, strip * height * 4) == LIB_STATUS_OK;
            matched = lib_base_sha256_finish(hash, updated ? digest : LIB_NULL) == LIB_STATUS_OK &&
                updated && !memcmp(digest, reference, sizeof(digest));
        }
        SelectObject(copy, old);
    }
    if (copy) DeleteDC(copy);
    if (image) DeleteObject(image);
    return matched;
}

static DWORD app_runos_test_integration_product_boot_sp2(HANDLE input, HANDLE process)
{
    const char *boot[] = {"Booting from Hard Disk", NULL};
    DWORD error = app_runos_test_integration_product_expect(process, boot);
    if (error) return error;
    error = app_runos_test_integration_product_tap(input, 'I', 0x17, 0, LEFT_CTRL_PRESSED | LEFT_ALT_PRESSED);
    if (error) return error;
    int progress = 0;
    ULONGLONG deadline = GetTickCount64() + 120000;
    while (GetTickCount64() < deadline && WaitForSingleObject(process, 200) == WAIT_TIMEOUT) {
        if (!app_runos_test_integration_product_guest_window) {
            EnumWindows(app_runos_test_integration_product_find_guest, GetProcessId(process));
            continue;
        }
        HDC dc = GetDC(app_runos_test_integration_product_guest_window);
        if (!dc) return ERROR_INVALID_HANDLE;
        /* Standard SP2 VGA boot. Observe a growing blue bar before RunVBE takeover. */
        if (progress >= 0 && app_runos_test_integration_product_client_size(640, 480)) {
            int count = 0;
            for (int x = 277; x < 437; x += 9)
                if (GetPixel(dc, x, 441) == RGB(0, 40, 158)) ++count;
            if (progress == 0 || (count > 0 && count < progress)) progress = count;
            else if (count > progress) progress = -1;
        }
        BOOL matched = progress < 0 && app_runos_test_integration_product_desktop_visible(dc);
        ReleaseDC(app_runos_test_integration_product_guest_window, dc);
        if (matched) return ERROR_SUCCESS;
    }
    return ERROR_TIMEOUT;
}

static BOOL app_runos_test_integration_product_fullscreen;

static DWORD app_runos_test_integration_product_interact(HANDLE input, HANDLE process)
{
    const char *prompts[][2] = {{"Enter new date", NULL}, {"Enter new time", NULL}};
    const char *ready[] = {"C>", NULL};
    const DWORD chord = LEFT_CTRL_PRESSED | LEFT_ALT_PRESSED;
    const char *paused[] = {"Machine paused.", "> ", NULL};
    if (app_runos_test_integration_product_sp2 || app_runos_test_integration_product_fullscreen) {
        DWORD error;
        if (app_runos_test_integration_product_sp2)
            error = app_runos_test_integration_product_boot_sp2(input, process);
        else {
            error = app_runos_test_integration_product_monitor(process);
            if (!error) error = app_runos_test_integration_product_window_mode(process, TRUE);
            if (!error) error = app_runos_test_integration_product_window_chord('I', 0x17);
            if (!error) error = app_runos_test_integration_product_expect(process, prompts[0]);
        }
        if (!error) error = app_runos_test_integration_product_sp2 ? app_runos_test_integration_product_window_chord('P', 0x19) :
            app_runos_test_integration_product_tap(input, 'P', 0x19, 0, chord);
        if (!error) error = app_runos_test_integration_product_expect(process, paused);
        if (!error) error = app_runos_test_integration_product_tap(input, 'Q', 0x10, L'q', 0);
        return error ? error : app_runos_test_integration_product_tap(input, VK_RETURN, 0x1c, L'\r', 0);
    }
    for (int i = 0; i < 2; ++i) {
        DWORD error = app_runos_test_integration_product_expect(process, prompts[i]);
        if (error) return error;
        error = app_runos_test_integration_product_tap(input, VK_RETURN, 0x1c, L'\r', 0);
        if (error) return error;
    }
    DWORD error = app_runos_test_integration_product_expect(process, ready);
    if (!error) error = (graphics || app_runos_test_integration_product_linear) ? app_runos_test_integration_product_graphics_test(input, process) : app_runos_test_integration_product_text_test(input, process);
    if (!error && !graphics && !app_runos_test_integration_product_linear) error = app_runos_test_integration_product_tap(input, 'D', 0x20, 0, chord);
    if (!error && !graphics && !app_runos_test_integration_product_linear) error = app_runos_test_integration_product_expect(process, prompts[0]);
    if (!error && !graphics && !app_runos_test_integration_product_linear) lib_c_printf("Native guest after CAD\n%s", app_runos_test_integration_product_screen);
    if (!error) error = app_runos_test_integration_product_tap(input, 'P', 0x19, 0, chord);
    if (!error) error = app_runos_test_integration_product_expect(process, paused);
    if (!error) error = app_runos_test_integration_product_tap(input, 'Q', 0x10, L'q', 0);
    if (!error) error = app_runos_test_integration_product_tap(input, VK_RETURN, 0x1c, L'\r', 0);
    return error;
}

static DWORD app_runos_test_integration_product_console_test(const PROCESS_INFORMATION *child)
{
    /* CreateProcess may return before the child has a console. */
    const ULONGLONG deadline = GetTickCount64() + 5000u;
    while (!AttachConsole(child->dwProcessId)) {
        DWORD error = GetLastError();
        if (error != ERROR_INVALID_HANDLE || GetTickCount64() >= deadline) return error;
        if (WaitForSingleObject(child->hProcess, 20u) != WAIT_TIMEOUT) return ERROR_PROCESS_ABORTED;
    }

    HANDLE input = CreateFileW(L"CONIN$", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL, OPEN_EXISTING, 0, NULL);
    if (input == INVALID_HANDLE_VALUE) return GetLastError();
    DWORD error = app_runos_test_integration_product_interact(input, child->hProcess);
    CloseHandle(input);
    return error;
}

int wmain(int argc, WCHAR **argv)
{
    /* Match RunOS physical scanout before sizing and sampling private windows. */
    (void)SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    app_runos_test_integration_product_linear = argc == 3 && lstrcmpW(argv[2], L"linear") == 0;
    graphics = argc == 3 && lstrcmpW(argv[2], L"graphics") == 0;
    app_runos_test_integration_product_sp2 = argc == 3 && lstrcmpW(argv[2], L"sp2") == 0;
    app_runos_test_integration_product_fullscreen = argc == 3 && lstrcmpW(argv[2], L"fullscreen") == 0;
    if (argc != 2 && !graphics && !app_runos_test_integration_product_linear && !app_runos_test_integration_product_sp2 && !app_runos_test_integration_product_fullscreen) return 2;
    STARTUPINFOW startup = {.cb = sizeof(startup), .dwFlags = STARTF_USESHOWWINDOW,
        .wShowWindow = SW_SHOWNOACTIVATE};
    /* Keep real keyboard focus outside the disposable VM. */
    WCHAR name[64];
    swprintf(name, 64, L"RunOS-Test-%lu", GetCurrentProcessId());
    HDESK desktop = CreateDesktopW(name, NULL, NULL, 0, GENERIC_ALL, NULL);
    if (!desktop || !SetThreadDesktop(desktop)) return 1;
    startup.lpDesktop = name;
    PROCESS_INFORMATION child;
    const ULONGLONG launched = GetTickCount64();
    if (!CreateProcessW(argv[1], NULL, NULL, NULL, FALSE, CREATE_NEW_CONSOLE,
            NULL, NULL, &startup, &child)) {
        lib_c_fprintf(lib_c_stderr, "CreateProcess failed: %lu\n", GetLastError());
        return 1;
    }
    CloseHandle(child.hThread);
    FreeConsole();
    DWORD error = app_runos_test_integration_product_console_test(&child);
    FreeConsole();
    if (!error && WaitForSingleObject(child.hProcess, 1000u) != WAIT_OBJECT_0) error = ERROR_TIMEOUT;
    if (error) {
        TerminateProcess(child.hProcess, 1);
        WaitForSingleObject(child.hProcess, 2000u);
    }
    DWORD code;
    if (!GetExitCodeProcess(child.hProcess, &code)) code = STILL_ACTIVE;
    FILETIME start, finish, kernel, user;
    if (GetProcessTimes(child.hProcess, &start, &finish, &kernel, &user)) {
        const ULONGLONG cpu = ((ULONGLONG)kernel.dwHighDateTime << 32) + kernel.dwLowDateTime +
            ((ULONGLONG)user.dwHighDateTime << 32) + user.dwLowDateTime;
        lib_c_printf("Client wall %llu ms CPU %llu us\n", GetTickCount64() - launched, cpu / 10);
    } else if (!error) error = GetLastError();
    CloseHandle(child.hProcess);
    AttachConsole(ATTACH_PARENT_PROCESS);
    if (error || code) {
        lib_c_fprintf(lib_c_stderr, "Native console failed: Win32 %lu exit %lu\n%s", error, code, app_runos_test_integration_product_screen);
        return 1;
    }
    if (app_runos_test_integration_product_sp2) lib_c_printf("SP2 workspace desktop verified\n");
    else if (app_runos_test_integration_product_fullscreen) lib_c_printf("Fullscreen startup, DOS Console return and pause verified\n");
    else if (app_runos_test_integration_product_linear) lib_c_printf("Linear RGB and CF9 verified\n");
    else if (graphics) lib_c_printf("Native graphics verified\n");
    else lib_c_printf("Native console verified: SeaBIOS, DOS 5.00 mouse, ver, cls, CAM, CAI, CAD, CAP and quit\n%s", app_runos_test_integration_product_screen);
    return 0;
}
