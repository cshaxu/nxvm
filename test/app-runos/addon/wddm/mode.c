/* Exercise the x86 miniport against a changing BAR viewport. */
#include <ntddk.h>
#include <dispmprt.h>
#include "contract.h"

__declspec(dllimport) VOID __stdcall ExitProcess(UINT code);
#define APP_RUNOS_TEST_ADDON_WDDM_CHECK(expr) do { if (!(expr)) ExitProcess(__LINE__); } while (0)

typedef struct app_runos_addon_wddm_adapter {
    DXGKRNL_INTERFACE kernel;
    PULONG ports, control;
    ULONG capacity, draw_revision;
    ULONG mode, origin;
    volatile ULONG monitor_current, monitor_target;
} app_runos_addon_wddm_adapter;

#undef READ_REGISTER_ULONG
#define READ_REGISTER_ULONG(port) (*(port))
#undef WRITE_REGISTER_ULONG
#define WRITE_REGISTER_ULONG(port,value) (*(port) = (value))
#undef READ_PORT_ULONG
#undef WRITE_PORT_ULONG
#define READ_PORT_ULONG(port) (*(port))
static ULONG app_runos_test_addon_wddm_writes;
#define WRITE_PORT_ULONG(port,value) (++app_runos_test_addon_wddm_writes, *(port) = (value))
static ULONG app_runos_test_addon_wddm_published;
#define app_runos_addon_winnt_notify(size) (app_runos_test_addon_wddm_published = (size))
#include "mode.h"

static D3DKMDT_MONITOR_SOURCE_MODE app_runos_test_addon_wddm_item;
static ULONG added, preferred, app_runos_test_addon_wddm_released;

static NTSTATUS app_runos_test_addon_wddm_create_mode(D3DKMDT_HMONITORSOURCEMODESET set,
    D3DKMDT_MONITOR_SOURCE_MODE **out)
{
    *out = &app_runos_test_addon_wddm_item;
    return STATUS_SUCCESS;
}

static NTSTATUS app_runos_test_addon_wddm_add_mode(D3DKMDT_HMONITORSOURCEMODESET set,
    D3DKMDT_MONITOR_SOURCE_MODE *mode)
{
    const D3DKMDT_VIDEO_SIGNAL_INFO *signal = &mode->VideoSignalInfo;
    ++added;
    if (mode->Preference == D3DKMDT_MP_PREFERRED) {
        ++preferred;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(signal->ActiveSize.cx == 1280 && signal->ActiveSize.cy == 649);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(signal->VSyncFreq.Numerator == 60 * signal->VSyncFreq.Denominator);
    }
    return signal->ActiveSize.cx == 1024 ? STATUS_GRAPHICS_MODE_ALREADY_IN_MODESET : STATUS_SUCCESS;
}

static NTSTATUS app_runos_test_addon_wddm_release_mode(D3DKMDT_HMONITORSOURCEMODESET set,
    const D3DKMDT_MONITOR_SOURCE_MODE *mode)
{
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(mode == &app_runos_test_addon_wddm_item);
    ++app_runos_test_addon_wddm_released;
    return STATUS_SUCCESS;
}

static VOID app_runos_test_addon_wddm_check_monitor(app_runos_addon_wddm_adapter *adapter)
{
    DXGK_MONITORSOURCEMODESET_INTERFACE ops = {0};
    DXGKARG_RECOMMENDMONITORMODES args = {0};
    DXGKARG_ISSUPPORTEDVIDPN disconnected = {0};
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_supported(adapter, &disconnected) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(disconnected.IsVidPnSupported);
    ops.pfnCreateNewModeInfo = app_runos_test_addon_wddm_create_mode;
    ops.pfnAddMode = app_runos_test_addon_wddm_add_mode;
    ops.pfnReleaseModeInfo = app_runos_test_addon_wddm_release_mode;
    args.pMonitorSourceModeSetInterface = &ops;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_monitor(adapter, &args) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(added == RTL_NUMBER_OF(app_runos_addon_wddm_timings) + 2 && preferred == 1 && app_runos_test_addon_wddm_released == 1);
}

