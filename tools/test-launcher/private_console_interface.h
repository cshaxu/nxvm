#ifndef TEST_LAUNCHER_PRIVATE_CONSOLE_INTERFACE_H
#define TEST_LAUNCHER_PRIVATE_CONSOLE_INTERFACE_H

#include <windows.h>
#include <wchar.h>

static inline HDESK test_private_desktop(WCHAR name[96])
{
    swprintf(name, 96, L"test-probe-%lu-%llu", GetCurrentProcessId(), GetTickCount64());
    return CreateDesktopW(name, NULL, NULL, 0, GENERIC_ALL, NULL);
}

/* The worker and a guest under observation share the same launch policy.
 * Never fall back to the interactive desktop or attach the parent's console. */
static inline BOOL test_private_launch(WCHAR *desktop, const WCHAR *image, WCHAR *command,
    const WCHAR *directory, DWORD priority, BOOL geometry, PROCESS_INFORMATION *child)
{
    STARTUPINFOW startup = {0};
    /* A headless console still has CONIN$ and CONOUT$. SW_HIDE would also
     * suppress the first ShowWindow of the program under test. */
    if (!desktop || wcsncmp(desktop, L"test-probe-", 11) ||
        (priority && priority != NORMAL_PRIORITY_CLASS && priority != ABOVE_NORMAL_PRIORITY_CLASS &&
            priority != HIGH_PRIORITY_CLASS && priority != BELOW_NORMAL_PRIORITY_CLASS)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    startup.cb = sizeof(startup);
    startup.lpDesktop = desktop;
    if (geometry) {
        startup.dwFlags = STARTF_USESHOWWINDOW;
        startup.wShowWindow = SW_HIDE;
    }
    if (command) {
        startup.dwFlags |= STARTF_USESTDHANDLES;
        startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
        startup.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
        startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    }
    return CreateProcessW(image, command, NULL, NULL, command != NULL, priority | (geometry ? CREATE_NEW_CONSOLE : CREATE_NO_WINDOW),
        NULL, directory, &startup, child);
}

/* Caller owns the attached console until FreeConsole. The probe
 * must already run on a private desktop. */
static inline DWORD test_private_attach(const PROCESS_INFORMATION *child, DWORD timeout)
{
    DWORD start = GetTickCount();
    DWORD bytes;
    WCHAR name[96];
    if (!GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME, name, sizeof(name), &bytes) ||
        wcsncmp(name, L"test-probe-", 11)) return ERROR_ACCESS_DENIED;
    FreeConsole();
    while (!AttachConsole(child->dwProcessId)) {
        DWORD error = GetLastError();
        if (error != ERROR_INVALID_HANDLE) return error;
        DWORD elapsed = GetTickCount() - start;
        if (elapsed >= timeout) return ERROR_TIMEOUT;
        DWORD left = timeout - elapsed;
        if (WaitForSingleObject(child->hProcess, left < 20 ? left : 20) != WAIT_TIMEOUT)
            return ERROR_PROCESS_ABORTED;
    }
    return ERROR_SUCCESS;
}

static inline BOOL test_private_console_child(const char *image, const char *directory, PROCESS_INFORMATION *child)
{
    DWORD bytes;
    WCHAR desktop[96], executable[32768], cwd[32768];
    if (!GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME, desktop, sizeof(desktop), &bytes) ||
        wcsncmp(desktop, L"test-probe-", 11) != 0 ||
        !MultiByteToWideChar(CP_ACP, 0, image, -1, executable, 32768) ||
        (directory && !MultiByteToWideChar(CP_ACP, 0, directory, -1, cwd, 32768))) return FALSE;
    return test_private_launch(desktop, executable, NULL, directory ? cwd : NULL, 0, FALSE, child);
}

static inline int test_private_console(int argc, char **argv)
{
    DWORD pid, bytes;
    WCHAR name[96];
    HWND window = GetConsoleWindow();
    if (argc != 2) return 0;
    BOOL geometry = lstrcmpA(argv[1], "--private-geometry") == 0;
    return (geometry ? window != NULL : lstrcmpA(argv[1], "--private-console") == 0) &&
        GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME, name, sizeof(name), &bytes) &&
        wcsncmp(name, L"test-probe-", 11) == 0 && !IsWindowVisible(window) &&
        GetConsoleProcessList(&pid, 1) == 1 && pid == GetCurrentProcessId();
}

#endif
