/* Bounded observation of the deployed EXE and its unchanged adjacent INI.
 * Captures are diagnostic evidence, never an automatic boot-success verdict. */
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include <stdio.h>
#include <stdlib.h>
#include "test/setup/console_process_interface.h"

typedef struct app_default_test_diagnostic_product_boot_window {
    DWORD process;
    HWND window;
} app_default_test_diagnostic_product_boot_window;

static BOOL CALLBACK app_default_test_diagnostic_product_boot_find_window(HWND window, LPARAM opaque)
{
    app_default_test_diagnostic_product_boot_window *found = (app_default_test_diagnostic_product_boot_window *)opaque;
    DWORD process = 0;
    char class_name[128];

    GetWindowThreadProcessId(window, &process);
    GetClassNameA(window, class_name, sizeof(class_name));
    if (process == found->process &&
        lib_text_compare(class_name, "LibKvmWindow") == 0) {
        found->window = window;
        return FALSE;
    }
    return TRUE;
}

static lib_bool app_default_test_diagnostic_product_boot_capture_window(HWND window, const char *path, lib_bool print_client, lib_bool wait_for_paint)
{
    RECT size;
    BITMAPINFO info = {0};
    BITMAPFILEHEADER header = {0};
    HDC source = GetDC(window);
    HDC memory = CreateCompatibleDC(source);
    void *pixels = LIB_NULL;
    HBITMAP bitmap = LIB_NULL;
    HGDIOBJ previous = LIB_NULL;
    FILE *file = LIB_NULL;
    lib_bool result = LIB_FALSE;

    ShowWindow(window, SW_SHOWNOACTIVATE);
    RedrawWindow(window, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
    if (!source || !memory || !GetClientRect(window, &size)) goto done;
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = size.right;
    info.bmiHeader.biHeight = -size.bottom;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biSizeImage = (DWORD)size.right * (DWORD)size.bottom * 4u;
    bitmap = CreateDIBSection(source, &info, DIB_RGB_COLORS, &pixels, NULL, 0);
    if (!bitmap) goto done;
    previous = SelectObject(memory, bitmap);
    if (print_client) {
        const DWORD start = GetTickCount();
        for (;;) {
            if (!PrintWindow(window, memory, PW_CLIENTONLY) || !GdiFlush()) goto done;
            if (!wait_for_paint) break;
            const lib_u32 *rgb = pixels;
            lib_size i = 1u;
            const lib_size count = info.bmiHeader.biSizeImage / sizeof(*rgb);
            while (i < count && ((rgb[i] ^ rgb[0]) & 0xffffffu) == 0u) ++i;
            if (i < count) break;
            if (GetTickCount() - start >= 6500u) goto done;
            Sleep(30);
        }
    } else if (!BitBlt(memory, 0, 0, size.right, size.bottom, source, 0, 0, SRCCOPY)) goto done;
    header.bfType = 0x4d42;
    header.bfOffBits = sizeof(header) + sizeof(info.bmiHeader);
    header.bfSize = header.bfOffBits + info.bmiHeader.biSizeImage;
    file = fopen(path, "wb");
    if (!file) goto done;
    result = fwrite(&header, sizeof(header), 1, file) == 1 &&
        fwrite(&info.bmiHeader, sizeof(info.bmiHeader), 1, file) == 1 &&
        fwrite(pixels, info.bmiHeader.biSizeImage, 1, file) == 1;
done:
    if (file && fclose(file)) result = LIB_FALSE;
    if (previous) SelectObject(memory, previous);
    if (bitmap) DeleteObject(bitmap);
    if (memory) DeleteDC(memory);
    if (source) ReleaseDC(window, source);
    return result;
}

static lib_bool app_default_test_diagnostic_product_boot_read_console(HANDLE output, char *text, DWORD capacity)
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    COORD origin = {0};
    DWORD count = 0;

    if (!GetConsoleScreenBufferInfo(output, &info)) return LIB_FALSE;
    origin.Y = info.srWindow.Top;
    if (!ReadConsoleOutputCharacterA(output, text, capacity - 1,
            origin, &count)) return LIB_FALSE;
    text[count] = 0;
    return LIB_TRUE;
}

