/* Two devices retain separate handles for one kernel allocation. */
typedef struct dll_runos_test_addon_wddm_owner {
    dll_runos_addon_wddm_surface surface;
    UINT releases;
    HRESULT result;
    UINT pixel;
} dll_runos_test_addon_wddm_owner;

static HRESULT APIENTRY dll_runos_test_addon_wddm_allocate_shared(HANDLE handle, D3DDDICB_ALLOCATE *args)
{
    dll_runos_test_addon_wddm_owner *owner = handle;
    D3DDDI_ALLOCATIONINFO *info = args->pAllocationInfo;
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(args->hResource == owner && args->NumAllocations == 1);
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(info->PrivateDriverDataSize == sizeof(owner->surface));
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(!info->Flags.Primary && !info->VidPnSourceId);
    if (FAILED(owner->result)) return owner->result;
    owner->surface = *(const dll_runos_addon_wddm_surface *)info->pPrivateDriverData;
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(owner->surface.shared);
    info->hAllocation = 20;
    return S_OK;
}

static HRESULT APIENTRY dll_runos_test_addon_wddm_free_shared(HANDLE handle, const D3DDDICB_DEALLOCATE *args)
{
    dll_runos_test_addon_wddm_owner *owner = handle;
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(args->hResource == owner && !args->NumAllocations);
    ++owner->releases;
    return S_OK;
}

static HRESULT APIENTRY dll_runos_test_addon_wddm_lock_shared(HANDLE handle, D3DDDICB_LOCK *args)
{
    dll_runos_test_addon_wddm_owner *owner = handle;
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(args->hAllocation == 20 && args->Flags.LockEntire);
    if (FAILED(owner->result)) return owner->result;
    args->pData = &owner->pixel;
    return S_OK;
}

static HRESULT APIENTRY dll_runos_test_addon_wddm_unlock_shared(HANDLE handle, const D3DDDICB_UNLOCK *args)
{
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(handle && args->NumAllocations == 1 && args->phAllocations[0] == 20);
    return S_OK;
}

static void dll_runos_test_addon_wddm_share(HANDLE adapter, const D3DDDI_ADAPTERFUNCS *api)
{
    static D3DDDI_DEVICECALLBACKS callbacks;
    static D3DDDI_DEVICEFUNCS ops;
    static dll_runos_test_addon_wddm_owner owner, peer;
    D3DDDIARG_CREATEDEVICE a, b;
    static D3DDDI_SURFACEINFO pixel = {1, 1, 1};
    D3DDDIARG_CREATERESOURCE create;
    D3DDDI_OPENALLOCATIONINFO info = {20, &owner.surface, sizeof(owner.surface)};
    static D3DDDIARG_OPENRESOURCE view;
    static D3DDDIARG_LOCK lock;
    static D3DDDIARG_UNLOCK unlock;
    SecureZeroMemory(&a, sizeof(a));
    SecureZeroMemory(&b, sizeof(b));
    SecureZeroMemory(&create, sizeof(create));
    callbacks.pfnCreateContextCb = dll_runos_test_addon_wddm_create;
    callbacks.pfnDestroyContextCb = dll_runos_test_addon_wddm_destroy;
    callbacks.pfnAllocateCb = dll_runos_test_addon_wddm_allocate_shared;
    callbacks.pfnDeallocateCb = dll_runos_test_addon_wddm_free_shared;
    callbacks.pfnLockCb = dll_runos_test_addon_wddm_lock_shared;
    callbacks.pfnUnlockCb = dll_runos_test_addon_wddm_unlock_shared;
    a.pCallbacks = b.pCallbacks = &callbacks;
    a.pDeviceFuncs = b.pDeviceFuncs = &ops;
    a.hDevice = &owner;
    b.hDevice = &peer;
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnCreateDevice(adapter, &a) == S_OK);
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnCreateDevice(adapter, &b) == S_OK);
    create.Format = D3DDDIFMT_A8R8G8B8;
    create.Pool = D3DDDIPOOL_VIDEOMEMORY;
    create.Flags.SharedResource = 1;
    create.VidPnSourceId = (UINT)-1; /* Not a primary, ignore source id. */
    create.SurfCount = 1;
    create.pSurfList = &pixel;
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnCreateResource(a.hDevice, &create) == D3DERR_INVALIDCALL);
    create.hResource = &owner;
    owner.result = E_OUTOFMEMORY;
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnCreateResource(a.hDevice, &create) == E_OUTOFMEMORY);
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(create.hResource == &owner && !owner.releases);
    owner.result = S_OK;
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnCreateResource(a.hDevice, &create) == S_OK);
    view.NumAllocations = 1;
    view.pOpenAllocationInfo = &info;
    view.hResource = &peer;
    view.hKMResource = 5;
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnOpenResource(b.hDevice, &view) == S_OK);
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnDestroyResource(a.hDevice, create.hResource) == S_OK);
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnDestroyDevice(a.hDevice) == S_OK);
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(owner.releases == 1 && !peer.releases);
    lock.hResource = unlock.hResource = view.hResource;
    peer.result = D3DERR_INVALIDCALL;
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnLock(b.hDevice, &lock) == D3DERR_INVALIDCALL && !lock.pSurfData);
    /* The mock may separately grant a mapping to exercise callback forwarding. */
    peer.result = S_OK;
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnLock(b.hDevice, &lock) == S_OK);
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(lock.Pitch == sizeof(UINT) && lock.pSurfData == &peer.pixel);
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnUnlock(b.hDevice, &unlock) == S_OK);
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnDestroyResource(b.hDevice, view.hResource) == S_OK);
    DLL_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnDestroyDevice(b.hDevice) == S_OK && peer.releases == 1);
}
