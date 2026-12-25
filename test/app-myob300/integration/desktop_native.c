#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include "lib/types/file_interface.h"
#include <wchar.h>

#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"

/* Native observation fixture for one owned child. JS owns media preparation,
 * polling, PNG encoding and evidence. No desktop is ever switched to. The
 * enclosing headless-run job owns forced process-tree termination. */
typedef struct app_myob300_test_integration_capture_image {
    HBITMAP bitmap;
    void *pixels;
    DWORD width, height;
} app_myob300_test_integration_capture_image;

typedef struct app_myob300_test_integration_desktop_probe {
    HDESK desktop;
    PROCESS_INFORMATION child;
    HANDLE input, output, sampled_thread;
    HWND window;
    wchar_t title[256];
    const wchar_t *frame_path;
    app_myob300_test_integration_capture_image last, scratch;
    DWORD allocations;
    DWORD sampled_tid, sample_failures;
    lib_uptr image_base;
    double suspended_seconds;
} app_myob300_test_integration_desktop_probe;

static lib_u64 app_myob300_test_integration_ticks(FILETIME value)
{
    return ((lib_u64)value.dwHighDateTime << 32) | value.dwLowDateTime;
}

static double app_myob300_test_integration_clock_seconds(void)
{
    LARGE_INTEGER counter, frequency;
    if (!QueryPerformanceCounter(&counter) || !QueryPerformanceFrequency(&frequency)) return 0.0;
    return (double)counter.QuadPart / (double)frequency.QuadPart;
}

static void app_myob300_test_integration_json_text(const wchar_t *text)
{
    const int size = WideCharToMultiByte(CP_UTF8, 0, text, -1, LIB_NULL, 0, LIB_NULL, LIB_NULL);
    char *bytes = size > 0 ? lib_allocate((lib_size)size) : LIB_NULL;
    putchar('"');
    if (bytes && WideCharToMultiByte(CP_UTF8, 0, text, -1, bytes, size, LIB_NULL, LIB_NULL)) {
        for (int index = 0; index < size - 1; ++index) {
            const unsigned char value = (unsigned char)bytes[index];
            if (value == '"' || value == '\\') { putchar('\\'); putchar(value); }
            else if (value < 32u) lib_c_printf("\\u%04x", (unsigned)value);
            else putchar(value);
        }
    }
    lib_release(bytes);
    putchar('"');
}

static BOOL CALLBACK app_myob300_test_integration_visit_window(HWND window, LPARAM context)
{
    app_myob300_test_integration_desktop_probe *probe = (app_myob300_test_integration_desktop_probe *)context;
    DWORD pid = 0u;
    wchar_t title[256] = {0};
    GetWindowThreadProcessId(window, &pid);
    if (pid != probe->child.dwProcessId || !IsWindowVisible(window)) return TRUE;
    GetWindowTextW(window, title, 256);
    if (wcsncmp(title, L"MyOB300 (", 9u) != 0 &&
        wcsncmp(title, L"MyPC110 (", 9u) != 0) return TRUE;
    if (!probe->window) {
        probe->window = window;
        lib_memory_copy(probe->title, title, sizeof(title));
        probe->title[255] = L'\0';
    }
    return TRUE;
}

static BOOL app_myob300_test_integration_find_window(app_myob300_test_integration_desktop_probe *probe)
{
    BOOL enumerated;
    probe->window = LIB_NULL;
    probe->title[0] = L'\0';
    SetLastError(ERROR_SUCCESS);
    enumerated = EnumDesktopWindows(probe->desktop, app_myob300_test_integration_visit_window, (LPARAM)probe);
    return enumerated || GetLastError() == ERROR_SUCCESS;
}

