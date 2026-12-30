#include <windows.h>
#include <shellapi.h>
#include <d3d9.h>
#include <dwmapi.h>
#include <d3d10_1.h>
#include "program.h"
/* Stock Vista and Win7 do not ship the universal C runtime. */
static void dll_runos_test_addon_wddm_report(const char *format, ...)
{
    char text[128];
    DWORD bytes;
    va_list args;
    va_start(args, format);
    int size = wvsprintfA(text, format, args);
    va_end(args);
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, size, &bytes, NULL);
}

#include "shared_process.h"

/* Exactly halfway between four texels, each channel is 127.5 before rounding. */
static BOOL dll_runos_test_addon_wddm_midpoint(DWORD argb)
{
    for (UINT channel = 0; channel < 3; ++channel, argb >>= 8) {
        BYTE value = (BYTE)argb;
        if (value != 127 && value != 128) return FALSE;
    }
    return argb == 255;
}

static HRESULT dll_runos_test_addon_wddm_linear(IDirect3DDevice9Ex *device,
    IDirect3DSurface9 *source, IDirect3DSurface9 *target)
{
    const DWORD colors[] = {0xffff0000, 0xff00ff00, 0xff0000ff, 0xffffffff};
    const RECT input = {4, 6, 6, 8};
    /* Place both centers on row one for one readback. */
    const RECT outputs[] = {{0, 0, 3, 3}, {3, 1, 4, 2}};
    D3DLOCKED_RECT map;
    HRESULT hr;
    for (UINT i = 0; i < ARRAYSIZE(colors); ++i) {
        LONG x = input.left + (LONG)(i % 2), y = input.top + (LONG)(i / 2);
        RECT texel = {x, y, x + 1, y + 1};
        hr = IDirect3DDevice9Ex_ColorFill(device, source, &texel, colors[i]);
        if (FAILED(hr)) return hr;
    }
    for (UINT i = 0; i < ARRAYSIZE(outputs); ++i) {
        hr = IDirect3DDevice9Ex_StretchRect(device, source, &input, target, &outputs[i], D3DTEXF_LINEAR);
        if (FAILED(hr)) return hr;
    }
    hr = IDirect3DSurface9_LockRect(target, &map, NULL, D3DLOCK_READONLY);
    if (FAILED(hr)) return hr;
    const DWORD *top = map.pBits;
    const DWORD *middle = (const DWORD *)((const BYTE *)map.pBits + map.Pitch);
    const DWORD *bottom = (const DWORD *)((const BYTE *)map.pBits + 2 * map.Pitch);
    BOOL corners = top[0] == colors[0] && top[2] == colors[1] &&
        bottom[0] == colors[2] && bottom[2] == colors[3];
    DWORD up = middle[1], down = middle[3];
    hr = IDirect3DSurface9_UnlockRect(target);
    if (FAILED(hr)) return hr;
    dll_runos_test_addon_wddm_report("Linear ARGB up %08lx down %08lx corners %d\n", up, down, corners);
    return corners && dll_runos_test_addon_wddm_midpoint(up) &&
        dll_runos_test_addon_wddm_midpoint(down) ? S_OK : E_FAIL;
}

/* Alternate views of equal size to catch stale GPU input formats. */
static HRESULT dll_runos_test_addon_wddm_convert(IDirect3DDevice9Ex *device)
{
    const D3DFORMAT formats[] = {D3DFMT_X8R8G8B8, D3DFMT_A8R8G8B8};
    IDirect3DSurface9 *target = NULL;
    HRESULT hr = IDirect3DDevice9Ex_CreateRenderTarget(device, 32, 32, D3DFMT_A8R8G8B8,
        D3DMULTISAMPLE_NONE, 0, TRUE, &target, NULL);
    if (FAILED(hr)) return hr;
    for (UINT size = 16; size <= 32 && SUCCEEDED(hr); size *= 2) {
        for (UINT i = 0; i < ARRAYSIZE(formats) && SUCCEEDED(hr); ++i) {
            IDirect3DSurface9 *source = NULL;
            DWORD expected = formats[i] == D3DFMT_X8R8G8B8 ? 0xff567890u : 0x34567890u;
            hr = IDirect3DDevice9Ex_CreateRenderTarget(device, size, size, formats[i],
                D3DMULTISAMPLE_NONE, 0, TRUE, &source, NULL);
            if (FAILED(hr)) break;
            hr = IDirect3DDevice9Ex_ColorFill(device, source, NULL, 0x34567890u);
            if (SUCCEEDED(hr)) hr = IDirect3DDevice9Ex_ColorFill(device, target, NULL, 0);
            if (SUCCEEDED(hr)) hr = dll_runos_test_addon_wddm_shared_pixel(device, source, target, expected);
            /* The X byte is undefined. Read back through an ARGB view
             * to check the RGB channels and opaque expansion together. */
            if (SUCCEEDED(hr) && formats[i] == D3DFMT_X8R8G8B8) {
                hr = IDirect3DDevice9Ex_ColorFill(device, target, NULL, 0x12765432u);
                if (SUCCEEDED(hr)) hr = IDirect3DDevice9Ex_StretchRect(device, target, NULL, source, NULL, D3DTEXF_NONE);
                if (SUCCEEDED(hr)) hr = dll_runos_test_addon_wddm_shared_pixel(device, source, target, 0xff765432u);
            }
            if (SUCCEEDED(hr) && size == 16 && formats[i] == D3DFMT_A8R8G8B8)
                hr = dll_runos_test_addon_wddm_linear(device, source, target);
            IDirect3DSurface9_Release(source);
        }
    }
    IDirect3DSurface9_Release(target);
    return hr;
}

/* The background is an independent GDI window. Retain its color on
 * WM_PAINT, including repaints during theme and focus transitions. */
static LRESULT CALLBACK dll_runos_test_addon_wddm_paint(HWND window, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_PAINT) {
        PAINTSTRUCT paint;
        HDC dc = BeginPaint(window, &paint);
        SetDCBrushColor(dc, (COLORREF)GetWindowLongPtrW(window, GWLP_USERDATA));
        FillRect(dc, &paint.rcPaint, (HBRUSH)GetStockObject(DC_BRUSH));
        EndPaint(window, &paint);
        return 0;
    }
    return DefWindowProcW(window, msg, wp, lp);
}

/* Test the interactive desktop. The inner popup must track changes to the
 * uncovered background without becoming either opaque or invisible. */
static BOOL dll_runos_test_addon_wddm_sample(HWND back, HWND preview, HDC screen,
    COLORREF color, COLORREF previous, COLORREF *result)
{
    COLORREF outside = CLR_INVALID, copy = CLR_INVALID;
    ULONGLONG start = GetTickCount64();
    POINT point = { 0, 0 };
    POINT center = { 80, 60 };
    MSG message;
    ClientToScreen(back, &point);
    ClientToScreen(preview, &center);
    SetWindowLongPtrW(back, GWLP_USERDATA, color);
    InvalidateRect(back, NULL, FALSE);
    UpdateWindow(back);
    GdiFlush();
    do {
        while (PeekMessage(&message, NULL, 0, 0, PM_REMOVE))
            DispatchMessage(&message);
        outside = GetPixel(screen, point.x + 32, point.y + 32);
        if (outside == color) {
            *result = GetPixel(screen, point.x + 160, point.y + 120);
            copy = GetPixel(screen, center.x, center.y);
            if (copy == color && *result != CLR_INVALID && *result != previous && *result != color) {
                dll_runos_test_addon_wddm_report("Thumbnail BGR %06lx\n", copy);
                return TRUE;
            }
        }
        MsgWaitForMultipleObjects(0, NULL, FALSE, 16, QS_ALLINPUT);
    } while (GetTickCount64() - start < 3000);
    dll_runos_test_addon_wddm_report("Background expected %06lx got %06lx inside %06lx thumbnail %06lx\n",
        color, outside, *result, copy);
    return FALSE;
}

/* The preview lies outside both windows. Its center must show the source
 * under the glass, not the blended pixel from a desktop screenshot. */
static BOOL dll_runos_test_addon_wddm_preview(HWND back, HWND preview, COLORREF *samples)
{
    HTHUMBNAIL thumbnail;
    DWM_THUMBNAIL_PROPERTIES props = {
        .dwFlags = DWM_TNP_VISIBLE | DWM_TNP_RECTDESTINATION | DWM_TNP_SOURCECLIENTAREAONLY,
        .rcDestination = {0, 0, 160, 120}, .fVisible = TRUE, .fSourceClientAreaOnly = TRUE
    };
    HRESULT hr = DwmRegisterThumbnail(preview, back, &thumbnail);
    if (FAILED(hr)) return FALSE;
    hr = DwmUpdateThumbnailProperties(thumbnail, &props);
    HDC screen = GetDC(NULL);
    BOOL ok = SUCCEEDED(hr) &&
        dll_runos_test_addon_wddm_sample(back, preview, screen, RGB(255, 0, 0), CLR_INVALID, samples) &&
        dll_runos_test_addon_wddm_sample(back, preview, screen, RGB(0, 0, 255), samples[0], samples + 1) &&
        dll_runos_test_addon_wddm_sample(back, preview, screen, RGB(255, 0, 0), samples[1], samples + 2);
    ReleaseDC(NULL, screen);
    return SUCCEEDED(DwmUnregisterThumbnail(thumbnail)) && ok;
}

static BOOL dll_runos_test_addon_wddm_glass(void)
{
    WNDCLASSW cls = {0};
    HWND back;
    MARGINS margins = { -1, -1, -1, -1 };
    COLORREF samples[3] = {0};
    HWND front, preview;
    BOOL ok;
    cls.lpfnWndProc = dll_runos_test_addon_wddm_paint;
    cls.hInstance = GetModuleHandleW(NULL);
    cls.lpszClassName = L"RunGlassBackground";
    if (!RegisterClassW(&cls)) return FALSE;
    back = CreateWindowExW(WS_EX_TOPMOST, cls.lpszClassName, L"", WS_POPUP,
        32, 32, 320, 240, NULL, NULL, cls.hInstance, NULL);
    if (!back) return FALSE;
    front = CreateWindowExW(WS_EX_TOPMOST, L"STATIC", L"",
        WS_POPUP | SS_BLACKRECT, 112, 112, 160, 80, NULL, NULL, NULL, NULL);
    if (!front) {
        DestroyWindow(back);
        return FALSE;
    }
    ShowWindow(back, SW_SHOW);
    ShowWindow(front, SW_SHOW);
    UpdateWindow(front);
    preview = CreateWindowExW(WS_EX_TOPMOST, L"STATIC", L"", WS_POPUP | WS_VISIBLE | SS_BLACKRECT,
        384, 32, 160, 120, NULL, NULL, cls.hInstance, NULL);
    ok = preview && SUCCEEDED(DwmExtendFrameIntoClientArea(front, &margins)) &&
        dll_runos_test_addon_wddm_preview(back, preview, samples);
    if (preview) DestroyWindow(preview);
    DestroyWindow(front);
    DestroyWindow(back);
    dll_runos_test_addon_wddm_report("Glass BGR %06lx %06lx %06lx\n", samples[0], samples[1], samples[2]);
    return ok && GetRValue(samples[0]) > GetRValue(samples[1]) &&
        GetBValue(samples[1]) > GetBValue(samples[0]) && samples[0] == samples[2];
}

