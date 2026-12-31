/* Paging records already carry physical addresses. Present and render
 * records need allocation-relative offsets resolved by the scheduler. */
static BOOLEAN app_runos_addon_wddm_resolve(const DXGK_ALLOCATIONLIST *entry, ULONG offset, UINT *address)
{
    if (entry->SegmentId != 1 || entry->PhysicalAddress.HighPart ||
        entry->PhysicalAddress.LowPart > MAXULONG - offset) return FALSE;
    *address = entry->PhysicalAddress.LowPart + offset;
    return TRUE;
}

static NTSTATUS app_runos_addon_wddm_patch(HANDLE context, const DXGKARG_PATCH *args)
{
    UINT i, first = args->PatchLocationListSubmissionStart;
    UINT length = args->PatchLocationListSubmissionLength;
    UNREFERENCED_PARAMETER(context);
    if (args->Flags.Paging && !length) return STATUS_SUCCESS;
    if (args->Flags.Paging || !length || first > args->PatchLocationListSize ||
        length > args->PatchLocationListSize - first) return STATUS_INVALID_PARAMETER;
    for (i = 0; i < length; ++i) {
        const D3DDDI_PATCHLOCATIONLIST *fix = &args->pPatchLocationList[first + i];
        const DXGK_ALLOCATIONLIST *entry;
        UINT address;
        if (fix->AllocationIndex >= args->AllocationListSize ||
            fix->PatchOffset < args->DmaBufferSubmissionStartOffset ||
            args->DmaBufferSubmissionEndOffset > args->DmaBufferSize ||
            fix->PatchOffset >= args->DmaBufferSubmissionEndOffset ||
            args->DmaBufferSubmissionEndOffset - fix->PatchOffset < sizeof(address))
            return STATUS_INVALID_PARAMETER;
        entry = &args->pAllocationList[fix->AllocationIndex];
        if (!app_runos_addon_wddm_resolve(entry, fix->AllocationOffset, &address))
            return STATUS_INVALID_PARAMETER;
        RtlCopyMemory((PUCHAR)args->pDmaBuffer + fix->PatchOffset, &address, sizeof(address));
    }
    return STATUS_SUCCESS;
}

static BOOLEAN app_runos_addon_wddm_relocate(const DXGK_ALLOCATIONLIST *list,
    D3DDDI_PATCHLOCATIONLIST **out, UINT index, UINT field, UINT offset, UINT *address)
{
    D3DDDI_PATCHLOCATIONLIST *fix = *out;
    RtlZeroMemory(fix, sizeof(*fix));
    fix->AllocationIndex = index;
    fix->AllocationOffset = offset;
    fix->PatchOffset = field;
    /* A resident surface can go directly to SubmitCommand without Patch. */
    if (list[index].SegmentId &&
        !app_runos_addon_wddm_resolve(&list[index], fix->AllocationOffset, address))
        return FALSE;
    ++*out;
    return TRUE;
}

static BOOLEAN app_runos_addon_wddm_region(const DXGK_ALLOCATIONLIST *list,
    D3DDDI_PATCHLOCATIONLIST **out, UINT index,
    UINT field, LONG x, LONG y, UINT width, UINT rows, UINT *pitch, UINT *address)
{
    const app_runos_addon_wddm_surface *surface = list[index].hDeviceSpecificAllocation;
    if (!surface || app_runos_addon_wddm_depth_format(surface->format) ||
        x < 0 || y < 0 || (UINT)x >= surface->width || (UINT)y >= surface->height ||
        width > surface->width - x || rows > surface->height - y ||
        !app_runos_addon_wddm_aligned((UINT)x | (UINT)y | width | rows, surface->format)) return FALSE;
    *pitch = app_runos_addon_wddm_pitch(surface->width, surface->format);
    return app_runos_addon_wddm_relocate(list, out, index, field,
        app_runos_addon_wddm_byte_offset(x, y, *pitch, surface->format), address);
}

