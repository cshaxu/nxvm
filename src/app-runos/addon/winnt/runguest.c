#define _WIN32_WINNT 0x0601
#include <windows.h>
#include "../common/vbe.h"

/* Keep the same executable loadable on NT5. On Win7 WDDM the GDI
 * mode cache can predate the viewport. Pin only the source and let
 * Windows enumerate a matching target, without saving a preference. */
static BOOL app_runos_addon_winnt_configure(DWORD size)
{
    HMODULE user = GetModuleHandleW(L"user32.dll");
    __typeof__(&QueryDisplayConfig) query = (void *)GetProcAddress(user, "QueryDisplayConfig");
    __typeof__(&SetDisplayConfig) apply = (void *)GetProcAddress(user, "SetDisplayConfig");
    DISPLAYCONFIG_PATH_INFO path;
    DISPLAYCONFIG_MODE_INFO modes[2];
    UINT32 paths = 1, count = 2;
    if (!query || !apply || query(QDC_ONLY_ACTIVE_PATHS, &paths, &path, &count, modes, NULL) ||
        paths != 1 || path.sourceInfo.modeInfoIdx >= count) return FALSE;
    DISPLAYCONFIG_MODE_INFO *source = modes + path.sourceInfo.modeInfoIdx;
    source->sourceMode.width = LOWORD(size);
    source->sourceMode.height = HIWORD(size);
    source->sourceMode.pixelFormat = DISPLAYCONFIG_PIXELFORMAT_32BPP;
    path.sourceInfo.modeInfoIdx = 0;
    path.targetInfo.modeInfoIdx = DISPLAYCONFIG_PATH_MODE_IDX_INVALID;
    path.targetInfo.scaling = DISPLAYCONFIG_SCALING_IDENTITY;
    path.targetInfo.refreshRate.Numerator = path.targetInfo.refreshRate.Denominator = 0;
    path.targetInfo.scanLineOrdering = DISPLAYCONFIG_SCANLINE_ORDERING_UNSPECIFIED;
    return apply(1, &path, 1, source, SDC_USE_SUPPLIED_DISPLAY_CONFIG | SDC_APPLY |
        SDC_FORCE_MODE_ENUMERATION | SDC_NO_OPTIMIZATION) == ERROR_SUCCESS;
}

