/* No separate cursor plane or palette on the true-color scanout.
 * Windows draws the pointer. Hiding a hardware pointer needs no write. */
static NTSTATUS app_runos_addon_wddm_position(HANDLE context, const DXGKARG_SETPOINTERPOSITION *args)
{
    UNREFERENCED_PARAMETER(context);
    if (args->VidPnSourceId) return STATUS_INVALID_PARAMETER;
    return args->Flags.Visible ? STATUS_NOT_SUPPORTED : STATUS_SUCCESS;
}

static NTSTATUS app_runos_addon_wddm_shape(HANDLE context, const DXGKARG_SETPOINTERSHAPE *args)
{
    UNREFERENCED_PARAMETER(context);
    UNREFERENCED_PARAMETER(args);
    return STATUS_NOT_SUPPORTED;
}

static NTSTATUS app_runos_addon_wddm_palette(HANDLE context, const DXGKARG_SETPALETTE *args)
{
    UNREFERENCED_PARAMETER(context);
    UNREFERENCED_PARAMETER(args);
    return STATUS_NOT_SUPPORTED;
}

static NTSTATUS app_runos_addon_wddm_collect(HANDLE context, const DXGKARG_COLLECTDBGINFO *args)
{
    const app_runos_addon_wddm_adapter *adapter = context;
    ULONG state[4];
    if (args->BufferSize < sizeof(state)) return STATUS_BUFFER_TOO_SMALL;
    state[0] = adapter->mode;
    state[1] = adapter->origin;
    state[2] = adapter->queue.completed;
    state[3] = adapter->queue.count;
    RtlCopyMemory(args->pBuffer, state, sizeof(state));
    return STATUS_SUCCESS;
}

static NTSTATUS app_runos_addon_wddm_recommend(HANDLE context, const DXGKARG_RECOMMENDFUNCTIONALVIDPN *args)
{
    UNREFERENCED_PARAMETER(context);
    UNREFERENCED_PARAMETER(args);
    return STATUS_GRAPHICS_NO_RECOMMENDED_FUNCTIONAL_VIDPN;
}

static NTSTATUS app_runos_addon_wddm_topology(HANDLE context, const DXGKARG_RECOMMENDVIDPNTOPOLOGY *args)
{
    UNREFERENCED_PARAMETER(context);
    UNREFERENCED_PARAMETER(args);
    return STATUS_GRAPHICS_NO_RECOMMENDED_VIDPN_TOPOLOGY;
}

static NTSTATUS app_runos_addon_wddm_control_interrupt(HANDLE context, DXGK_INTERRUPT_TYPE type, BOOLEAN enable)
{
    app_runos_addon_wddm_adapter *adapter = context;
    if (type != DXGK_INTERRUPT_CRTC_VSYNC) return STATUS_INVALID_PARAMETER;
    adapter->interrupt_mask = APP_RUNOS_ADDON_WDDM_DMA | APP_RUNOS_BOARD_VIEWPORT | (enable ? APP_RUNOS_BOARD_VSYNC : 0);
    WRITE_REGISTER_ULONG(adapter->control + APP_RUNOS_BOARD_MASK, adapter->interrupt_mask);
    return STATUS_SUCCESS;
}

static NTSTATUS app_runos_addon_wddm_scanline(HANDLE context, DXGKARG_GETSCANLINE *args)
{
    UNREFERENCED_PARAMETER(context);
    UNREFERENCED_PARAMETER(args);
    return STATUS_NOT_SUPPORTED;
}

/* The adapter exposes no private escapes. Only KMD-generated paging,
 * render and Present records may reach the device. */
static NTSTATUS app_runos_addon_wddm_escape(HANDLE context, const DXGKARG_ESCAPE *args)
{
    UNREFERENCED_PARAMETER(context);
    UNREFERENCED_PARAMETER(args);
    return STATUS_NOT_SUPPORTED;
}
