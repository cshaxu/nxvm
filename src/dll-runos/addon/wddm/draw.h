static HRESULT APIENTRY dll_runos_addon_wddm_flush(HANDLE handle)
{
    dll_runos_addon_wddm_client *device = handle;
    D3DDDICB_CREATECONTEXT *context = &device->context;
    D3DDDICB_RENDER request;
    HRESULT hr;
    if (!device->used) return S_OK;
    SecureZeroMemory(&request, sizeof(request));
    request.hContext = context->hContext;
    request.CommandLength = device->used;
    request.NumAllocations = device->allocations;
    device->used = device->draws = device->allocations = 0;
    hr = device->callbacks.pfnRenderCb(device->runtime, &request);
    if (FAILED(hr)) return hr;
    context->pCommandBuffer = request.pNewCommandBuffer;
    context->CommandBufferSize = request.NewCommandBufferSize;
    context->pAllocationList = request.pNewAllocationList;
    context->AllocationListSize = request.NewAllocationListSize;
    context->pPatchLocationList = request.pNewPatchLocationList;
    context->PatchLocationListSize = request.NewPatchLocationListSize;
    return S_OK;
}

static BOOL dll_runos_addon_wddm_equal(const void *left, const void *right, UINT bytes)
{
    const BYTE *a = left, *b = right;
    while (bytes--) if (*a++ != *b++) return FALSE;
    return TRUE;
}

static void dll_runos_addon_wddm_append_vectors(BYTE *out, const dll_runos_board_strip *strip, UINT width)
{
    UINT i;
    for (i = 0; i < strip->count; ++i) {
        CopyMemory(out, strip->inputs[i], sizeof(strip->inputs[i]));
        __movsb(out + sizeof(strip->inputs[i]), (const BYTE *)strip->extra_inputs[i], (width - 2) * 16);
        out += width * 16;
    }
}

/* Fold only adjacent wide records in this unsubmitted list. The mesh
 * tail grows by at most four vertices of sixteen float4s, so it cannot
 * reach the new record's inline inputs while we unpack them. */
static BOOL dll_runos_addon_wddm_join(dll_runos_addon_wddm_client *device,
    const dll_runos_addon_wddm_command *record, const dll_runos_board_strip *next)
{
    dll_runos_addon_wddm_command *last = (dll_runos_addon_wddm_command *)
        ((BYTE *)device->context.pCommandBuffer + device->last_offset);
    dll_runos_board_strip *strip = (dll_runos_board_strip *)(last + 1);
    BYTE *tail = (BYTE *)strip + DLL_RUNOS_BOARD_COMPACT_BYTES;
    UINT groups = LOWORD(last->color) == DLL_RUNOS_BOARD_WIDE_BYTES ? 1 : strip->inputs[0][0][0];
    UINT width = device->last_width, vectors = width * next->count, bytes;
    if (groups >= DLL_RUNOS_BOARD_MESH_LIMIT || (groups + 1) * vectors > DLL_RUNOS_BOARD_MESH_VECTORS ||
        HIWORD(last->color) != HIWORD(record->color) ||
        !dll_runos_addon_wddm_equal(&last->x, &record->x, sizeof(*last) - FIELD_OFFSET(dll_runos_addon_wddm_command, x)) ||
        strip->count != next->count ||
        (groups == 1 ? strip->blend_factor : strip->inputs[0][0][2]) != next->blend_factor ||
        !dll_runos_addon_wddm_equal(&strip->state, &next->state, sizeof(strip->state)) ||
        !dll_runos_addon_wddm_equal(strip, next, FIELD_OFFSET(dll_runos_board_strip, inputs)))
        return FALSE;
    if (groups == 1) {
        UINT factor = strip->blend_factor;
        dll_runos_addon_wddm_append_vectors(tail, strip, width);
        SecureZeroMemory(strip->inputs, sizeof(strip->inputs));
        strip->inputs[0][0][1] = width;
        strip->inputs[0][0][2] = factor;
    }
    dll_runos_addon_wddm_append_vectors(tail + groups * vectors * 16, next, width);
    strip->inputs[0][0][0] = ++groups;
    bytes = dll_runos_board_mesh_bytes(groups * vectors);
    SecureZeroMemory(tail + groups * vectors * 16, bytes - DLL_RUNOS_BOARD_COMPACT_BYTES - groups * vectors * 16);
    last->color = (last->color & 0xffff0000u) | bytes;
    device->used = device->last_offset + sizeof(*last) + bytes;
    return TRUE;
}