static BOOLEAN app_runos_addon_wddm_location(const DXGK_ALLOCATIONLIST *list,
    D3DDDI_PATCHLOCATIONLIST **out, UINT index,
    UINT field, LONG x, LONG y, ULONG bytes, ULONG rows, UINT *pitch, UINT *address)
{
    const app_runos_addon_wddm_surface *surface = list[index].hDeviceSpecificAllocation;
    return surface && app_runos_addon_wddm_surface_format(surface->format) &&
        app_runos_addon_wddm_region(list, out, index, field, x, y, bytes / 4u, rows, pitch, address);
}

/* Dxgkrnl clips the subrectangles, not the original scale transform.
 * Keep the complete source and a signed destination origin until the
 * visible rectangle has been located inside the scaled image. */
static NTSTATUS app_runos_addon_wddm_stretch(const app_runos_addon_wddm_device *device,
    DXGKARG_PRESENT *args)
{
    const RECT *src = &args->SrcRect, *dst = &args->DstRect;
    const RECT *rect = args->SubRectCnt ? &args->pDstSubRects[args->MultipassOffset] : dst;
    LONGLONG width = (LONGLONG)dst->right - dst->left;
    LONGLONG height = (LONGLONG)dst->bottom - dst->top;
    app_runos_board_stretch_clip clip = {0};
    app_runos_board_packet packet = {APP_RUNOS_BOARD_PROTOCOL, sizeof(packet), APP_RUNOS_BOARD_STRETCH};
    D3DDDI_PATCHLOCATIONLIST *out = args->pPatchLocationListOut;
    UINT sw, sh, extra;
    if (!app_runos_addon_wddm_valid_rect(src) || !app_runos_addon_wddm_valid_rect(rect) ||
        rect->left < dst->left || rect->top < dst->top || rect->right > dst->right || rect->bottom > dst->bottom)
        return STATUS_INVALID_PARAMETER;
    sw = src->right - src->left;
    sh = src->bottom - src->top;
    if (width > APP_RUNOS_BOARD_STRETCH_LIMIT || height > APP_RUNOS_BOARD_STRETCH_LIMIT ||
        sw > MAXUSHORT || sh > MAXUSHORT) return STATUS_NOT_SUPPORTED;
    clip.width = (UINT)width;
    clip.height = (UINT)height;
    clip.x = rect->left - dst->left;
    clip.y = rect->top - dst->top;
    packet.bytes = (rect->right - rect->left) * 4u;
    packet.rows = rect->bottom - rect->top;
    extra = packet.bytes == clip.width * 4 && packet.rows == clip.height ? 0 : sizeof(clip);
    if (extra && device->adapter->draw_revision < APP_RUNOS_BOARD_STRETCH_CLIP_REVISION)
        return STATUS_NOT_SUPPORTED;
    if (args->DmaSize < sizeof(packet) + extra || args->PatchLocationListOutSize < 2)
        return STATUS_GRAPHICS_INSUFFICIENT_DMA_BUFFER;
    if (!app_runos_addon_wddm_location(args->pAllocationList, &out, DXGK_PRESENT_DESTINATION_INDEX,
            FIELD_OFFSET(app_runos_board_packet, offset), rect->left, rect->top,
            packet.bytes, packet.rows, &packet.pitch, &packet.offset) ||
        !app_runos_addon_wddm_location(args->pAllocationList, &out, DXGK_PRESENT_SOURCE_INDEX,
            FIELD_OFFSET(app_runos_board_packet, source), src->left, src->top,
            sw * 4u, sh, &packet.source_pitch, &packet.source)) return STATUS_INVALID_PARAMETER;
    packet.bytes |= sw << 16;
    packet.rows |= sh << 16;
    RtlCopyMemory(args->pDmaBuffer, &packet, sizeof(packet));
    if (extra) RtlCopyMemory((PUCHAR)args->pDmaBuffer + sizeof(packet), &clip, sizeof(clip));
    args->pDmaBuffer = (PUCHAR)args->pDmaBuffer + sizeof(packet) + extra;
    args->pPatchLocationListOut = out;
    /* One GPU operation per DMA list. Resume at the next visible region. */
    if (args->MultipassOffset + 1 < args->SubRectCnt) {
        ++args->MultipassOffset;
        return STATUS_GRAPHICS_INSUFFICIENT_DMA_BUFFER;
    }
    return STATUS_SUCCESS;
}