static lib_bool app_default_test_diagnostic_product_boot_send_text(HANDLE input, const char *command, DWORD return_release_ms)
{
    INPUT_RECORD record = {0};
    DWORD written;

    record.EventType = KEY_EVENT;
    record.Event.KeyEvent.wRepeatCount = 1;
    while (*command) {
        SHORT mapping = VkKeyScanA(*command);

        record.Event.KeyEvent.uChar.AsciiChar = *command;
        record.Event.KeyEvent.wVirtualKeyCode = *command == '\r' ? VK_RETURN :
            (mapping == -1 ? 0u : (WORD)(mapping & 0xffu));
        record.Event.KeyEvent.wVirtualScanCode = (WORD)MapVirtualKeyA(
            record.Event.KeyEvent.wVirtualKeyCode, MAPVK_VK_TO_VSC);
        record.Event.KeyEvent.bKeyDown = TRUE;
        if (!WriteConsoleInputA(input, &record, 1, &written) || written != 1)
            return LIB_FALSE;
        if (*command == '\r' && return_release_ms != 0u) Sleep(return_release_ms);
        record.Event.KeyEvent.bKeyDown = FALSE;
        if (!WriteConsoleInputA(input, &record, 1, &written) || written != 1)
            return LIB_FALSE;
        ++command;
    }
    return LIB_TRUE;
}

static lib_bool app_default_test_diagnostic_product_boot_send_chord(HANDLE input, WORD key, WORD scan)
{
    INPUT_RECORD records[2] = {0};
    DWORD written;

    records[0].EventType = KEY_EVENT;
    records[0].Event.KeyEvent.bKeyDown = TRUE;
    records[0].Event.KeyEvent.wRepeatCount = 1;
    records[0].Event.KeyEvent.wVirtualKeyCode = key;
    records[0].Event.KeyEvent.wVirtualScanCode = scan;
    records[0].Event.KeyEvent.dwControlKeyState = LEFT_CTRL_PRESSED | LEFT_ALT_PRESSED;
    records[1] = records[0];
    records[1].Event.KeyEvent.bKeyDown = FALSE;
    return WriteConsoleInputA(input, records, 2, &written) && written == 2u;
}

static lib_bool app_default_test_diagnostic_product_boot_request_pause(HANDLE input, HWND window)
{
    return window ? PostMessageA(window, WM_CLOSE, 0, 0) != 0 :
        app_default_test_diagnostic_product_boot_send_chord(input, 'P', 0x19);
}

static lib_bool app_default_test_diagnostic_product_boot_monitor_prompt(HANDLE output)
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    COORD origin = {0};
    char line[32] = {0};
    DWORD count;

    if (!GetConsoleScreenBufferInfo(output, &info) ||
        info.dwCursorPosition.X <= 0 || (lib_size)info.dwCursorPosition.X >= sizeof(line))
        return LIB_FALSE;
    origin.Y = info.dwCursorPosition.Y;
    if (!ReadConsoleOutputCharacterA(output, line, info.dwCursorPosition.X,
            origin, &count)) return LIB_FALSE;
    while (count != 0u && line[count - 1u] == ' ') --count;
    line[count] = '\0';
    return lib_text_compare(line, ">") == 0;
}