static BOOL app_myob300_test_integration_counters(app_myob300_test_integration_desktop_probe *probe)
{
    FILETIME created, exited, kernel, user;
    ULONG64 cycles;
    if (!GetProcessTimes(probe->child.hProcess, &created, &exited, &kernel, &user) ||
            !QueryProcessCycleTime(probe->child.hProcess, &cycles)) return FALSE;
    lib_c_printf("{\"cpu_ms\":%.4f,\"cycles\":%llu}\n",
        (double)(app_myob300_test_integration_ticks(kernel) + app_myob300_test_integration_ticks(user)) / 10000.0, (unsigned long long)cycles);
    return TRUE;
}

/* Use only the owned child's private desktop and input queue. Synchronous
 * messages keep the modifier state valid through both key transitions. */
typedef struct { app_myob300_test_integration_desktop_probe *probe; DWORD key; DWORD scan; } app_myob300_test_integration_probe_chord;

static DWORD WINAPI app_myob300_test_integration_chord_thread(void *context)
{
    const app_myob300_test_integration_probe_chord *chord = context;
    app_myob300_test_integration_desktop_probe *probe = chord->probe;
    BYTE saved[256], keys[256] = {0};
    DWORD_PTR result;
    MSG message;
    DWORD pid = 0u;
    const DWORD target = GetWindowThreadProcessId(probe->window, &pid);
    const DWORD own = GetCurrentThreadId();

    if (!target || pid != probe->child.dwProcessId || !SetThreadDesktop(probe->desktop))
        return 1u;
    PeekMessageW(&message, LIB_NULL, 0, 0, PM_NOREMOVE);
    if (!AttachThreadInput(own, target, TRUE)) return 2u;
    BOOL success = GetKeyboardState(saved);
    if (success) {
        keys[VK_CONTROL] = keys[VK_MENU] = 0x80;
        success = SetKeyboardState(keys) &&
            SendMessageTimeoutW(probe->window, WM_KEYDOWN, chord->key, 1 | (chord->scan << 16),
                SMTO_ABORTIFHUNG, 2000u, &result) &&
            SendMessageTimeoutW(probe->window, WM_KEYUP, chord->key,
                (LPARAM)(1u | (chord->scan << 16) | (3u << 30)), SMTO_ABORTIFHUNG, 2000u, &result);
        if (!SetKeyboardState(saved)) success = FALSE;
    }
    if (!AttachThreadInput(own, target, FALSE)) success = FALSE;
    return success ? 0u : 3u;
}

static BOOL app_myob300_test_integration_send_chord(app_myob300_test_integration_desktop_probe *probe, DWORD key, DWORD scan)
{
    app_myob300_test_integration_probe_chord chord = {probe, key, scan};
    DWORD code = 1u;
    HANDLE thread = CreateThread(LIB_NULL, 0u, app_myob300_test_integration_chord_thread, &chord, 0u, LIB_NULL);
    if (!thread) return FALSE;
    BOOL success = WaitForSingleObject(thread, INFINITE) == WAIT_OBJECT_0 &&
        GetExitCodeThread(thread, &code) && code == 0u;
    return CloseHandle(thread) && success;
}

/* Select Window through the active input surface once the first frame arrives. */
static BOOL app_myob300_test_integration_select_window(app_myob300_test_integration_desktop_probe *probe)
{
    DWORD mode, written;
    if (!app_myob300_test_integration_find_window(probe) || !GetConsoleMode(probe->input, &mode)) return FALSE;
    if (probe->window) {
        if (!app_myob300_test_integration_send_chord(probe, 'I', 0x17u)) return FALSE;
    } else if (!(mode & ENABLE_LINE_INPUT)) {
        INPUT_RECORD keys[2] = {0};
        keys[0].EventType = KEY_EVENT;
        keys[0].Event.KeyEvent = (KEY_EVENT_RECORD){
            TRUE, 1, 'I', 0x17, {0}, LEFT_CTRL_PRESSED | LEFT_ALT_PRESSED};
        keys[1] = keys[0];
        keys[1].Event.KeyEvent.bKeyDown = FALSE;
        if (!WriteConsoleInputW(probe->input, keys, 2, &written) || written != 2) return FALSE;
    } else {
        puts("false");
        return TRUE;
    }
    puts("true");
    return TRUE;
}

