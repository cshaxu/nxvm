#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <setupapi.h>
#include <newdev.h>

void WINAPI start(void)
{
    WCHAR path[MAX_PATH], message[128];
    DWORD size = GetModuleFileNameW(NULL, path, ARRAYSIZE(path));
    if (!size || size >= ARRAYSIZE(path)) ExitProcess(ERROR_BAD_PATHNAME);
    /* runcom.exe and runcom.inf are packaged side by side. */
    while (size && path[size - 1] != L'\\') --size;
    if (size + ARRAYSIZE(L"runcom.inf") > ARRAYSIZE(path)) ExitProcess(ERROR_BAD_PATHNAME);
    lstrcpyW(path + size, L"runcom.inf");
    BOOL reboot = FALSE;
    if (!UpdateDriverForPlugAndPlayDevicesW(NULL, L"USB\\VID_5255&PID_0007", path, 0, &reboot)) {
        DWORD error = GetLastError();
        wsprintfW(message, L"USB serial installation failed (Windows error %lu).", error);
        MessageBoxW(NULL, message, L"RunCOM", MB_ICONERROR);
        ExitProcess(error);
    }
    MessageBoxW(NULL, reboot ? L"Restart Windows to finish installation." :
        L"USB serial driver installed.", L"RunCOM", MB_OK);
    ExitProcess(0);
}