static HRESULT dll_runos_addon_wddm_send(dll_runos_addon_wddm_client *device,
    const dll_runos_addon_wddm_resource *dst, const dll_runos_addon_wddm_resource *src,
    const dll_runos_addon_wddm_command *command, const dll_runos_addon_wddm_vertices *strip)
{
    D3DDDICB_CREATECONTEXT *context = &device->context;
    dll_runos_board_strip *packed;
    UINT i, inputs = 1 + (strip ? strip->sources : (src != NULL));
    HRESULT hr;
    /* Keep each transfer list homogeneous and within one allocation pair. */
    const BOOL plain = device->abi >= DLL_RUNOS_ADDON_WDDM_COPY_ABI &&
        command->operation == DLL_RUNOS_ADDON_WDDM_COPY &&
        command->width == command->source_width && command->height == command->source_height;
    const BOOL filter = device->abi >= DLL_RUNOS_ADDON_WDDM_FILTER_ABI &&
        command->operation == DLL_RUNOS_ADDON_WDDM_LINEAR;
    const UINT copy = (plain || filter) && src && src->allocation != dst->allocation ? command->operation : 0;
    const BOOL defer = device->abi >= DLL_RUNOS_ADDON_WDDM_LIST_ABI && strip &&
        strip->sources <= 1 && !strip->depth && strip->bytes != sizeof(dll_runos_board_strip) &&
        sizeof(*command) + strip->bytes + sizeof(dll_runos_board_list) <= context->CommandBufferSize;
    UINT length = sizeof(*command) + (strip ? strip->bytes : 0);
    UINT slots = inputs + (strip && strip->depth);
    dll_runos_addon_wddm_command record = *command;
    if (device->used && ((!defer && !copy) || device->copy_operation != copy ||
        (copy && context->pAllocationList[1].hAllocation != src->allocation) ||
        device->draws == (UINT)(defer && device->abi >= DLL_RUNOS_ADDON_WDDM_LONG_ABI
            ? DLL_RUNOS_BOARD_LONG_LIMIT : DLL_RUNOS_BOARD_LIST_LIMIT) ||
        context->pAllocationList[0].hAllocation != dst->allocation ||
        device->used + length + sizeof(dll_runos_board_list) > context->CommandBufferSize ||
        (!copy && device->allocations + slots - 1u > context->AllocationListSize))) {
        hr = dll_runos_addon_wddm_flush(device);
        if (FAILED(hr)) return hr;
    }
    if (context->CommandBufferSize < length || context->AllocationListSize < slots)
        return D3DERR_OUTOFVIDEOMEMORY;
    packed = (dll_runos_board_strip *)((BYTE *)context->pCommandBuffer + device->used + sizeof(*command));
    if (strip && !dll_runos_addon_wddm_pack_strip(device, packed, strip)) return D3DERR_INVALIDCALL;
    context->pAllocationList[0].hAllocation = dst->allocation;
    context->pAllocationList[0].Value = 1;
    if (!device->used) {
        device->allocations = 1;
        device->copy_operation = copy;
    }
    if (defer) {
        record.operation = DLL_RUNOS_ADDON_WDDM_LIST;
        record.color = strip->bytes;
    }
    for (i = 1; i < inputs; ++i) {
        UINT slot = copy ? 1 : device->allocations;
        if (strip) src = device->texture[strip->slot[i - 1]];
        if (defer) {
            for (slot = 1; slot < device->allocations; ++slot)
                if (context->pAllocationList[slot].hAllocation == src->allocation) break;
            record.color |= slot << 16;
        }
        context->pAllocationList[slot].hAllocation = src->allocation;
        context->pAllocationList[slot].Value = 0;
        if (slot == device->allocations) ++device->allocations;
    }
    if (inputs < slots) {
        context->pAllocationList[inputs].hAllocation = device->depth->allocation;
        context->pAllocationList[inputs].Value = packed->state.depth_write ||
            (strip->bytes >= DLL_RUNOS_BOARD_EXTENDED_BYTES && dll_runos_board_stencil_writes(&packed->stencil));
        ++device->allocations;
    }
    if (defer && strip->bytes == DLL_RUNOS_BOARD_WIDE_BYTES && strip->vector_width > 2 &&
        strip->count >= 3 && (!src || src->allocation != dst->allocation)) {
        if (device->used && device->last_width == strip->vector_width &&
            dll_runos_addon_wddm_join(device, &record, packed)) return S_OK;
        device->last_width = strip->vector_width;
        device->last_offset = device->used;
    } else device->last_width = 0;
    CopyMemory((BYTE *)context->pCommandBuffer + device->used, &record, sizeof(record));
    device->used += length;
    ++device->draws;
    return (defer || copy) ? S_OK : dll_runos_addon_wddm_flush(device);
}

static HRESULT APIENTRY dll_runos_addon_wddm_indices(HANDLE handle, UINT size, const VOID *data)
{
    dll_runos_addon_wddm_client *device = handle;
    if (data && size != 2 && size != 4) return D3DERR_INVALIDCALL;
    device->index_buffer = NULL;
    device->indices = data;
    device->index_size = size;
    return S_OK;
}

