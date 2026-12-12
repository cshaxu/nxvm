#include "lib/types/types_interface.h"
#include <stdio.h>

#include <windows.h>

#include "test/setup/console_process.h"

#define EMULATOR_CONSOLE_WAIT_MILLISECONDS 5000u

static lib_i32 emulator_console_send_key(HANDLE input, WORD virtual_key,
    CHAR character, lib_i32 pressed)
{
    INPUT_RECORD record = {0};
    DWORD written = 0u;

    record.EventType = KEY_EVENT;
    record.Event.KeyEvent.bKeyDown = pressed ? TRUE : FALSE;
    record.Event.KeyEvent.wRepeatCount = 1u;
    record.Event.KeyEvent.wVirtualKeyCode = virtual_key;
    record.Event.KeyEvent.uChar.AsciiChar = pressed ? character : 0;
    return WriteConsoleInputA(input, &record, 1u, &written) && written == 1u;
}

static lib_i32 emulator_console_send_text(HANDLE input, const char *text)
{
    lib_size index;

    if (input == INVALID_HANDLE_VALUE || text == LIB_NULL) return 0;
    for (index = 0u; text[index] != '\0'; ++index) {
        CHAR character = text[index];
        WORD virtual_key = character == '\r' ? VK_RETURN : 0u;

        if (!emulator_console_send_key(input, virtual_key, character, LIB_TRUE) ||
            !emulator_console_send_key(input, virtual_key, 0, LIB_FALSE)) return 0;
    }
    return 1;
}

static lib_i32 emulator_console_has_text(HANDLE output, const char *text)
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    char buffer[4096];
    COORD origin = {0};
    DWORD read = 0u;
    DWORD count;
    DWORD offset = 0u;
    DWORD limit;
    lib_size index;
    lib_size length;

    if (output == INVALID_HANDLE_VALUE || text == LIB_NULL ||
        !GetConsoleScreenBufferInfo(output, &info)) return 0;
    length = lib_text_length(text);
    if (length == 0u) return 1;
    if (length >= sizeof(buffer)) return 0;
    /* Monitor output may already have scrolled outside the visible viewport. */
    limit = (DWORD)info.dwSize.X * ((DWORD)info.dwCursorPosition.Y + 1u);
    while (offset < limit) {
        origin.X = (SHORT)(offset % (DWORD)info.dwSize.X);
        origin.Y = (SHORT)(offset / (DWORD)info.dwSize.X);
        count = limit - offset;
        if (count >= sizeof(buffer)) count = sizeof(buffer) - 1u;
        if (!ReadConsoleOutputCharacterA(output, buffer, count, origin, &read)) return 0;
        for (index = 0u; index + length <= read; ++index) {
            if (lib_memory_compare(buffer + index, text, length) == 0) return 1;
        }
        if (read < length) return 0;
        offset += read - (DWORD)length + 1u;
    }
    return 0;
}

static lib_i32 emulator_console_wait_for_text(HANDLE output, const char *text,
    DWORD timeout)
{
    DWORD deadline = GetTickCount() + timeout;

    do {
        if (emulator_console_has_text(output, text)) return 1;
        Sleep(20u);
    } while ((LONG)(GetTickCount() - deadline) < 0);
    return 0;
}

static const DWORD standard_ids[] = {STD_INPUT_HANDLE, STD_OUTPUT_HANDLE, STD_ERROR_HANDLE};

lib_bool emulator_console_close(emulator_console_child *child)
{
    lib_bool ok = LIB_TRUE;
    HANDLE process = child->process.hProcess;

    if (WaitForSingleObject(process, 0u) != WAIT_OBJECT_0) {
        (void)TerminateProcess(process, 1u);
        ok = WaitForSingleObject(process, EMULATOR_CONSOLE_WAIT_MILLISECONDS) == WAIT_OBJECT_0;
    }
    if (child->input != INVALID_HANDLE_VALUE) CloseHandle(child->input);
    if (child->output != INVALID_HANDLE_VALUE) CloseHandle(child->output);
    (void)FreeConsole();
    /* Only independent file/pipe handles survive detaching the original Console. */
    for (lib_size index = 0u; index < 3u; ++index)
        if (!SetStdHandle(standard_ids[index], child->saved_streams[index])) ok = LIB_FALSE;
    CloseHandle(child->process.hThread);
    CloseHandle(process);
    return ok;
}