static HRESULT dll_runos_test_addon_wddm_strip(IDirect3DDevice9Ex *device, const float *constant,
    float ramp, float right)
{
    const float vertices[][5] = {
        {-right, 1.f, ramp, 0.f, 0.f}, {right, 1.f, 0.375f * ramp, 1.f, 0.f},
        {-right,-1.f, 0.625f * ramp, 0.f, 1.f}, {right,-1.f, 0.f, 1.f, 1.f}
    };
    HRESULT end;
    HRESULT hr = IDirect3DDevice9Ex_SetPixelShaderConstantF(device, 0, constant, 1);
    if (FAILED(hr)) return hr;
    hr = IDirect3DDevice9Ex_BeginScene(device);
    if (FAILED(hr)) return hr;
    hr = IDirect3DDevice9Ex_DrawPrimitiveUP(device, D3DPT_TRIANGLESTRIP, 2,
        vertices, sizeof(vertices[0]));
    end = IDirect3DDevice9Ex_EndScene(device);
    return FAILED(hr) ? hr : end;
}

/* Compare RGB on both XRGB back buffers and ARGB desktop copies. */
static HRESULT dll_runos_test_addon_wddm_pixel(IDirect3DSurface9 *back, UINT x, UINT y, DWORD expected)
{
    D3DLOCKED_RECT map;
    DWORD rgb;
    HRESULT hr = IDirect3DSurface9_LockRect(back, &map, NULL, D3DLOCK_READONLY);
    if (FAILED(hr)) return hr;
    rgb = ((DWORD *)((BYTE *)map.pBits + y * map.Pitch))[x] & 0xffffff;
    hr = IDirect3DSurface9_UnlockRect(back);
    if (FAILED(hr)) return hr;
    dll_runos_test_addon_wddm_report("D3D9Ex RGB %06lx expected %06lx\n", rgb, expected);
    return rgb == expected ? S_OK : E_FAIL;
}

static HRESULT dll_runos_test_addon_wddm_readback(IDirect3DSurface9 *back, UINT x, DWORD expected)
{
    return dll_runos_test_addon_wddm_pixel(back, x, 120, expected);
}

static HRESULT dll_runos_test_addon_wddm_draw(IDirect3DDevice9Ex *device, IDirect3DSurface9 *back,
                    const float *constant, DWORD expected)
{
    HRESULT hr = dll_runos_test_addon_wddm_strip(device, constant, 0.f, 1.f);
    if (FAILED(hr)) return hr;
    hr = dll_runos_test_addon_wddm_readback(back, 160, expected);
    if (FAILED(hr)) return hr;
    return IDirect3DDevice9Ex_PresentEx(device, NULL, NULL, NULL, NULL, 0);
}

/* At (160,120) the 320x240 ramp has Z=0.5 and slopes -1/512, -1/640.
 * Bias +0.25 puts it behind 0.625. A scale of -48 still fails (0.65625),
 * then -72 passes (0.609375). Using the sum or the smaller slope fails. */
static HRESULT dll_runos_test_addon_wddm_bias(IDirect3DDevice9Ex *device,
    IDirect3DSurface9 *back, const float *red)
{
    static const struct { float scale; DWORD expected; } samples[] = {
        {0.f, 0}, {-48.f, 0}, {-72.f, 0x220000}
    };
    union { float number; DWORD bits; } state = {0.25f};
    HRESULT hr = IDirect3DDevice9Ex_Clear(device, 0, NULL,
        D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0, 0.625f, 0);
    if (FAILED(hr)) return hr;
    hr = IDirect3DDevice9Ex_SetRenderState(device, D3DRS_DEPTHBIAS, state.bits);
    for (UINT i = 0; i < ARRAYSIZE(samples) && SUCCEEDED(hr); ++i) {
        state.number = samples[i].scale;
        hr = IDirect3DDevice9Ex_SetRenderState(device, D3DRS_SLOPESCALEDEPTHBIAS, state.bits);
        if (FAILED(hr)) break;
        hr = dll_runos_test_addon_wddm_strip(device, red, 1.f, 1.f);
        if (FAILED(hr)) break;
        hr = dll_runos_test_addon_wddm_readback(back, 160, samples[i].expected);
    }
    HRESULT slope = IDirect3DDevice9Ex_SetRenderState(device, D3DRS_SLOPESCALEDEPTHBIAS, 0);
    HRESULT bias = IDirect3DDevice9Ex_SetRenderState(device, D3DRS_DEPTHBIAS, 0);
    if (FAILED(hr)) return hr;
    return FAILED(slope) ? slope : bias;
}

#define DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(call) do { hr = (call); if (hr != S_OK) { dll_runos_test_addon_wddm_report("Draw line %u %08lx\n", __LINE__, (DWORD)hr); goto done; } } while (0)

static HRESULT dll_runos_test_addon_wddm_stencil(IDirect3DDevice9Ex *device, IDirect3DSurface9 *back,
    const float *red, const float *blue)
{
    const D3DRECT inset = {128, 96, 192, 144};
    const D3DVIEWPORT9 view = {0, 0, 320, 240, 0.5f, 1.f};
    static const struct { D3DRENDERSTATETYPE state; DWORD value; } setup[] = {
        {D3DRS_CULLMODE, D3DCULL_NONE},
        {D3DRS_STENCILENABLE, TRUE},
        {D3DRS_TWOSIDEDSTENCILMODE, TRUE},
        {D3DRS_STENCILFUNC, D3DCMP_EQUAL},
        {D3DRS_CCW_STENCILFUNC, D3DCMP_NEVER},
        {D3DRS_STENCILREF, 6},
        {D3DRS_STENCILMASK, 0x0f},
        {D3DRS_STENCILWRITEMASK, 0x0f},
        {D3DRS_STENCILZFAIL, D3DSTENCILOP_INVERT}
    };
    HRESULT hr;
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_Clear(device, 0, NULL,
        D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL, 0, 0.25f, 0xa5));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_Clear(device, 1, &inset,
        D3DCLEAR_STENCIL, 0, 1.f, 0xb6));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetViewport(device, &view));
    for (UINT i = 0; i < ARRAYSIZE(setup); ++i)
        DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetRenderState(device, setup[i].state, setup[i].value));
    /* Only B6 matches. Z=.5 fails against the preserved .25, inverting just
     * the low nibble to B9. The next depth-only clear must retain B9. */
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_strip(device, red, 0.f, 1.f));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_readback(back, 160, 0));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_Clear(device, 0, NULL, D3DCLEAR_ZBUFFER, 0, 0.75f, 0));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetRenderState(device, D3DRS_STENCILMASK, 0xff));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetRenderState(device, D3DRS_STENCILREF, 0xb9));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_strip(device, red, 0.f, 1.f));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_readback(back, 160, 0x220000));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_readback(back, 80, 0));
    /* Mirror X to reverse winding. CCW first rejects and then admits blue. */
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_strip(device, blue, 0.f, -1.f));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_readback(back, 160, 0x220000));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetRenderState(device, D3DRS_STENCILFUNC, D3DCMP_NEVER));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetRenderState(device, D3DRS_CCW_STENCILFUNC, D3DCMP_EQUAL));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_strip(device, blue, 0.f, -1.f));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_readback(back, 160, 0x000088));
    hr = IDirect3DDevice9Ex_PresentEx(device, NULL, NULL, NULL, NULL, 0);
done:
    return hr;
}

typedef enum dll_runos_test_addon_wddm_probe {
    DLL_RUNOS_TEST_ADDON_WDDM_DESKTOP,
    DLL_RUNOS_TEST_ADDON_WDDM_HAL,
    DLL_RUNOS_TEST_ADDON_WDDM_DEPTH,
    DLL_RUNOS_TEST_ADDON_WDDM_STENCIL,
    DLL_RUNOS_TEST_ADDON_WDDM_LUMA,
    DLL_RUNOS_TEST_ADDON_WDDM_BC,
    DLL_RUNOS_TEST_ADDON_WDDM_FORMATS,
    DLL_RUNOS_TEST_ADDON_WDDM_OUTPUT,
    DLL_RUNOS_TEST_ADDON_WDDM_MIP,
    DLL_RUNOS_TEST_ADDON_WDDM_CUBE,
    DLL_RUNOS_TEST_ADDON_WDDM_VOLUME,
    DLL_RUNOS_TEST_ADDON_WDDM_RESET,
    DLL_RUNOS_TEST_ADDON_WDDM_SCALED,
    DLL_RUNOS_TEST_ADDON_WDDM_FRONT,
    DLL_RUNOS_TEST_ADDON_WDDM_RESET_FLIP,
    DLL_RUNOS_TEST_ADDON_WDDM_DXGI,
    DLL_RUNOS_TEST_ADDON_WDDM_FLIPEX,
    DLL_RUNOS_TEST_ADDON_WDDM_FLIP,
    DLL_RUNOS_TEST_ADDON_WDDM_DISCARD,
    DLL_RUNOS_TEST_ADDON_WDDM_SHARED_TARGET,
    DLL_RUNOS_TEST_ADDON_WDDM_SHARE
} dll_runos_test_addon_wddm_probe;

/* Each row of blocks spans four texel rows. BC2 has four explicit alpha
 * bits per texel. BC3 selects its first alpha endpoint throughout. */
static void dll_runos_test_addon_wddm_blocks(const D3DLOCKED_RECT *map, D3DFORMAT format)
{
    /* Premultiplied DXT2/4 use red and blue at 8/31, below either alpha. */
    const DWORD endpoints = format == D3DFMT_DXT2 || format == D3DFMT_DXT4 ? 0x00084000 : 0x001ff800;
    for (int y = 0; y < 4; ++y) {
        DWORD *block = (DWORD *)((BYTE *)map->pBits + y * map->Pitch);
        for (int x = 0; x < 4; ++x) {
            if (format == D3DFMT_DXT2 || format == D3DFMT_DXT3) {
                *block++ = 0xaaaaaaaa;
                *block++ = 0xaaaaaaaa;
            } else if (format == D3DFMT_DXT4 || format == D3DFMT_DXT5) {
                *block++ = 0x00000066;
                *block++ = 0;
            }
            *block++ = endpoints;
            *block++ = x < 2 ? 0 : 0x55555555;
        }
    }
}

static void dll_runos_test_addon_wddm_texels(const D3DLOCKED_RECT *map, D3DFORMAT format)
{
    DWORD left, right;
    int half;
    /* Eight texels per half, packed into complete words. */
    switch (format) {
    case D3DFMT_L8: half = 2; left = 0x33333333; right = 0xcccccccc; break;
    case D3DFMT_V16U16: half = 8; left = 0x7fff8001; right = 0x7fff7fff; break;
    case D3DFMT_V8U8: half = 4; left = 0x7f817f81; right = 0x7f7f7f7f; break;
    case D3DFMT_Q8W8V8U8: half = 8; left = 0x7f818181; right = 0x7f817f7f; break;
    case D3DFMT_A8R8G8B8: half = 8; left = right = 0xff808080; break;
    default: dll_runos_test_addon_wddm_blocks(map, format); return;
    }
    for (int y = 0; y < 16; ++y) {
        DWORD *row = (DWORD *)((BYTE *)map->pBits + y * map->Pitch);
        for (int x = 0; x < half; ++x) {
            row[x] = left;
            row[x + half] = right;
        }
    }
}

/* Sample both halves in one draw using the same upload and presentation. */
static HRESULT dll_runos_test_addon_wddm_sample_texture(IDirect3DDevice9Ex *device, IDirect3DSurface9 *back,
    D3DFORMAT format, DWORD left, DWORD right)
{
    static const float white[] = {1, 1, 1, 1};
    /* Reverse U and W before UNORM clamping to distinguish -1 from zero. */
    static const float reverse[] = {-1, 1, -1, 1};
    const BOOL bump = format == D3DFMT_V16U16 || format == D3DFMT_V8U8 || format == D3DFMT_Q8W8V8U8;
    IDirect3DTexture9 *texture = NULL;
    D3DLOCKED_RECT map;
    HRESULT hr;
    dll_runos_test_addon_wddm_report("Texture format %08lx\n", (DWORD)format);
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_CreateTexture(device, 16, 16, 1, D3DUSAGE_DYNAMIC,
        format, D3DPOOL_DEFAULT, &texture, NULL));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DTexture9_LockRect(texture, 0, &map, NULL, 0));
    dll_runos_test_addon_wddm_texels(&map, format);
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DTexture9_UnlockRect(texture, 0));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetTexture(device, 0, (IDirect3DBaseTexture9 *)texture));
    if (format == D3DFMT_A8R8G8B8) {
        /* sRGB 128 decodes to linear 55. Reuse the same bound texture. */
        DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetSamplerState(device, 0, D3DSAMP_SRGBTEXTURE, TRUE));
        DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_draw(device, back, white, 0x373737));
        DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetSamplerState(device, 0, D3DSAMP_SRGBTEXTURE, FALSE));
    }
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_strip(device, bump ? reverse : white, 0.f, 1.f));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_readback(back, 80, left));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_readback(back, 240, right));
    hr = IDirect3DDevice9Ex_PresentEx(device, NULL, NULL, NULL, NULL, 0);
