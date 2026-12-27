#include <windows.h>
#include <d3d9.h>
#include <dwmapi.h>
#include "program.h"
/* Stock Vista and Win7 do not ship the universal C runtime. */
static void report(const char *format, ...)
{
    char text[128];
    DWORD bytes;
    va_list args;
    va_start(args, format);
    int size = wvsprintfA(text, format, args);
    va_end(args);
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, size, &bytes, NULL);
}

/* Test the interactive desktop. The inner popup must track changes to the
 * uncovered background without becoming either opaque or invisible. */
static BOOL sample(HWND back, HDC screen, COLORREF color, COLORREF previous,
                   COLORREF *result)
{
    RECT client;
    HDC dc = GetDC(back);
    HBRUSH brush = CreateSolidBrush(color);
    ULONGLONG start = GetTickCount64();
    POINT point = { 0, 0 };
    MSG message;
    GetClientRect(back, &client);
    ClientToScreen(back, &point);
    FillRect(dc, &client, brush);
    DeleteObject(brush);
    ReleaseDC(back, dc);
    GdiFlush();
    do {
        while (PeekMessage(&message, NULL, 0, 0, PM_REMOVE))
            DispatchMessage(&message);
        if (GetPixel(screen, point.x + 32, point.y + 32) == color) {
            *result = GetPixel(screen, point.x + 160, point.y + 120);
            if (*result != CLR_INVALID && *result != previous && *result != color)
                return TRUE;
        }
        MsgWaitForMultipleObjects(0, NULL, FALSE, 16, QS_ALLINPUT);
    } while (GetTickCount64() - start < 3000);
    return FALSE;
}

static BOOL glass(HWND back)
{
    MARGINS margins = { -1, -1, -1, -1 };
    COLORREF red = 0, blue = 0, again = 0;
    HWND front = CreateWindowExW(WS_EX_TOPMOST, L"STATIC", L"",
        WS_POPUP | SS_BLACKRECT, 112, 112, 160, 80, back, NULL, NULL, NULL);
    HDC screen;
    BOOL ok;
    if (!front) return FALSE;
    ShowWindow(back, SW_SHOW);
    ShowWindow(front, SW_SHOW);
    UpdateWindow(front);
    screen = GetDC(NULL);
    ok = SUCCEEDED(DwmExtendFrameIntoClientArea(front, &margins)) &&
        sample(back, screen, RGB(255, 0, 0), CLR_INVALID, &red) &&
        sample(back, screen, RGB(0, 0, 255), red, &blue) &&
        sample(back, screen, RGB(255, 0, 0), blue, &again);
    ReleaseDC(NULL, screen);
    DestroyWindow(front);
    report("Glass BGR %06lx %06lx %06lx\n", red, blue, again);
    return ok && GetRValue(red) > GetRValue(blue) &&
        GetBValue(blue) > GetBValue(red) && red == again;
}

/* Exercise the system runtime independently of the kernel thunk test.
 * Use a lockable XRGB back buffer. Read before DISCARD PresentEx. */