static NTSTATUS app_runos_addon_wddm_present(HANDLE context, DXGKARG_PRESENT *args)
{
    UINT i = args->MultipassOffset;
    UINT count = args->SubRectCnt ? args->SubRectCnt : 1;
    UINT patches = args->Flags.Blt ? 2 : 1;
    UINT emitted = 0;
    const app_runos_addon_wddm_surface *dst;
    UINT step;
    /* MMIO flips have no DMA packet. The scheduler supplies the
     * resident address later through SetVidPnSourceAddress. */
    if (args->Flags.Flip) {
        const app_runos_addon_wddm_device *device = context;
        const app_runos_addon_wddm_surface *source;
        /* Win7 also marks scheduler-managed MMIO flips as nonblocking.
         * Neither form queues a wait or a DMA flip in this driver. */
        DXGK_PRESENTFLAGS extra = args->Flags;
        extra.Flip = 0;
        extra.FlipWithNoWait = 0;
        if (device->adapter->draw_revision < APP_RUNOS_BOARD_FLIP_REVISION ||
            extra.Value || args->FlipInterval > D3DDDI_FLIPINTERVAL_ONE)
            return STATUS_NOT_SUPPORTED;
        source = args->pAllocationList[DXGK_PRESENT_SOURCE_INDEX].hDeviceSpecificAllocation;
        if (!source || source->volume_depth || source->cube || source->extra_levels ||
            (!app_runos_addon_wddm_surface_format(source->format) && source->format != D3DDDIFMT_R5G6B5) ||
            8u * app_runos_addon_wddm_block_bytes(source->format) != device->adapter->mode >> 24 ||
            source->width != (device->adapter->mode & 0xfffu) ||
            source->height != ((device->adapter->mode >> 12) & 0xfffu))
            return STATUS_INVALID_PARAMETER;
        return STATUS_SUCCESS;
    }
    if (args->Flags.Value != 1 && args->Flags.Value != 2) return STATUS_NOT_SUPPORTED;
    if (i >= count) return STATUS_INVALID_PARAMETER;
    dst = args->pAllocationList[DXGK_PRESENT_DESTINATION_INDEX].hDeviceSpecificAllocation;
    if (!dst || (dst->format != D3DDDIFMT_R5G6B5 && !app_runos_addon_wddm_surface_format(dst->format)))
        return STATUS_INVALID_PARAMETER;
    step = app_runos_addon_wddm_block_bytes(dst->format);
    if (args->Flags.Blt) {
        const app_runos_addon_wddm_surface *src =
            args->pAllocationList[DXGK_PRESENT_SOURCE_INDEX].hDeviceSpecificAllocation;
        if (!src || (step == 2 ? src->format != dst->format : !app_runos_addon_wddm_surface_format(src->format)))
            return STATUS_INVALID_PARAMETER;
    }
    if (args->Flags.Blt &&
        ((LONGLONG)args->SrcRect.right - args->SrcRect.left != (LONGLONG)args->DstRect.right - args->DstRect.left ||
         (LONGLONG)args->SrcRect.bottom - args->SrcRect.top != (LONGLONG)args->DstRect.bottom - args->DstRect.top))
        return app_runos_addon_wddm_stretch(context, args);
    for (; i < count; ++i) {
        const RECT *rect = args->SubRectCnt ? &args->pDstSubRects[i] : &args->DstRect;
        app_runos_board_packet packet = {APP_RUNOS_BOARD_PROTOCOL, sizeof(packet)};
        UINT base = emitted * sizeof(packet);
        if (args->DmaSize - base < sizeof(packet) || args->PatchLocationListOutSize / patches <= emitted) {
            args->MultipassOffset = i;
            return STATUS_GRAPHICS_INSUFFICIENT_DMA_BUFFER;
        }
        if (!app_runos_addon_wddm_valid_rect(rect) || (UINT)(rect->right - rect->left) > MAXULONG / 4)
            return STATUS_INVALID_PARAMETER;
        packet.bytes = (rect->right - rect->left) * step;
        packet.rows = rect->bottom - rect->top;
        packet.operation = args->Flags.Blt ? APP_RUNOS_BOARD_BLIT :
            step == 2 ? APP_RUNOS_BOARD_CLEAR_D16 : APP_RUNOS_BOARD_COLOR;
        packet.source = args->Color;
        if (!app_runos_addon_wddm_region(args->pAllocationList, &args->pPatchLocationListOut,
                DXGK_PRESENT_DESTINATION_INDEX,
                base + FIELD_OFFSET(app_runos_board_packet, offset), rect->left, rect->top,
                packet.bytes / step, packet.rows, &packet.pitch, &packet.offset)) return STATUS_INVALID_PARAMETER;
        if (args->Flags.Blt) {
            LONGLONG x = (LONGLONG)args->SrcRect.left + rect->left - args->DstRect.left;
            LONGLONG y = (LONGLONG)args->SrcRect.top + rect->top - args->DstRect.top;
            if (x < 0 || y < 0 || x > MAXLONG || y > MAXLONG ||
                !app_runos_addon_wddm_region(args->pAllocationList, &args->pPatchLocationListOut,
                    DXGK_PRESENT_SOURCE_INDEX,
                    base + FIELD_OFFSET(app_runos_board_packet, source), (LONG)x, (LONG)y,
                    packet.bytes / step, packet.rows, &packet.source_pitch, &packet.source)) return STATUS_INVALID_PARAMETER;
        }
        RtlCopyMemory(args->pDmaBuffer, &packet, sizeof(packet));
        args->pDmaBuffer = (PUCHAR)args->pDmaBuffer + sizeof(packet);
        ++emitted;
    }
    return STATUS_SUCCESS;
}