done:
    if (texture) IDirect3DTexture9_Release(texture);
    return hr;
}

static HRESULT dll_runos_test_addon_wddm_formats(IDirect3DDevice9Ex *device, IDirect3DSurface9 *back,
    BOOL extended)
{
    HRESULT hr;
    if (extended) {
        DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_sample_texture(device, back,
            D3DFMT_V16U16, 0xffff00, 0x00ff00));
        DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_sample_texture(device, back,
            D3DFMT_V8U8, 0xffff00, 0x00ff00));
        DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_sample_texture(device, back,
            D3DFMT_Q8W8V8U8, 0xff00ff, 0x00ffff));
        DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_sample_texture(device, back,
            D3DFMT_A8R8G8B8, 0x808080, 0x808080));
    }
    /* Weight the stored RGB by source alpha to observe both on XRGB. */
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetRenderState(device, D3DRS_SRCBLEND, D3DBLEND_SRCALPHA));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetRenderState(device, D3DRS_DESTBLEND, D3DBLEND_ZERO));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetRenderState(device, D3DRS_ALPHABLENDENABLE, TRUE));
    if (extended) {
        DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_sample_texture(device, back,
            D3DFMT_DXT2, 0x2c0000, 0x00002c));
        hr = dll_runos_test_addon_wddm_sample_texture(device, back, D3DFMT_DXT4, 0x1a0000, 0x00001a);
    } else {
        DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_sample_texture(device, back,
            D3DFMT_DXT1, 0xff0000, 0x0000ff));
        DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_sample_texture(device, back,
            D3DFMT_DXT3, 0xaa0000, 0x0000aa));
        hr = dll_runos_test_addon_wddm_sample_texture(device, back, D3DFMT_DXT5, 0x660000, 0x000066);
    }
done:
    return hr;
}

static void dll_runos_test_addon_wddm_solid(const D3DLOCKED_RECT *map, int side, DWORD argb)
{
    for (int y = 0; y < side; ++y) {
        DWORD *row = (DWORD *)((BYTE *)map->pBits + y * map->Pitch);
        for (int x = 0; x < side; ++x) row[x] = argb;
    }
}

static HRESULT dll_runos_test_addon_wddm_mip(IDirect3DDevice9Ex *device, IDirect3DSurface9 *back)
{
    static const DWORD colors[] = {0xffff0000, 0xff00ff00, 0xff0000ff, 0xffffff00, 0xff00ffff};
    static const float white[] = {1, 1, 1, 1};
    IDirect3DTexture9 *texture = NULL;
    D3DVIEWPORT9 view = {156, 116, 8, 8, 0.f, 1.f};
    HRESULT hr;
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_CreateTexture(device, 16, 16,
        ARRAYSIZE(colors), D3DUSAGE_DYNAMIC, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &texture, NULL));
    for (UINT level = 0; level < ARRAYSIZE(colors); ++level) {
        D3DLOCKED_RECT map;
        DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DTexture9_LockRect(texture, level, &map, NULL, 0));
        dll_runos_test_addon_wddm_solid(&map, 16 >> level, colors[level]);
        DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DTexture9_UnlockRect(texture, level));
    }
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetTexture(device, 0, (IDirect3DBaseTexture9 *)texture));
    /* Minifying 16x16 to 8x8 selects green at level one. Clamp to the
     * blue level two, then disable mip filtering to sample red at 4x8. */
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetViewport(device, &view));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetSamplerState(device, 0, D3DSAMP_MIPFILTER, D3DTEXF_POINT));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_draw(device, back, white, 0x00ff00));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetSamplerState(device, 0, D3DSAMP_MAXMIPLEVEL, 2));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_draw(device, back, white, 0x0000ff));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetSamplerState(device, 0, D3DSAMP_MAXMIPLEVEL, 0));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetSamplerState(device, 0, D3DSAMP_MIPFILTER, D3DTEXF_NONE));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetSamplerState(device, 0, D3DSAMP_MAXANISOTROPY, 2));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetSamplerState(device, 0,
        D3DSAMP_MINFILTER, D3DTEXF_ANISOTROPIC));
    view.X = 158;
    view.Width = 4;
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetViewport(device, &view));
    hr = dll_runos_test_addon_wddm_draw(device, back, white, 0xff0000);
done:
    if (texture) IDirect3DTexture9_Release(texture);
    return hr;
}

typedef struct dll_runos_test_addon_wddm_tap {
    float xyz[4];
    DWORD rgb;
} dll_runos_test_addon_wddm_tap;

static HRESULT dll_runos_test_addon_wddm_sample_xyz(IDirect3DDevice9Ex *device, IDirect3DSurface9 *back,
    IDirect3DBaseTexture9 *texture, const dll_runos_test_addon_wddm_tap *samples, UINT count)
{
    HRESULT hr = IDirect3DDevice9Ex_SetTexture(device, 0, texture);
    for (UINT i = 0; i < count && hr == S_OK; ++i)
        hr = dll_runos_test_addon_wddm_draw(device, back, samples[i].xyz, samples[i].rgb);
    return hr;
}

/* D3DCUBEMAP_FACES orders each positive axis before its negative. */
static HRESULT dll_runos_test_addon_wddm_cube(IDirect3DDevice9Ex *device, IDirect3DSurface9 *back)
{
    static const dll_runos_test_addon_wddm_tap faces[] = {
        {{ 1, 0, 0, 0}, 0xff0000}, {{-1, 0, 0, 0}, 0x00ffff},
        {{ 0, 1, 0, 0}, 0x00ff00}, {{ 0,-1, 0, 0}, 0xff00ff},
        {{ 0, 0, 1, 0}, 0x0000ff}, {{ 0, 0,-1, 0}, 0xffff00}
    };
    IDirect3DCubeTexture9 *cube = NULL;
    HRESULT hr;
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_CreateCubeTexture(device, 16, 1,
        D3DUSAGE_DYNAMIC, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &cube, NULL));
    for (UINT i = 0; i < ARRAYSIZE(faces); ++i) {
        D3DCUBEMAP_FACES face = (D3DCUBEMAP_FACES)i;
        D3DLOCKED_RECT map;
        DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DCubeTexture9_LockRect(cube, face, 0, &map, NULL, 0));
        dll_runos_test_addon_wddm_solid(&map, 16, 0xff000000 | faces[i].rgb);
        DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DCubeTexture9_UnlockRect(cube, face, 0));
    }
    hr = dll_runos_test_addon_wddm_sample_xyz(device, back, (IDirect3DBaseTexture9 *)cube, faces, ARRAYSIZE(faces));
done:
    if (cube) IDirect3DCubeTexture9_Release(cube);
    return hr;
}

/* Hold UV fixed and sample each slice center to isolate W addressing. */
static HRESULT dll_runos_test_addon_wddm_volume(IDirect3DDevice9Ex *device, IDirect3DSurface9 *back)
{
    static const dll_runos_test_addon_wddm_tap slices[] = {
        {{0.5f, 0.5f, 0.125f, 0}, 0x112233}, {{0.5f, 0.5f, 0.375f, 0}, 0x445566},
        {{0.5f, 0.5f, 0.625f, 0}, 0x778899}, {{0.5f, 0.5f, 0.875f, 0}, 0xaabbcc}
    };
    IDirect3DVolumeTexture9 *volume = NULL;
    D3DLOCKED_BOX box;
    HRESULT hr;
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_CreateVolumeTexture(device, 16, 16,
        ARRAYSIZE(slices), 1, D3DUSAGE_DYNAMIC, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &volume, NULL));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DVolumeTexture9_LockBox(volume, 0, &box, NULL, 0));
    for (UINT z = 0; z < ARRAYSIZE(slices); ++z) {
        D3DLOCKED_RECT map = {box.RowPitch, (BYTE *)box.pBits + z * box.SlicePitch};
        dll_runos_test_addon_wddm_solid(&map, 16, 0xff000000 | slices[z].rgb);
    }
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DVolumeTexture9_UnlockBox(volume, 0));
    hr = dll_runos_test_addon_wddm_sample_xyz(device, back, (IDirect3DBaseTexture9 *)volume,
        slices, ARRAYSIZE(slices));
done:
    if (volume) IDirect3DVolumeTexture9_Release(volume);
    return hr;
}

/* The 8x8 viewport selects level one, where the sampled column averages
 * columns 8 and 9. Point sampling keeps generation distinct from sampling. */
static HRESULT dll_runos_test_addon_wddm_output(IDirect3DDevice9Ex *device, IDirect3DSurface9 *back,
    IDirect3DTexture9 *texture, IDirect3DSurface9 *source)
{
    static const float white[] = {1, 1, 1, 1};
    const D3DVIEWPORT9 view = {156, 116, 8, 8, 0.f, 1.f};
    const RECT stripe = {9, 0, 10, 16};
    HRESULT hr;
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DTexture9_SetAutoGenFilterType(texture, D3DTEXF_LINEAR));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_ColorFill(device, source, NULL, 0xff404040));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_ColorFill(device, source, &stripe, 0xffd0d0d0));
    IDirect3DTexture9_GenerateMipSubLevels(texture);
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetTexture(device, 0, (IDirect3DBaseTexture9 *)texture));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetViewport(device, &view));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetSamplerState(device, 0, D3DSAMP_MIPFILTER, D3DTEXF_POINT));
    /* Linear 136 encodes to 193.009 in sRGB, well away from a rounding tie. */
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_draw(device, back, white, 0x888888));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetRenderState(device, D3DRS_SRGBWRITEENABLE, TRUE));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_draw(device, back, white, 0xc1c1c1));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetRenderState(device, D3DRS_SRGBWRITEENABLE, FALSE));
    /* A top-level mutation must regenerate the hidden mip without another hint. */
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetTexture(device, 0, NULL));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_ColorFill(device, source, &stripe, 0xff0040c0));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetTexture(device, 0, (IDirect3DBaseTexture9 *)texture));
    hr = dll_runos_test_addon_wddm_draw(device, back, white, 0x204080);
done:
    return hr;
}

/* Present discards the previous contents. Start from blue and combine
 * red 34*120/255 with blue 255*(255-191)/255 on the active driver. */
static HRESULT dll_runos_test_addon_wddm_factor(IDirect3DDevice9Ex *device,
    IDirect3DSurface9 *back, const float *red)
{
    HRESULT hr;
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_Clear(device, 0, NULL, D3DCLEAR_TARGET, 0xff0000ff, 1.f, 0));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetRenderState(device, D3DRS_BLENDFACTOR, 0xff7800bf));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetRenderState(device, D3DRS_SRCBLEND, D3DBLEND_BLENDFACTOR));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetRenderState(device, D3DRS_DESTBLEND, D3DBLEND_INVBLENDFACTOR));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetRenderState(device, D3DRS_ALPHABLENDENABLE, TRUE));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_draw(device, back, red, 0x100040));
    return IDirect3DDevice9Ex_SetRenderState(device, D3DRS_ALPHABLENDENABLE, FALSE);