static HRESULT draw(IDirect3DDevice9Ex *device, IDirect3DSurface9 *back,
                    const float *constant, DWORD expected)
{
    static const float vertices[][4] = {
        {-1.f, 1.f, 0.f, 0.f}, {1.f, 1.f, 1.f, 0.f},
        {-1.f,-1.f, 0.f, 1.f}, {1.f,-1.f, 1.f, 1.f}
    };
    D3DLOCKED_RECT map;
    HRESULT end;
    DWORD rgb;
    HRESULT hr = IDirect3DDevice9Ex_SetPixelShaderConstantF(device, 0, constant, 1);
    if (FAILED(hr)) return hr;
    hr = IDirect3DDevice9Ex_BeginScene(device);
    if (FAILED(hr)) return hr;
    hr = IDirect3DDevice9Ex_DrawPrimitiveUP(device, D3DPT_TRIANGLESTRIP, 2,
        vertices, sizeof(vertices[0]));
    end = IDirect3DDevice9Ex_EndScene(device);
    if (FAILED(hr)) return hr;
    if (FAILED(end)) return end;
    hr = IDirect3DSurface9_LockRect(back, &map, NULL, D3DLOCK_READONLY);
    if (FAILED(hr)) return hr;
    rgb = ((DWORD *)((BYTE *)map.pBits + 120 * map.Pitch))[160] & 0xffffff;
    hr = IDirect3DSurface9_UnlockRect(back);
    if (FAILED(hr)) return hr;
    report("D3D9Ex RGB %06lx expected %06lx\n", rgb, expected);
    if (rgb != expected) return E_FAIL;
    return IDirect3DDevice9Ex_PresentEx(device, NULL, NULL, NULL, NULL, 0);
}

static HRESULT render(IDirect3DDevice9Ex *device)
{
    static const D3DVERTEXELEMENT9 fields[] = {
        {0, 0, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_POSITION, 0},
        {0, 8, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 0},
        D3DDECL_END()
    };
    static const float red[] = {1, 0, 0, 1}, blue[] = {0, 0, 1, 1};
    IDirect3DTexture9 *texture = NULL;
    IDirect3DSurface9 *source = NULL, *back = NULL;
    IDirect3DVertexDeclaration9 *layout = NULL;
    IDirect3DVertexShader9 *vertex = NULL;
    IDirect3DPixelShader9 *pixel = NULL;
    HRESULT hr;
#define REQUIRE(call) do { hr = (call); if (hr != S_OK) { report("Draw line %u %08lx\n", __LINE__, (DWORD)hr); goto done; } } while (0)
    REQUIRE(IDirect3DDevice9Ex_GetBackBuffer(device, 0, 0, D3DBACKBUFFER_TYPE_MONO, &back));
    REQUIRE(IDirect3DDevice9Ex_CreateTexture(device, 16, 16, 1, D3DUSAGE_RENDERTARGET,
        D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &texture, NULL));
    REQUIRE(IDirect3DTexture9_GetSurfaceLevel(texture, 0, &source));
    REQUIRE(IDirect3DDevice9Ex_ColorFill(device, source, NULL, 0xff226688));
    REQUIRE(IDirect3DDevice9Ex_CreateVertexDeclaration(device, fields, &layout));
    REQUIRE(IDirect3DDevice9Ex_CreateVertexShader(device, (const DWORD *)vs, &vertex));
    REQUIRE(IDirect3DDevice9Ex_CreatePixelShader(device, (const DWORD *)ps, &pixel));
    REQUIRE(IDirect3DDevice9Ex_SetVertexDeclaration(device, layout));
    REQUIRE(IDirect3DDevice9Ex_SetVertexShader(device, vertex));
    REQUIRE(IDirect3DDevice9Ex_SetPixelShader(device, pixel));
    REQUIRE(IDirect3DDevice9Ex_SetTexture(device, 0, (IDirect3DBaseTexture9 *)texture));
    REQUIRE(draw(device, back, red, 0x220000));
    REQUIRE(draw(device, back, blue, 0x000088));
done:
    if (pixel) IDirect3DPixelShader9_Release(pixel);
    if (vertex) IDirect3DVertexShader9_Release(vertex);
    if (layout) IDirect3DVertexDeclaration9_Release(layout);
    if (source) IDirect3DSurface9_Release(source);
    if (texture) IDirect3DTexture9_Release(texture);
    if (back) IDirect3DSurface9_Release(back);
    return hr;
#undef REQUIRE
}