static HRESULT APIENTRY dll_runos_addon_wddm_set_indices(HANDLE handle, const D3DDDIARG_SETINDICES *args)
{
    dll_runos_addon_wddm_client *device = handle;
    const dll_runos_addon_wddm_resource *buffer = args->hIndexBuffer;
    if (buffer && !(args->Stride == 2 && buffer->format == D3DDDIFMT_INDEX16) &&
        !(args->Stride == 4 && buffer->format == D3DDDIFMT_INDEX32)) return D3DERR_INVALIDCALL;
    device->index_buffer = buffer;
    device->indices = buffer ? buffer->data : NULL;
    device->index_size = args->Stride;
    return S_OK;
}

/* VStart and BaseVertexIndex count vertices. Apply the byte stride later
 * for each field, after checking the common index against all streams. */
static BOOL dll_runos_addon_wddm_vertex_index(const dll_runos_addon_wddm_client *device,
    const D3DDDIARG_DRAWINDEXEDPRIMITIVE *indexed, UINT vertex, INT base, UINT last, UINT *result)
{
    if (indexed) {
        UINT size = device->index_size;
        vertex = size == 2 ? ((const WORD *)device->indices)[vertex] :
            ((const UINT *)device->indices)[vertex];
        if (vertex < indexed->MinIndex || vertex - indexed->MinIndex >= indexed->NumVertices ||
            (LONGLONG)vertex + base < 0 || (LONGLONG)vertex + base > MAXDWORD)
            return FALSE;
        vertex += base;
    }
    if (vertex > last) return FALSE;
    *result = vertex;
    return TRUE;
}

/* Validate the whole index range before the first submission. User
 * memory supplies no length, so only its byte offsets are bounded. */
static BOOL dll_runos_addon_wddm_span(const dll_runos_addon_wddm_client *device,
    const D3DDDIARG_DRAWINDEXEDPRIMITIVE *indexed, UINT start, UINT span)
{
    UINT bytes, limit;
    if (!indexed) return start <= MAXDWORD - (span - 1);
    if (!device->indices) return FALSE;
    bytes = device->index_buffer ? device->index_buffer->width : MAXDWORD;
    limit = bytes / device->index_size;
    return start <= limit && span <= limit - start;
}

/* Keep the allocation list dense in sampler order. A sparse program
 * using only higher slots leaves the legacy source fields empty. */
static BOOL dll_runos_addon_wddm_bind_sources(const dll_runos_addon_wddm_client *device,
    dll_runos_addon_wddm_command *command, dll_runos_addon_wddm_vertices *packet)
{
    UINT mask = device->pixel ? device->pixel->samplers : dll_runos_addon_wddm_stage(device, packet);
    UINT slot;
    if (mask > 1) packet->bytes = sizeof(dll_runos_board_strip);
    packet->sources = 0;
    for (slot = 0; mask; ++slot, mask >>= 1) {
        const dll_runos_addon_wddm_resource *source;
        if (!(mask & 1u)) continue;
        source = device->texture[slot];
        if (!source || source->allocation == device->target->allocation) return FALSE;
        if (device->pixel) {
            const dll_runos_addon_wddm_program_data *ps = device->pixel;
            UINT declared = ps->sampler_2d | ps->sampler_cube | ps->sampler_volume;
            UINT actual = source->volume_depth ? ps->sampler_volume :
                source->faces == 1 ? ps->sampler_2d : ps->sampler_cube;
            if ((declared & ~actual) & (1u << slot)) return FALSE;
        }
        packet->slot[packet->sources++] = (BYTE)slot;
        if (!slot) {
            if (source->volume_depth && packet->bytes < DLL_RUNOS_BOARD_EXTENDED_BYTES)
                packet->bytes = DLL_RUNOS_BOARD_EXTENDED_BYTES;
            command->source_width = source->width;
            command->source_height = source->height;
        }
    }
    return TRUE;
}

/* Two ordered triangles sharing a reversed edge fit one strip. Cyclic
 * rotation preserves winding. Only Gouraud shading is supported. */
static BOOL dll_runos_addon_wddm_pair(UINT *v, const UINT *next)
{
    UINT i, j;
    for (i = 0; i < 3; ++i) {
        UINT a = v[i], b = v[(i + 1) % 3], c = v[(i + 2) % 3];
        for (j = 0; j < 3; ++j) {
            if (next[j] != c || next[(j + 1) % 3] != b) continue;
            v[0] = a;
            v[1] = b;
            v[2] = c;
            v[3] = next[(j + 2) % 3];
            return TRUE;
        }
    }
    return FALSE;
}

typedef struct dll_runos_addon_wddm_shape { UINT size, advance; } dll_runos_addon_wddm_shape;