done:
    return hr;
}

static HRESULT dll_runos_test_addon_wddm_depth_planes(IDirect3DDevice9Ex *device,
    IDirect3DSurface9 *back, const float *red, const float *blue)
{
    HRESULT hr;
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_bias(device, back, red));
    /* The flat strip has clip Z zero, so MinZ selects its window depth.
     * A farther blue strip must fail until the depth-only clear. */
    D3DVIEWPORT9 view;
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_GetViewport(device, &view));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_Clear(device, 0, NULL,
        D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0, 1.f, 0));
    view.MinZ = 0.5f;
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetViewport(device, &view));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_strip(device, red, 0.f, 1.f));
    view.MinZ = 0.75f;
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetViewport(device, &view));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_strip(device, blue, 0.f, 1.f));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_readback(back, 160, 0x220000));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_Clear(device, 0, NULL, D3DCLEAR_ZBUFFER, 0, 1.f, 0));
    return dll_runos_test_addon_wddm_draw(device, back, blue, 0x000088);
done:
    return hr;
}

static HRESULT dll_runos_test_addon_wddm_color_stages(IDirect3DDevice9Ex *device,
    IDirect3DSurface9 *back, const float *red, const float *blue, BOOL desktop)
{
    HRESULT hr;
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_draw(device, back, red, 0x220000));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_draw(device, back, blue, 0x000088));
    if (desktop)
        DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(dll_runos_test_addon_wddm_factor(device, back, red));
    /* Select the texture, then square CURRENT without a second sampler. */
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetPixelShader(device, NULL));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetTextureStageState(device, 0, D3DTSS_COLOROP, D3DTOP_SELECTARG1));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetTextureStageState(device, 1, D3DTSS_COLORARG1, D3DTA_CURRENT));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetTextureStageState(device, 1, D3DTSS_COLOROP, D3DTOP_MODULATE));
    return dll_runos_test_addon_wddm_draw(device, back, blue, 0x052949);
done:
    return hr;
}

static HRESULT dll_runos_test_addon_wddm_render(IDirect3DDevice9Ex *device, dll_runos_test_addon_wddm_probe probe)
{
    /* ps_2_0: dcl_cube or dcl_volume s0, mov r0,c0, texld r1,r0,s0, mov oC0,r1 */
    const BOOL volume = probe == DLL_RUNOS_TEST_ADDON_WDDM_VOLUME;
    const BOOL xyz = volume || probe == DLL_RUNOS_TEST_ADDON_WDDM_CUBE;
    const DWORD xyz_program[] = {
        D3DPS_VERSION(2, 0),
        0x0200001f, 0x80000000u | (volume ? D3DSTT_VOLUME : D3DSTT_CUBE), 0xa00f0800,
        0x02000001, 0x800f0000, 0xa0e40000,
        0x03000042, 0x800f0001, 0x80e40000, 0xa0e40800,
        0x02000001, 0x800f0800, 0x80e40001,
        D3DSIO_END
    };
    static const D3DVERTEXELEMENT9 fields[] = {
        {0, 0, D3DDECLTYPE_FLOAT3, 0, D3DDECLUSAGE_POSITION, 0},
        {0, 12, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 0},
        D3DDECL_END()
    };
    static const float red[] = {1, 0, 0, 1}, blue[] = {0, 0, 1, 1};
    IDirect3DTexture9 *texture = NULL;
    IDirect3DSurface9 *source = NULL, *back = NULL;
    IDirect3DVertexDeclaration9 *layout = NULL;
    IDirect3DVertexShader9 *vertex = NULL;
    IDirect3DPixelShader9 *pixel = NULL;
    HRESULT hr;
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_GetBackBuffer(device, 0, 0, D3DBACKBUFFER_TYPE_MONO, &back));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_CreateVertexDeclaration(device, fields, &layout));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_CreateVertexShader(device, (const DWORD *)dll_runos_test_addon_wddm_vs, &vertex));
    const DWORD *program = xyz ? xyz_program : (const DWORD *)dll_runos_test_addon_wddm_ps;
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_CreatePixelShader(device, program, &pixel));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetVertexDeclaration(device, layout));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetVertexShader(device, vertex));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetPixelShader(device, pixel));
    if (xyz) {
        hr = volume ? dll_runos_test_addon_wddm_volume(device, back)
                    : dll_runos_test_addon_wddm_cube(device, back);
        goto done;
    }
    if (probe == DLL_RUNOS_TEST_ADDON_WDDM_MIP) {
        hr = dll_runos_test_addon_wddm_mip(device, back);
        goto done;
    }
    if (probe == DLL_RUNOS_TEST_ADDON_WDDM_LUMA) {
        hr = dll_runos_test_addon_wddm_sample_texture(device, back, D3DFMT_L8, 0x333333, 0xcccccc);
        goto done;
    }
    if (probe == DLL_RUNOS_TEST_ADDON_WDDM_BC || probe == DLL_RUNOS_TEST_ADDON_WDDM_FORMATS) {
        hr = dll_runos_test_addon_wddm_formats(device, back, probe == DLL_RUNOS_TEST_ADDON_WDDM_FORMATS);
        goto done;
    }
    const BOOL output = probe == DLL_RUNOS_TEST_ADDON_WDDM_OUTPUT;
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_CreateTexture(device, 16, 16, output ? 0 : 1,
        D3DUSAGE_RENDERTARGET | (output ? D3DUSAGE_AUTOGENMIPMAP : 0), D3DFMT_A8R8G8B8,
        D3DPOOL_DEFAULT, &texture, NULL));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DTexture9_GetSurfaceLevel(texture, 0, &source));
    if (output) {
        hr = dll_runos_test_addon_wddm_output(device, back, texture, source);
        goto done;
    }
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_ColorFill(device, source, NULL, 0xff226688));
    DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE(IDirect3DDevice9Ex_SetTexture(device, 0, (IDirect3DBaseTexture9 *)texture));
    if (probe == DLL_RUNOS_TEST_ADDON_WDDM_STENCIL) {
        hr = dll_runos_test_addon_wddm_stencil(device, back, red, blue);
        goto done;
    }
    if (probe == DLL_RUNOS_TEST_ADDON_WDDM_DEPTH)
        hr = dll_runos_test_addon_wddm_depth_planes(device, back, red, blue);
    else
        hr = dll_runos_test_addon_wddm_color_stages(device, back, red, blue,
            probe == DLL_RUNOS_TEST_ADDON_WDDM_DESKTOP);
done:
    if (pixel) IDirect3DPixelShader9_Release(pixel);
    if (vertex) IDirect3DVertexShader9_Release(vertex);
    if (layout) IDirect3DVertexDeclaration9_Release(layout);
    if (source) IDirect3DSurface9_Release(source);
    if (texture) IDirect3DTexture9_Release(texture);
    if (back) IDirect3DSurface9_Release(back);
    return hr;
#undef DLL_RUNOS_TEST_ADDON_WDDM_REQUIRE
}

/* Separate display-mode enumeration from hardware eligibility. No mode change. */
static void dll_runos_test_addon_wddm_modes(IDirect3D9Ex *api, D3DFORMAT format)
{
    D3DDISPLAYMODE first = {0};
    UINT count = IDirect3D9Ex_GetAdapterModeCount(api, D3DADAPTER_DEFAULT, D3DFMT_X8R8G8B8);
    HRESULT hr;
    if (count) {
        hr = IDirect3D9Ex_EnumAdapterModes(api, D3DADAPTER_DEFAULT, D3DFMT_X8R8G8B8, 0, &first);
        dll_runos_test_addon_wddm_report("XRGB modes %u first %08lx %ux%u\n",
            count, (DWORD)hr, first.Width, first.Height);
    } else dll_runos_test_addon_wddm_report("No XRGB modes\n");
    hr = IDirect3D9Ex_CheckDeviceType(api, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL,
        format, D3DFMT_X8R8G8B8, FALSE);
    dll_runos_test_addon_wddm_report("Fullscreen XRGB %08lx\n", (DWORD)hr);
}

static BOOL dll_runos_test_addon_wddm_matches_adapter(const D3DADAPTER_IDENTIFIER9 *id)
{
    dll_runos_test_addon_wddm_report("Driver %s %u.%u.%u.%u\n", id->Driver,
        HIWORD(id->DriverVersion.HighPart), LOWORD(id->DriverVersion.HighPart),
        HIWORD(id->DriverVersion.LowPart), LOWORD(id->DriverVersion.LowPart));
    return id->VendorId == 0x5255 && id->DeviceId == 0x0004 &&
        id->DriverVersion.HighPart == MAKELONG(14, 7) && !lstrcmpiA(id->Driver, "runumd.dll");
}

static BOOL dll_runos_test_addon_wddm_check_adapter(IDirect3D9Ex *api, BOOL output)
{
    D3DADAPTER_IDENTIFIER9 id;
    D3DCAPS9 caps;
    D3DDISPLAYMODE mode = {0};
    LUID luid = {0};
    HRESULT hr = IDirect3D9Ex_GetAdapterIdentifier(api, D3DADAPTER_DEFAULT, 0, &id);
    BOOL ok = SUCCEEDED(hr);
    dll_runos_test_addon_wddm_report("Adapter %08lx", (DWORD)hr);
    if (ok) dll_runos_test_addon_wddm_report(" %04lx:%04lx %s", id.VendorId, id.DeviceId, id.DeviceName);
    dll_runos_test_addon_wddm_report("\n");
    ok = ok && dll_runos_test_addon_wddm_matches_adapter(&id);
    hr = IDirect3D9Ex_GetAdapterLUID(api, D3DADAPTER_DEFAULT, &luid);
    dll_runos_test_addon_wddm_report("9Ex LUID %08lx:%08lx status %08lx\n",
        (DWORD)luid.HighPart, luid.LowPart, (DWORD)hr);
    ok &= SUCCEEDED(hr);
    hr = IDirect3D9Ex_GetAdapterDisplayMode(api, D3DADAPTER_DEFAULT, &mode);
    dll_runos_test_addon_wddm_report("Mode %08lx %ux%u fmt %u\n", (DWORD)hr, mode.Width, mode.Height, mode.Format);
    BOOL have_mode = SUCCEEDED(hr);
    ok &= have_mode;
    hr = IDirect3D9Ex_GetDeviceCaps(api, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, &caps);
    dll_runos_test_addon_wddm_report("GetDeviceCaps %08lx\n", (DWORD)hr);
    if (SUCCEEDED(hr)) {
        const DWORD hardware = D3DDEVCAPS_HWRASTERIZATION | D3DDEVCAPS_HWTRANSFORMANDLIGHT;
        ok &= (caps.DevCaps & hardware) == hardware;
        dll_runos_test_addon_wddm_report("DevCaps %08lx VS %08lx PS %08lx streams %lu\n",
            caps.DevCaps, caps.VertexShaderVersion, caps.PixelShaderVersion, caps.MaxStreams);
    }
    ok &= SUCCEEDED(hr);
    if (output && SUCCEEDED(hr)) ok &= !!(caps.Caps2 & D3DCAPS2_CANAUTOGENMIPMAP);
    if (have_mode) {
        dll_runos_test_addon_wddm_modes(api, mode.Format);
        hr = IDirect3D9Ex_CheckDeviceType(api, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL,
            mode.Format, D3DFMT_X8R8G8B8, TRUE);
        dll_runos_test_addon_wddm_report("Windowed XRGB %08lx\n", (DWORD)hr);
        ok &= SUCCEEDED(hr);
        hr = IDirect3D9Ex_CheckDeviceFormat(api, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL,
            mode.Format, D3DUSAGE_RENDERTARGET, D3DRTYPE_TEXTURE, D3DFMT_A8R8G8B8);
        dll_runos_test_addon_wddm_report("ARGB target %08lx\n", (DWORD)hr);
        ok &= SUCCEEDED(hr);
        if (output) {
            hr = IDirect3D9Ex_CheckDeviceFormat(api, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL,
                mode.Format, D3DUSAGE_RENDERTARGET | D3DUSAGE_AUTOGENMIPMAP, D3DRTYPE_TEXTURE, D3DFMT_A8R8G8B8);
            dll_runos_test_addon_wddm_report("ARGB autogen %08lx\n", (DWORD)hr);
            ok &= hr == S_OK; /* D3DOK_NOAUTOGEN is a successful fallback. */
        }
    }
    return ok;
}

