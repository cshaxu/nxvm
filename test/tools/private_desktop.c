/* Run a real console/window probe off the interactive desktop. The outer
 * headless-run job owns the deadline and process tree. No desktop switch. */
#include "../setup/private_console_interface.h"
#include <stdio.h>
#include <wchar.h>

int wmain(int argc, wchar_t **argv)
{
    wchar_t name[96];
    PROCESS_INFORMATION child;
    DWORD status = 1;
    HDESK desktop;
    wchar_t *command = GetCommandLineW();

    /* Node quotes the image path only when it contains whitespace.
     * Preserve the probe's original command line, including empty args. */
    if (argc == 2 && !wcscmp(argv[1], L"--desktop-name")) {
        DWORD bytes;
        if (!GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME,
                name, sizeof(name), &bytes)) return 1;
        wprintf(L"%ls\n", name);
        return 0;
    }
    if (argc < 2) return 2;
    if (*command == L'"') {
        command = wcschr(command + 1, L'"');
        if (!command) return 2;
        ++command;
    } else {
        command += wcscspn(command, L" \t");
    }
    command += wcsspn(command, L" \t");
    desktop = test_private_desktop(name);
    if (!desktop) {
        fprintf(stderr, "CreateDesktop failed (%lu)\n", GetLastError());
        return 1;
    }
    BOOL console = argc == 3 && !wcscmp(argv[2], L"--private-console");
    if (test_private_launch(name, NULL, command, NULL, 0, console, &child)) {
        CloseHandle(child.hThread);
        if (WaitForSingleObject(child.hProcess, INFINITE) != WAIT_OBJECT_0 ||
                !GetExitCodeProcess(child.hProcess, &status)) status = 1;
        CloseHandle(child.hProcess);
    } else {
        fprintf(stderr, "Probe launch failed (%lu)\n", GetLastError());
    }
    if (!CloseDesktop(desktop)) return 1;
    return (int)status;
}