/* A raw presenter may have switched the active screen buffer. */
static void app_default_test_diagnostic_product_boot_refresh_output(HANDLE *output)
{
    if (*output != INVALID_HANDLE_VALUE) CloseHandle(*output);
    *output = CreateFileA("CONOUT$", GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
}

static lib_bool app_default_test_diagnostic_product_boot_wait_paused(HANDLE input, HANDLE *output, FILE *log)
{
    char text[8192];
    DWORD begin = GetTickCount();
    lib_bool queried = LIB_FALSE;
    lib_size previous_info_count = 0u;

    /* A fixed sleep is not a lifecycle acknowledgement. Only type into the
     * current monitor prompt, then confirm its fresh INFO says Running: No. */
    do {
        app_default_test_diagnostic_product_boot_refresh_output(output);
        if (app_default_test_diagnostic_product_boot_read_console(*output, text, sizeof(text)) && app_default_test_diagnostic_product_boot_monitor_prompt(*output)) {
            lib_size info_count = 0u;
            char *info = text;
            while ((info = strstr(info, "Device Info")) != LIB_NULL) {
                ++info_count;
                ++info;
            }
            if (!queried) {
                if (!app_default_test_diagnostic_product_boot_send_text(input, "info\r", 0u)) return LIB_FALSE;
                previous_info_count = info_count;
                queried = LIB_TRUE;
            } else if (info_count > previous_info_count) {
                char *query = strstr(text, "> info"), *next, *state;
                if (query != LIB_NULL) {
                    while ((next = strstr(query + 1, "> info")) != LIB_NULL) query = next;
                    state = strstr(query, "Running:");
                    if (state != LIB_NULL) {
                        state += sizeof("Running:") - 1u;
                        while (*state == ' ') ++state;
                        if (lib_text_compare_n(state, "No", 2u) == 0) {
                            fprintf(log, "PAUSE_ACK=1\n[paused monitor]\n%s\n", text);
                            return LIB_TRUE;
                        }
                    }
                }
            }
        }
        Sleep(20);
    } while (GetTickCount() - begin < 5000u);
    fprintf(log, "PAUSE_ACK=0 monitor_query=%d\n", queried);
    if (app_default_test_diagnostic_product_boot_read_console(*output, text, sizeof(text)))
        fprintf(log, "[pause timeout]\n%s\n", text);
    return LIB_FALSE;
}

static lib_bool app_default_test_diagnostic_product_expect_console(test_console_child *child, const char *needle, DWORD limit, FILE *log)
{
    char text[8192] = {0};
    DWORD start = GetTickCount();
    do {
        app_default_test_diagnostic_product_boot_refresh_output(&child->output);
        if (app_default_test_diagnostic_product_boot_read_console(child->output, text, sizeof(text)) &&
            (needle ? strstr(text, needle) != LIB_NULL : app_default_test_diagnostic_product_boot_monitor_prompt(child->output))) {
            fprintf(log, "%s\n", text);
            return LIB_TRUE;
        }
        Sleep(20);
    } while (GetTickCount() - start < limit);
    fprintf(log, "Timeout waiting for %s\n%s\n", needle ? needle : "prompt", text);
    return LIB_FALSE;
}

static lib_bool app_default_test_diagnostic_product_qualify_guest(test_console_child *child, const char *mode, const char *image, FILE *log)
{
    app_default_test_diagnostic_product_boot_window window = {child->process.dwProcessId, LIB_NULL};
    if (!app_default_test_diagnostic_product_expect_console(child, LIB_NULL, 8000u, log) ||
        !app_default_test_diagnostic_product_boot_send_text(child->input, "speed standard\r", 0u) ||
        !app_default_test_diagnostic_product_expect_console(child, "Speed: standard", 4000u, log) ||
        !app_default_test_diagnostic_product_boot_send_text(child->input, "info\r", 0u) ||
        !app_default_test_diagnostic_product_expect_console(child, "Running: No", 4000u, log) ||
        !app_default_test_diagnostic_product_boot_send_text(child->input, "start\r", 0u)) return LIB_FALSE;
    if (!lib_text_compare(mode, "window")) {
        lib_bool selected = LIB_FALSE;
        for (int i = 0; i < 200 && !window.window; ++i) {
            if (!selected) {
                DWORD input_mode;
                if (!GetConsoleMode(child->input, &input_mode)) return LIB_FALSE;
                if (!(input_mode & ENABLE_LINE_INPUT)) {
                    if (!app_default_test_diagnostic_product_boot_send_chord(child->input, 'I', 0x17)) return LIB_FALSE;
                    selected = LIB_TRUE;
                }
            }
            EnumWindows(app_default_test_diagnostic_product_boot_find_window, (LPARAM)&window);
            if (!window.window) Sleep(30);
        }
        if (!window.window) return LIB_FALSE;
        if (!app_default_test_diagnostic_product_boot_capture_window(window.window, image, LIB_TRUE, LIB_TRUE)) return LIB_FALSE;
    } else if (!lib_text_compare(mode, "setup")) {
        if (!app_default_test_diagnostic_product_expect_console(child, "To continue Setup, press ENTER.", 155000u, log)) return LIB_FALSE;
        if (!app_default_test_diagnostic_product_boot_send_text(child->input, "\r", 0u) ||
            !app_default_test_diagnostic_product_expect_console(child, "Setup has determined", 15000u, log)) return LIB_FALSE;
    } else {
        if (!app_default_test_diagnostic_product_expect_console(child, "A:\\>", 30000u, log)) return LIB_FALSE;
        if (!app_default_test_diagnostic_product_boot_send_text(child->input, "x", 0u) ||
            !app_default_test_diagnostic_product_expect_console(child, "A:\\>x", 4000u, log)) return LIB_FALSE;
    }
    if (!app_default_test_diagnostic_product_boot_request_pause(child->input, window.window) ||
        !app_default_test_diagnostic_product_expect_console(child, "Machine paused.", 5000u, log) ||
        !app_default_test_diagnostic_product_expect_console(child, LIB_NULL, 5000u, log)) return LIB_FALSE;
    /* Scrolling can replace one Device Info with another at constant
     * count. Clear only the private monitor history above its prompt. */
    CONSOLE_SCREEN_BUFFER_INFO info;
    DWORD filled;
    if (!GetConsoleScreenBufferInfo(child->output, &info)) return LIB_FALSE;
    DWORD count = (DWORD)info.dwSize.X * (DWORD)info.dwCursorPosition.Y;
    if (count && (!FillConsoleOutputCharacterA(child->output, ' ', count,
        (COORD){0}, &filled) || filled != count)) return LIB_FALSE;
    return app_default_test_diagnostic_product_boot_wait_paused(child->input, &child->output, log) &&
        app_default_test_diagnostic_product_boot_send_text(child->input, "exit\r", 0u);
}

static int app_default_test_diagnostic_product_qualification(char **argv)
{
    test_console_child child;
    DWORD status = 1;
    FILE *log = fopen(argv[4], "wb");
    if (!log) return 2;
    if (test_console_open(&child, argv[1], argv[2])) {
        if (app_default_test_diagnostic_product_qualify_guest(&child, argv[3], argv[5], log) &&
            WaitForSingleObject(child.process.hProcess, 7000u) == WAIT_OBJECT_0)
            GetExitCodeProcess(child.process.hProcess, &status);
        if (!test_console_close(&child)) status = 1;
    }
    fprintf(log, "exit=%lu\n", status);
    fclose(log);
    return status ? 1 : 0;
}

lib_i32 main(lib_i32 argc, char **argv)
{
    if (argc == 6 && (!lib_text_compare(argv[3], "setup") ||
        !lib_text_compare(argv[3], "window") || !lib_text_compare(argv[3], "dos")))
        return app_default_test_diagnostic_product_qualification(argv);
    test_console_child child;
    char text[8192] = {0};
    char previous[8192] = {0};
    DWORD begin, code = STILL_ACTIVE;
    lib_bool started = LIB_FALSE;
    lib_bool information_requested = LIB_FALSE;
    FILE *log;
    lib_i32 result = 1;
    app_default_test_diagnostic_product_boot_window window = {0};
    HWND previous_window = NULL;
    char previous_title[128] = {0};
    char *duration_end;
    unsigned long duration;
    unsigned long return_release_ms = 0u;
    lib_bool lifecycle_sent = LIB_FALSE;
    lib_u32 post_keys_sent = 0u;

    if (argc < 6 || argc > 8) {
        fprintf(stderr, "usage: probe EXE DIRECTORY SECONDS LOG BMP [START_RETURN_RELEASE_MS [reset|restart|post-key|post-burst|post-hold]]\n");
        return 2;
    }
    duration = strtoul(argv[3], &duration_end, 10);
    if (*duration_end != '\0' || duration == 0 || duration > 300) return 2;
    if (argc >= 7) {
        return_release_ms = strtoul(argv[6], &duration_end, 10);
        if (*duration_end != '\0' || return_release_ms > 1000u) return 2;
    }
    if (argc == 8 && lib_text_compare(argv[7], "reset") &&
        lib_text_compare(argv[7], "restart") &&
        lib_text_compare(argv[7], "post-key") &&
        lib_text_compare(argv[7], "post-burst") &&
        lib_text_compare(argv[7], "post-hold")) return 2;
    log = fopen(argv[4], "wb");
    if (!log) return 2;
    lib_bool opened = test_console_open(&child, argv[1], argv[2]);
    if (!opened) goto done;
    window.process = child.process.dwProcessId;
    begin = GetTickCount();
    do {
        GetExitCodeProcess(child.process.hProcess, &code);
        if (code != STILL_ACTIVE) {
            if (app_default_test_diagnostic_product_boot_read_console(child.output, text, sizeof(text)))
                fprintf(log, "\n[process exit console]\n%s\n", text);
            break;
        }
        /* STARTF_USESHOWWINDOW hides the first native Window as well as the
         * Console. Let an existing guest Window paint normally, without
         * moving keyboard focus to the diagnostic run. */
        window.window = NULL;
        EnumWindows(app_default_test_diagnostic_product_boot_find_window, (LPARAM)&window);
        {
            char title[128] = {0};
            if (window.window) GetWindowTextA(window.window, title, sizeof(title));
            if (window.window != previous_window || lib_text_compare(title, previous_title)) {
                fprintf(log, "WINDOW_STATE ms=%lu handle=%p title=%s\n",
                    (unsigned long)(GetTickCount() - begin), (void *)window.window, title);
                previous_window = window.window;
                lib_memory_copy(previous_title, title, sizeof(previous_title));
                fflush(log);
            }
        }
        if (window.window && !IsWindowVisible(window.window))
            ShowWindow(window.window, SW_SHOWNOACTIVATE);
        app_default_test_diagnostic_product_boot_refresh_output(&child.output);
        if (app_default_test_diagnostic_product_boot_read_console(child.output, text, sizeof(text))) {
            if (lib_text_compare(text, previous)) {
                fprintf(log, "\n[%lu ms console]\n%s\n",
                    (unsigned long)(GetTickCount() - begin), text);
                lib_memory_copy(previous, text, sizeof(previous));
                fflush(log);
            }
            if (!information_requested && strstr(text, "> ")) {
                information_requested = app_default_test_diagnostic_product_boot_send_text(child.input, "info\r", 0u);
            } else if (!started && information_requested && strstr(text, "Machine:")) {
                started = app_default_test_diagnostic_product_boot_send_text(child.input, "start\r", (DWORD)return_release_ms);
                fprintf(log, "START_SENT=%d\n", started);
            }
        }
        if (argc == 8 && started &&
            (((!lib_text_compare(argv[7], "post-key") ||
                !lib_text_compare(argv[7], "post-hold")) && !lifecycle_sent &&
                strstr(text, "00512 KB OK")) ||
             (!lib_text_compare(argv[7], "post-burst") && post_keys_sent < 120u &&
                (post_keys_sent != 0u || strstr(text, "00512 KB OK"))))) {
            INPUT_RECORD key[2] = {0};
            DWORD written;
            DWORD count = !lib_text_compare(argv[7], "post-hold") ? 1u : 2u;
            key[0].EventType = KEY_EVENT;
            key[0].Event.KeyEvent.bKeyDown = TRUE;
            key[0].Event.KeyEvent.wRepeatCount = 1;
            key[0].Event.KeyEvent.wVirtualKeyCode = 'A';
            key[0].Event.KeyEvent.wVirtualScanCode = 0x1eu;
            key[0].Event.KeyEvent.uChar.AsciiChar = 'a';
            key[1] = key[0];
            key[1].Event.KeyEvent.bKeyDown = FALSE;
            fprintf(log, "POST_KEY_SENT=%d\n",
                WriteConsoleInputA(child.input, key, count, &written) && written == count);
            lifecycle_sent = LIB_TRUE;
            ++post_keys_sent;
        }
        if (argc == 8 &&
            (!lib_text_compare(argv[7], "reset") || !lib_text_compare(argv[7], "restart")) &&
            started && !lifecycle_sent &&
            GetTickCount() - begin >= (DWORD)duration * 500u) {
            if (!app_default_test_diagnostic_product_boot_request_pause(child.input, window.window) ||
                !app_default_test_diagnostic_product_boot_wait_paused(child.input, &child.output, log)) goto done;
            (void)app_default_test_diagnostic_product_boot_send_text(child.input,
                !lib_text_compare(argv[7], "reset") ? "reset\r" : "stop\r", 0u);
            Sleep(1000);
            (void)app_default_test_diagnostic_product_boot_send_text(child.input,
                !lib_text_compare(argv[7], "reset") ? "resume\r" : "start\r", 0u);
            fprintf(log, "LIFECYCLE_SENT=%s\n", argv[7]);
            lifecycle_sent = LIB_TRUE;
        }
        Sleep(100);
    } while (GetTickCount() - begin < (DWORD)duration * 1000u);
    window.window = NULL;
    EnumWindows(app_default_test_diagnostic_product_boot_find_window, (LPARAM)&window);
    if (window.window) {
        RECT client, outer;
        char printed[MAX_PATH];
        int length = snprintf(printed, sizeof(printed), "%s.print.bmp", argv[5]);
        if (GetClientRect(window.window, &client) && GetWindowRect(window.window, &outer))
            fprintf(log, "WINDOW_GEOMETRY client=%ldx%ld outer=%ldx%ld remote=%d\n",
                client.right - client.left, client.bottom - client.top,
                outer.right - outer.left, outer.bottom - outer.top,
                GetSystemMetrics(SM_REMOTESESSION));
        fprintf(log, "WINDOW_CAPTURE=%d\n",
            app_default_test_diagnostic_product_boot_capture_window(window.window, argv[5], LIB_FALSE, LIB_FALSE));
        if (length > 0 && (lib_size)length < sizeof(printed))
            fprintf(log, "WINDOW_PRINT_CAPTURE=%d\n",
                app_default_test_diagnostic_product_boot_capture_window(window.window, printed, LIB_TRUE, LIB_FALSE));
    }
    if (started && code == STILL_ACTIVE) {
        if (!app_default_test_diagnostic_product_boot_request_pause(child.input, window.window) ||
            !app_default_test_diagnostic_product_boot_wait_paused(child.input, &child.output, log)) goto done;
        if (app_default_test_diagnostic_product_boot_read_console(child.output, text, sizeof(text)))
            fprintf(log, "\n[after pause request]\n%s\n", text);
        (void)app_default_test_diagnostic_product_boot_send_text(child.input, "debug\r", 0u);
        Sleep(300);
        (void)app_default_test_diagnostic_product_boot_send_text(child.input, "r\r", 0u);
        Sleep(300);
        if (app_default_test_diagnostic_product_boot_read_console(child.output, text, sizeof(text)))
            fprintf(log, "\n[diagnostic registers]\n%s\n", text);
        (void)app_default_test_diagnostic_product_boot_send_text(child.input, "d b800:a0\r", 0u);
        Sleep(300);
        if (app_default_test_diagnostic_product_boot_read_console(child.output, text, sizeof(text)))
            fprintf(log, "\n[diagnostic text memory]\n%s\n", text);
    }
    result = 0;
done:
    fprintf(log, "OBSERVATION_ONLY start=%d exit=%lu last_native_error=%lu\n", started,
        (unsigned long)code, (unsigned long)GetLastError());
    fclose(log);
    if (opened && !test_console_close(&child)) return 1;
    return result;
}