/* Reject an unavailable back buffer, then replace the swap chain.
 * render releases its surface references before ResetEx. */
static HRESULT dll_runos_test_addon_wddm_reset(IDirect3DDevice9Ex *device,
    D3DPRESENT_PARAMETERS *params, BOOL scaled)
{
    IDirect3DSurface9 *surface = NULL;
    D3DSURFACE_DESC desc;
    HRESULT hr = IDirect3DDevice9Ex_GetBackBuffer(device, 0, 1, D3DBACKBUFFER_TYPE_MONO, &surface);
    dll_runos_test_addon_wddm_report("Invalid buffer %08lx\n", (DWORD)hr);
    if (SUCCEEDED(hr)) IDirect3DSurface9_Release(surface);
    if (hr != D3DERR_INVALIDCALL) return E_FAIL;

    params->BackBufferWidth = 384;
    params->BackBufferHeight = 288;
    /* /scaled retains the original 320x240 client across the reset. */
    if (!scaled && !SetWindowPos(params->hDeviceWindow, NULL, 0, 0, 384, 288,
            SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE)) return E_FAIL;
    hr = IDirect3DDevice9Ex_ResetEx(device, params, NULL);
    dll_runos_test_addon_wddm_report("ResetEx %08lx\n", (DWORD)hr);
    if (hr != S_OK) return hr;
    hr = IDirect3DDevice9Ex_GetBackBuffer(device, 0, 0, D3DBACKBUFFER_TYPE_MONO, &surface);
    if (FAILED(hr)) return hr;
    hr = IDirect3DSurface9_GetDesc(surface, &desc);
    IDirect3DSurface9_Release(surface);
    if (FAILED(hr)) return hr;
    dll_runos_test_addon_wddm_report("Reset size %ux%u\n", desc.Width, desc.Height);
    if (desc.Width != 384 || desc.Height != 288) return E_FAIL;
    return dll_runos_test_addon_wddm_render(device, DLL_RUNOS_TEST_ADDON_WDDM_RESET);
}

/* Order the draw before resetting its swap chain. Flush requests progress,
 * but only a completed event proves the queue passed the marker. */
static HRESULT dll_runos_test_addon_wddm_fence(IDirect3DDevice9Ex *device)
{
    IDirect3DQuery9 *query;
    BOOL complete = FALSE;
    HRESULT hr = IDirect3DDevice9Ex_CreateQuery(device, D3DQUERYTYPE_EVENT, &query);
    if (FAILED(hr)) return hr;
    hr = IDirect3DQuery9_Issue(query, D3DISSUE_END);
    if (hr == S_OK) {
        const ULONGLONG deadline = GetTickCount64() + 30000;
        do {
            hr = IDirect3DQuery9_GetData(query, &complete, sizeof(complete), D3DGETDATA_FLUSH);
            if (hr != S_FALSE) break;
            Sleep(1);
        } while (GetTickCount64() < deadline);
    }
    ULONG refs = IDirect3DQuery9_Release(query);
    dll_runos_test_addon_wddm_report("Event %08lx complete %d refs %lu\n", (DWORD)hr, complete, refs);
    if (hr == S_FALSE) return HRESULT_FROM_WIN32(ERROR_TIMEOUT);
    if (FAILED(hr)) return hr;
    return complete && !refs ? S_OK : E_FAIL;
}

/* Read the visible desktop through 9Ex without acquiring exclusive ownership. */
static HRESULT dll_runos_test_addon_wddm_front(IDirect3DDevice9Ex *device, HWND window)
{
    D3DDISPLAYMODEEX mode = {0};
    IDirect3DSurface9 *copy;
    POINT point = {160, 120};
    HRESULT hr = IDirect3DDevice9Ex_CheckDeviceState(device, window);
    if (hr != S_OK) return hr;
    mode.Size = sizeof(mode);
    hr = IDirect3DDevice9Ex_GetDisplayModeEx(device, 0, &mode, NULL);
    if (FAILED(hr)) return hr;
    if (!ClientToScreen(window, &point) || (UINT)point.x >= mode.Width || (UINT)point.y >= mode.Height)
        return E_FAIL;
    hr = IDirect3DDevice9Ex_CreateOffscreenPlainSurface(device, mode.Width, mode.Height,
        D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &copy, NULL);
    if (FAILED(hr)) return hr;
    hr = IDirect3DDevice9Ex_GetFrontBufferData(device, 0, copy);
    dll_runos_test_addon_wddm_report("Front %ux%u at %ld,%ld hr %08lx\n",
        mode.Width, mode.Height, point.x, point.y, (DWORD)hr);
    if (hr == S_OK) hr = dll_runos_test_addon_wddm_pixel(copy, point.x, point.y, 0x052949);
    IDirect3DSurface9_Release(copy);
    return hr;
}

/* Observe the composed desktop, without drawing into the flip HWND. */
static BOOL dll_runos_test_addon_wddm_visible(HWND window, D3DCOLOR color)
{
    POINT center = {160, 120};
    COLORREF expected = RGB(color >> 16, color >> 8, color);
    if (!ClientToScreen(window, &center)) return FALSE;
    HDC dc = GetDC(NULL);
    if (!dc) return FALSE;
    COLORREF pixel;
    MSG msg;
    ULONGLONG start = GetTickCount64();
    do {
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
            DispatchMessage(&msg);
        pixel = GetPixel(dc, center.x, center.y);
        if (pixel == expected) break;
        MsgWaitForMultipleObjects(0, NULL, FALSE, 16, QS_ALLINPUT);
    } while (GetTickCount64() - start < 3000);
    ReleaseDC(NULL, dc);
    BOOL composed = FALSE;
    HRESULT hr = DwmIsCompositionEnabled(&composed);
    dll_runos_test_addon_wddm_report("FlipEx BGR %06lx expected %06lx DWM %d\n", pixel, expected, composed);
    return hr == S_OK && composed && pixel == expected;
}

static HRESULT dll_runos_test_addon_wddm_flip_chain(IDirect3DDevice9Ex *device, HWND window)
{
    IDirect3DSwapChain9 *chain;
    D3DPRESENT_PARAMETERS params;
    IDirect3DSurface9 *buffer;
    D3DSURFACE_DESC desc;
    HRESULT hr = IDirect3DDevice9Ex_GetSwapChain(device, 0, &chain);
    if (FAILED(hr)) return hr;
    hr = IDirect3DSwapChain9_GetPresentParameters(chain, &params);
    if (SUCCEEDED(hr)) hr = IDirect3DSwapChain9_GetBackBuffer(chain, 0, D3DBACKBUFFER_TYPE_MONO, &buffer);
    IDirect3DSwapChain9_Release(chain);
    if (FAILED(hr)) return hr;
    hr = IDirect3DSurface9_GetDesc(buffer, &desc);
    IDirect3DSurface9_Release(buffer);
    if (FAILED(hr)) return hr;
    hr = IDirect3DDevice9Ex_CheckDeviceState(device, window);
    dll_runos_test_addon_wddm_report("FlipEx effect %u count %u flags %lx %ux%u fmt %u state %08lx\n",
        params.SwapEffect, params.BackBufferCount, params.Flags, desc.Width, desc.Height, desc.Format, (DWORD)hr);
    if (params.SwapEffect != D3DSWAPEFFECT_FLIPEX || params.hDeviceWindow != window ||
        !params.Windowed || (params.Flags & D3DPRESENTFLAG_LOCKABLE_BACKBUFFER) ||
        desc.Width != 320 || desc.Height != 240 || desc.Format != D3DFMT_X8R8G8B8) return E_FAIL;
    return hr;
}

static HRESULT dll_runos_test_addon_wddm_exercise(IDirect3DDevice9Ex *device,
    D3DPRESENT_PARAMETERS *params, dll_runos_test_addon_wddm_probe probe, HANDLE *tokens)
{
    if (probe == DLL_RUNOS_TEST_ADDON_WDDM_SCALED) {
        HRESULT result = dll_runos_test_addon_wddm_convert(device);
        if (FAILED(result)) return result;
    }
    if (probe == DLL_RUNOS_TEST_ADDON_WDDM_FLIPEX) {
        HRESULT state = dll_runos_test_addon_wddm_flip_chain(device, params->hDeviceWindow);
        if (state != S_OK) return state;
    }
    if (!params->Windowed || probe == DLL_RUNOS_TEST_ADDON_WDDM_FLIPEX) {
        const D3DCOLOR colors[] = {0xff226688, 0xff884422};
        for (UINT i = 0; i < ARRAYSIZE(colors); ++i) {
            HRESULT result = IDirect3DDevice9Ex_Clear(device, 0, NULL, D3DCLEAR_TARGET, colors[i], 1.0f, 0);
            dll_runos_test_addon_wddm_report("Clear %u %08lx\n", i, (DWORD)result);
            if (FAILED(result)) return result;
            result = IDirect3DDevice9Ex_PresentEx(device, NULL, NULL, NULL, NULL, 0);
            dll_runos_test_addon_wddm_report("PresentEx %u %08lx\n", i, (DWORD)result);
            if (result != S_OK) return result;
            if (params->Windowed && !dll_runos_test_addon_wddm_visible(params->hDeviceWindow, colors[i]))
                return E_FAIL;
        }
        return dll_runos_test_addon_wddm_fence(device);
    }
    if (probe == DLL_RUNOS_TEST_ADDON_WDDM_SHARED_TARGET) {
        IDirect3DSurface9 *surface = NULL;
        HANDLE shared = NULL;
        HRESULT hr = IDirect3DDevice9Ex_CreateRenderTargetEx(device, 16, 16, D3DFMT_A8R8G8B8,
            D3DMULTISAMPLE_NONE, 0, FALSE, &surface, &shared, 0);
        dll_runos_test_addon_wddm_report("Shared target %08lx token %u\n", (DWORD)hr, !!shared);
        if (FAILED(hr)) return hr;
        ULONG refs = IDirect3DSurface9_Release(surface);
        return shared && !refs ? S_OK : E_FAIL;
    }
    if (probe == DLL_RUNOS_TEST_ADDON_WDDM_SHARE)
        return dll_runos_test_addon_wddm_exchange(device, tokens);
    HRESULT hr = dll_runos_test_addon_wddm_render(device, probe);
    if (hr != S_OK || probe == DLL_RUNOS_TEST_ADDON_WDDM_DESKTOP) return hr;
    hr = dll_runos_test_addon_wddm_fence(device);
    if (hr == S_OK && probe == DLL_RUNOS_TEST_ADDON_WDDM_FRONT)
        return dll_runos_test_addon_wddm_front(device, params->hDeviceWindow);
    if (hr != S_OK || (probe != DLL_RUNOS_TEST_ADDON_WDDM_RESET &&
        probe != DLL_RUNOS_TEST_ADDON_WDDM_SCALED)) return hr;
    return dll_runos_test_addon_wddm_reset(device, params, probe == DLL_RUNOS_TEST_ADDON_WDDM_SCALED);
}