static BOOL app_myob300_test_integration_command(app_myob300_test_integration_desktop_probe *probe, const char *text)
{
    const lib_size length = lib_text_length(text);

    for (lib_size index = 0u; index <= length; ++index) {
        const wchar_t value = text[index] ? (wchar_t)(unsigned char)text[index] : L'\r';
        for (int pressed = 1; pressed >= 0; --pressed) {
            INPUT_RECORD event = {0};
            DWORD count = 0u;
            event.EventType = KEY_EVENT;
            event.Event.KeyEvent.bKeyDown = pressed;
            event.Event.KeyEvent.wRepeatCount = 1u;
            event.Event.KeyEvent.wVirtualKeyCode = value == L'\r' ? VK_RETURN : 0u;
            event.Event.KeyEvent.uChar.UnicodeChar = pressed ? value : L'\0';
            if (!WriteConsoleInputW(probe->input, &event, 1u, &count) || count != 1u) return FALSE;
        }
    }
    puts("{}");
    return TRUE;
}

/* The capture and status use the same desktop enumeration. */
static void app_myob300_test_integration_window_status(const app_myob300_test_integration_desktop_probe *probe)
{
    lib_c_printf("{\"alive\":%s,\"window\":\"%llu\",\"title\":",
        WaitForSingleObject(probe->child.hProcess, 0u) == WAIT_OBJECT_0 ? "false" : "true",
        (unsigned long long)(lib_uptr)probe->window);
    app_myob300_test_integration_json_text(probe->title);
}

static BOOL app_myob300_test_integration_capture(app_myob300_test_integration_desktop_probe *probe)
{
    RECT rectangle;
    HDC screen = LIB_NULL, dc = LIB_NULL;
    app_myob300_test_integration_capture_image *image = &probe->scratch;
    HGDIOBJ previous = LIB_NULL;
    BITMAPINFO info = {0};
    HANDLE file = INVALID_HANDLE_VALUE;
    DWORD written = 0u, dimensions[2], count;
    BOOL unchanged = FALSE;
    BOOL success = FALSE;

    if (!app_myob300_test_integration_find_window(probe) || !probe->window || !GetClientRect(probe->window, &rectangle)) return FALSE;
    if (rectangle.right <= 0 || rectangle.right > 2048 || rectangle.bottom <= 0 || rectangle.bottom > 1536) {
        app_myob300_test_integration_window_status(probe);
        puts(",\"frame\":false}");
        return TRUE;
    }
    dimensions[0] = (DWORD)rectangle.right;
    dimensions[1] = (DWORD)rectangle.bottom;
    count = dimensions[0] * dimensions[1] * 4u;
    screen = GetDC(probe->window);
    if (!screen) goto done;
    dc = CreateCompatibleDC(screen);
    if (!dc) goto done;
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = rectangle.right;
    info.bmiHeader.biHeight = -rectangle.bottom;
    info.bmiHeader.biPlanes = 1u;
    info.bmiHeader.biBitCount = 32u;
    info.bmiHeader.biSizeImage = count;
    if (image->width != dimensions[0] || image->height != dimensions[1]) {
        if (image->bitmap) DeleteObject(image->bitmap);
        image->bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &image->pixels, LIB_NULL, 0u);
        if (!image->bitmap) goto done;
        image->width = dimensions[0];
        image->height = dimensions[1];
        ++probe->allocations;
    }
    /* A partial paint must never inherit a previous guest image. */
    lib_memory_set(image->pixels, 0, count);
    previous = SelectObject(dc, image->bitmap);
    if (!previous || previous == HGDI_ERROR || !PrintWindow(probe->window, dc, 3u) || !GdiFlush()) goto done;
    /* Always sample the live Window. Only avoid the transfer when every
     * byte of the new DIB, including the margins, matches the last one. */
    unchanged = dimensions[0] == probe->last.width && dimensions[1] == probe->last.height &&
        lib_memory_compare(probe->last.pixels, image->pixels, count) == 0;
    if (unchanged) {
        success = TRUE;
        goto done;
    }
    file = CreateFileW(probe->frame_path, GENERIC_WRITE, 0u, LIB_NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, LIB_NULL);
    if (file == INVALID_HANDLE_VALUE ||
            !WriteFile(file, dimensions, sizeof(dimensions), &written, LIB_NULL) || written != sizeof(dimensions) ||
            !WriteFile(file, image->pixels, count, &written, LIB_NULL) || written != count) goto done;
    success = TRUE;
