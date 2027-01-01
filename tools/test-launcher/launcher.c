/* Run a real console/window probe off the interactive desktop. The outer
 * supervisor supplies shorter deadlines. No desktop switch. */
#include "private_console_interface.h"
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
    /* Join before creating any child. Only this process holds the job handle.
     * Let the kernel close it at process exit, even after forced cancellation. */
    HANDLE job = CreateJobObjectW(NULL, NULL);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits = {0};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!job || !SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits)) ||
        !AssignProcessToJobObject(job, GetCurrentProcess())) {
        fprintf(stderr, "Private job failed (%lu)\n", GetLastError());
        return 1;
    }
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    desktop = test_private_desktop(name);
    if (!desktop) {
        fprintf(stderr, "CreateDesktop failed (%lu)\n", GetLastError());
        return 1;
    }
    BOOL geometry = argc == 3 && !wcscmp(argv[2], L"--private-geometry");
    if (test_private_launch(name, NULL, command, NULL, 0, geometry, &child)) {
        CloseHandle(child.hThread);
        if (WaitForSingleObject(child.hProcess, 3u * 60u * 60u * 1000u) != WAIT_OBJECT_0) {
            fprintf(stderr, "Private worker wait failed or expired\n");
            status = 124;
        } else if (!GetExitCodeProcess(child.hProcess, &status)) status = 1;
        CloseHandle(child.hProcess);
    } else {
        fprintf(stderr, "Probe launch failed (%lu)\n", GetLastError());
    }
    if (!CloseDesktop(desktop)) return 1;
    return (int)status;
}