static HRESULT dll_runos_test_addon_wddm_fullscreen(IDirect3D9Ex *api,
    D3DPRESENT_PARAMETERS *params, D3DDISPLAYMODEEX *mode, BOOL flip)
{
    mode->Size = sizeof(*mode);
    HRESULT hr = IDirect3D9Ex_GetAdapterDisplayModeEx(api, 0, mode, NULL);
    if (FAILED(hr)) return hr;
    hr = IDirect3D9Ex_CheckDeviceType(api, 0, D3DDEVTYPE_HAL, mode->Format, D3DFMT_X8R8G8B8, FALSE);
    dll_runos_test_addon_wddm_report("Exclusive %ux%u Hz %u scan %u type %08lx\n",
        mode->Width, mode->Height, mode->RefreshRate, mode->ScanLineOrdering, (DWORD)hr);
    if (FAILED(hr)) return hr;
    D3DDISPLAYMODEFILTER filter = {sizeof(filter), mode->Format, D3DSCANLINEORDERING_UNKNOWN};
    UINT count = IDirect3D9Ex_GetAdapterModeCountEx(api, 0, &filter);
    for (UINT i = 0; i < count; ++i) {
        D3DDISPLAYMODEEX entry = {0};
        entry.Size = sizeof(entry);
        hr = IDirect3D9Ex_EnumAdapterModesEx(api, 0, &filter, i, &entry);
        if (FAILED(hr)) return hr;
        if (entry.Width == mode->Width && entry.Height == mode->Height)
            dll_runos_test_addon_wddm_report("Exclusive entry %u fmt %u Hz %u scan %u\n",
                i, entry.Format, entry.RefreshRate, entry.ScanLineOrdering);
    }
    params->Windowed = FALSE;
    params->Flags = 0;
    params->SwapEffect = flip ? D3DSWAPEFFECT_FLIP : D3DSWAPEFFECT_DISCARD;
    params->BackBufferCount = 1;
    params->BackBufferWidth = mode->Width;
    params->BackBufferHeight = mode->Height;
    params->FullScreen_RefreshRateInHz = mode->RefreshRate;
    params->PresentationInterval = D3DPRESENT_INTERVAL_ONE;
    return S_OK;
}

/* /hal isolates device creation from readback requirements and DWM. */
static BOOL dll_runos_test_addon_wddm_hardware(HWND window, dll_runos_test_addon_wddm_probe probe, HANDLE *tokens)
{
    IDirect3D9Ex *api;
    IDirect3DDevice9Ex *device;
    D3DPRESENT_PARAMETERS params = {0};
    D3DCAPS9 caps = {0};
    HRESULT hr = Direct3DCreate9Ex(D3D_SDK_VERSION, &api);
    BOOL ok;
    dll_runos_test_addon_wddm_report("Direct3DCreate9Ex %08lx caps %u params %u\n",
        (DWORD)hr, (UINT)sizeof(caps), (UINT)sizeof(params));
    if (FAILED(hr)) return FALSE;
    dll_runos_test_addon_wddm_report("Adapters %u\n", IDirect3D9Ex_GetAdapterCount(api));
    ok = dll_runos_test_addon_wddm_check_adapter(api, probe == DLL_RUNOS_TEST_ADDON_WDDM_OUTPUT);
    D3DDISPLAYMODEEX mode = {0};
    if (probe == DLL_RUNOS_TEST_ADDON_WDDM_SCALED) {
        hr = IDirect3D9Ex_CheckDeviceFormatConversion(api, 0, D3DDEVTYPE_HAL,
            D3DFMT_X8R8G8B8, D3DFMT_A8R8G8B8);
        dll_runos_test_addon_wddm_report("XRGB to ARGB %08lx\n", (DWORD)hr);
        ok &= hr == S_OK;
        hr = IDirect3D9Ex_CheckDeviceFormatConversion(api, 0, D3DDEVTYPE_HAL,
            D3DFMT_A8R8G8B8, D3DFMT_X8R8G8B8);
        dll_runos_test_addon_wddm_report("ARGB to XRGB %08lx\n", (DWORD)hr);
        ok &= hr == S_OK;
    }
    params.Windowed = TRUE;
    params.BackBufferWidth = 320;
    params.BackBufferHeight = 240;
    params.BackBufferFormat = D3DFMT_X8R8G8B8;
    if (probe == DLL_RUNOS_TEST_ADDON_WDDM_DEPTH || probe == DLL_RUNOS_TEST_ADDON_WDDM_STENCIL) {
        params.EnableAutoDepthStencil = TRUE;
        params.AutoDepthStencilFormat = probe == DLL_RUNOS_TEST_ADDON_WDDM_STENCIL ? D3DFMT_D24S8 : D3DFMT_D16;
    }
    params.SwapEffect = D3DSWAPEFFECT_DISCARD;
    if (probe == DLL_RUNOS_TEST_ADDON_WDDM_FLIPEX) {
        params.SwapEffect = D3DSWAPEFFECT_FLIPEX;
        params.BackBufferCount = 2;
        params.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
    } else if (probe != DLL_RUNOS_TEST_ADDON_WDDM_HAL) params.Flags = D3DPRESENTFLAG_LOCKABLE_BACKBUFFER;
    params.hDeviceWindow = window;
    if (probe == DLL_RUNOS_TEST_ADDON_WDDM_FLIP || probe == DLL_RUNOS_TEST_ADDON_WDDM_DISCARD) {
        hr = dll_runos_test_addon_wddm_fullscreen(api, &params, &mode, probe == DLL_RUNOS_TEST_ADDON_WDDM_FLIP);
        if (FAILED(hr)) {
            IDirect3D9Ex_Release(api);
            return FALSE;
        }
    }
    hr = IDirect3D9Ex_CreateDeviceEx(api, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL,
        window, D3DCREATE_HARDWARE_VERTEXPROCESSING, &params, params.Windowed ? NULL : &mode, &device);
    dll_runos_test_addon_wddm_report("D3D9Ex HAL %08lx%s\n", (DWORD)hr,
        hr == D3DERR_NOTAVAILABLE ? " NOTAVAILABLE" : hr == D3DERR_INVALIDCALL ? " INVALIDCALL" : "");
    if (SUCCEEDED(hr)) {
        hr = IDirect3DDevice9Ex_GetDeviceCaps(device, &caps);
        dll_runos_test_addon_wddm_report("Device caps %08lx Caps2 %08lx intervals %08lx\n",
            (DWORD)hr, caps.Caps2, caps.PresentationIntervals);
        if (SUCCEEDED(hr) && probe == DLL_RUNOS_TEST_ADDON_WDDM_HAL) {
            D3DRASTER_STATUS raster = {0};
            hr = IDirect3DDevice9Ex_GetRasterStatus(device, 0, &raster);
            dll_runos_test_addon_wddm_report("Raster %08lx caps %08lx blank %u line %u\n",
                (DWORD)hr, caps.Caps, raster.InVBlank, raster.ScanLine);
        }
        if (SUCCEEDED(hr) && probe == DLL_RUNOS_TEST_ADDON_WDDM_RESET_FLIP) {
            hr = dll_runos_test_addon_wddm_fullscreen(api, &params, &mode, TRUE);
            if (SUCCEEDED(hr)) {
                hr = IDirect3DDevice9Ex_ResetEx(device, &params, &mode);
                dll_runos_test_addon_wddm_report("Exclusive ResetEx %08lx\n", (DWORD)hr);
            }
        }
        if (probe != DLL_RUNOS_TEST_ADDON_WDDM_HAL && SUCCEEDED(hr))
            hr = dll_runos_test_addon_wddm_exercise(device, &params, probe, tokens);
        ULONG refs = IDirect3DDevice9Ex_Release(device);
        dll_runos_test_addon_wddm_report("Device result %08lx refs %lu\n", (DWORD)hr, refs);
        ok &= refs == 0;
    }
    IDirect3D9Ex_Release(api);
    dll_runos_test_addon_wddm_report("API released\n");
    if (!ok || hr != S_OK) return FALSE;
    if (probe == DLL_RUNOS_TEST_ADDON_WDDM_HAL) return TRUE;
    dll_runos_test_addon_wddm_report("VS %08lx PS %08lx\n", caps.VertexShaderVersion, caps.PixelShaderVersion);
    return caps.PixelShaderVersion >= D3DPS_VERSION(2, 0) &&
        caps.VertexShaderVersion >= D3DVS_VERSION(2, 0);
}

/* Sample the compositor around the live thumbnail and glass changes.
 * These desktop-wide counters are not a per-window frame rate. */
static BOOL dll_runos_test_addon_wddm_composition(void)
{
    DWM_TIMING_INFO before = {.cbSize = sizeof(before)}, after = {.cbSize = sizeof(after)};
    if (FAILED(DwmGetCompositionTimingInfo(NULL, &before))) return FALSE;
    BOOL visible = dll_runos_test_addon_wddm_glass();
    if (FAILED(DwmGetCompositionTimingInfo(NULL, &after))) return FALSE;
    dll_runos_test_addon_wddm_report("DWM submitted %lu -> %lu confirmed %lu -> %lu\n",
        (DWORD)before.cFrameSubmitted, (DWORD)after.cFrameSubmitted,
        (DWORD)before.cFrameConfirmed, (DWORD)after.cFrameConfirmed);
    return visible && after.cFrameSubmitted > before.cFrameSubmitted &&
        after.cFrameConfirmed > before.cFrameConfirmed;
}

/* Only /recover temporarily disables desktop composition.
 * A notification and a matching query are both required on each edge. */
static LRESULT CALLBACK dll_runos_test_addon_wddm_changed(HWND window, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_DWMCOMPOSITIONCHANGED) SetWindowLongPtrW(window, GWLP_USERDATA, TRUE);
    return DefWindowProcW(window, msg, wp, lp);
}

static BOOL dll_runos_test_addon_wddm_transition(HWND window, BOOL enable)
{
    BOOL active = FALSE;
    MSG msg;
    const DWORD start = GetTickCount();
    const DWORD timeout = 30000;
    SetWindowLongPtrW(window, GWLP_USERDATA, FALSE);
    HRESULT hr = DwmEnableComposition(enable ? DWM_EC_ENABLECOMPOSITION : DWM_EC_DISABLECOMPOSITION);
    if (FAILED(hr)) return FALSE;
    for (;;) {
        if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);
        DWORD elapsed = GetTickCount() - start;
        if (GetWindowLongPtrW(window, GWLP_USERDATA)) break;
        if (elapsed >= timeout || MsgWaitForMultipleObjectsEx(0, NULL, timeout - elapsed,
            QS_ALLINPUT, MWMO_INPUTAVAILABLE) != WAIT_OBJECT_0) return FALSE;
    }
    hr = DwmIsCompositionEnabled(&active);
    dll_runos_test_addon_wddm_report("Composition message %lu ms state %d hr %08lx\n",
        GetTickCount() - start, active, (DWORD)hr);
    return SUCCEEDED(hr) && active == enable;
}

static BOOL dll_runos_test_addon_wddm_recover(void)
{
    BOOL active = FALSE;
    WNDCLASSW cls = {.lpfnWndProc = dll_runos_test_addon_wddm_changed,
        .hInstance = GetModuleHandleW(NULL), .lpszClassName = L"RunGlassRecovery"};
    if (FAILED(DwmIsCompositionEnabled(&active)) || !active || !RegisterClassW(&cls)) return FALSE;
    HWND window = CreateWindowW(cls.lpszClassName, L"", WS_POPUP, 0, 0, 0, 0, NULL, NULL, cls.hInstance, NULL);
    if (!window) return FALSE;
    BOOL off = dll_runos_test_addon_wddm_transition(window, FALSE);
    BOOL on = dll_runos_test_addon_wddm_transition(window, TRUE);
    return DestroyWindow(window) && off && on;
}

