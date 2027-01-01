#ifndef TEST_SETUP_PRIVATE_CONSOLE_INTERFACE_H
#define TEST_SETUP_PRIVATE_CONSOLE_INTERFACE_H

#include <windows.h>
#include <wchar.h>

static inline HDESK test_private_desktop(WCHAR name[96])
{
    swprintf(name, 96, L"nxvm-probe-%lu-%llu", GetCurrentProcessId(), GetTickCount64());
    return CreateDesktopW(name, NULL, NULL, 0, GENERIC_ALL, NULL);
}

/* The worker and a guest under observation share the same launch policy.
 * Never fall back to the interactive desktop or attach the parent's console. */
static inline BOOL test_private_launch(WCHAR *desktop, const WCHAR *image, WCHAR *command,
    const WCHAR *directory, DWORD priority, BOOL console, PROCESS_INFORMATION *child)
{
    STARTUPINFOW startup = {0};
    DWORD flags = priority | (console ? CREATE_NEW_CONSOLE : CREATE_NO_WINDOW);
    startup.cb = sizeof(startup);
    startup.lpDesktop = desktop;
    if (console) {
        startup.dwFlags = STARTF_USESHOWWINDOW;
        startup.wShowWindow = SW_HIDE;
    }
    if (command) {
        startup.dwFlags |= STARTF_USESTDHANDLES;
        startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
        startup.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
        startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    }
    return CreateProcessW(image, command, NULL, NULL, command != NULL, flags,
        NULL, directory, &startup, child);
}

static inline BOOL test_private_console_child(const char *image, const char *directory, PROCESS_INFORMATION *child)
{
    DWORD bytes;
    WCHAR desktop[96], executable[32768], cwd[32768];
    if (!GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME, desktop, sizeof(desktop), &bytes) ||
        wcsncmp(desktop, L"nxvm-probe-", 11) != 0 ||
        !MultiByteToWideChar(CP_ACP, 0, image, -1, executable, 32768) ||
        (directory && !MultiByteToWideChar(CP_ACP, 0, directory, -1, cwd, 32768))) return FALSE;
    return test_private_launch(desktop, executable, NULL, directory ? cwd : NULL, 0, TRUE, child);
}

static inline int test_private_console(int argc, char **argv)
{
    DWORD pid, bytes;
    WCHAR name[96];
    HWND window = GetConsoleWindow();
    return argc == 2 && lstrcmpA(argv[1], "--private-console") == 0 &&
        GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME, name, sizeof(name), &bytes) &&
        wcsncmp(name, L"nxvm-probe-", 11) == 0 && window && !IsWindowVisible(window) &&
        GetConsoleProcessList(&pid, 1) == 1 && pid == GetCurrentProcessId();
}

#endif