static UINT dll_runos_addon_wddm_primitive(const dll_runos_addon_wddm_client *device,
    D3DPRIMITIVETYPE type, dll_runos_addon_wddm_shape shape, UINT count, INT base, UINT start,
    const D3DDDIARG_DRAWINDEXEDPRIMITIVE *indexed, UINT last, UINT n, UINT *vertex)
{
    UINT i, points;
    points = type == D3DPT_TRIANGLESTRIP && n + 1 < count ? 4 : shape.size;
    for (i = 0; i < points; ++i) {
        UINT relative = shape.advance * n + i;
        if (type == D3DPT_TRIANGLEFAN && !i) relative = 0;
        if (!dll_runos_addon_wddm_vertex_index(device, indexed, start + relative, base,
                last, &vertex[i]))
            return 0;
    }
    if (indexed && type == D3DPT_TRIANGLELIST && n + 1 < count) {
        UINT next[3];
        for (i = 0; i < 3; ++i)
            if (!dll_runos_addon_wddm_vertex_index(device, indexed, start + 3 * (n + 1) + i,
                    base, last, &next[i])) return 0;
        if (dll_runos_addon_wddm_pair(vertex, next)) points = 4;
    }
    return points;
}

static UINT dll_runos_addon_wddm_group_limit(const dll_runos_addon_wddm_client *device,
    dll_runos_addon_wddm_vertices *packet)
{
    packet->vector_width = 0;
    if (device->abi < DLL_RUNOS_ADDON_WDDM_BATCH_ABI || packet->depth ||
        packet->bytes == sizeof(dll_runos_board_strip) || dll_runos_addon_wddm_long_program(device, packet->program) ||
        (device->abi < DLL_RUNOS_ADDON_WDDM_MESH_FACTOR_ABI && dll_runos_addon_wddm_uses_factor(device)) ||
        packet->program->loops || packet->program->calls ||
        (packet->sources && device->texture[0]->volume_depth)) return 1;
    if (device->abi < DLL_RUNOS_ADDON_WDDM_MESH_ABI)
        return packet->program->input_mask & ~7u ? 1 : DLL_RUNOS_BOARD_BATCH_LIMIT;
    /* Inputs were resolved in ascending register order, including holes. */
    packet->vector_width = packet->fields ? packet->input[packet->fields - 1].slot + 1 : 1;
    return min(DLL_RUNOS_BOARD_MESH_LIMIT, DLL_RUNOS_BOARD_MESH_VECTORS / (4 * packet->vector_width));
}

static HRESULT dll_runos_addon_wddm_geometry(dll_runos_addon_wddm_client *device,
    D3DPRIMITIVETYPE type, UINT count, INT base, UINT start, const D3DDDIARG_DRAWINDEXEDPRIMITIVE *indexed)
{
    dll_runos_addon_wddm_command command = {DLL_RUNOS_ADDON_WDDM_DRAW};
    /* Lists consume an entire primitive. Strips share vertices, and
     * a fan reuses the first vertex of the draw. */
    static const dll_runos_addon_wddm_shape topology[] = {
        {1, 1}, {2, 2}, {2, 1}, /* point list, line list, line strip */
        {3, 3}, {3, 1}, {3, 1}  /* triangle list, strip, fan */
    };
    const UINT shape = (UINT)type - D3DPT_POINTLIST;
    dll_runos_addon_wddm_vertices packet;
    UINT n = 0, span, bytes, limit;
    if (shape >= ARRAYSIZE(topology) || !count || count > 65535 || !device->target)
        return D3DERR_INVALIDCALL;
    span = topology[shape].size + (count - 1) * topology[shape].advance;
    if (!dll_runos_addon_wddm_span(device, indexed, start, span) ||
        !dll_runos_addon_wddm_inputs(device, &packet)) return D3DERR_INVALIDCALL;
    packet.bytes = dll_runos_addon_wddm_strip_bytes(device, packet.program);
    command.width = device->target->width;
    command.height = device->target->height;
    packet.depth = device->depth && (device->depth_enabled ||
        (device->depth->format == D3DDDIFMT_D24S8 && device->stencil.enabled));
    if (packet.depth && packet.bytes < DLL_RUNOS_BOARD_EXTENDED_BYTES &&
        (device->depth->format == D3DDDIFMT_D24S8 ||
            (topology[shape].size == 3 && (device->depth_bias || device->slope_bias))))
        packet.bytes = DLL_RUNOS_BOARD_EXTENDED_BYTES;
    if (packet.depth && (device->depth->width < command.width || device->depth->height < command.height))
        return D3DERR_INVALIDCALL;
    if (!dll_runos_addon_wddm_bind_sources(device, &command, &packet)) return D3DERR_INVALIDCALL;

    bytes = packet.bytes;
    limit = dll_runos_addon_wddm_group_limit(device, &packet);

    /* Advance strips in pairs so each new packet retains the original winding. */
    while (n < count) {
        HRESULT hr;
        packet.groups = 0;
        packet.count = 0;
        do {
            UINT *vertex = packet.vertex + packet.groups * packet.count;
            UINT points = dll_runos_addon_wddm_primitive(device, type, topology[shape], count, base,
                start, indexed, packet.last_vertex, n, vertex);
            if (!points) return D3DERR_INVALIDCALL;
            if (packet.groups && packet.count != points) break;
            packet.count = points;
            ++packet.groups;
            n += points == 4 ? 2 : 1;
        } while (packet.groups < limit && n < count &&
            (packet.count == 4 || (packet.count == 3 && packet.vector_width)));
        packet.bytes = packet.groups == 1 ? bytes : packet.vector_width ?
            dll_runos_board_mesh_bytes(packet.groups * packet.count * packet.vector_width) :
            DLL_RUNOS_BOARD_COMPACT_BYTES + DLL_RUNOS_BOARD_BATCH_STRIDE * packet.groups;
        hr = dll_runos_addon_wddm_send(device, device->target, NULL, &command, &packet);
        if (FAILED(hr)) return hr;
    }
    return S_OK;
}