static void app_runos_test_addon_wddm_scanline(app_runos_addon_wddm_adapter *adapter)
{
    DXGKARG_GETSCANLINE line = {0};
    ULONG saved = adapter->mode;
    ULONG *remaining = adapter->control + APP_RUNOS_BOARD_FRAME_REMAINING;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_scanline(adapter, &line) == STATUS_INVALID_PARAMETER);
    line.VidPnTargetId = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_scanline(adapter, &line) == STATUS_NOT_SUPPORTED);
    *remaining = 65536;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_addon_wddm_scanline(adapter, &line) && line.InVerticalBlank);
    *remaining = 32768;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_addon_wddm_scanline(adapter, &line) &&
        !line.InVerticalBlank && line.ScanLine == 238);
    adapter->mode = (32u << 24) | (768u << 12) | 1024;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_addon_wddm_scanline(adapter, &line) && line.ScanLine == 365);
    *remaining = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_addon_wddm_scanline(adapter, &line) && line.ScanLine == 767);
    adapter->mode = saved;
}

static ULONG app_runos_test_addon_wddm_paths_released;

static NTSTATUS APIENTRY app_runos_test_addon_wddm_acquire_path(D3DKMDT_HVIDPNTOPOLOGY topology,
    D3DDDI_VIDEO_PRESENT_SOURCE_ID source, D3DDDI_VIDEO_PRESENT_TARGET_ID target,
    const D3DKMDT_VIDPN_PRESENT_PATH **out)
{
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!source && target == 1);
    *out = (const D3DKMDT_VIDPN_PRESENT_PATH *)topology;
    return STATUS_SUCCESS;
}

static NTSTATUS APIENTRY app_runos_test_addon_wddm_release_path(D3DKMDT_HVIDPNTOPOLOGY topology,
    const D3DKMDT_VIDPN_PRESENT_PATH *path)
{
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(path == (const D3DKMDT_VIDPN_PRESENT_PATH *)topology);
    ++app_runos_test_addon_wddm_paths_released;
    return STATUS_SUCCESS;
}

static NTSTATUS APIENTRY app_runos_test_addon_wddm_topology(D3DKMDT_HVIDPN plan,
    D3DKMDT_HVIDPNTOPOLOGY *topology, const DXGK_VIDPNTOPOLOGY_INTERFACE **out)
{
    static DXGK_VIDPNTOPOLOGY_INTERFACE paths;
    paths.pfnAcquirePathInfo = app_runos_test_addon_wddm_acquire_path;
    paths.pfnReleasePathInfo = app_runos_test_addon_wddm_release_path;
    *topology = (D3DKMDT_HVIDPNTOPOLOGY)plan;
    *out = &paths;
    return STATUS_SUCCESS;
}

static void app_runos_test_addon_wddm_gamma(app_runos_addon_wddm_adapter *adapter)
{
    static D3DDDI_GAMMA_RAMP_RGB256x3x16 rgb;
    static DXGKARG_UPDATEACTIVEVIDPNPRESENTPATH args;
    static DXGK_VIDPN_INTERFACE api;
    D3DKMDT_VIDPN_PRESENT_PATH *path = &args.VidPnPresentPathInfo;
    D3DKMDT_HVIDPN plan = (D3DKMDT_HVIDPN)path;
    D3DKMDT_GAMMA_RAMP *ramp = &path->GammaRamp;
    ULONG *enabled = adapter->control + APP_RUNOS_BOARD_GAMMA_ENABLE;
    ULONG *table = adapter->control + APP_RUNOS_BOARD_GAMMA_TABLE;
    ULONG i, mode = adapter->mode;
    api.pfnGetTopology = app_runos_test_addon_wddm_topology;
    path->VidPnTargetId = 1;
    path->ContentTransformation.Scaling = D3DKMDT_VPPS_IDENTITY;
    path->ContentTransformation.Rotation = D3DKMDT_VPPR_IDENTITY;
    ramp->Type = D3DDDI_GAMMARAMP_RGB256x3x16;
    ramp->DataSize = sizeof(rgb);
    ramp->Data.pRgb256x3x16 = &rgb;
    for (i = 0; i < RTL_NUMBER_OF(rgb.Red); ++i) {
        rgb.Red[i] = (USHORT)((255 - i) << 8);
        rgb.Green[i] = (USHORT)((i << 8) | 0xff);
        rgb.Blue[i] = 0x37ad;
    }
    adapter->draw_revision = APP_RUNOS_BOARD_GAMMA_REVISION - 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_addon_wddm_update(adapter, &args) && !*enabled && !table[0]);
    adapter->draw_revision = APP_RUNOS_BOARD_GAMMA_REVISION;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_addon_wddm_update(adapter, &args) && *enabled == 1);
    for (i = 0; i < RTL_NUMBER_OF(rgb.Red); ++i)
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(table[i] == (((255 - i) << 16) | (i << 8) | 0x37));
    --ramp->DataSize;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_commit_path(adapter, &api, plan, 0) ==
        STATUS_GRAPHICS_INVALID_GAMMA_RAMP && *enabled && adapter->mode == mode &&
        app_runos_test_addon_wddm_paths_released == 1);
    ramp->Type = D3DDDI_GAMMARAMP_DXGI_1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_update(adapter, &args) ==
        STATUS_GRAPHICS_GAMMA_RAMP_NOT_SUPPORTED && *enabled);
    ramp->Type = D3DDDI_GAMMARAMP_DEFAULT;
    ramp->DataSize = 0;
    ramp->Data.pRaw = NULL;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_addon_wddm_commit_path(adapter, &api, plan, mode) &&
        !*enabled && table[0] == 0xff0037 && app_runos_test_addon_wddm_paths_released == 2);
}

