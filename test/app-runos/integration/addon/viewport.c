/* Run inside NT5 after a post-login resize. Compare the installed pair
 * with the read-only kit and distinguish delivery from registry fallback. */
#define _WIN32_WINNT 0x0500
#include <windows.h>
#include <shlobj.h>

static BOOL app_runos_test_integration_addon_same_file(const WCHAR *installed, const WCHAR *kit)
{
    HANDLE a = CreateFileW(installed, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
        NULL, OPEN_EXISTING, 0, NULL);
    if (a == INVALID_HANDLE_VALUE) return FALSE;
    HANDLE b = CreateFileW(kit, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    BOOL match = FALSE;
    if (b != INVALID_HANDLE_VALUE) {
        BYTE left[1024], right[1024];
        DWORD n, m, total = 0;
        while (ReadFile(a, left, sizeof(left), &n, NULL) &&
            ReadFile(b, right, sizeof(right), &m, NULL) && n == m) {
            if (!n) {
                match = total != 0;
                break;
            }
            DWORD i = 0;
            while (i < n && left[i] == right[i]) ++i;
            if (i != n) break;
            total += n;
        }
        CloseHandle(b);
    }
    CloseHandle(a);
    return match;
}

static BOOL app_runos_test_integration_addon_retired_hint(void)
{
    HKEY key;
    DWORD type, value, bytes = sizeof(value);
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Services\\RunVBE\\Viewport",
            0, KEY_QUERY_VALUE, &key)) return FALSE;
    LONG rc = RegQueryValueExW(key, L"Size", NULL, &type, (BYTE *)&value, &bytes);
    RegCloseKey(key);
    return !rc && type == REG_DWORD && bytes == sizeof(value) && value == 0;
}

void WINAPI start(void)
{
    WCHAR path[MAX_PATH + 32], report[128];
    BOOL driver = GetSystemDirectoryW(path, MAX_PATH) &&
        app_runos_test_integration_addon_same_file(lstrcatW(path, L"\\drivers\\runvbe.sys"), L"A:\\runvbe.sys");
    BOOL helper = SHGetSpecialFolderPathW(NULL, path, CSIDL_STARTUP, FALSE) &&
        app_runos_test_integration_addon_same_file(lstrcatW(path, L"\\RunGuest.exe"), L"A:\\runguest.exe");
    BOOL live = app_runos_test_integration_addon_retired_hint();
    int width = GetSystemMetrics(SM_CXSCREEN), height = GetSystemMetrics(SM_CYSCREEN);
    BOOL pass = driver && helper && live && width == 824 && height == 616;
    wsprintfW(report, L"RunVBE %d   RunGuest %d   Hint cleared %d\r\nDesktop %d x %d",
        driver, helper, live, width, height);
    MessageBoxW(NULL, report, pass ? L"Viewport PASS" : L"Viewport FAIL", MB_TOPMOST);
    ExitProcess(pass ? 0 : 1);
}