/* Stretch and draw pack both extents. Zero source dimensions denote a solid draw. */
static BOOLEAN app_runos_addon_wddm_extents(app_runos_board_packet *packet,
    const app_runos_addon_wddm_command *command)
{
    if (packet->bytes > MAXUSHORT || packet->rows > MAXUSHORT ||
        command->source_width > MAXUSHORT || command->source_height > MAXUSHORT)
        return FALSE;
    packet->bytes |= command->source_width << 16;
    packet->rows |= command->source_height << 16;
    return TRUE;
}

/* A color view may suppress alpha. Storage determines all other formats. */
static UINT app_runos_addon_wddm_sample_view(const app_runos_addon_wddm_surface *surface, UINT view)
{
    UINT encoding = app_runos_addon_wddm_encoding(surface->format);
    if (encoding == APP_RUNOS_BOARD_ARGB && view) encoding = APP_RUNOS_BOARD_XRGB;
    if (surface->cube) encoding |= APP_RUNOS_BOARD_CUBE;
    return encoding | ((UINT)surface->extra_levels << 4) | ((UINT)surface->volume_depth << 8);
}

/* Additional sampled surfaces follow the optional slot zero in ascending
 * slot order. The dimensions must describe the whole allocated texture. */
static BOOLEAN app_runos_addon_wddm_textures(DXGKARG_RENDER *args,
    D3DDDI_PATCHLOCATIONLIST **out, UINT *next)
{
    UINT index = *next;
    PUCHAR base = args->pDmaBuffer;
    app_runos_board_strip *strip = (app_runos_board_strip *)(base + sizeof(app_runos_board_packet));
    UINT i;
    for (i = 0; i < ARRAYSIZE(strip->textures); ++i) {
        app_runos_board_texture *texture = &strip->textures[i];
        const app_runos_addon_wddm_surface *surface;
        texture->offset = texture->pitch = 0;
        if (!texture->width) continue;
        if (index >= args->AllocationListSize) return FALSE;
        surface = args->pAllocationList[index].hDeviceSpecificAllocation;
        if (!surface || !app_runos_addon_wddm_texture_format(surface->format) ||
            surface->width != texture->width || surface->height != texture->height)
            return FALSE;
        texture->xrgb = app_runos_addon_wddm_sample_view(surface, texture->xrgb);
        if (!app_runos_addon_wddm_region(args->pAllocationList, out, index,
                (UINT)((PUCHAR)&texture->offset - base), 0, 0, texture->width, texture->height,
                &texture->pitch, &texture->offset)) return FALSE;
        ++index;
    }
    *next = index;
    return TRUE;
}