static void app_runos_test_addon_wddm_rgb565(app_runos_addon_wddm_adapter *adapter)
{
    app_runos_addon_wddm_modes list;
    static D3DKMDT_GRAPHICS_RENDERING_FORMAT source;
    static DXGKARG_SETVIDPNSOURCEADDRESS address;
    static DXGKARG_SETVIDPNSOURCEVISIBILITY visibility;
    ULONG mode, end = adapter->capacity - 642u * 2 * 480;
    adapter->draw_revision = APP_RUNOS_BOARD_RGB565_REVISION - 1;
    app_runos_addon_wddm_snapshot(adapter, &list);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(list.format_count == 2);
    ++adapter->draw_revision;
    app_runos_addon_wddm_snapshot(adapter, &list);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(list.format_count == 3);
    source.PixelFormat = app_runos_addon_wddm_scanout_formats[2];
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(source.PixelFormat == D3DDDIFMT_R5G6B5);
    source.VisibleRegionSize.cx = 641;
    source.VisibleRegionSize.cy = 480;
    mode = app_runos_addon_wddm_scanout_mode(&source);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(mode == ((16u << 24) | (480u << 12) | 641));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_addon_wddm_set_mode(adapter, mode) && adapter->ports[1] == 642);
    address.PrimarySegment = 1;
    address.PrimaryAddress.LowPart = end;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_addon_wddm_address(adapter, &address) && adapter->ports[2] == end / 2);
    address.PrimaryAddress.LowPart += 4;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_address(adapter, &address) == STATUS_INVALID_PARAMETER);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_addon_wddm_visibility(adapter, &visibility));
    adapter->ports[1] = adapter->ports[2] = 0;
    visibility.Visible = TRUE;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_addon_wddm_visibility(adapter, &visibility));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(adapter->ports[1] == 642 && adapter->ports[2] == end / 2);
    address.Flags.FlipOnNextVSync = 1;
    address.PrimaryAddress.LowPart = 4096;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_addon_wddm_address(adapter, &address));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(adapter->control[APP_RUNOS_BOARD_NEXT_SCANOUT] == 4096 && adapter->origin == 2048);
}

