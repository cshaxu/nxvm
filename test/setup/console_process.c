#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "test/setup/console_process_interface.h"
#include <stdio.h>

#define TEST_CONSOLE_WAIT_MILLISECONDS 5000u

static lib_bool test_console_send_key(HANDLE input, WORD virtual_key,
    CHAR character, lib_bool pressed)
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

static lib_bool test_console_send_text(HANDLE input, const char *text)
{
    lib_size index;

    for (index = 0u; text[index] != '\0'; ++index) {
        CHAR character = text[index];
        WORD virtual_key = character == '\r' ? VK_RETURN : 0u;

        if (!test_console_send_key(input, virtual_key, character, LIB_TRUE) ||
            !test_console_send_key(input, virtual_key, 0, LIB_FALSE)) return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool test_console_has_text(HANDLE output, const char *text)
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

    if (!GetConsoleScreenBufferInfo(output, &info)) return LIB_FALSE;
    /* A result can precede Console reactivation. Only issue the next
     * command after the new monitor prompt reaches the input cursor. */
    if (!info.dwCursorPosition.X) return LIB_FALSE;
    COORD prompt = info.dwCursorPosition;
    DWORD width = prompt.X == 1 ? 1u : 2u;
    prompt.X -= (SHORT)width;
    if (!ReadConsoleOutputCharacterA(output, buffer, width, prompt, &read) ||
        read != width || (width == 1 ? buffer[0] != '-' :
            (buffer[0] != '>' || buffer[1] != ' '))) return LIB_FALSE;
    length = lib_text_length(text);
    if (length >= sizeof(buffer)) return LIB_FALSE;
    /* Monitor output may already have scrolled outside the visible viewport. */
    limit = (DWORD)info.dwSize.X * ((DWORD)info.dwCursorPosition.Y + 1u);
    while (offset < limit) {
        origin.X = (SHORT)(offset % (DWORD)info.dwSize.X);
        origin.Y = (SHORT)(offset / (DWORD)info.dwSize.X);
        count = limit - offset;
        if (count >= sizeof(buffer)) count = sizeof(buffer) - 1u;
        if (!ReadConsoleOutputCharacterA(output, buffer, count, origin, &read)) return LIB_FALSE;
        for (index = 0u; index + length <= read; ++index) {
            if (lib_memory_compare(buffer + index, text, length) == 0) return LIB_TRUE;
        }
        if (read < length) return LIB_FALSE;
        offset += read - (DWORD)length + 1u;
    }
    return LIB_FALSE;
}

static lib_bool test_console_wait_for_text(HANDLE output, const char *text,
    DWORD timeout)
{
    DWORD deadline = GetTickCount() + timeout;

    do {
        if (test_console_has_text(output, text)) return LIB_TRUE;
        Sleep(20u);
    } while ((LONG)(GetTickCount() - deadline) < 0);
    return LIB_FALSE;
}

static const DWORD standard_ids[] = {STD_INPUT_HANDLE, STD_OUTPUT_HANDLE, STD_ERROR_HANDLE};

lib_bool test_console_close(test_console_child *child)
{
    lib_bool ok = LIB_TRUE;
    HANDLE process = child->process.hProcess;

    if (WaitForSingleObject(process, 0u) != WAIT_OBJECT_0) {
        (void)TerminateProcess(process, 1u);
        ok = WaitForSingleObject(process, TEST_CONSOLE_WAIT_MILLISECONDS) == WAIT_OBJECT_0;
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

lib_bool test_console_open(test_console_child *child,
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
        if (GetTickCount() - begin >= TEST_CONSOLE_WAIT_MILLISECONDS ||
                WaitForSingleObject(child->process.hProcess, 20u) != WAIT_TIMEOUT) goto fail;
    }
    child->input = CreateFileA("CONIN$", GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, LIB_NULL, OPEN_EXISTING, 0u, LIB_NULL);
    child->output = CreateFileA("CONOUT$", GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, LIB_NULL, OPEN_EXISTING, 0u, LIB_NULL);
    if (child->input != INVALID_HANDLE_VALUE && child->output != INVALID_HANDLE_VALUE)
        return LIB_TRUE;
fail:
    (void)test_console_close(child);
    return LIB_FALSE;
}

static lib_bool test_console_wait_for_exit(HANDLE process)
{
    DWORD wait = WaitForSingleObject(process, TEST_CONSOLE_WAIT_MILLISECONDS);
    DWORD exit_code;

    if (wait == WAIT_TIMEOUT) {
        fprintf(stderr, "Console process exit timed out.\n");
    } else if (wait != WAIT_OBJECT_0) {
        fprintf(stderr, "Console process wait failed (error=%lu).\n", GetLastError());
    } else if (!GetExitCodeProcess(process, &exit_code)) {
        fprintf(stderr, "Console process exit query failed (error=%lu).\n", GetLastError());
    } else if (exit_code != 0u) {
        fprintf(stderr, "Console process failed (exit=%lu).\n", exit_code);
    } else {
        return LIB_TRUE;
    }
    return LIB_FALSE;
}

lib_bool test_console_process_run(const char *executable,
    const char *session_directory,
    const char *const *commands, const char *const *markers,
    lib_size command_count)
{
    test_console_child child;
    lib_size index;
    lib_bool result = LIB_FALSE;
    const char *stage;

    if (executable == LIB_NULL || session_directory == LIB_NULL ||
        (command_count != 0u && (commands == LIB_NULL || markers == LIB_NULL))) return LIB_FALSE;
    if (!test_console_open(&child, executable, session_directory)) return LIB_FALSE;
    if (!test_console_wait_for_text(child.output, "> ", TEST_CONSOLE_WAIT_MILLISECONDS)) {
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
        if (!test_console_send_text(child.input, commands[index])) {
            stage = "command input";
            goto done;
        }
        if (markers[index][0] != '\0' && !test_console_wait_for_text(child.output,
                markers[index], TEST_CONSOLE_WAIT_MILLISECONDS)) {
            fprintf(stderr, "Console expected result %zu: %s.\n",
                index, markers[index]);
            stage = "command result";
            goto done;
        }
    }
    stage = LIB_NULL;
    result = command_count == 0u || test_console_wait_for_exit(child.process.hProcess);
done:
    if (stage != LIB_NULL) {
        DWORD exit_code;
        fprintf(stderr, "Console integration failed at %s.\n", stage);
        if (GetExitCodeProcess(child.process.hProcess, &exit_code) && exit_code != STILL_ACTIVE)
            fprintf(stderr, "Console process exited early (exit=%lu).\n", exit_code);
    }
    return test_console_close(&child) && result;
}