static UINT app_runos_addon_wddm_operation(const app_runos_addon_wddm_command *command)
{
    switch (command->operation) {
    case APP_RUNOS_ADDON_WDDM_MARKER:
        return command->width == 1 && command->height == 1 ? APP_RUNOS_BOARD_COLOR : 0;
    case APP_RUNOS_ADDON_WDDM_CLEAR_DEPTH:
        return APP_RUNOS_BOARD_CLEAR_DEPTH;
    case APP_RUNOS_ADDON_WDDM_CLEAR_STENCIL:
        return APP_RUNOS_BOARD_CLEAR_STENCIL;
    case APP_RUNOS_ADDON_WDDM_CLEAR:
        return APP_RUNOS_BOARD_RENDER_CLEAR;
    case APP_RUNOS_ADDON_WDDM_DRAW:
        return APP_RUNOS_BOARD_DRAW;
    case APP_RUNOS_ADDON_WDDM_LINEAR:
        return APP_RUNOS_BOARD_LINEAR;
    case APP_RUNOS_ADDON_WDDM_LINEAR_XRGB:
        return APP_RUNOS_BOARD_LINEAR_XRGB;
    case APP_RUNOS_ADDON_WDDM_COPY_XRGB:
        return APP_RUNOS_BOARD_STRETCH_XRGB;
    case APP_RUNOS_ADDON_WDDM_COPY:
        return command->width == command->source_width && command->height == command->source_height
            ? APP_RUNOS_BOARD_BLIT : APP_RUNOS_BOARD_STRETCH;
    default:
        return 0;
    }
}

static BOOLEAN app_runos_addon_wddm_source_location(const DXGK_ALLOCATIONLIST *list,
    D3DDDI_PATCHLOCATIONLIST **out, const app_runos_addon_wddm_command *command,
    app_runos_board_packet *packet)
{
    const app_runos_addon_wddm_surface *src = list[1].hDeviceSpecificAllocation;
    if (!src || !command->source_width || !command->source_height || command->source_width > MAXULONG / 4)
        return FALSE;
    if ((src->cube || src->extra_levels || src->volume_depth) && (packet->operation != APP_RUNOS_BOARD_DRAW || command->source_x ||
        command->source_y || command->source_width != src->width || command->source_height != src->height))
        return FALSE;
    if (packet->operation == APP_RUNOS_BOARD_DRAW) {
        if (!app_runos_addon_wddm_texture_format(src->format)) return FALSE;
    } else {
        const app_runos_addon_wddm_surface *dst = list[0].hDeviceSpecificAllocation;
        if (src->format != dst->format && (!app_runos_addon_wddm_surface_format(src->format) ||
            !app_runos_addon_wddm_surface_format(dst->format))) return FALSE;
    }
    return app_runos_addon_wddm_region(list, out, 1, FIELD_OFFSET(app_runos_board_packet, source),
        command->source_x, command->source_y, command->source_width, command->source_height,
        &packet->source_pitch, &packet->source);
}

