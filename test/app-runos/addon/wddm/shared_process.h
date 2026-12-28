/* Both programs open the same D3D9Ex textures. Only their tokens
 * cross the process boundary. A local lockable copy orders each
 * handoff without requiring a particular D3D query capability. */
static HRESULT app_runos_test_addon_wddm_shared_pixel(IDirect3DDevice9Ex *device,
    IDirect3DSurface9 *source, IDirect3DSurface9 *copy, DWORD expected)
{
    D3DLOCKED_RECT map;
    HRESULT hr = IDirect3DDevice9Ex_StretchRect(device, source, NULL, copy, NULL, D3DTEXF_NONE);
    if (FAILED(hr)) return hr;
    hr = IDirect3DSurface9_LockRect(copy, &map, NULL, D3DLOCK_READONLY);
    if (FAILED(hr)) return hr;
    DWORD pixel = *(const DWORD *)map.pBits;
    hr = IDirect3DSurface9_UnlockRect(copy);
    if (FAILED(hr)) return hr;
    app_runos_test_addon_wddm_report("Shared ARGB %08lx expected %08lx\n", pixel, expected);
    return pixel == expected ? S_OK : E_FAIL;
}

/* A second device may synchronously notify the first window. */
static HRESULT app_runos_test_addon_wddm_wait_peer(HANDLE process)
{
    const ULONGLONG deadline = GetTickCount64() + 30000;
    for (;;) {
        ULONGLONG now = GetTickCount64();
        if (now >= deadline) return HRESULT_FROM_WIN32(ERROR_TIMEOUT);
        DWORD result = MsgWaitForMultipleObjects(1, &process, FALSE, (DWORD)(deadline - now), QS_ALLINPUT);
        if (result == WAIT_OBJECT_0) {
            DWORD code;
            if (!GetExitCodeProcess(process, &code)) return HRESULT_FROM_WIN32(GetLastError());
            app_runos_test_addon_wddm_report("Peer exit %lu\n", code);
            return code == 0 ? S_OK : E_FAIL;
        }
        if (result == WAIT_TIMEOUT) return HRESULT_FROM_WIN32(ERROR_TIMEOUT);
        if (result == WAIT_FAILED) return HRESULT_FROM_WIN32(GetLastError());
        MSG message;
        while (PeekMessageW(&message, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&message);
    }
}

static HRESULT app_runos_test_addon_wddm_child(LPCWSTR path, LPWSTR command)
{
    STARTUPINFOW startup = {0};
    PROCESS_INFORMATION child;
    startup.cb = sizeof(startup);
    if (!CreateProcessW(path, command, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &child))
        return HRESULT_FROM_WIN32(GetLastError());
    CloseHandle(child.hThread);
    HRESULT hr = app_runos_test_addon_wddm_wait_peer(child.hProcess);
    CloseHandle(child.hProcess);
    return hr;
}

static HRESULT app_runos_test_addon_wddm_peer(const HANDLE *tokens)
{
    WCHAR path[MAX_PATH], command[48];
    DWORD length = GetModuleFileNameW(NULL, path, MAX_PATH);
    if (!length || length == MAX_PATH) return HRESULT_FROM_WIN32(GetLastError());
    wsprintfW(command, L"glass.exe /peer %lu %lu", (DWORD)(ULONG_PTR)tokens[0], (DWORD)(ULONG_PTR)tokens[1]);
    return app_runos_test_addon_wddm_child(path, command);
}

typedef struct app_runos_test_addon_wddm_pair {
    IDirect3DTexture9 *texture;
    IDirect3DSurface9 *source, *copy;
} app_runos_test_addon_wddm_pair;

static HRESULT app_runos_test_addon_wddm_shared_open(IDirect3DDevice9Ex *device,
    app_runos_test_addon_wddm_pair *pair, HANDLE *token, UINT width, UINT height, D3DFORMAT format)
{
    BOOL opening = *token != NULL;
    HRESULT hr = IDirect3DDevice9Ex_CreateTexture(device, width, height, 1, D3DUSAGE_RENDERTARGET,
        format, D3DPOOL_DEFAULT, &pair->texture, token);
    app_runos_test_addon_wddm_report("Shared %s %ux%u %08lx\n", opening ? "open" : "create", width, height, (DWORD)hr);
    if (FAILED(hr)) return hr;
    if (!*token) return E_FAIL;
    IDirect3DResource9 *resource = (IDirect3DResource9 *)pair->texture;
    hr = IDirect3DDevice9Ex_CheckResourceResidency(device, &resource, 1);
    app_runos_test_addon_wddm_report("Shared texture residency %08lx\n", (DWORD)hr);
    if (FAILED(hr)) return hr;
    hr = IDirect3DTexture9_GetSurfaceLevel(pair->texture, 0, &pair->source);
    if (FAILED(hr)) return hr;
    return IDirect3DDevice9Ex_CreateRenderTarget(device, width, height, D3DFMT_A8R8G8B8,
        D3DMULTISAMPLE_NONE, 0, TRUE, &pair->copy, NULL);
}

/* Keep both formats live across one process handoff. Distinct colors
 * detect aliasing. Read XRGB through ARGB to check opaque expansion. */
static HRESULT app_runos_test_addon_wddm_exchange(IDirect3DDevice9Ex *device, HANDLE *tokens)
{
    const DWORD colors[][2] = {{0xff226688, 0xff884422}, {0xff3579ac, 0xffac7935}};
    app_runos_test_addon_wddm_pair pairs[ARRAYSIZE(colors)] = {0};
    BOOL producer = !tokens[0];
    HRESULT hr = app_runos_test_addon_wddm_shared_open(device, &pairs[0], &tokens[0], 16, 16, D3DFMT_A8R8G8B8);
    if (SUCCEEDED(hr))
        hr = app_runos_test_addon_wddm_shared_open(device, &pairs[1], &tokens[1], 320, 240, D3DFMT_X8R8G8B8);
    for (UINT pass = 0; pass < 2 && SUCCEEDED(hr); ++pass) {
        if (producer && pass) hr = app_runos_test_addon_wddm_peer(tokens);
        for (UINT i = 0; i < ARRAYSIZE(pairs) && SUCCEEDED(hr); ++i) {
            if (pass == (producer ? 0u : 1u))
                hr = IDirect3DDevice9Ex_ColorFill(device, pairs[i].source, NULL, colors[i][pass]);
            if (SUCCEEDED(hr))
                hr = app_runos_test_addon_wddm_shared_pixel(device, pairs[i].source, pairs[i].copy, colors[i][pass]);
        }
    }
    for (UINT i = 0; i < ARRAYSIZE(pairs); ++i) {
        if (pairs[i].copy) IDirect3DSurface9_Release(pairs[i].copy);
        if (pairs[i].source) IDirect3DSurface9_Release(pairs[i].source);
        if (pairs[i].texture) IDirect3DTexture9_Release(pairs[i].texture);
    }
    return hr;
}
