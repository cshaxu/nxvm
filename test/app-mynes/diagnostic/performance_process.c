#include <windows.h>
#include <stdio.h>
#include <wchar.h>

#include "lib/types/scalar_interface.h"

/* Native measurement fixture: pin the suspended leaf before its first
 * instruction, then read its completed process CPU counters. The JS caller
 * runs this fixture under headless-run, which owns the deadline and job tree.
 * A 64-bit fixture can measure either executable width. */
static wchar_t *app_mynes_test_diagnostic_quote_argument(wchar_t *out, const wchar_t *argument)
{
    lib_size slashes = 0u;

    *out++ = L'"';
    for (;;) {
        const wchar_t value = *argument++;
        if (value == L'\\') {
            ++slashes;
            continue;
        }
        if (value == L'"' || value == L'\0') slashes *= 2u;
        while (slashes != 0u) { *out++ = L'\\'; --slashes; }
        if (value == L'\0') break;
        if (value == L'"') *out++ = L'\\';
        *out++ = value;
    }
    *out++ = L'"';
    return out;
}

static HANDLE app_mynes_test_diagnostic_inherited_stream(DWORD identifier)
{
    HANDLE copy = NULL;
    const HANDLE process = GetCurrentProcess();
    if (!DuplicateHandle(process, GetStdHandle(identifier), process, &copy,
            0u, TRUE, DUPLICATE_SAME_ACCESS)) return NULL;
    return copy;
}

int wmain(int argc, wchar_t **argv)
{
    wchar_t *end = NULL;
    wchar_t command[32768];
    wchar_t *cursor = command;
    lib_size capacity = 1u;
    DWORD_PTR available, system_mask, affinity;
    STARTUPINFOW startup = {0};
    PROCESS_INFORMATION child = {0};
    FILETIME creation, exit_time, kernel, user;
    ULARGE_INTEGER kernel_ticks, user_ticks;
    HANDLE metrics = INVALID_HANDLE_VALUE;
    DWORD exit_code = 125u, written = 0u;
    char result[128];
    int length;
    unsigned long processor;

    if (argc != 6) {
        fprintf(stderr, "Usage: performance-process cpu-index cpu.json probe.exe rom mode\n");
        return 125;
    }
    processor = wcstoul(argv[1], &end, 10);
    if (*argv[1] == L'\0' || *end != L'\0' || processor > 62u ||
            processor >= sizeof(DWORD_PTR) * 8u) {
        fprintf(stderr, "Invalid processor index; use the x64 fixture for indices above 31.\n");
        return 125;
    }
    affinity = (DWORD_PTR)1u << processor;
    if (!GetProcessAffinityMask(GetCurrentProcess(), &available, &system_mask) ||
            (available & affinity) == 0u) {
        fprintf(stderr, "Selected processor is not available to this process.\n");
        return 125;
    }
    for (int index = 3; index < argc; ++index) capacity += 2u * wcslen(argv[index]) + 3u;
    if (capacity > sizeof(command) / sizeof(command[0])) return 125;
    for (int index = 3; index < argc; ++index) {
        if (index != 3) *cursor++ = L' ';
        cursor = app_mynes_test_diagnostic_quote_argument(cursor, argv[index]);
    }
    *cursor = L'\0';
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = app_mynes_test_diagnostic_inherited_stream(STD_INPUT_HANDLE);
    startup.hStdOutput = app_mynes_test_diagnostic_inherited_stream(STD_OUTPUT_HANDLE);
    startup.hStdError = app_mynes_test_diagnostic_inherited_stream(STD_ERROR_HANDLE);
    if (!startup.hStdInput || !startup.hStdOutput || !startup.hStdError) goto fail;
    metrics = CreateFileW(argv[2], GENERIC_WRITE, 0u, NULL, CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL, NULL);
    if (metrics == INVALID_HANDLE_VALUE) goto fail;
    if (!CreateProcessW(argv[3], command, NULL, NULL, TRUE,
            CREATE_SUSPENDED | CREATE_NO_WINDOW, NULL, NULL, &startup, &child)) goto fail;
    if (!SetProcessAffinityMask(child.hProcess, affinity) ||
            ResumeThread(child.hThread) == (DWORD)-1) goto fail;
    if (WaitForSingleObject(child.hProcess, INFINITE) != WAIT_OBJECT_0 ||
            !GetExitCodeProcess(child.hProcess, &exit_code) ||
            !GetProcessTimes(child.hProcess, &creation, &exit_time, &kernel, &user)) goto fail;
    kernel_ticks.LowPart = kernel.dwLowDateTime;
    kernel_ticks.HighPart = kernel.dwHighDateTime;
    user_ticks.LowPart = user.dwLowDateTime;
    user_ticks.HighPart = user.dwHighDateTime;
    length = snprintf(result, sizeof(result), "{\"cpu_ms\":%.4f,\"exit_code\":%lu}\n",
        (double)(kernel_ticks.QuadPart + user_ticks.QuadPart) / 10000.0,
        (unsigned long)exit_code);
    if (length <= 0 || length >= (int)sizeof(result) ||
            !WriteFile(metrics, result, (DWORD)length, &written, NULL) || written != (DWORD)length) goto fail;
    CloseHandle(metrics);
    CloseHandle(child.hThread);
    CloseHandle(child.hProcess);
    CloseHandle(startup.hStdInput);
    CloseHandle(startup.hStdOutput);
    CloseHandle(startup.hStdError);
    return (int)exit_code;

fail:
    fprintf(stderr, "Native performance measurement failed: %lu\n", (unsigned long)GetLastError());
    if (child.hProcess) {
        TerminateProcess(child.hProcess, 125u);
        WaitForSingleObject(child.hProcess, INFINITE);
        CloseHandle(child.hProcess);
    }
    if (child.hThread) CloseHandle(child.hThread);
    if (metrics != INVALID_HANDLE_VALUE) CloseHandle(metrics);
    if (startup.hStdInput) CloseHandle(startup.hStdInput);
    if (startup.hStdOutput) CloseHandle(startup.hStdOutput);
    if (startup.hStdError) CloseHandle(startup.hStdError);
    return 125;
}