static HRESULT APIENTRY dll_runos_addon_wddm_draw(HANDLE handle,
    const D3DDDIARG_DRAWPRIMITIVE *args, const UINT *flags)
{
    UNREFERENCED_PARAMETER(flags);
    return dll_runos_addon_wddm_geometry(handle, args->PrimitiveType,
        args->PrimitiveCount, 0, args->VStart, NULL);
}

static HRESULT APIENTRY dll_runos_addon_wddm_indexed(HANDLE handle,
    const D3DDDIARG_DRAWINDEXEDPRIMITIVE *args)
{
    return dll_runos_addon_wddm_geometry(handle, args->PrimitiveType,
        args->PrimitiveCount, args->BaseVertexIndex, args->StartIndex, args);
}

static HRESULT dll_runos_addon_wddm_clear_plane(dll_runos_addon_wddm_client *device,
    dll_runos_addon_wddm_resource *surface, UINT operation, UINT value, UINT count, const RECT *rectangles)
{
    dll_runos_addon_wddm_command cmd = {operation, value};
    UINT i;
    if (!count) {
        cmd.width = device->target->width;
        cmd.height = device->target->height;
        return dll_runos_addon_wddm_send(device, surface, NULL, &cmd, NULL);
    }
    for (i = 0; i < count; ++i) {
        const RECT *r = &rectangles[i];
        HRESULT hr;
        if (!dll_runos_addon_wddm_valid_rect(r)) return D3DERR_INVALIDCALL;
        cmd.x = r->left;
        cmd.y = r->top;
        cmd.width = r->right - r->left;
        cmd.height = r->bottom - r->top;
        hr = dll_runos_addon_wddm_send(device, surface, NULL, &cmd, NULL);
        if (FAILED(hr)) return hr;
    }
    return S_OK;
}

/* Display and render-target commands do not select a face or mip level. */
static BOOL dll_runos_addon_wddm_display_surface(const dll_runos_addon_wddm_resource *surface)
{
    return surface && !surface->data && !surface->volume_depth && surface->faces == 1 && surface->levels == 1 &&
        (dll_runos_addon_wddm_surface_format(surface->format) || surface->format == D3DDDIFMT_R5G6B5);
}

static HRESULT APIENTRY dll_runos_addon_wddm_fill(HANDLE handle, const D3DDDIARG_COLORFILL *args)
{
    dll_runos_addon_wddm_resource *page = dll_runos_addon_wddm_page(args->hResource, args->SubResourceIndex);
    if (args->Flags.Value || !dll_runos_addon_wddm_display_surface(page) ||
        !dll_runos_addon_wddm_region_valid(page, 0, &args->DstRect)) return D3DERR_INVALIDCALL;
    return dll_runos_addon_wddm_clear_plane(handle, page, DLL_RUNOS_ADDON_WDDM_CLEAR,
        args->Color, 1, &args->DstRect);
}

static HRESULT dll_runos_addon_wddm_upload(HANDLE handle, const D3DDDIARG_TEXBLT *args,
    UINT first, UINT target_level, UINT count, const D3DDDIARG_VOLUMEBLT *volume)
{
    const dll_runos_addon_wddm_resource *src = args->hSrcResource, *dst = args->hDstResource;
    const RECT *r = &args->SrcRect;
    D3DDDIARG_LOCK lock = {0};
    D3DDDIARG_UNLOCK unlock = {0};
    UINT width, height, offset = 0, i;
    HRESULT hr;
    if (dst->data || dst->format != src->format) return D3DERR_INVALIDCALL;
    width = r->right - r->left;
    height = r->bottom - r->top;
    lock.hResource = unlock.hResource = args->hDstResource;
    lock.SubResourceIndex = unlock.SubResourceIndex = target_level;
    lock.Flags.WriteOnly = 1;
    hr = dll_runos_addon_wddm_lock(handle, &lock);
    if (FAILED(hr)) return hr;
    for (i = 0; i < count; ++i) {
        const D3DDDI_SURFACEINFO *s = src->system + first + i;
        UINT pitch = i ? dll_runos_addon_wddm_pitch(s->Width, src->format) : lock.Pitch;
        UINT bytes = dll_runos_addon_wddm_units(i ? s->Width : width, src->format) *
            dll_runos_addon_wddm_block_bytes(src->format);
        UINT rows = dll_runos_addon_wddm_units(i ? s->Height : height, src->format), row;
        UINT slices = 1, z, stride = i ? rows * pitch : lock.SlicePitch;
        const BYTE *source = (const BYTE *)s->pSysMem +
            dll_runos_addon_wddm_byte_offset(r->left, r->top, s->SysMemPitch, src->format);
        BYTE *target = (BYTE *)lock.pSurfData + offset +
            dll_runos_addon_wddm_byte_offset(args->DstPoint.x, args->DstPoint.y, pitch, dst->format);
        if (volume) {
            source += volume->SrcBox.Front * s->SysMemSlicePitch;
            target += volume->DstZ * stride;
            slices = i ? s->Depth : volume->SrcBox.Back - volume->SrcBox.Front;
        }
        for (z = 0; z < slices; ++z)
            for (row = 0; row < rows; ++row)
                __movsb(target + z * stride + row * pitch, source + z * s->SysMemSlicePitch + row * s->SysMemPitch, bytes);
        offset += slices * stride;
    }
    return dll_runos_addon_wddm_unlock(handle, &unlock);
}