/* The depth allocation follows all sampled surfaces. Only extended draws carry stencil. */
static BOOLEAN app_runos_addon_wddm_draw_locations(DXGKARG_RENDER *args,
    D3DDDI_PATCHLOCATIONLIST **out, UINT index, const app_runos_addon_wddm_command *command)
{
    PUCHAR base = args->pDmaBuffer;
    app_runos_board_strip *strip = (app_runos_board_strip *)(base + sizeof(app_runos_board_packet));
    app_runos_board_draw_state *state = &strip->state;
    const app_runos_addon_wddm_surface *depth;
    const app_runos_board_stencil *stencil = !app_runos_board_mesh_length(args->CommandLength - sizeof(*command)) &&
        args->CommandLength >=
        sizeof(*command) + APP_RUNOS_BOARD_EXTENDED_BYTES ? &strip->stencil : NULL;
    BOOLEAN d24 = stencil && stencil->d24s8;
    BOOLEAN writes = state->depth_write || (stencil && app_runos_board_stencil_writes(stencil));
    UINT pitch;
    if (stencil) strip->volume_depth = 0;
    if (index == 2) {
        const app_runos_addon_wddm_surface *src = args->pAllocationList[1].hDeviceSpecificAllocation;
        if (src->volume_depth && !stencil) return FALSE;
        if (stencil) strip->volume_depth = src->volume_depth;
        state->source_xrgb = (BYTE)app_runos_addon_wddm_sample_view(src, state->source_xrgb);
    }
    if (args->CommandLength == sizeof(*command) + sizeof(*strip) &&
        !app_runos_addon_wddm_textures(args, out, &index)) return FALSE;
    state->depth_offset = state->depth_pitch = 0;
    if (!state->depth_func) return !writes && !d24 && index == args->AllocationListSize;
    if (stencil && stencil->enabled && !d24) return FALSE;
    if (index + 1 != args->AllocationListSize || state->depth_func > 8 || state->depth_write > 1 ||
        (writes && !args->pAllocationList[index].WriteOperation)) return FALSE;
    depth = args->pAllocationList[index].hDeviceSpecificAllocation;
    if (!depth || depth->format != (d24 ? D3DDDIFMT_D24S8 : D3DDDIFMT_D16) ||
        depth->width < command->width || depth->height < command->height) return FALSE;
    pitch = app_runos_addon_wddm_pitch(depth->width, depth->format);
    if (pitch > MAXUSHORT) return FALSE;
    state->depth_pitch = (USHORT)pitch;
    return app_runos_addon_wddm_relocate(args->pAllocationList, out, index,
        (UINT)((PUCHAR)&state->depth_offset - base), 0, &state->depth_offset);
}

/* Translate one complete operation. Build every relocation from the
 * kernel's allocation list, never from a guest-provided physical address. */
