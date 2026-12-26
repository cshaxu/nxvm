/* Windows x64 development probe. No guest ABI, device or presentation.
 * gcc -O2 -std=c11 -Wall -Werror offscreen.c -o offscreen.exe
 *     -ld3d11 -ld3dcompiler -ldxgi -ldxguid
 */
#define COBJMACROS
#include <windows.h>
#include <dxgi.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <stdio.h>

enum {
    APP_RUNOS_TEST_ADDON_WDDM_WIDTH = 1920,
    APP_RUNOS_TEST_ADDON_WDDM_HEIGHT = 1080,
    APP_RUNOS_TEST_ADDON_WDDM_VERSION = 1,
    APP_RUNOS_TEST_ADDON_WDDM_DRAW = 1
};

/* One immutable draw descriptor and one live RGBA8 allocation. */
typedef struct app_runos_test_addon_wddm_batch {
    UINT version, bytes, operation, target, offset, pitch, rows, fence;
} app_runos_test_addon_wddm_batch;

_Static_assert(sizeof(app_runos_test_addon_wddm_batch) == 32, "fixed descriptor");

static BOOL app_runos_test_addon_wddm_accept(app_runos_test_addon_wddm_batch batch,
    UINT live_target, UINT completed)
{
    const UINT pitch = APP_RUNOS_TEST_ADDON_WDDM_WIDTH * 4;
    return batch.version == APP_RUNOS_TEST_ADDON_WDDM_VERSION &&
        batch.bytes == sizeof(batch) && batch.operation == APP_RUNOS_TEST_ADDON_WDDM_DRAW &&
        batch.target == live_target && batch.offset == 0 && batch.pitch == pitch &&
        batch.rows == APP_RUNOS_TEST_ADDON_WDDM_HEIGHT && batch.fence == completed + 1;
}

static BOOL app_runos_test_addon_wddm_rejects(app_runos_test_addon_wddm_batch valid)
{
    /* Every field is exact in this profile. Mutate each byte independently. */
    for (UINT i = 0; i < sizeof(valid); ++i) {
        app_runos_test_addon_wddm_batch invalid = valid;
        ((BYTE *)&invalid)[i] ^= 0xff;
        if (app_runos_test_addon_wddm_accept(invalid, valid.target, 0)) return FALSE;
    }
    return !app_runos_test_addon_wddm_accept(valid, valid.target + 1, 0) &&
        !app_runos_test_addon_wddm_accept(valid, valid.target, valid.fence);
}

static double app_runos_test_addon_wddm_ms(void)
{
    LARGE_INTEGER ticks, hz;
    QueryPerformanceCounter(&ticks);
    QueryPerformanceFrequency(&hz);
    return 1000.0 * ticks.QuadPart / hz.QuadPart;
}

/* This diagnostic waits only for its own single outstanding submission. */
static HRESULT app_runos_test_addon_wddm_wait(ID3D11DeviceContext *context, ID3D11Query *event)
{
    const double deadline = app_runos_test_addon_wddm_ms() + 3000.0;
    do {
        BOOL ready;
        HRESULT hr = ID3D11DeviceContext_GetData(context, (ID3D11Asynchronous *)event,
            &ready, sizeof(ready), D3D11_ASYNC_GETDATA_DONOTFLUSH);
        if (hr != S_FALSE) return hr == S_OK && !ready ? E_FAIL : hr;
        SwitchToThread();
    } while (app_runos_test_addon_wddm_ms() < deadline);
    return HRESULT_FROM_WIN32(ERROR_TIMEOUT);
}

static UINT app_runos_test_addon_wddm_compare(const D3D11_MAPPED_SUBRESOURCE *map, UINT phase)
{
    UINT wrong = 0;
    for (UINT y = 0; y < APP_RUNOS_TEST_ADDON_WDDM_HEIGHT; ++y) {
        const UINT *row = (const UINT *)((const BYTE *)map->pData + map->RowPitch * y);
        for (UINT x = 0; x < APP_RUNOS_TEST_ADDON_WDDM_WIDTH; ++x) {
            const UINT expected = 0xff000000u | (phase ? 0xff0000u : 0) |
                (y < APP_RUNOS_TEST_ADDON_WDDM_HEIGHT / 2 ? 0xff00u : 0) |
                ((x < APP_RUNOS_TEST_ADDON_WDDM_WIDTH / 2) == phase ? 255u : 0);
            wrong += row[x] != expected;
        }
    }
    return wrong;
}

