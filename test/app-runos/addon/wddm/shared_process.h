/* Both programs open the same D3D9Ex texture. Only its runtime token
 * crosses the process boundary. A local lockable copy orders each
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

static HRESULT app_runos_test_addon_wddm_peer(HANDLE token)
{
    WCHAR path[MAX_PATH], command[48];
    DWORD length = GetModuleFileNameW(NULL, path, MAX_PATH);
    if (!length || length == MAX_PATH) return HRESULT_FROM_WIN32(GetLastError());
    wsprintfW(command, L"glass.exe /peer %lu", (DWORD)(ULONG_PTR)token);
    return app_runos_test_addon_wddm_child(path, command);
}

static HRESULT app_runos_test_addon_wddm_exchange(IDirect3DDevice9Ex *device, HANDLE token)
{
    const DWORD first = 0xff226688, second = 0xff884422;
    BOOL producer = !token;
    /* A non-null texture on entry can select the system-memory source
     * path when a shared handle is supplied. Only the token is input. */
    IDirect3DTexture9 *texture = NULL;
    IDirect3DSurface9 *source = NULL, *copy = NULL;
    HRESULT hr = IDirect3DDevice9Ex_CreateTexture(device, 16, 16, 1, D3DUSAGE_RENDERTARGET,
        D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &texture, &token);
    app_runos_test_addon_wddm_report("Shared %s %08lx\n", producer ? "create" : "open", (DWORD)hr);
    if (FAILED(hr)) return hr;
    IDirect3DResource9 *resource = (IDirect3DResource9 *)texture;
    hr = IDirect3DDevice9Ex_CheckResourceResidency(device, &resource, 1);
    app_runos_test_addon_wddm_report("Shared texture residency %08lx\n", (DWORD)hr);
    if (SUCCEEDED(hr)) hr = IDirect3DTexture9_GetSurfaceLevel(texture, 0, &source);
    if (FAILED(hr)) goto done;
    hr = IDirect3DDevice9Ex_CreateRenderTarget(device, 16, 16, D3DFMT_A8R8G8B8,
        D3DMULTISAMPLE_NONE, 0, TRUE, &copy, NULL);
    if (FAILED(hr)) goto done;
    if (producer) {
        hr = IDirect3DDevice9Ex_ColorFill(device, source, NULL, first);
        if (FAILED(hr)) goto done;
    }
    hr = app_runos_test_addon_wddm_shared_pixel(device, source, copy, first);
    if (FAILED(hr)) goto done;
    hr = producer ? app_runos_test_addon_wddm_peer(token)
                  : IDirect3DDevice9Ex_ColorFill(device, source, NULL, second);
    if (SUCCEEDED(hr)) hr = app_runos_test_addon_wddm_shared_pixel(device, source, copy, second);
done:
    if (copy) IDirect3DSurface9_Release(copy);
    if (source) IDirect3DSurface9_Release(source);
    IDirect3DTexture9_Release(texture);
    return hr;
}