done:
    if (file != INVALID_HANDLE_VALUE && !CloseHandle(file)) success = FALSE;
    if (previous && previous != HGDI_ERROR) SelectObject(dc, previous);
    if (success && !unchanged) {
        const app_myob300_test_integration_capture_image previous_image = probe->last;
        probe->last = *image;
        *image = previous_image;
    }
    if (dc) DeleteDC(dc);
    if (screen) ReleaseDC(probe->window, screen);
    if (success) {
        app_myob300_test_integration_window_status(probe);
        lib_c_printf(",\"frame\":true,\"unchanged\":%s,\"width\":%lu,\"height\":%lu,\"allocations\":%lu}\n",
            unchanged ? "true" : "false", (unsigned long)dimensions[0], (unsigned long)dimensions[1], (unsigned long)probe->allocations);
    }
    return success;
}

#if defined(_WIN64)
static BOOL app_myob300_test_integration_select_thread(app_myob300_test_integration_desktop_probe *probe)
{
    HANDLE snapshot;
    THREADENTRY32 entry = {0};
    lib_u64 best = 0u;
    HMODULE modules[256];
    DWORD needed = 0u;

    if (!K32EnumProcessModules(probe->child.hProcess, modules, sizeof(modules), &needed) || needed == 0u) return FALSE;
    probe->image_base = (lib_uptr)modules[0];
    snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0u);
    if (snapshot == INVALID_HANDLE_VALUE) return FALSE;
    entry.dwSize = sizeof(entry);
    for (BOOL available = Thread32First(snapshot, &entry); available; available = Thread32Next(snapshot, &entry)) {
        HANDLE thread;
        FILETIME created, exited, kernel, user;
        lib_u64 cpu;
        if (entry.th32OwnerProcessID != probe->child.dwProcessId) continue;
        thread = OpenThread(THREAD_QUERY_INFORMATION | THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE, entry.th32ThreadID);
        if (!thread) continue;
        if (!GetThreadTimes(thread, &created, &exited, &kernel, &user)) { CloseHandle(thread); continue; }
        cpu = app_myob300_test_integration_ticks(kernel) + app_myob300_test_integration_ticks(user);
        if (!probe->sampled_thread || cpu > best) {
            if (probe->sampled_thread) CloseHandle(probe->sampled_thread);
            probe->sampled_thread = thread;
            probe->sampled_tid = entry.th32ThreadID;
            best = cpu;
        } else CloseHandle(thread);
    }
    CloseHandle(snapshot);
    return probe->sampled_thread != LIB_NULL;
}
#endif

static BOOL app_myob300_test_integration_sample_thread(app_myob300_test_integration_desktop_probe *probe)
{
#if defined(_WIN64)
    CONTEXT context = {0};
    double begin;
    BOOL sampled = FALSE;
    if (!probe->sampled_thread && !app_myob300_test_integration_select_thread(probe)) return FALSE;
    begin = app_myob300_test_integration_clock_seconds();
    if (SuspendThread(probe->sampled_thread) == (DWORD)-1) {
        ++probe->sample_failures;
    } else {
        context.ContextFlags = CONTEXT_CONTROL;
        sampled = GetThreadContext(probe->sampled_thread, &context);
        if (!sampled) ++probe->sample_failures;
        if (ResumeThread(probe->sampled_thread) == (DWORD)-1) return FALSE;
        probe->suspended_seconds += app_myob300_test_integration_clock_seconds() - begin;
    }
    lib_c_printf("{\"sampled\":%s,\"offset\":%lld,\"thread_id\":%lu,\"image_base\":%llu,\"failures\":%lu,\"suspended_seconds\":%.9f}\n",
        sampled ? "true" : "false", sampled ? (long long)(context.Rip - probe->image_base) : 0ll,
        (unsigned long)probe->sampled_tid, (unsigned long long)probe->image_base,
        (unsigned long)probe->sample_failures, probe->suspended_seconds);
    return TRUE;
#else
    (void)probe;
    SetLastError(ERROR_NOT_SUPPORTED);
    return FALSE;
#endif
}

