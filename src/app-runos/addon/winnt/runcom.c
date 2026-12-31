#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <setupapi.h>

/* The USB serial string is the host port name. Reject location-based
 * instance suffixes and leave unrelated devices to the class installer. */
static DWORD app_runos_addon_winnt_com_number(const WCHAR *id)
{
    static const WCHAR prefix[] = L"USB\\VID_5255&PID_0007\\COM";
    const WCHAR *p = id + ARRAYSIZE(prefix) - 1;
    if (CompareStringW(LOCALE_SYSTEM_DEFAULT, NORM_IGNORECASE, id, ARRAYSIZE(prefix) - 1,
            prefix, -1) != CSTR_EQUAL || *p == L'0') return 0;
    DWORD n = 0;
    for (; *p; ++p) {
        if (*p < L'0' || *p > L'9') return 0;
        n = n * 10 + *p - L'0';
        if (n > 255) return 0;
    }
    return n;
}

static void app_runos_addon_winnt_com_assign(HKEY key, DWORD n, HMODULE module)
{
    typedef LONG (WINAPI *open_db)(HANDLE *);
    typedef LONG (WINAPI *claim_port)(HANDLE, DWORD, BOOL, PBOOL);
    typedef LONG (WINAPI *release_port)(HANDLE, DWORD);
    typedef LONG (WINAPI *close_db)(HANDLE);
    open_db open = (open_db)GetProcAddress(module, "ComDBOpen");
    close_db close = (close_db)GetProcAddress(module, "ComDBClose");
    claim_port claim = (claim_port)GetProcAddress(module, "ComDBClaimPort");
    release_port release = (release_port)GetProcAddress(module, "ComDBReleasePort");
    HANDLE db;
    if (!open || !close || !claim || !release || open(&db) != ERROR_SUCCESS) return;
    if (claim(db, n, FALSE, NULL) == ERROR_SUCCESS) {
        WCHAR name[7];
        DWORD bytes = (wsprintfW(name, L"COM%u", n) + 1) * sizeof(WCHAR);
        if (RegSetValueExW(key, L"PortName", 0, REG_SZ, (BYTE *)name, bytes) != ERROR_SUCCESS)
            release(db, n);
    }
    close(db);
}

__declspec(dllexport) DWORD CALLBACK RunCom(DI_FUNCTION fn, HDEVINFO devices,
    PSP_DEVINFO_DATA device, PCOINSTALLER_CONTEXT_DATA context)
{
    WCHAR id[MAX_PATH] = {0};
    if (fn != DIF_INSTALLDEVICE || context->PostProcessing ||
        !SetupDiGetDeviceInstanceIdW(devices, device, id, ARRAYSIZE(id), NULL)) return NO_ERROR;
    DWORD n = app_runos_addon_winnt_com_number(id);
    if (!n) return NO_ERROR;
    HKEY key = SetupDiCreateDevRegKeyW(devices, device, DICS_FLAG_GLOBAL, 0, DIREG_DEV, NULL, NULL);
    if (key == INVALID_HANDLE_VALUE) return NO_ERROR;
    DWORD size;
    if (RegQueryValueExW(key, L"PortName", NULL, NULL, NULL, &size) == ERROR_FILE_NOT_FOUND) {
        HMODULE module = LoadLibraryW(L"msports.dll");
        if (module) {
            app_runos_addon_winnt_com_assign(key, n, module);
            FreeLibrary(module);
        }
    }
    RegCloseKey(key);
    return NO_ERROR;
}