static const char app_runos_test_addon_wddm_shader[] =
    "float4 vs(uint i:SV_VertexID):SV_Position{"
    " return float4(i==2?3:-1,i==1?3:-1,0,1);}"
    "cbuffer color{float4 tint;};"
    "float4 ps(float4 p:SV_Position):SV_Target{"
    " return float4(p.x<tint.z?tint.x:tint.y,p.y<tint.w?1:0,tint.x,1);}";

#define APP_RUNOS_TEST_ADDON_WDDM_TRY(call) do { \
    const HRESULT result = (call); \
    if (FAILED(result)) { \
        fprintf(stderr, "line %d HRESULT %08lx\n", __LINE__, (unsigned long)result); \
        goto done; \
    } \
} while (0)
#define APP_RUNOS_TEST_ADDON_WDDM_RELEASE(x) if (x) (x)->lpVtbl->Release(x)

int main(void)
{
    const UINT width = APP_RUNOS_TEST_ADDON_WDDM_WIDTH;
    const UINT height = APP_RUNOS_TEST_ADDON_WDDM_HEIGHT;
    const UINT target = 1;
    UINT completed = 0;
    app_runos_test_addon_wddm_batch batch = { APP_RUNOS_TEST_ADDON_WDDM_VERSION,
        sizeof(batch), APP_RUNOS_TEST_ADDON_WDDM_DRAW, target, 0, width * 4, height, 1 };
    if (!app_runos_test_addon_wddm_rejects(batch)) return 1;

    IDXGIFactory1 *factory = NULL;
    IDXGIAdapter1 *adapter = NULL;
    ID3D11Device *device = NULL;
    ID3D11DeviceContext *context = NULL;
    ID3D11Texture2D *surface = NULL, *staging = NULL;
    ID3D11RenderTargetView *view = NULL;
    ID3D11VertexShader *vs = NULL;
    ID3D11PixelShader *ps = NULL;
    ID3DBlob *vertex = NULL, *pixel = NULL;
    ID3D11Buffer *params = NULL;
    ID3D11Query *event = NULL;
    DXGI_ADAPTER_DESC1 desc;
    D3D_FEATURE_LEVEL level;
    int rc = 1;
    const double start = app_runos_test_addon_wddm_ms();
    APP_RUNOS_TEST_ADDON_WDDM_TRY(CreateDXGIFactory1(&IID_IDXGIFactory1, (void **)&factory));
    for (UINT i = 0; ; ++i) {
        APP_RUNOS_TEST_ADDON_WDDM_TRY(IDXGIFactory1_EnumAdapters1(factory, i, &adapter));
        APP_RUNOS_TEST_ADDON_WDDM_TRY(IDXGIAdapter1_GetDesc1(adapter, &desc));
        if (!(desc.Flags & (DXGI_ADAPTER_FLAG_SOFTWARE | DXGI_ADAPTER_FLAG_REMOTE))) break;
        IDXGIAdapter1_Release(adapter);
        adapter = NULL;
    }
    APP_RUNOS_TEST_ADDON_WDDM_TRY(D3D11CreateDevice((IDXGIAdapter *)adapter, D3D_DRIVER_TYPE_UNKNOWN,
        NULL, 0, NULL, 0, D3D11_SDK_VERSION, &device, &level, &context));
    printf("%ls %04x:%04x FL=%04x init=%.3f ms\n", desc.Description,
        desc.VendorId, desc.DeviceId, (UINT)level, app_runos_test_addon_wddm_ms() - start);

    APP_RUNOS_TEST_ADDON_WDDM_TRY(D3DCompile(app_runos_test_addon_wddm_shader, sizeof(app_runos_test_addon_wddm_shader) - 1,
        NULL, NULL, NULL, "vs", "vs_4_0", 0, 0, &vertex, NULL));
    APP_RUNOS_TEST_ADDON_WDDM_TRY(D3DCompile(app_runos_test_addon_wddm_shader, sizeof(app_runos_test_addon_wddm_shader) - 1,
        NULL, NULL, NULL, "ps", "ps_4_0", 0, 0, &pixel, NULL));
    APP_RUNOS_TEST_ADDON_WDDM_TRY(ID3D11Device_CreateVertexShader(device, vertex->lpVtbl->GetBufferPointer(vertex),
        vertex->lpVtbl->GetBufferSize(vertex), NULL, &vs));
    APP_RUNOS_TEST_ADDON_WDDM_TRY(ID3D11Device_CreatePixelShader(device, pixel->lpVtbl->GetBufferPointer(pixel),
        pixel->lpVtbl->GetBufferSize(pixel), NULL, &ps));
    D3D11_TEXTURE2D_DESC texture = { width, height, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM,
        { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET, 0, 0 };
    APP_RUNOS_TEST_ADDON_WDDM_TRY(ID3D11Device_CreateTexture2D(device, &texture, NULL, &surface));
    APP_RUNOS_TEST_ADDON_WDDM_TRY(ID3D11Device_CreateRenderTargetView(device, (ID3D11Resource *)surface, NULL, &view));
    texture.Usage = D3D11_USAGE_STAGING;
    texture.BindFlags = 0;
    texture.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    APP_RUNOS_TEST_ADDON_WDDM_TRY(ID3D11Device_CreateTexture2D(device, &texture, NULL, &staging));
    const D3D11_BUFFER_DESC buffer = { 16, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0 };
    APP_RUNOS_TEST_ADDON_WDDM_TRY(ID3D11Device_CreateBuffer(device, &buffer, NULL, &params));
    const D3D11_QUERY_DESC query = { D3D11_QUERY_EVENT, 0 };
    APP_RUNOS_TEST_ADDON_WDDM_TRY(ID3D11Device_CreateQuery(device, &query, &event));
    const D3D11_VIEWPORT viewport = { 0, 0, (FLOAT)width, (FLOAT)height, 0, 1 };
    ID3D11DeviceContext_IASetPrimitiveTopology(context, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_RSSetViewports(context, 1, &viewport);
    ID3D11DeviceContext_OMSetRenderTargets(context, 1, &view, NULL);
    ID3D11DeviceContext_VSSetShader(context, vs, NULL, 0);
    ID3D11DeviceContext_PSSetShader(context, ps, NULL, 0);
    ID3D11DeviceContext_PSSetConstantBuffers(context, 0, 1, &params);

    for (; batch.fence <= 8; ++batch.fence) {
        if (!app_runos_test_addon_wddm_accept(batch, target, completed)) goto done;
        const UINT phase = batch.fence & 1;
        const float tint[4] = { (float)phase, 1.0f - phase, width * 0.5f, height * 0.5f };
        const double submit = app_runos_test_addon_wddm_ms();
        ID3D11DeviceContext_UpdateSubresource(context, (ID3D11Resource *)params, 0, NULL, tint, 0, 0);
        ID3D11DeviceContext_Draw(context, 3, 0);
        ID3D11DeviceContext_CopyResource(context, (ID3D11Resource *)staging, (ID3D11Resource *)surface);
        ID3D11DeviceContext_End(context, (ID3D11Asynchronous *)event);
        ID3D11DeviceContext_Flush(context);
        APP_RUNOS_TEST_ADDON_WDDM_TRY(app_runos_test_addon_wddm_wait(context, event));
        D3D11_MAPPED_SUBRESOURCE map;
        APP_RUNOS_TEST_ADDON_WDDM_TRY(ID3D11DeviceContext_Map(context, (ID3D11Resource *)staging, 0, D3D11_MAP_READ, 0, &map));
        const double visible = app_runos_test_addon_wddm_ms();
        const UINT wrong = app_runos_test_addon_wddm_compare(&map, phase);
        ID3D11DeviceContext_Unmap(context, (ID3D11Resource *)staging, 0);
        printf("fence=%u wrong=%u readback=%.3f check=%.3f ms\n",
            batch.fence, wrong, visible - submit, app_runos_test_addon_wddm_ms() - visible);
        if (wrong) goto done;
        completed = batch.fence;
    }
    APP_RUNOS_TEST_ADDON_WDDM_TRY(ID3D11Device_GetDeviceRemovedReason(device));
    rc = 0;
done:
    if (context) ID3D11DeviceContext_ClearState(context);
    APP_RUNOS_TEST_ADDON_WDDM_RELEASE(event);
    APP_RUNOS_TEST_ADDON_WDDM_RELEASE(params);
    APP_RUNOS_TEST_ADDON_WDDM_RELEASE(pixel);
    APP_RUNOS_TEST_ADDON_WDDM_RELEASE(vertex);
    APP_RUNOS_TEST_ADDON_WDDM_RELEASE(ps);
    APP_RUNOS_TEST_ADDON_WDDM_RELEASE(vs);
    APP_RUNOS_TEST_ADDON_WDDM_RELEASE(view);
    APP_RUNOS_TEST_ADDON_WDDM_RELEASE(staging);
    APP_RUNOS_TEST_ADDON_WDDM_RELEASE(surface);
    APP_RUNOS_TEST_ADDON_WDDM_RELEASE(context);
    APP_RUNOS_TEST_ADDON_WDDM_RELEASE(device);
    APP_RUNOS_TEST_ADDON_WDDM_RELEASE(adapter);
    APP_RUNOS_TEST_ADDON_WDDM_RELEASE(factory);
    return rc;
}
