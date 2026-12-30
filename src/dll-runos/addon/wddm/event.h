/* One write-only marker per event, ordered by the same graphics queue
 * as the draws. A nonblocking CPU lock observes the scheduler fence.
 * Neither submission nor a vblank implies completion. */
static HRESULT APIENTRY dll_runos_addon_wddm_create_event(HANDLE handle, D3DDDIARG_CREATEQUERY *args)
{
    D3DDDI_SURFACEINFO pixel = {1, 1, 1};
    D3DDDIARG_CREATERESOURCE request;
    HRESULT hr;
    if (args->QueryType != D3DDDIQUERYTYPE_EVENT) return D3DERR_NOTAVAILABLE;
    SecureZeroMemory(&request, sizeof(request));
    request.Format = D3DDDIFMT_X8R8G8B8;
    request.Pool = D3DDDIPOOL_VIDEOMEMORY;
    request.pSurfList = &pixel;
    request.SurfCount = 1;
    hr = dll_runos_addon_wddm_create_resource(handle, &request);
    if (SUCCEEDED(hr)) args->hQuery = request.hResource;
    return hr;
}

static HRESULT APIENTRY dll_runos_addon_wddm_issue_event(HANDLE handle, const D3DDDIARG_ISSUEQUERY *args)
{
    dll_runos_addon_wddm_command marker = {DLL_RUNOS_ADDON_WDDM_MARKER};
    if (!args->Flags.End || args->Flags.Begin) return D3DERR_INVALIDCALL;
    marker.width = marker.height = 1;
    return dll_runos_addon_wddm_send(handle, args->hQuery, NULL, &marker, NULL);
}

static HRESULT APIENTRY dll_runos_addon_wddm_event_data(HANDLE handle, const D3DDDIARG_GETQUERYDATA *args)
{
    D3DDDIARG_LOCK lock;
    D3DDDIARG_UNLOCK unlock = {args->hQuery};
    HRESULT hr;
    SecureZeroMemory(&lock, sizeof(lock));
    lock.hResource = args->hQuery;
    lock.Flags.ReadOnly = lock.Flags.DoNotWait = 1;
    hr = dll_runos_addon_wddm_lock(handle, &lock);
    if (hr == D3DDDIERR_WASSTILLDRAWING) return S_FALSE;
    if (FAILED(hr)) return hr;
    hr = dll_runos_addon_wddm_unlock(handle, &unlock);
    if (SUCCEEDED(hr)) *(BOOL *)args->pData = TRUE;
    return hr;
}
