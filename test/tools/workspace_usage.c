/* Win32 directory enumeration already supplies logical size and link flags.
 * Never follow reparse points or accept an incomplete enumeration. */
#include <windows.h>
#include <stdio.h>
#include <wchar.h>

static int measure(wchar_t *path, SIZE_T end, ULONGLONG *bytes)
{
    WIN32_FIND_DATAW entry;
    if (end + MAX_PATH + 2 >= 32768) return 1;
    wcscpy(path + end, L"\\*");
    HANDLE scan = FindFirstFileExW(path, FindExInfoBasic, &entry,
        FindExSearchNameMatch, NULL, FIND_FIRST_EX_LARGE_FETCH);
    if (scan == INVALID_HANDLE_VALUE) return GetLastError() != ERROR_FILE_NOT_FOUND;

    int result = 0;
    do {
        if (!wcscmp(entry.cFileName, L".") || !wcscmp(entry.cFileName, L"..")) continue;
        if (entry.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) {
            result = 2;
            break;
        }
        if (entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            wcscpy(path + end + 1, entry.cFileName);
            result = measure(path, end + 1 + wcslen(entry.cFileName), bytes);
            if (result) break;
        } else {
            *bytes += ((ULONGLONG)entry.nFileSizeHigh << 32) | entry.nFileSizeLow;
        }
    } while (FindNextFileW(scan, &entry));
    if (!result && GetLastError() != ERROR_NO_MORE_FILES) result = 1;
    FindClose(scan);
    return result;
}

int wmain(int argc, wchar_t **argv)
{
    static wchar_t path[32768];
    ULONGLONG bytes = 0;
    if (argc != 2 || wcslen(argv[1]) + 4 >= 32768) return 1;
    wcscpy(path, L"\\\\?\\");
    wcscat(path, argv[1]);
    int result = measure(path, wcslen(path), &bytes);
    if (!result) printf("%llu\n", bytes);
    return result;
}