static BOOL dll_runos_test_addon_wddm_desktop(HWND back)
{
    BOOL enabled = FALSE, opaque = TRUE, visible;
    DWORD color = 0;
    DEVMODEW info = {.dmSize = sizeof(info)};
    for (DWORD i = 0; EnumDisplaySettingsW(NULL, i, &info); ++i)
        if (info.dmBitsPerPel == 32) dll_runos_test_addon_wddm_report("Available %lux%lu %lu Hz\n",
            info.dmPelsWidth, info.dmPelsHeight, info.dmDisplayFrequency);
    BOOL hal = dll_runos_test_addon_wddm_hardware(back, DLL_RUNOS_TEST_ADDON_WDDM_DESKTOP, NULL);
    ShowWindow(back, SW_HIDE);
    visible = SUCCEEDED(DwmIsCompositionEnabled(&enabled)) && enabled &&
        SUCCEEDED(DwmGetColorizationColor(&color, &opaque)) && !opaque && dll_runos_test_addon_wddm_composition();

    dll_runos_test_addon_wddm_report("DWM %d opaque %d color %08lx visible %d\n", enabled, opaque, color, visible);
    return hal && visible;
}

/* Verify the installed UMD through both runtimes before device creation. */
static BOOL dll_runos_test_addon_wddm_identity(IDirect3D9 *api)
{
    D3DADAPTER_IDENTIFIER9 id;
    D3DCAPS9 caps;
    HRESULT hr = IDirect3D9_GetAdapterIdentifier(api, D3DADAPTER_DEFAULT, 0, &id);
    if (FAILED(hr)) return FALSE;
    hr = IDirect3D9_GetDeviceCaps(api, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, &caps);
    if (FAILED(hr)) return FALSE;
    dll_runos_test_addon_wddm_report("HAL PS %08lx Caps2 %08lx\n", caps.PixelShaderVersion, caps.Caps2);
    return dll_runos_test_addon_wddm_matches_adapter(&id) &&
        caps.PixelShaderVersion >= D3DPS_VERSION(2, 0);
}

static BOOL dll_runos_test_addon_wddm_enumerate(void)
{
    IDirect3D9 *legacy = Direct3DCreate9(D3D_SDK_VERSION);
    IDirect3D9Ex *api;
    BOOL ok = legacy && dll_runos_test_addon_wddm_identity(legacy);
    if (legacy) IDirect3D9_Release(legacy);
    HRESULT hr = Direct3DCreate9Ex(D3D_SDK_VERSION, &api);
    UINT count;
    dll_runos_test_addon_wddm_report("Direct3DCreate9Ex %08lx\n", (DWORD)hr);
    if (FAILED(hr)) return FALSE;
    count = IDirect3D9Ex_GetAdapterCount(api);
    dll_runos_test_addon_wddm_report("Adapters %u\n", count);
    ok &= dll_runos_test_addon_wddm_identity((IDirect3D9 *)api);
    IDirect3D9Ex_Release(api);
    dll_runos_test_addon_wddm_report("API released\n");
    return ok && count == 1;
}

/* GDI can report success without changing the ramp. Check every entry. */
static BOOL dll_runos_test_addon_wddm_ramp(HDC dc, WORD expected[3][256])
{
    WORD actual[3][256];
    if (!SetDeviceGammaRamp(dc, expected) || !GetDeviceGammaRamp(dc, actual)) return FALSE;
    for (UINT c = 0; c < 3; ++c)
        for (UINT i = 0; i < 256; ++i)
            if (actual[c][i] != expected[c][i]) {
                dll_runos_test_addon_wddm_report("Gamma channel %u index %u got %04x expected %04x\n",
                    c, i, actual[c][i], expected[c][i]);
                return FALSE;
            }
    return TRUE;
}

/* This operation affects the interactive display. Only exercise the
 * single RunOS guest adapter, independently of exclusive mode creation. */
static BOOL dll_runos_test_addon_wddm_gamma(void)
{
    IDirect3D9 *api = Direct3DCreate9(D3D_SDK_VERSION);
    D3DADAPTER_IDENTIFIER9 id;
    D3DCAPS9 caps;
    if (!api) return FALSE;
    BOOL guest = IDirect3D9_GetAdapterCount(api) == 1 &&
        SUCCEEDED(IDirect3D9_GetAdapterIdentifier(api, D3DADAPTER_DEFAULT, 0, &id)) &&
        dll_runos_test_addon_wddm_matches_adapter(&id);
    HRESULT hr = IDirect3D9_GetDeviceCaps(api, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, &caps);
    IDirect3D9_Release(api);
    if (!guest || FAILED(hr)) return FALSE;
    BOOL full = !!(caps.Caps2 & D3DCAPS2_FULLSCREENGAMMA);
    dll_runos_test_addon_wddm_report("Gamma Caps2 %08lx fullscreen %d\n", caps.Caps2, full);

    static WORD original[3][256], trial[3][256];
    HDC dc = GetDC(NULL);
    if (!dc) return FALSE;
    BOOL saved = GetDeviceGammaRamp(dc, original), applied = FALSE, restored = FALSE;
    if (saved) {
        /* Fix black and white. Bend each curve by at most 2.4 percent of
         * full scale, moving red away from the saved midpoint. */
        int red = original[0][128] > 0x8080 ? -8 : 8;
        for (int i = 0; i < 256; ++i) {
            int level = i * 257, weight = i < 128 ? i : 255 - i;
            trial[0][i] = (WORD)(level + red * weight);
            trial[1][i] = (WORD)(level - 4 * weight);
            trial[2][i] = (WORD)(level + 12 * weight);
        }
        applied = dll_runos_test_addon_wddm_ramp(dc, trial);
        restored = dll_runos_test_addon_wddm_ramp(dc, original);
    }
    ReleaseDC(NULL, dc);
    dll_runos_test_addon_wddm_report("Gamma saved %d applied %d restored %d\n", saved, applied, restored);
    return full && applied && restored;
}

/* Report what the guest runtime exposes after a failed hardware request.
 * The probe never opens a second graphics API before the 9_1 call. */
static void dll_runos_test_addon_wddm_runtime_caps(void)
{
    IDirect3D9Ex *api = NULL;
    D3DCAPS9 c;
    if (FAILED(Direct3DCreate9Ex(D3D_SDK_VERSION, &api))) return;
    if (SUCCEEDED(IDirect3D9Ex_GetDeviceCaps(api, 0, D3DDEVTYPE_HAL, &c))) {
        dll_runos_test_addon_wddm_report("Tex %08lx filter %08lx addr %08lx op %08lx\n",
            c.TextureCaps, c.TextureFilterCaps, c.TextureAddressCaps, c.TextureOpCaps);
        dll_runos_test_addon_wddm_report("Max %lux%lux%lu aniso %lu stages %lu textures %lu decl %08lx\n",
            c.MaxTextureWidth, c.MaxTextureHeight, c.MaxVolumeExtent, c.MaxAnisotropy,
            c.MaxTextureBlendStages, c.MaxSimultaneousTextures, c.DeclTypes);
        dll_runos_test_addon_wddm_report("Blend %08lx/%08lx shade %08lx misc %08lx\n",
            c.SrcBlendCaps, c.DestBlendCaps, c.ShadeCaps, c.PrimitiveMiscCaps);
        dll_runos_test_addon_wddm_report("Raster %08lx stretch %08lx stencil %08lx z %08lx\n",
            c.RasterCaps, c.StretchRectFilterCaps, c.StencilCaps, c.ZCmpCaps);
        dll_runos_test_addon_wddm_report("Prims %lu index %lu repeat %lu targets %lu\n",
            c.MaxPrimitiveCount, c.MaxVertexIndex, c.MaxTextureRepeat, c.NumSimultaneousRTs);
    }
    IDirect3D9Ex_Release(api);
}

/* Exercise the Win7 compositor's feature level independently of 9Ex.
 * Release every back-buffer reference before changing ownership. */
static HRESULT dll_runos_test_addon_wddm_dxgi_frame(ID3D10Device1 *device, IDXGISwapChain *chain,
    const FLOAT color[4])
{
    ID3D10Texture2D *buffer;
    ID3D10RenderTargetView *target;
    HRESULT hr = IDXGISwapChain_GetBuffer(chain, 0, &IID_ID3D10Texture2D, (void **)&buffer);
    if (FAILED(hr)) return hr;
    hr = ID3D10Device1_CreateRenderTargetView(device, (ID3D10Resource *)buffer, NULL, &target);
    ID3D10Texture2D_Release(buffer);
    if (FAILED(hr)) return hr;
    ID3D10Device1_ClearRenderTargetView(device, target, color);
    ID3D10RenderTargetView_Release(target);
    return IDXGISwapChain_Present(chain, 1, 0);
}

/* Windowed blits have no DXGI frame statistics. Once exclusive, wait
 * for the submitted page, not just the next refresh after Present. */
static HRESULT dll_runos_test_addon_wddm_dxgi_confirm(IDXGISwapChain *chain, IDXGIOutput *output, UINT *previous)
{
    UINT submitted;
    HRESULT hr = IDXGISwapChain_GetLastPresentCount(chain, &submitted);
    if (FAILED(hr)) return hr;
    if (submitted == *previous) return E_FAIL;
    ULONGLONG start = GetTickCount64();
    do {
        DXGI_FRAME_STATISTICS stats;
        hr = IDXGIOutput_WaitForVBlank(output);
        if (FAILED(hr)) return hr;
        hr = IDXGISwapChain_GetFrameStatistics(chain, &stats);
        if (hr == DXGI_ERROR_FRAME_STATISTICS_DISJOINT) continue;
        if (FAILED(hr)) return hr;
        if (stats.PresentCount == submitted) {
            *previous = submitted;
            dll_runos_test_addon_wddm_report("DXGI confirmed %u refresh %u\n", submitted, stats.PresentRefreshCount);
            return S_OK;
        }
    } while (GetTickCount64() - start < 3000);
    return HRESULT_FROM_WIN32(ERROR_TIMEOUT);
}

static HRESULT dll_runos_test_addon_wddm_dxgi_pages(ID3D10Device1 *device, IDXGISwapChain *chain)
{
    static const FLOAT colors[][4] = {
        {0x22 / 255.f, 0x66 / 255.f, 0x88 / 255.f, 1.f},
        {0x88 / 255.f, 0x44 / 255.f, 0x22 / 255.f, 1.f}
    };
    UINT previous = 0;
    IDXGIOutput *output;
    HRESULT hr = IDXGISwapChain_GetContainingOutput(chain, &output);
    if (FAILED(hr)) return hr;
    for (UINT i = 0; i < ARRAYSIZE(colors); ++i) {
        hr = dll_runos_test_addon_wddm_dxgi_frame(device, chain, colors[i]);
        if (hr == S_OK) hr = dll_runos_test_addon_wddm_dxgi_confirm(chain, output, &previous);
        if (hr != S_OK) break;
    }
    IDXGIOutput_Release(output);
    return hr;
}

static BOOL dll_runos_test_addon_wddm_dxgi_mode(IDXGISwapChain *chain, BOOL exclusive)
{
    BOOL actual = !exclusive;
    HRESULT hr = IDXGISwapChain_SetFullscreenState(chain, exclusive, NULL);
    if (hr == S_OK) hr = IDXGISwapChain_GetFullscreenState(chain, &actual, NULL);
    dll_runos_test_addon_wddm_report("DXGI exclusive %d actual %d status %08lx\n", exclusive, actual, (DWORD)hr);
    return hr == S_OK && actual == exclusive;
}