VOID __stdcall app_runos_test_addon_wddm_run(VOID)
{
    static app_runos_addon_wddm_adapter adapter;
    static ULONG ports[4], control[APP_RUNOS_BOARD_GAMMA_TABLE + APP_RUNOS_BOARD_GAMMA_ENTRIES];
    app_runos_addon_wddm_modes list;
    static DXGKARG_SETVIDPNSOURCEADDRESS address;
    static DXGKARG_SETVIDPNSOURCEVISIBILITY visibility;
    DXGKARG_SETPOINTERPOSITION pointer = {0};
    pointer.Flags.Visible = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_position(&adapter, &pointer) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_test_addon_wddm_writes && !adapter.mode);
    adapter.ports = ports;
    adapter.control = control;
    adapter.capacity = 16u << 20;
    app_runos_addon_wddm_snapshot(&adapter, &list);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(list.count == RTL_NUMBER_OF(app_runos_addon_wddm_timings) && list.items[list.preferred].width == 1024);

    adapter.mode = (32u << 24) | (521u << 12) | 664;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_position(&adapter, &pointer) == STATUS_NOT_SUPPORTED);
    pointer.Flags.Visible = 0;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_position(&adapter, &pointer) == STATUS_SUCCESS);
    pointer.VidPnSourceId = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_position(&adapter, &pointer) == STATUS_INVALID_PARAMETER);
    app_runos_test_addon_wddm_scanline(&adapter);
    app_runos_test_addon_wddm_gamma(&adapter);
    /* The gamma commit left the mode visible. Set the next address
     * while hidden, as the scheduler does before restoring visibility. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_visibility(&adapter, &visibility) == STATUS_SUCCESS);
    address.PrimarySegment = 1;
    address.PrimaryAddress.LowPart = 4096;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_address(&adapter, &address) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!ports[0] && !ports[2] && adapter.origin == 1024);
    ports[3] = 0x80000000u | (649u << 16) | 1280;
    app_runos_test_addon_wddm_check_monitor(&adapter);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_published == ((649u << 16) | 1280));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_reuse_monitor(&adapter));
    app_runos_addon_wddm_snapshot(&adapter, &list);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(list.count == RTL_NUMBER_OF(list.items));
    ports[3] = 0x80000000u | (521u << 16) | 664;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_reuse_monitor(&adapter));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_published == ((521u << 16) | 664));
    app_runos_addon_wddm_snapshot(&adapter, &list);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(list.count == RTL_NUMBER_OF(list.items));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(list.items[list.preferred].width == 664);
    ports[3]++;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_addon_wddm_reuse_monitor(&adapter));
    ports[3]--;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_addon_wddm_reuse_monitor(&adapter));
    app_runos_addon_wddm_snapshot(&adapter, &list);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(list.count == RTL_NUMBER_OF(app_runos_addon_wddm_timings) + 1);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(list.items[list.preferred].width == 664 && list.items[list.preferred].height == 521);
    ports[3] = 0xc0000000u | (240u << 16) | 320;
    app_runos_addon_wddm_snapshot(&adapter, &list);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(list.items[list.preferred].width == 640 && list.items[list.preferred].height == 480);

    visibility.Visible = TRUE;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_visibility(&adapter, &visibility) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ports[0] == adapter.mode && ports[2] == adapter.origin);
    visibility.Visible = FALSE;
    visibility.VidPnSourceId = D3DDDI_ID_UNINITIALIZED;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_visibility(&adapter, &visibility) == STATUS_INVALID_PARAMETER);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ports[0] == adapter.mode && ports[2] == adapter.origin);
    visibility.VidPnSourceId = D3DDDI_ID_ALL;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_visibility(&adapter, &visibility) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!ports[0] && adapter.mode);
    address.PrimaryAddress.LowPart = 8192;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_address(&adapter, &address) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ports[2] == 1024 && adapter.origin == 2048);
    visibility.Visible = TRUE;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_visibility(&adapter, &visibility) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ports[2] == 2048 && ports[0] == adapter.mode);
    address.Flags.FlipOnNextVSync = 1;
    address.PrimaryAddress.LowPart = 16384;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_address(&adapter, &address) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ports[2] == 2048 && control[APP_RUNOS_BOARD_NEXT_SCANOUT] == 16384);
    app_runos_test_addon_wddm_writes = 0;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_visibility(&adapter, &visibility) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_test_addon_wddm_writes && ports[2] == 2048 && adapter.origin == 4096);
    address.PrimaryAddress.LowPart = adapter.capacity - 4;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_address(&adapter, &address) == STATUS_INVALID_PARAMETER);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(control[APP_RUNOS_BOARD_NEXT_SCANOUT] == 16384);
    app_runos_test_addon_wddm_rgb565(&adapter);
    ExitProcess(0);
}