/* TexBlt names a chain, Blt names individual subresources. Match chains
 * from the smallest level and use a single lock for the entire upload. */
static HRESULT APIENTRY dll_runos_addon_wddm_tex_blt(HANDLE handle, const D3DDDIARG_TEXBLT *args)
{
    const dll_runos_addon_wddm_resource *src = args->hSrcResource, *dst = args->hDstResource;
    const RECT *r = &args->SrcRect;
    UINT first, width, height, face = args->CubeMapFace;
    if (!src->system || src->volume_depth || dst->volume_depth ||
        src->faces != dst->faces || face >= src->faces || src->levels < dst->levels)
        return D3DERR_INVALIDCALL;
    first = face * src->levels + (src->levels - dst->levels);
    if (!dll_runos_addon_wddm_region_valid(src, first, r)) return D3DERR_INVALIDCALL;
    width = r->right - r->left;
    height = r->bottom - r->top;
    if (width > dst->width || height > dst->height ||
        (UINT)args->DstPoint.x > dst->width - width || (UINT)args->DstPoint.y > dst->height - height ||
        !dll_runos_addon_wddm_aligned(args->DstPoint.x | args->DstPoint.y, dst->format))
        return D3DERR_INVALIDCALL;
    if (src->levels > 1 && (width != dst->width || height != dst->height ||
        width != src->system[first].Width || height != src->system[first].Height)) return D3DERR_NOTAVAILABLE;
    return dll_runos_addon_wddm_upload(handle, args, first, face * dst->levels, dst->levels, NULL);
}

static HRESULT APIENTRY dll_runos_addon_wddm_vol_blt(HANDLE handle, const D3DDDIARG_VOLUMEBLT *args)
{
    const dll_runos_addon_wddm_resource *src = args->hSrcResource, *dst = args->hDstResource;
    const D3DDDIBOX *box = &args->SrcBox;
    D3DDDIARG_TEXBLT region = {args->hDstResource, args->hSrcResource, 0,
        {args->DstX, args->DstY}, {box->Left, box->Top, box->Right, box->Bottom}};
    UINT first, width, height, depth;
    if (!src->system || !dst->volume_depth || src->levels < dst->levels) return D3DERR_INVALIDCALL;
    first = src->levels - dst->levels;
    if (!dll_runos_addon_wddm_box_valid(src, first, box)) return D3DERR_INVALIDCALL;
    width = box->Right - box->Left;
    height = box->Bottom - box->Top;
    depth = box->Back - box->Front;
    if (width > dst->width || height > dst->height || depth > dst->volume_depth ||
        args->DstX > dst->width - width || args->DstY > dst->height - height ||
        args->DstZ > dst->volume_depth - depth) return D3DERR_INVALIDCALL;
    if (src->levels > 1 && (width != dst->width || height != dst->height || depth != dst->volume_depth ||
        width != src->system[first].Width || height != src->system[first].Height ||
        depth != src->system[first].Depth)) return D3DERR_NOTAVAILABLE;
    return dll_runos_addon_wddm_upload(handle, &region, first, 0, dst->levels, args);
}

/* DWM labels the boundaries of a present sequence. Each rectangle
 * already goes straight to RenderCb in order, including the last. */
static BOOL dll_runos_addon_wddm_blt_flags(D3DDDI_BLTFLAGS flags)
{
    if (flags.ContinuePresentToDwm && (flags.BeginPresentToDwm || flags.EndPresentToDwm)) return FALSE;
    flags.BeginPresentToDwm = flags.ContinuePresentToDwm = flags.EndPresentToDwm = 0;
    return flags.Value <= D3DTEXF_LINEAR;
}