static NTSTATUS app_runos_addon_wddm_translate(DXGKARG_RENDER *args,
    const app_runos_addon_wddm_command *command)
{
    app_runos_board_packet packet = {APP_RUNOS_BOARD_PROTOCOL, sizeof(packet)};
    D3DDDI_PATCHLOCATIONLIST *out = args->pPatchLocationListOut;
    BOOLEAN draw = command->operation == APP_RUNOS_ADDON_WDDM_DRAW;
    const app_runos_addon_wddm_surface *target;
    UINT count = 1;
    packet.operation = app_runos_addon_wddm_operation(command);
    if (!packet.operation || !command->width || command->width > MAXULONG / 4 || !command->height)
        return STATUS_INVALID_PARAMETER;
    if (command->operation == APP_RUNOS_ADDON_WDDM_COPY || command->operation == APP_RUNOS_ADDON_WDDM_COPY_XRGB ||
        command->operation == APP_RUNOS_ADDON_WDDM_LINEAR || command->operation == APP_RUNOS_ADDON_WDDM_LINEAR_XRGB ||
        (draw && (command->source_width || command->source_height))) ++count;
    if (args->AllocationListSize < count || (!draw && args->AllocationListSize != count) ||
        !args->pAllocationList[0].WriteOperation) return STATUS_INVALID_PARAMETER;
    if (args->PatchLocationListOutSize < args->AllocationListSize || args->DmaSize < sizeof(packet))
        return STATUS_GRAPHICS_INSUFFICIENT_DMA_BUFFER;
    packet.bytes = command->width * 4;
    packet.rows = command->height;
    target = args->pAllocationList[0].hDeviceSpecificAllocation;
    if (target && (target->cube || target->volume_depth)) return STATUS_INVALID_PARAMETER;
    if ((packet.operation == APP_RUNOS_BOARD_CLEAR_DEPTH || packet.operation == APP_RUNOS_BOARD_CLEAR_STENCIL) &&
        (!target || target->format != D3DDDIFMT_D24S8)) return STATUS_INVALID_PARAMETER;
    if (target && app_runos_addon_wddm_depth_format(target->format)) {
        UINT step = target->format == D3DDDIFMT_D16 ? 2 : 4;
        if (command->operation == APP_RUNOS_ADDON_WDDM_CLEAR)
            packet.operation = step == 2 ? APP_RUNOS_BOARD_CLEAR_D16 : APP_RUNOS_BOARD_COLOR;
        else if (packet.operation != APP_RUNOS_BOARD_CLEAR_DEPTH && packet.operation != APP_RUNOS_BOARD_CLEAR_STENCIL)
            return STATUS_INVALID_PARAMETER;
        if (command->x < 0 || command->y < 0 || (UINT)command->x >= target->width ||
            (UINT)command->y >= target->height || command->width > target->width - command->x ||
            command->height > target->height - command->y) return STATUS_INVALID_PARAMETER;
        packet.bytes = command->width * step;
        packet.pitch = app_runos_addon_wddm_pitch(target->width, target->format);
        if (!app_runos_addon_wddm_relocate(args->pAllocationList, &out, 0,
                FIELD_OFFSET(app_runos_board_packet, offset), command->y * packet.pitch + command->x * step,
                &packet.offset)) return STATUS_INVALID_PARAMETER;
    } else if (target && !app_runos_addon_wddm_surface_format(target->format)) {
        if (target->format == D3DDDIFMT_R5G6B5 && command->operation == APP_RUNOS_ADDON_WDDM_CLEAR)
            packet.operation = APP_RUNOS_BOARD_CLEAR_D16;
        else if (packet.operation != APP_RUNOS_BOARD_BLIT) return STATUS_INVALID_PARAMETER;
        if (!app_runos_addon_wddm_region(args->pAllocationList, &out, 0,
                FIELD_OFFSET(app_runos_board_packet, offset), command->x, command->y,
                command->width, packet.rows, &packet.pitch, &packet.offset)) return STATUS_INVALID_PARAMETER;
        packet.bytes = app_runos_addon_wddm_units(command->width, target->format) *
            app_runos_addon_wddm_block_bytes(target->format);
        packet.rows = app_runos_addon_wddm_units(command->height, target->format);
    } else if (!app_runos_addon_wddm_location(args->pAllocationList, &out, 0,
            FIELD_OFFSET(app_runos_board_packet, offset), command->x, command->y,
            packet.bytes, packet.rows, &packet.pitch, &packet.offset))
        return STATUS_INVALID_PARAMETER;
    if (count == 2) {
        if (!app_runos_addon_wddm_source_location(args->pAllocationList, &out, command, &packet))
            return STATUS_INVALID_PARAMETER;
    } else if (!draw) {
        UINT rgb = command->color;
        packet.source = target->format == D3DDDIFMT_R5G6B5
            ? ((rgb >> 8) & 0xf800u) | ((rgb >> 5) & 0x07e0u) | ((rgb >> 3) & 0x001fu)
            : rgb;
    }
    if (draw && !app_runos_addon_wddm_draw_locations(args, &out, count, command))
        return STATUS_INVALID_PARAMETER;
    if ((draw || (count == 2 && packet.operation != APP_RUNOS_BOARD_BLIT)) &&
        !app_runos_addon_wddm_extents(&packet, command)) return STATUS_INVALID_PARAMETER;
    RtlCopyMemory(args->pDmaBuffer, &packet, sizeof(packet));
    args->pDmaBuffer = (PUCHAR)args->pDmaBuffer + sizeof(packet);
    args->pPatchLocationListOut = out;
    return STATUS_SUCCESS;
}