static BOOL hardware(HWND window)
{
    IDirect3D9Ex *api;
    IDirect3DDevice9Ex *device;
    D3DPRESENT_PARAMETERS params = {0};
    D3DCAPS9 caps;
    D3DDISPLAYMODE mode = {0};
    HRESULT hr = Direct3DCreate9Ex(D3D_SDK_VERSION, &api);
    report("Direct3DCreate9Ex %08lx\n", (DWORD)hr);
    if (FAILED(hr)) return FALSE;
    report("Adapters %u\n", IDirect3D9Ex_GetAdapterCount(api));
    hr = IDirect3D9Ex_GetAdapterDisplayMode(api, D3DADAPTER_DEFAULT, &mode);
    report("Mode %08lx %ux%u fmt %u\n", (DWORD)hr, mode.Width, mode.Height, mode.Format);
    if (SUCCEEDED(hr)) {
        hr = IDirect3D9Ex_CheckDeviceType(api, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL,
            mode.Format, D3DFMT_X8R8G8B8, TRUE);
        report("Windowed XRGB %08lx\n", (DWORD)hr);
        hr = IDirect3D9Ex_CheckDeviceFormat(api, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL,
            mode.Format, D3DUSAGE_RENDERTARGET, D3DRTYPE_TEXTURE, D3DFMT_A8R8G8B8);
        report("ARGB target %08lx\n", (DWORD)hr);
    }
    hr = IDirect3D9Ex_GetDeviceCaps(api, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, &caps);
    report("GetDeviceCaps %08lx\n", (DWORD)hr);
    params.Windowed = TRUE;
    params.BackBufferWidth = 320;
    params.BackBufferHeight = 240;
    params.BackBufferFormat = D3DFMT_X8R8G8B8;
    params.Flags = D3DPRESENTFLAG_LOCKABLE_BACKBUFFER;
    params.SwapEffect = D3DSWAPEFFECT_DISCARD;
    params.hDeviceWindow = window;
    hr = IDirect3D9Ex_CreateDeviceEx(api, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL,
        window, D3DCREATE_HARDWARE_VERTEXPROCESSING, &params, NULL, &device);
    report("D3D9Ex HAL %08lx\n", (DWORD)hr);
    if (SUCCEEDED(hr)) {
        hr = IDirect3DDevice9Ex_GetDeviceCaps(device, &caps);
        if (SUCCEEDED(hr)) hr = render(device);
        IDirect3DDevice9Ex_Release(device);
    }
    IDirect3D9Ex_Release(api);
    if (hr != S_OK) return FALSE;
    report("VS %08lx PS %08lx\n", caps.VertexShaderVersion, caps.PixelShaderVersion);
    return caps.PixelShaderVersion >= D3DPS_VERSION(2, 0) &&
        caps.VertexShaderVersion >= D3DVS_VERSION(2, 0);
}

void WINAPI start(void)
{
    BOOL enabled = FALSE, opaque = TRUE, hal, visible;
    DWORD color = 0;
    HWND back;
    SetProcessDPIAware();
    back = CreateWindowExW(WS_EX_TOPMOST, L"STATIC", L"", WS_POPUP | SS_BLACKRECT,
        32, 32, 320, 240, NULL, NULL, NULL, NULL);
    if (!back) ExitProcess(2);
    ShowWindow(back, SW_SHOW);
    DEVMODEW info = {.dmSize = sizeof(info)};
    for (DWORD i = 0; EnumDisplaySettingsW(NULL, i, &info); ++i)
        if (info.dmBitsPerPel == 32) report("Available %lux%lu %lu Hz\n",
            info.dmPelsWidth, info.dmPelsHeight, info.dmDisplayFrequency);
    hal = hardware(back);
    visible = SUCCEEDED(DwmIsCompositionEnabled(&enabled)) && enabled &&
        SUCCEEDED(DwmGetColorizationColor(&color, &opaque)) && !opaque && glass(back);
    DestroyWindow(back);
    report("DWM %d opaque %d color %08lx visible %d\n", enabled, opaque, color, visible);
    ExitProcess(hal && visible ? 0 : 1);
}