static HRESULT dll_runos_addon_wddm_download(HANDLE handle, const D3DDDIARG_BLT *args)
{
    const dll_runos_addon_wddm_resource *from = args->hSrcResource, *to = args->hDstResource;
    const D3DDDI_SURFACEINFO *out = to->system + args->DstSubResourceIndex;
    const RECT *dst = &args->DstRect;
    D3DDDIARG_LOCK lock = {0};
    D3DDDIARG_UNLOCK unlock = {0};
    UINT rows, bytes, y;
    BYTE *target;
    HRESULT hr;
    if (from->format != to->format || from->data ||
        dst->right - dst->left != args->SrcRect.right - args->SrcRect.left ||
        dst->bottom - dst->top != args->SrcRect.bottom - args->SrcRect.top) return D3DERR_NOTAVAILABLE;
    lock.hResource = unlock.hResource = args->hSrcResource;
    lock.SubResourceIndex = unlock.SubResourceIndex = args->SrcSubResourceIndex;
    lock.Flags.ReadOnly = lock.Flags.AreaValid = 1;
    lock.Area = args->SrcRect;
    hr = dll_runos_addon_wddm_lock(handle, &lock);
    if (FAILED(hr)) return hr;
    rows = dll_runos_addon_wddm_units(dst->bottom - dst->top, to->format);
    bytes = dll_runos_addon_wddm_units(dst->right - dst->left, to->format) *
        dll_runos_addon_wddm_block_bytes(to->format);
    target = (BYTE *)out->pSysMem +
        dll_runos_addon_wddm_byte_offset(dst->left, dst->top, out->SysMemPitch, to->format);
    for (y = 0; y < rows; ++y)
        __movsb(target + y * out->SysMemPitch, (BYTE *)lock.pSurfData + y * lock.Pitch, bytes);
    return dll_runos_addon_wddm_unlock(handle, &unlock);
}

static HRESULT APIENTRY dll_runos_addon_wddm_blt(HANDLE handle, const D3DDDIARG_BLT *args)
{
    const RECT *dst = &args->DstRect, *src = &args->SrcRect;
    UINT i = args->SrcSubResourceIndex, j = args->DstSubResourceIndex;
    const dll_runos_addon_wddm_resource *from = dll_runos_addon_wddm_subresource(args->hSrcResource, &i);
    const dll_runos_addon_wddm_resource *to = dll_runos_addon_wddm_subresource(args->hDstResource, &j);
    dll_runos_addon_wddm_command cmd = {DLL_RUNOS_ADDON_WDDM_COPY};
    if (!from || !to || from->volume_depth || to->volume_depth || !dll_runos_addon_wddm_blt_flags(args->Flags) ||
        !dll_runos_addon_wddm_region_valid(to, j, dst) ||
        !dll_runos_addon_wddm_region_valid(from, i, src))
        return D3DERR_INVALIDCALL;
    if (to->system) return dll_runos_addon_wddm_download(handle, args);
    if (from->system) {
        D3DDDIARG_TEXBLT upload = {args->hDstResource, args->hSrcResource, 0,
            {dst->left, dst->top}, *src};
        if (dst->right - dst->left != src->right - src->left ||
            dst->bottom - dst->top != src->bottom - src->top) return D3DERR_NOTAVAILABLE;
        return dll_runos_addon_wddm_upload(handle, &upload, args->SrcSubResourceIndex, args->DstSubResourceIndex, 1, NULL);
    }
    if (to->data || from->faces > 1 || to->faces > 1 || from->levels > 1 || to->levels > 1)
        return D3DERR_NOTAVAILABLE;
    /* X is undefined storage, never an alpha value, even on a 1:1 copy. */
    if (from->format == D3DDDIFMT_X8R8G8B8 && to->format == D3DDDIFMT_A8R8G8B8)
        cmd.operation = DLL_RUNOS_ADDON_WDDM_COPY_XRGB;
    if (!dll_runos_addon_wddm_surface_format(from->format) || !dll_runos_addon_wddm_surface_format(to->format)) {
        if (from->format != to->format || dst->right - dst->left != src->right - src->left ||
            dst->bottom - dst->top != src->bottom - src->top) return D3DERR_NOTAVAILABLE;
    } else if (args->Flags.Linear)
        cmd.operation = cmd.operation == DLL_RUNOS_ADDON_WDDM_COPY_XRGB
            ? DLL_RUNOS_ADDON_WDDM_LINEAR_XRGB : DLL_RUNOS_ADDON_WDDM_LINEAR;
    cmd.x = dst->left;
    cmd.y = dst->top;
    cmd.width = dst->right - dst->left;
    cmd.height = dst->bottom - dst->top;
    cmd.source_x = src->left;
    cmd.source_y = src->top;
    cmd.source_width = src->right - src->left;
    cmd.source_height = src->bottom - src->top;
    return dll_runos_addon_wddm_send(handle, to, from, &cmd, NULL);
}


/* Allocation alone must not change scanout. The runtime selects a
 * primary explicitly after it has acquired the display source. */