static LONG app_runos_addon_winnt_resize(DWORD size, BOOL wddm)
{
    size = app_runos_addon_common_size(size);
    DEVMODEW mode = {.dmSize = sizeof(mode)};
    if (!EnumDisplaySettingsW(NULL, ENUM_CURRENT_SETTINGS, &mode))
        return DISP_CHANGE_FAILED;
    const DWORD width = mode.dmPelsWidth, height = mode.dmPelsHeight;
    if (width == LOWORD(size) && height == HIWORD(size)) return DISP_CHANGE_SUCCESSFUL;
    if (app_runos_addon_winnt_configure(size)) return DISP_CHANGE_SUCCESSFUL;
    DEVMODEW request = {
        .dmSize = sizeof(request),
        .dmFields = DM_PELSWIDTH | DM_PELSHEIGHT | DM_BITSPERPEL,
        .dmPelsWidth = LOWORD(size), .dmPelsHeight = HIWORD(size), .dmBitsPerPel = 32
    };
    /* Enumerate through the end to refresh NT5. The returned snapshot
     * can lag one resize, so request the viewport itself. */
    for (DWORD i = 0; EnumDisplaySettingsW(NULL, i, &mode); ++i) {
        /* The end-of-list query releases the previous snapshot. */
    }
    const LONG result = ChangeDisplaySettingsW(&request, 0);
    if (!wddm && result == DISP_CHANGE_SUCCESSFUL) {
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

/* Only the system worker publishes sizes. Do not accept commands from
 * other interactive sessions or remote mailslot writers. */
static HANDLE app_runos_addon_winnt_open_slot(void)
{
    SID system = {SID_REVISION, 1, {SECURITY_NT_AUTHORITY}, {SECURITY_LOCAL_SYSTEM_RID}};
    struct {
        ACL acl;
        ACCESS_ALLOWED_ACE ace;
        SID sid;
    } access;
    SECURITY_DESCRIPTOR sd;
    SECURITY_ATTRIBUTES attributes = {sizeof(attributes), &sd, FALSE};
    if (!InitializeAcl(&access.acl, sizeof(access), ACL_REVISION) ||
        !AddAccessAllowedAce(&access.acl, ACL_REVISION, GENERIC_WRITE, &system) ||
        !InitializeSecurityDescriptor(&sd, SECURITY_DESCRIPTOR_REVISION) ||
        !SetSecurityDescriptorDacl(&sd, TRUE, &access.acl, FALSE)) return INVALID_HANDLE_VALUE;
    return CreateMailslotW(L"\\\\.\\mailslot\\RunVBE.Viewport", sizeof(DWORD),
        MAILSLOT_WAIT_FOREVER, &attributes);
}

/* Registration precedes the snapshot so login cannot lose an update. */
static DWORD app_runos_addon_winnt_bootstrap(HKEY key, HANDLE changed, DWORD *size)
{
    LONG rc = RegNotifyChangeKeyValue(key, FALSE, REG_NOTIFY_CHANGE_LAST_SET, changed, TRUE);
    if (rc) return rc;
    DWORD bytes = sizeof(*size), type;
    if (RegQueryValueExW(key, L"Size", NULL, &type, (BYTE *)size, &bytes) ||
        type != REG_DWORD || bytes != sizeof(*size)) *size = 0;
    return ERROR_SUCCESS;
}

/* Out-of-context events are dispatched on the installing thread.
 * Only the initial failed mode change needs a desktop notification. */
static BOOL app_runos_addon_winnt_switched;

static void CALLBACK app_runos_addon_winnt_desktop(HWINEVENTHOOK hook, DWORD event,
    HWND window, LONG object, LONG child, DWORD thread, DWORD time)
{
    app_runos_addon_winnt_switched = TRUE;
}

/* A thread using User32 must remain dispatchable during display changes
 * and logoff. Sent messages must not extend the single login retry. */
static DWORD app_runos_addon_winnt_wait_update(const HANDLE events[3], BOOL retry)
{
    const DWORD login_retry_ms = 2000;
    DWORD start = retry ? GetTickCount() : 0;
    DWORD timeout = retry ? login_retry_ms : INFINITE;
    for (;;) {
        DWORD event = MsgWaitForMultipleObjectsEx(3, events, timeout, retry ? QS_ALLINPUT : QS_SENDMESSAGE, MWMO_INPUTAVAILABLE);
        if (event != WAIT_OBJECT_0 + 3) return event;
        MSG msg;
        PeekMessageW(&msg, NULL, 0, 0, retry ? PM_REMOVE : PM_NOREMOVE);
        if (retry) {
            DWORD elapsed = GetTickCount() - start;
            if (app_runos_addon_winnt_switched || elapsed >= login_retry_ms) return WaitForMultipleObjects(3, events, FALSE, 0);
            timeout = login_retry_ms - elapsed;
        }
    }
}

/* Drain already queued sizes, leaving one read armed across the mode
 * change. The registry remains available to older display drivers. */
static DWORD app_runos_addon_winnt_follow(HKEY key, HANDLE slot, HANDLE stop, BOOL wddm)
{
    OVERLAPPED input = { .hEvent = CreateEventW(NULL, TRUE, FALSE, NULL) };
    HANDLE changed = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (!input.hEvent || !changed) return GetLastError();
    HANDLE events[] = {stop, changed, input.hEvent};
    DWORD size, queued, bytes, rc = app_runos_addon_winnt_bootstrap(key, changed, &size);
    if (rc) return rc;
    BOOL login = size != 0;
    for (;;) {
        while (ReadFile(slot, &queued, sizeof(queued), &bytes, &input)) {
            login = FALSE;
            size = queued;
        }
        rc = GetLastError();
        if (rc != ERROR_IO_PENDING) return rc;
        for (;;) {
            /* Vista can reject the login mode before Winlogon switches
             * desktops. Arm before the request. Stop and newer sizes
             * still win over the one retry, even on notification. */
            HWINEVENTHOOK hook = login ? SetWinEventHook(EVENT_SYSTEM_DESKTOPSWITCH,
                EVENT_SYSTEM_DESKTOPSWITCH, NULL, app_runos_addon_winnt_desktop,
                0, 0, WINEVENT_OUTOFCONTEXT) : NULL;
            LONG result = size ? app_runos_addon_winnt_resize(size, wddm) : DISP_CHANGE_SUCCESSFUL;
            BOOL retry = login && result == DISP_CHANGE_FAILED;
            if (hook && !retry) UnhookWinEvent(hook);
            login = FALSE;
            if (result && !retry) OutputDebugStringW(L"RunGuest: mode change failed\n");
            DWORD event = app_runos_addon_winnt_wait_update(events, retry);
            if (hook && retry) UnhookWinEvent(hook);
            if (event == WAIT_TIMEOUT) continue;
            if (event == WAIT_OBJECT_0 + 2) break;
            if (event == WAIT_OBJECT_0 + 1) {
                rc = app_runos_addon_winnt_bootstrap(key, changed, &size);
                if (!rc) continue;
            } else rc = event == WAIT_OBJECT_0 ? 0 : GetLastError();
            CancelIo(slot);
            GetOverlappedResult(slot, &input, &bytes, TRUE);
            return rc;
        }
        if (!GetOverlappedResult(slot, &input, &bytes, FALSE)) return GetLastError();
        size = queued;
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
    /* The active driver creates its volatile hint before login. */
    LONG rc = RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Services\\RunWDM\\Viewport", 0, KEY_READ, &key);
    const BOOL wddm = rc == ERROR_SUCCESS;
    if (rc == ERROR_FILE_NOT_FOUND || rc == ERROR_PATH_NOT_FOUND)
        rc = RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Services\\RunVBE\\Viewport", 0, KEY_READ, &key);
    if (rc) ExitProcess(rc);
    HANDLE slot = app_runos_addon_winnt_open_slot();
    ExitProcess(slot == INVALID_HANDLE_VALUE ? GetLastError() : app_runos_addon_winnt_follow(key, slot, stop, wddm));
}
