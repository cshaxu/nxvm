/* Exercise the x86 miniport against a changing BAR viewport. */
#include <ntddk.h>
#include <dispmprt.h>

__declspec(dllimport) VOID __stdcall ExitProcess(UINT code);
#define CHECK(expr) do { if (!(expr)) ExitProcess(__LINE__); } while (0)

typedef struct app_runos_addon_wddm_adapter {
    DXGKRNL_INTERFACE kernel;
    PULONG ports;
    ULONG mode, origin;
} app_runos_addon_wddm_adapter;

#undef READ_PORT_ULONG
#undef WRITE_PORT_ULONG
#define READ_PORT_ULONG(port) (*(port))
#define WRITE_PORT_ULONG(port,value) (*(port) = (value))
static ULONG published;
#define app_runos_addon_winnt_notify(size) (published = (size))
#include "mode.h"

static D3DKMDT_MONITOR_SOURCE_MODE item;
static ULONG added, preferred, released;

static NTSTATUS create_mode(D3DKMDT_HMONITORSOURCEMODESET set,
    D3DKMDT_MONITOR_SOURCE_MODE **out)
{
    *out = &item;
    return STATUS_SUCCESS;
}

static NTSTATUS add_mode(D3DKMDT_HMONITORSOURCEMODESET set,
    D3DKMDT_MONITOR_SOURCE_MODE *mode)
{
    const D3DKMDT_VIDEO_SIGNAL_INFO *signal = &mode->VideoSignalInfo;
    ++added;
    if (mode->Preference == D3DKMDT_MP_PREFERRED) {
        ++preferred;
        CHECK(signal->ActiveSize.cx == 1280 && signal->ActiveSize.cy == 649);
        CHECK(signal->VSyncFreq.Numerator == 60 * signal->VSyncFreq.Denominator);
    }
    return signal->ActiveSize.cx == 1024 ? STATUS_GRAPHICS_MODE_ALREADY_IN_MODESET : STATUS_SUCCESS;
}

static NTSTATUS release_mode(D3DKMDT_HMONITORSOURCEMODESET set,
    const D3DKMDT_MONITOR_SOURCE_MODE *mode)
{
    CHECK(mode == &item);
    ++released;
    return STATUS_SUCCESS;
}

static VOID check_monitor(app_runos_addon_wddm_adapter *adapter)
{
    DXGK_MONITORSOURCEMODESET_INTERFACE ops = {0};
    DXGKARG_RECOMMENDMONITORMODES args = {0};
    ops.pfnCreateNewModeInfo = create_mode;
    ops.pfnAddMode = add_mode;
    ops.pfnReleaseModeInfo = release_mode;
    args.pMonitorSourceModeSetInterface = &ops;
    CHECK(app_runos_addon_wddm_monitor(adapter, &args) == STATUS_SUCCESS);
    CHECK(added == RTL_NUMBER_OF(modes) + 2 && preferred == 1 && released == 1);
}

VOID __stdcall run(VOID)
{
    static app_runos_addon_wddm_adapter adapter;
    static ULONG ports[4];
    app_runos_addon_wddm_modes list;
    DXGKARG_SETVIDPNSOURCEVISIBILITY visibility = {0};
    adapter.ports = ports;
    app_runos_addon_wddm_snapshot(&adapter, &list);
    CHECK(list.count == RTL_NUMBER_OF(modes) && list.items[list.preferred].width == 1024);

    adapter.mode = (32u << 24) | (521u << 12) | 664;
    adapter.origin = 1024;
    ports[3] = 0x80000000u | (649u << 16) | 1280;
    check_monitor(&adapter);
    CHECK(published == ((649u << 16) | 1280));
    ports[3] = 0x80000000u | (521u << 16) | 664;
    app_runos_addon_wddm_snapshot(&adapter, &list);
    CHECK(list.count == RTL_NUMBER_OF(modes) + 1);
    CHECK(list.items[list.preferred].width == 664 && list.items[list.preferred].height == 521);
    ports[3] = 0xc0000000u | (240u << 16) | 320;
    app_runos_addon_wddm_snapshot(&adapter, &list);
    CHECK(list.items[list.preferred].width == 640 && list.items[list.preferred].height == 480);

    visibility.Visible = TRUE;
    CHECK(app_runos_addon_wddm_visibility(&adapter, &visibility) == STATUS_SUCCESS);
    CHECK(ports[0] == adapter.mode && ports[2] == adapter.origin);
    visibility.Visible = FALSE;
    CHECK(app_runos_addon_wddm_visibility(&adapter, &visibility) == STATUS_SUCCESS);
    CHECK(!ports[0] && adapter.mode);
    {
        static DXGKARG_SETVIDPNSOURCEADDRESS address;
        address.PrimarySegment = 1;
        address.PrimaryAddress.LowPart = 8192;
        CHECK(app_runos_addon_wddm_address(&adapter, &address) == STATUS_SUCCESS);
        CHECK(ports[2] == 1024 && adapter.origin == 2048);
        visibility.Visible = TRUE;
        CHECK(app_runos_addon_wddm_visibility(&adapter, &visibility) == STATUS_SUCCESS);
        CHECK(ports[2] == 2048 && ports[0] == adapter.mode);
    }
    ExitProcess(0);
}