static HRESULT APIENTRY dll_runos_addon_wddm_set_display_mode(HANDLE handle,
    const D3DDDIARG_SETDISPLAYMODE *args)
{
    dll_runos_addon_wddm_client *device = handle;
    const dll_runos_addon_wddm_resource *surface = dll_runos_addon_wddm_page(args->hResource, args->SubResourceIndex);
    D3DDDICB_SETDISPLAYMODE mode = {0};
    if (!surface || !surface->primary) return D3DERR_INVALIDCALL;
    mode.hPrimaryAllocation = surface->allocation;
    { HRESULT hr = dll_runos_addon_wddm_flush(device); if (FAILED(hr)) return hr; }
    return device->callbacks.pfnSetDisplayModeCb(device->runtime, &mode);
}

static HRESULT APIENTRY dll_runos_addon_wddm_present_surface(HANDLE handle,
    const D3DDDIARG_PRESENT *args)
{
    dll_runos_addon_wddm_client *device = handle;
    const dll_runos_addon_wddm_resource *src = dll_runos_addon_wddm_page(args->hSrcResource, args->SrcSubResourceIndex);
    const dll_runos_addon_wddm_resource *dst = dll_runos_addon_wddm_page(args->hDstResource, args->DstSubResourceIndex);
    D3DDDICB_PRESENT request;
    /* Screen fills can omit both surfaces. Only supplied handles
     * have a subresource index. The miniport receives the color. */
    if (!src && (!args->Flags.ColorFill || args->Flags.Blt || args->Flags.Flip)) return D3DERR_INVALIDCALL;
    if ((args->hSrcResource && !dll_runos_addon_wddm_display_surface(src)) ||
        (args->hDstResource && !dll_runos_addon_wddm_display_surface(dst)) ||
        (src && dst && src->format != dst->format &&
            (src->format == D3DDDIFMT_R5G6B5 || dst->format == D3DDDIFMT_R5G6B5)) ||
        (args->Flags.Flip && args->FlipInterval > D3DDDI_FLIPINTERVAL_ONE))
        return D3DERR_INVALIDCALL;
    SecureZeroMemory(&request, sizeof(request));
    request.hContext = device->context.hContext;
    request.hSrcAllocation = src ? src->allocation : 0;
    request.hDstAllocation = dst ? dst->allocation : 0;
    { HRESULT hr = dll_runos_addon_wddm_flush(device); if (FAILED(hr)) return hr; }
    return device->callbacks.pfnPresentCb(device->runtime, &request);
}

static HRESULT APIENTRY dll_runos_addon_wddm_target(HANDLE handle, const D3DDDIARG_SETRENDERTARGET *args)
{
    dll_runos_addon_wddm_client *device = handle;
    dll_runos_addon_wddm_resource *target = dll_runos_addon_wddm_page(args->hRenderTarget, args->SubResourceIndex);
    if (args->RenderTargetIndex || ((args->hRenderTarget || args->SubResourceIndex) &&
        (!dll_runos_addon_wddm_display_surface(target) || target->format == D3DDDIFMT_R5G6B5)))
        return D3DERR_INVALIDCALL;
    device->target = target;
    return S_OK;
}

static HRESULT APIENTRY dll_runos_addon_wddm_clear(HANDLE handle, const D3DDDIARG_CLEAR *args,
    UINT count, const RECT *rectangles)
{
    dll_runos_addon_wddm_client *device = handle;
    HRESULT hr = S_OK;
    UINT planes = args->Flags & (D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL);
    UINT operation = DLL_RUNOS_ADDON_WDDM_CLEAR, value = 0;
    BOOL d24s8 = device->depth && device->depth->format == D3DDDIFMT_D24S8;
    if (!device->target || !args->Flags || (args->Flags & ~(D3DCLEAR_TARGET | planes)))
        return D3DERR_INVALIDCALL;
    if (planes & D3DCLEAR_ZBUFFER) {
        if (!device->depth || !(args->FillDepth >= 0 && args->FillDepth <= 1)) return D3DERR_INVALIDCALL;
        /* Double precision keeps depth 1.0 in the low 24 bits after rounding. */
        value = (UINT)(INT)(args->FillDepth * (d24s8 ? 16777215.0 : 65535.0) + 0.5);
        if (d24s8 && planes == D3DCLEAR_ZBUFFER) operation = DLL_RUNOS_ADDON_WDDM_CLEAR_DEPTH;
    }
    if (planes & D3DCLEAR_STENCIL) {
        if (!d24s8) return D3DERR_INVALIDCALL;
        value |= args->FillStencil << 24;
        if (planes == D3DCLEAR_STENCIL) operation = DLL_RUNOS_ADDON_WDDM_CLEAR_STENCIL;
    }
    if (args->Flags & D3DCLEAR_TARGET)
        hr = dll_runos_addon_wddm_clear_plane(device, device->target, DLL_RUNOS_ADDON_WDDM_CLEAR,
            args->FillColor, count, rectangles);
    if (SUCCEEDED(hr) && planes)
        hr = dll_runos_addon_wddm_clear_plane(device, device->depth, operation, value, count, rectangles);
    return hr;
}