lib_bool emulator_console_open(emulator_console_child *child,
    const char *executable, const char *directory)
{
    STARTUPINFOA startup = {0};
    DWORD begin;

    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    child->input = child->output = INVALID_HANDLE_VALUE;
    if (!CreateProcessA(executable, LIB_NULL, LIB_NULL, LIB_NULL, FALSE,
            CREATE_NEW_CONSOLE, LIB_NULL, directory, &startup, &child->process))
        return LIB_FALSE;
    for (lib_size index = 0u; index < 3u; ++index) {
        DWORD mode;
        HANDLE stream = GetStdHandle(standard_ids[index]);
        child->saved_streams[index] = stream == INVALID_HANDLE_VALUE ||
            GetConsoleMode(stream, &mode) ? LIB_NULL : stream;
    }
    (void)FreeConsole();
    begin = GetTickCount();
    while (!AttachConsole(child->process.dwProcessId)) {
        if (GetTickCount() - begin >= EMULATOR_CONSOLE_WAIT_MILLISECONDS ||
                WaitForSingleObject(child->process.hProcess, 20u) != WAIT_TIMEOUT) goto fail;
    }
    child->input = CreateFileA("CONIN$", GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, LIB_NULL, OPEN_EXISTING, 0u, LIB_NULL);
    child->output = CreateFileA("CONOUT$", GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, LIB_NULL, OPEN_EXISTING, 0u, LIB_NULL);
    if (child->input != INVALID_HANDLE_VALUE && child->output != INVALID_HANDLE_VALUE)
        return LIB_TRUE;
fail:
    (void)emulator_console_close(child);
    return LIB_FALSE;
}

lib_i32 emulator_console_process_run(const char *executable,
    const char *session_directory,
    const char *const *commands, const char *const *markers,
    lib_size command_count)
{
    emulator_console_child child;
    lib_size index;
    lib_i32 result = 0;
    const char *stage;

    if (executable == LIB_NULL || session_directory == LIB_NULL ||
        (command_count != 0u && (commands == LIB_NULL || markers == LIB_NULL))) return 0;
    if (!emulator_console_open(&child, executable, session_directory)) return 0;
    if (!emulator_console_wait_for_text(child.output, "> ", EMULATOR_CONSOLE_WAIT_MILLISECONDS)) {
        stage = "monitor prompt";
        goto done;
    }
    for (index = 0u; index < command_count; ++index) {
        CONSOLE_SCREEN_BUFFER_INFO info;
        DWORD cleared = 0u;
        DWORD count;

        /* This private test Console must not satisfy a command with old output.
         * Leave its cursor, geometry and input stream untouched. */
        stage = "old output removal";
        if (!GetConsoleScreenBufferInfo(child.output, &info)) goto done;
        count = (DWORD)info.dwSize.X * ((DWORD)info.dwCursorPosition.Y + 1u);
        if (!FillConsoleOutputCharacterA(child.output, ' ', count, (COORD){0}, &cleared) ||
            cleared != count) goto done;
        if (!emulator_console_send_text(child.input, commands[index])) {
            stage = "command input";
            goto done;
        }
        if (markers[index][0] != '\0' && !emulator_console_wait_for_text(child.output,
                markers[index], EMULATOR_CONSOLE_WAIT_MILLISECONDS)) {
            fprintf(stderr, "PC Console expected result %zu: %s.\n",
                index, markers[index]);
            stage = "command result";
            goto done;
        }
    }
    result = 1;
done:
    if (result && command_count != 0u &&
        WaitForSingleObject(child.process.hProcess, EMULATOR_CONSOLE_WAIT_MILLISECONDS) !=
            WAIT_OBJECT_0) result = 0;
    if (result && command_count != 0u) {
        DWORD exit_code;
        result = GetExitCodeProcess(child.process.hProcess, &exit_code) && exit_code == 0u;
    }
    if (!result) {
        DWORD exit_code = STILL_ACTIVE;

        (void)GetExitCodeProcess(child.process.hProcess, &exit_code);
        fprintf(stderr, "PC Console integration failed at %s "
            "(error=%lu exit=%lu).\n", stage, (unsigned long)GetLastError(),
            (unsigned long)exit_code);
    }
    return emulator_console_close(&child) && result;
}