static BOOL app_myob300_test_integration_start(app_myob300_test_integration_desktop_probe *probe, const wchar_t *executable, DWORD priority)
{
    wchar_t name[96], directory[32768], *separator;
    STARTUPINFOW startup = {0};
    double deadline;
    if (wcslen(executable) >= sizeof(directory) / sizeof(directory[0])) return FALSE;
    wcscpy(directory, executable);
    separator = wcsrchr(directory, L'\\');
    if (!separator) return FALSE;
    *separator = L'\0';
    swprintf(name, 96u, L"nxvm-ob300-%lu-%llu", (unsigned long)GetCurrentProcessId(), (unsigned long long)GetTickCount64());
    probe->desktop = CreateDesktopW(name, LIB_NULL, LIB_NULL, 0u, 0x01ffu, LIB_NULL);
    if (!probe->desktop) return FALSE;
    startup.cb = sizeof(startup);
    startup.lpDesktop = name;
    if (!CreateProcessW(executable, LIB_NULL, LIB_NULL, LIB_NULL, FALSE, CREATE_NEW_CONSOLE | priority, LIB_NULL, directory, &startup, &probe->child)) return FALSE;
    FreeConsole();
    deadline = app_myob300_test_integration_clock_seconds() + 10.0;
    while (!AttachConsole(probe->child.dwProcessId)) {
        if (app_myob300_test_integration_clock_seconds() >= deadline || WaitForSingleObject(probe->child.hProcess, 0u) == WAIT_OBJECT_0) return FALSE;
        Sleep(20u);
    }
    probe->input = CreateFileW(L"CONIN$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, LIB_NULL, OPEN_EXISTING, 0u, LIB_NULL);
    probe->output = CreateFileW(L"CONOUT$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, LIB_NULL, OPEN_EXISTING, 0u, LIB_NULL);
    return probe->input != INVALID_HANDLE_VALUE && probe->output != INVALID_HANDLE_VALUE;
}

static BOOL app_myob300_test_integration_close_probe(app_myob300_test_integration_desktop_probe *probe)
{
    BOOL success = TRUE;
    if (probe->last.bitmap) DeleteObject(probe->last.bitmap);
    if (probe->scratch.bitmap) DeleteObject(probe->scratch.bitmap);
    if (probe->sampled_thread) CloseHandle(probe->sampled_thread);
    if (probe->child.hProcess && WaitForSingleObject(probe->child.hProcess, 0u) != WAIT_OBJECT_0) {
        success = TerminateProcess(probe->child.hProcess, 1u) && WaitForSingleObject(probe->child.hProcess, 10000u) == WAIT_OBJECT_0;
    }
    if (probe->input && probe->input != INVALID_HANDLE_VALUE) CloseHandle(probe->input);
    if (probe->output && probe->output != INVALID_HANDLE_VALUE) CloseHandle(probe->output);
    if (probe->child.hThread) CloseHandle(probe->child.hThread);
    if (probe->child.hProcess) CloseHandle(probe->child.hProcess);
    FreeConsole();
    if (probe->desktop && !CloseDesktop(probe->desktop)) success = FALSE;
    return success;
}

int wmain(int argc, wchar_t **argv)
{
    app_myob300_test_integration_desktop_probe probe = {0};
    char request[128];
    const char *operation = "startup";
    BOOL success = FALSE;
    /* Limit scheduling interference in refresh-sensitive POST on a busy host. */
    const BOOL sensitive = argc == 4 && wcscmp(argv[3], L"--refresh-sensitive") == 0;
    if (argc != 3 && !sensitive) return 2;
    setvbuf(lib_c_stdout, LIB_NULL, _IONBF, 0u);
    probe.frame_path = argv[2];
    if (!app_myob300_test_integration_start(&probe, argv[1], sensitive ? ABOVE_NORMAL_PRIORITY_CLASS : 0u)) goto done;
    lib_c_printf("{\"pid\":%lu,\"pointer_bits\":%u}\n", (unsigned long)probe.child.dwProcessId, (unsigned)(sizeof(void *) * 8u));
    success = TRUE;
    while (fgets(request, sizeof(request), stdin)) {
        request[strcspn(request, "\r\n")] = '\0';
        operation = request;
        if (lib_text_compare(request, "close") == 0) break;
        if (lib_text_compare(request, "status") == 0) {
            if (!app_myob300_test_integration_find_window(&probe)) { success = FALSE; break; }
            app_myob300_test_integration_window_status(&probe);
            puts("}");
        } else if (lib_text_compare(request, "console") == 0) {
            wchar_t text[16384];
            DWORD count = 0u;
            if (!ReadConsoleOutputCharacterW(probe.output, text, 16383u, (COORD){0, 0}, &count)) { success = FALSE; break; }
            text[count] = L'\0';
            lib_c_printf("{\"text\":"); app_myob300_test_integration_json_text(text); puts("}");
        } else if (lib_text_compare(request, "counters") == 0) success = app_myob300_test_integration_counters(&probe);
        else if (lib_text_compare(request, "capture") == 0) success = app_myob300_test_integration_capture(&probe);
        else if (lib_text_compare(request, "sample") == 0) success = app_myob300_test_integration_sample_thread(&probe);
        else if (lib_text_compare(request, "window") == 0) success = app_myob300_test_integration_select_window(&probe);
        else if (lib_text_compare(request, "power-key") == 0) {
            success = app_myob300_test_integration_find_window(&probe) && probe.window && app_myob300_test_integration_send_chord(&probe, 'O', 0x18u);
            if (success) puts("{}");
        } else if (lib_text_compare(request, "enter") == 0) {
            success = app_myob300_test_integration_find_window(&probe) && probe.window &&
                PostMessageW(probe.window, WM_KEYDOWN, VK_RETURN, 1 | (0x1c << 16)) &&
                PostMessageW(probe.window, WM_KEYUP, VK_RETURN, (LPARAM)(1u | (0x1cu << 16) | (3u << 30)));
            if (success) puts("{}");
        } else if (lib_text_compare(request, "wait-exit") == 0) {
            DWORD code;
            success = WaitForSingleObject(probe.child.hProcess, 10000u) == WAIT_OBJECT_0 && GetExitCodeProcess(probe.child.hProcess, &code);
            if (success) lib_c_printf("{\"exit_code\":%lu}\n", (unsigned long)code);
        } else if (lib_text_compare(request, "info") == 0 ||
                lib_text_compare(request, "speed standard") == 0 ||
                lib_text_compare(request, "reset") == 0 || lib_text_compare(request, "stop") == 0 ||
                lib_text_compare(request, "start") == 0 || lib_text_compare(request, "pause") == 0 ||
                lib_text_compare(request, "resume") == 0 || lib_text_compare(request, "exit") == 0) success = app_myob300_test_integration_command(&probe, request);
        else { SetLastError(ERROR_INVALID_PARAMETER); success = FALSE; }
        if (!success) break;
    }
done:
    if (!success) lib_c_fprintf(lib_c_stderr, "Native desktop observation failed during %s: %lu\n", operation, (unsigned long)GetLastError());
    if (!app_myob300_test_integration_close_probe(&probe)) { lib_c_fprintf(lib_c_stderr, "Private desktop cleanup failed\n"); success = FALSE; }
    return success ? 0 : 1;
}