static BOOL dll_runos_test_addon_wddm_dxgi(ID3D10Device1 *device, IDXGISwapChain *chain,
    const DXGI_MODE_DESC *mode)
{
    const FLOAT window[4] = {0.2f, 0.5f, 0.7f, 1.0f};
    HRESULT hr = dll_runos_test_addon_wddm_dxgi_frame(device, chain, window);
    dll_runos_test_addon_wddm_report("DXGI window %08lx\n", (DWORD)hr);
    if (hr != S_OK) return FALSE;
    BOOL entered = dll_runos_test_addon_wddm_dxgi_mode(chain, TRUE);
    if (entered) {
        hr = IDXGISwapChain_ResizeBuffers(chain, 1, mode->Width, mode->Height, mode->Format, 0);
        dll_runos_test_addon_wddm_report("DXGI resize %08lx\n", (DWORD)hr);
        if (hr == S_OK) {
            hr = dll_runos_test_addon_wddm_dxgi_pages(device, chain);
            dll_runos_test_addon_wddm_report("DXGI present %08lx\n", (DWORD)hr);
        }
    }
    BOOL restored = dll_runos_test_addon_wddm_dxgi_mode(chain, FALSE);
    return entered && restored && hr == S_OK;
}

static HRESULT dll_runos_test_addon_wddm_swap_chain(HMODULE runtime, HWND window, ID3D10Device1 **device)
{
    union {
        FARPROC entry;
        HRESULT (WINAPI *create)(IDXGIAdapter *, D3D10_DRIVER_TYPE, HMODULE, UINT,
            D3D10_FEATURE_LEVEL1, UINT, DXGI_SWAP_CHAIN_DESC *, IDXGISwapChain **, ID3D10Device1 **);
    } api;
    api.entry = GetProcAddress(runtime, "D3D10CreateDeviceAndSwapChain1");
    if (!api.entry) return E_NOINTERFACE;
    IDXGISwapChain *chain;
    DXGI_SWAP_CHAIN_DESC desc = {0};
    desc.BufferDesc.Width = GetSystemMetrics(SM_CXSCREEN);
    desc.BufferDesc.Height = GetSystemMetrics(SM_CYSCREEN);
    desc.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.BufferCount = 1;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.Windowed = TRUE;
    desc.OutputWindow = window;
    desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    HRESULT hr = api.create(NULL, D3D10_DRIVER_TYPE_HARDWARE, NULL, 0,
        D3D10_FEATURE_LEVEL_9_1, D3D10_1_SDK_VERSION, &desc, &chain, device);
    if (FAILED(hr)) return hr;
    BOOL ok = dll_runos_test_addon_wddm_dxgi(*device, chain, &desc.BufferDesc);
    ULONG refs = IDXGISwapChain_Release(chain);
    return ok && !refs ? S_OK : E_FAIL;
}

/* Probe the Win7 desktop API independently of the 9Ex checks.
 * Late binding keeps the Vista probe usable without the platform update. */
static BOOL dll_runos_test_addon_wddm_level9(HWND window)
{
    HMODULE runtime = LoadLibraryW(L"d3d10_1.dll");
    if (!runtime) return FALSE;
    union {
        FARPROC entry;
        HRESULT (WINAPI *create)(IDXGIAdapter *, D3D10_DRIVER_TYPE, HMODULE, UINT,
            D3D10_FEATURE_LEVEL1, UINT, ID3D10Device1 **);
    } api;
    api.entry = GetProcAddress(runtime, "D3D10CreateDevice1");
    ID3D10Device1 *device = NULL;
    HRESULT hr = window ? dll_runos_test_addon_wddm_swap_chain(runtime, window, &device) :
        api.entry ? api.create(NULL, D3D10_DRIVER_TYPE_HARDWARE, NULL, 0,
        D3D10_FEATURE_LEVEL_9_1, D3D10_1_SDK_VERSION, &device) : E_NOINTERFACE;
    dll_runos_test_addon_wddm_report("D3D10.1 hardware 9_1 %08lx level9 loaded %u\n",
        (DWORD)hr, GetModuleHandleW(L"d3d10level9.dll") != NULL);
    BOOL ok = SUCCEEDED(hr);
    if (device) {
        ok &= ID3D10Device1_GetFeatureLevel(device) == D3D10_FEATURE_LEVEL_9_1;
        dll_runos_test_addon_wddm_report("Hardware level match %d, releasing device\n", ok);
        ok &= ID3D10Device1_Release(device) == 0;
        dll_runos_test_addon_wddm_report("Hardware release complete %d\n", ok);
    }
    FreeLibrary(runtime);
    if (!ok) dll_runos_test_addon_wddm_runtime_caps();
    return ok;
}

static BOOL dll_runos_test_addon_wddm_select_probe(LPCWSTR name, dll_runos_test_addon_wddm_probe *probe)
{
    static const struct {
        LPCWSTR name;
        dll_runos_test_addon_wddm_probe probe;
    } options[] = {
        {L"/hal", DLL_RUNOS_TEST_ADDON_WDDM_HAL},
        {L"/reset", DLL_RUNOS_TEST_ADDON_WDDM_RESET},
        {L"/depth", DLL_RUNOS_TEST_ADDON_WDDM_DEPTH},
        {L"/stencil", DLL_RUNOS_TEST_ADDON_WDDM_STENCIL},
        {L"/luma", DLL_RUNOS_TEST_ADDON_WDDM_LUMA},
        {L"/bc", DLL_RUNOS_TEST_ADDON_WDDM_BC},
        {L"/formats", DLL_RUNOS_TEST_ADDON_WDDM_FORMATS},
        {L"/output", DLL_RUNOS_TEST_ADDON_WDDM_OUTPUT},
        {L"/mip", DLL_RUNOS_TEST_ADDON_WDDM_MIP},
        {L"/cube", DLL_RUNOS_TEST_ADDON_WDDM_CUBE},
        {L"/volume", DLL_RUNOS_TEST_ADDON_WDDM_VOLUME},
        {L"/scaled", DLL_RUNOS_TEST_ADDON_WDDM_SCALED},
        {L"/front", DLL_RUNOS_TEST_ADDON_WDDM_FRONT},
        {L"/resetflip", DLL_RUNOS_TEST_ADDON_WDDM_RESET_FLIP},
        {L"/dxgi", DLL_RUNOS_TEST_ADDON_WDDM_DXGI},
        {L"/flipex", DLL_RUNOS_TEST_ADDON_WDDM_FLIPEX},
        {L"/flip", DLL_RUNOS_TEST_ADDON_WDDM_FLIP},
        {L"/discard", DLL_RUNOS_TEST_ADDON_WDDM_DISCARD},
        {L"/target", DLL_RUNOS_TEST_ADDON_WDDM_SHARED_TARGET},
        {L"/share", DLL_RUNOS_TEST_ADDON_WDDM_SHARE},
    };
    for (UINT i = 0; i < ARRAYSIZE(options); ++i) {
        if (lstrcmpW(name, options[i].name)) continue;
        *probe = options[i].probe;
        return TRUE;
    }
    return FALSE;
}

/* Reopen 9Ex after changing owners. A cached adapter list cannot
 * establish that the compositor recovered on the original adapter. */
static BOOL dll_runos_test_addon_wddm_active(LUID *id)
{
    IDirect3D9Ex *api;
    BOOL enabled = FALSE;
    if (FAILED(DwmIsCompositionEnabled(&enabled)) || !enabled) return FALSE;
    if (FAILED(Direct3DCreate9Ex(D3D_SDK_VERSION, &api))) return FALSE;
    BOOL ok = IDirect3D9Ex_GetAdapterCount(api) == 1 &&
        SUCCEEDED(IDirect3D9Ex_GetAdapterLUID(api, D3DADAPTER_DEFAULT, id));
    IDirect3D9Ex_Release(api);
    return ok;
}

static BOOL dll_runos_test_addon_wddm_handoff(void)
{
    WCHAR path[MAX_PATH], command[] = L"transfer.exe /scanout";
    LUID before, after;
    DWORD length = GetModuleFileNameW(NULL, path, MAX_PATH);
    if (!length || length == MAX_PATH) return FALSE;
    while (length && path[length - 1] != L'\\') --length;
    if (!length || length + ARRAYSIZE(L"transfer.exe") > MAX_PATH) return FALSE;
    lstrcpyW(path + length, L"transfer.exe");
    return dll_runos_test_addon_wddm_active(&before) &&
        SUCCEEDED(dll_runos_test_addon_wddm_child(path, command)) &&
        dll_runos_test_addon_wddm_active(&after) &&
        before.LowPart == after.LowPart && before.HighPart == after.HighPart;
}

/* Keep GDI background painting off the swap-chain HWND. */
static HWND dll_runos_test_addon_wddm_window(void)
{
    WNDCLASSW cls = {.lpfnWndProc = DefWindowProcW,
        .hInstance = GetModuleHandleW(NULL), .lpszClassName = L"RunGlassSwap"};
    if (!RegisterClassW(&cls)) return NULL;
    return CreateWindowExW(WS_EX_TOPMOST, cls.lpszClassName, L"", WS_POPUP,
        32, 32, 320, 240, NULL, NULL, cls.hInstance, NULL);
}

void WINAPI start(void)
{
    int count;
    HWND back;
    BOOL ok;
    HANDLE tokens[2] = {0};
    dll_runos_test_addon_wddm_probe probe;
    LPWSTR *args = CommandLineToArgvW(GetCommandLineW(), &count);
    if (!args) ExitProcess(2);
    if (count == 1) probe = DLL_RUNOS_TEST_ADDON_WDDM_DESKTOP;
    else if (count == 2 && !lstrcmpW(args[1], L"/recover")) {
        if (!dll_runos_test_addon_wddm_recover()) ExitProcess(1);
        probe = DLL_RUNOS_TEST_ADDON_WDDM_DESKTOP;
    } else if (count == 2 && !lstrcmpW(args[1], L"/level9")) {
        LocalFree(args);
        ExitProcess(!dll_runos_test_addon_wddm_level9(NULL));
    } else if (count == 2 && !lstrcmpW(args[1], L"/gamma")) {
        LocalFree(args);
        ExitProcess(!dll_runos_test_addon_wddm_gamma());
    } else if (count == 2 && !lstrcmpW(args[1], L"/adapter")) {
        LocalFree(args);
        ExitProcess(!dll_runos_test_addon_wddm_enumerate());
    } else if (count == 2 && !lstrcmpW(args[1], L"/handoff")) {
        if (!dll_runos_test_addon_wddm_handoff()) ExitProcess(1);
        probe = DLL_RUNOS_TEST_ADDON_WDDM_DESKTOP;
    } else if (count == 2) {
        if (!dll_runos_test_addon_wddm_select_probe(args[1], &probe)) ExitProcess(2);
    } else if (count == 4 && !lstrcmpW(args[1], L"/peer")) {
        for (UINT i = 0; i < ARRAYSIZE(tokens); ++i) {
            DWORD value = 0;
            for (const WCHAR *s = args[2 + i]; *s; ++s) {
                DWORD digit = *s - L'0';
                if (digit > 9 || value > (MAXDWORD - digit) / 10u) ExitProcess(2);
                value = value * 10u + digit;
            }
            if (!value) ExitProcess(2);
            tokens[i] = (HANDLE)(ULONG_PTR)value;
        }
        probe = DLL_RUNOS_TEST_ADDON_WDDM_SHARE;
    } else ExitProcess(2);
    LocalFree(args);
    SetProcessDPIAware();
    back = dll_runos_test_addon_wddm_window();
    if (!back) ExitProcess(2);
    ShowWindow(back, SW_SHOW);
    if (probe == DLL_RUNOS_TEST_ADDON_WDDM_DESKTOP) ok = dll_runos_test_addon_wddm_desktop(back);
    else if (probe == DLL_RUNOS_TEST_ADDON_WDDM_DXGI) ok = dll_runos_test_addon_wddm_level9(back);
    else ok = dll_runos_test_addon_wddm_hardware(back, probe, tokens);
    if (!DestroyWindow(back)) ExitProcess(2);
    dll_runos_test_addon_wddm_report("Window destroyed, exit %d\n", !ok);
    ExitProcess(!ok);
}
