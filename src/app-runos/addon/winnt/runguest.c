#define _WIN32_WINNT 0x0500
#include <windows.h>
#include "../common/vbe.h"

static LONG resize(DWORD size)
{
    DEVMODEW mode = {.dmSize = sizeof(mode)};
    if (!EnumDisplaySettingsW(NULL, ENUM_CURRENT_SETTINGS, &mode))
        return DISP_CHANGE_FAILED;
    const DWORD width = mode.dmPelsWidth, height = mode.dmPelsHeight;
    runvid_mode modes[32];
    DWORD count = 0;
    for (DWORD i = 0; count < 32 && EnumDisplaySettingsW(NULL, i, &mode); ++i) {
        if (mode.dmBitsPerPel != 32 || mode.dmDisplayFrequency != 60) continue;
        modes[count++] = (runvid_mode){.width = mode.dmPelsWidth, .height = mode.dmPelsHeight};
    }
    if (!count) return DISP_CHANGE_BADMODE;
    const runvid_mode *next = &modes[runvid_fit(modes, count, LOWORD(size), HIWORD(size))];
    if (width == next->width && height == next->height) return DISP_CHANGE_SUCCESSFUL;
    DEVMODEW request = {
        .dmSize = sizeof(request),
        .dmFields = DM_PELSWIDTH | DM_PELSHEIGHT | DM_BITSPERPEL,
        .dmPelsWidth = next->width, .dmPelsHeight = next->height, .dmBitsPerPel = 32
    };
    const LONG result = ChangeDisplaySettingsW(&request, 0);
    if (result == DISP_CHANGE_SUCCESSFUL) {
        /* Windows 2000 may leave the taskbar at its old coordinates even
         * after updating the work area. Ask Explorer to recalculate. */
        HWND tray = FindWindowW(L"Shell_TrayWnd", NULL);
        if (tray) {
            SendMessageTimeoutW(tray, WM_SETTINGCHANGE, 0, (LPARAM)L"TraySettings",
                SMTO_ABORTIFHUNG, 500, NULL);
            SendMessageTimeoutW(tray, WM_SETTINGCHANGE, SPI_SETNONCLIENTMETRICS, 0,
                SMTO_ABORTIFHUNG, 500, NULL);
        }
    }
    return result;
}

/* The miniport publishes one volatile value. Arm before reading so a
 * second drag during a mode transition is observed on the next pass. */
static DWORD follow(HKEY key, HANDLE changed, HANDLE stop)
{
    HANDLE events[] = {stop, changed};
    for (;;) {
        LONG rc = RegNotifyChangeKeyValue(key, FALSE, REG_NOTIFY_CHANGE_LAST_SET, changed, TRUE);
        if (rc) return rc;
        DWORD size, bytes = sizeof(size), type;
        rc = RegQueryValueExW(key, L"Size", NULL, &type, (BYTE *)&size, &bytes);
        if (!rc && type == REG_DWORD && bytes == sizeof(size) && size && resize(size))
            OutputDebugStringW(L"RunGuest: mode change failed\n");
        if (WaitForMultipleObjects(2, events, FALSE, INFINITE) != WAIT_OBJECT_0 + 1)
            return 0;
    }
}

void WINAPI start(void)
{
    HANDLE stop = CreateEventW(NULL, TRUE, FALSE, L"RunGuest.Stop");
    if (!stop) ExitProcess(GetLastError());
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        SetEvent(stop);
        ExitProcess(0);
    }
    HKEY key;
    LONG rc = RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Services\\RunVid\\Viewport", 0, KEY_READ, &key);
    if (rc) ExitProcess(rc);
    HANDLE changed = CreateEventW(NULL, FALSE, FALSE, NULL);
    ExitProcess(changed ? follow(key, changed, stop) : GetLastError());
}
