void __cdecl __movsb(unsigned char *, const unsigned char *, SIZE_T);
#pragma intrinsic(__movsb)

/* The first two inputs stay in the compact prefix. Only high input
 * registers need the final extension. Pack into the runtime buffer. */
C_ASSERT(FIELD_OFFSET(app_runos_board_strip, vertex_tail) == APP_RUNOS_BOARD_COMPACT_BYTES);
C_ASSERT(FIELD_OFFSET(app_runos_board_strip, extra_inputs) == APP_RUNOS_BOARD_EXTENDED_BYTES);
C_ASSERT(FIELD_OFFSET(app_runos_board_strip, textures) == APP_RUNOS_BOARD_WIDE_BYTES);
C_ASSERT(sizeof(app_runos_board_strip) + sizeof(app_runos_addon_wddm_command) <= APP_RUNOS_BOARD_DRAW_BYTES);

static HRESULT APIENTRY app_runos_addon_wddm_bind_vertex(HANDLE handle, HANDLE shader)
{
    app_runos_addon_wddm_client *device = handle;
    device->vertex = shader;
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_pixel(HANDLE handle,
    D3DDDIARG_CREATEPIXELSHADER *args, const UINT *words)
{
    const app_runos_addon_wddm_client *device = handle;
    return app_runos_addon_wddm_program(&args->ShaderHandle, words, args->CodeSize, TRUE, device->abi);
}

static HRESULT APIENTRY app_runos_addon_wddm_bind_pixel(HANDLE handle, HANDLE shader)
{
    app_runos_addon_wddm_client *device = handle;
    device->pixel = shader;
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_set_texture(HANDLE handle, UINT index, HANDLE resource)
{
    app_runos_addon_wddm_client *device = handle;
    app_runos_addon_wddm_resource *texture = resource;
    if (index >= ARRAYSIZE(device->texture)) return resource ? D3DERR_INVALIDCALL : S_OK;
    if (texture && (texture->data || !app_runos_addon_wddm_texture_format(texture->format))) return D3DERR_INVALIDCALL;
    device->texture[index] = texture;
    return S_OK;
}

static HRESULT app_runos_addon_wddm_bind_stream(app_runos_addon_wddm_client *device,
    UINT index, UINT stride, const app_runos_addon_wddm_resource *buffer, const BYTE *data, UINT available)
{
    app_runos_addon_wddm_stream *stream;
    if (index >= ARRAYSIZE(device->stream) ||
        (data && ((stride & 3u) || stride > APP_RUNOS_ADDON_WDDM_MAX_STRIDE))) return D3DERR_INVALIDCALL;
    stream = device->stream + index;
    stream->buffer = buffer;
    stream->data = data;
    stream->available = available;
    stream->stride = stride;
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_set_stream(HANDLE handle,
    const D3DDDIARG_SETSTREAMSOURCEUM *args, const VOID *data)
{
    app_runos_addon_wddm_client *device = handle;
    UINT i;
    if (data) {
        if (!args->Stride) return D3DERR_INVALIDCALL;
        for (i = 0; i < ARRAYSIZE(device->stream); ++i)
            if (i != args->Stream && device->stream[i].data && !device->stream[i].buffer)
                return D3DERR_INVALIDCALL;
    }
    return app_runos_addon_wddm_bind_stream(device, args->Stream, args->Stride, NULL, data,
        MAXDWORD - (UINT)(UINT_PTR)data);
}

static HRESULT APIENTRY app_runos_addon_wddm_set_buffer(HANDLE handle,
    const D3DDDIARG_SETSTREAMSOURCE *args)
{
    app_runos_addon_wddm_client *device = handle;
    const app_runos_addon_wddm_resource *buffer = args->hVertexBuffer;
    if (buffer && (buffer->format != D3DDDIFMT_VERTEXDATA || args->Offset >= buffer->width ||
        (args->Offset & 3u)))
        return D3DERR_INVALIDCALL;
    return app_runos_addon_wddm_bind_stream(device, args->Stream, args->Stride, buffer,
        buffer ? buffer->data + args->Offset : NULL, buffer ? buffer->width - args->Offset : 0);
}

static UINT app_runos_addon_wddm_semantic(const D3DDDIVERTEXELEMENT *field)
{
    return 0x80000000u | field->Usage | ((UINT)field->UsageIndex << D3DSP_DCL_USAGEINDEX_SHIFT);
}

static UINT app_runos_addon_wddm_field_bytes(UINT type)
{
    if (type <= D3DDECLTYPE_FLOAT4) return (type + 1u) * sizeof(FLOAT);
    return type == D3DDECLTYPE_SHORT4 || type == D3DDECLTYPE_SHORT4N ? 8 : 4;
}

static void app_runos_addon_wddm_move(app_runos_board_instruction *op, UINT dest, UINT input)
{
    op->opcode = D3DSIO_MOV;
    op->destination = (BYTE)dest;
    op->mask = dest >= APP_RUNOS_ADDON_WDDM_FOG ? 1 : D3DSP_WRITEMASK_ALL >> 16;
    op->source[0].slot = (BYTE)input;
    op->source[0].slot_hi = (BYTE)(input >> 8);
    op->source[0].swizzle = D3DSP_NOSWIZZLE >> D3DSP_SWIZZLE_SHIFT;
}

/* POSITIONT bypasses the bound VS. Compile a pass-through once, reserving
 * input zero for XYZRHW regardless of the byte order in stream zero. */
static BOOL app_runos_addon_wddm_screen(app_runos_addon_wddm_program_data *vs,
    const D3DDDIVERTEXELEMENT *fields, UINT count)
{
    static const FLOAT white[] = {1, 1, 1, 1};
    UINT i, end = 0, next = 1;
    BOOL diffuse = FALSE;
    for (i = 0; i < count; ++i) {
        const D3DDDIVERTEXELEMENT *field = fields + i;
        UINT index = field->UsageIndex, slot = next;
        int dest;
        if (field->Stream || field->Offset % sizeof(DWORD) || field->Offset < end) return FALSE;
        end = field->Offset + app_runos_addon_wddm_field_bytes(field->Type);
        switch (field->Usage) {
        case D3DDECLUSAGE_POSITIONT:
            if (index || field->Type != D3DDECLTYPE_FLOAT4) return FALSE;
            slot = 0;
            dest = APP_RUNOS_ADDON_WDDM_OUTPUT;
            break;
        case D3DDECLUSAGE_FOG:
        case D3DDECLUSAGE_PSIZE:
            if (index || field->Type != D3DDECLTYPE_FLOAT1) return FALSE;
            dest = app_runos_addon_wddm_output(D3DSPR_RASTOUT,
                field->Usage == D3DDECLUSAGE_FOG ? D3DSRO_FOG : D3DSRO_POINT_SIZE, FALSE);
            break;
        case D3DDECLUSAGE_COLOR:
            dest = app_runos_addon_wddm_output(D3DSPR_ATTROUT, index, FALSE);
            if (!index) diffuse = TRUE;
            break;
        case D3DDECLUSAGE_TEXCOORD:
            dest = app_runos_addon_wddm_output(D3DSPR_TEXCRDOUT, index, FALSE);
            break;
        default: return FALSE;
        }
        if (dest < 0) return FALSE;
        if (slot) ++next;
        vs->semantics[slot] = app_runos_addon_wddm_semantic(field);
        vs->input_mask |= 1u << slot;
        app_runos_addon_wddm_move(vs->code + slot, dest, app_runos_addon_wddm_vertex_input(slot));
    }
    vs->count = count;
    if (!diffuse) {
        vs->used = 1;
        vs->defined[0] = 1;
        CopyMemory(vs->literals[0], white, sizeof(white));
        app_runos_addon_wddm_move(vs->code + vs->count++,
            app_runos_addon_wddm_output(D3DSPR_ATTROUT, 0, FALSE), APP_RUNOS_ADDON_WDDM_CONSTANT);
    }
    return TRUE;
}

static HRESULT APIENTRY app_runos_addon_wddm_layout(HANDLE handle,
    D3DDDIARG_CREATEVERTEXSHADERDECL *args, const D3DDDIVERTEXELEMENT *elements)
{
    UINT i, j;
    app_runos_addon_wddm_layout_data *layout;
    BOOL screen = FALSE;
    UNREFERENCED_PARAMETER(handle);
    if (!args->NumVertexElements || args->NumVertexElements > APP_RUNOS_ADDON_WDDM_VERTEX_INPUTS)
        return D3DERR_INVALIDCALL;
    for (i = 0; i < args->NumVertexElements; ++i) {
        const D3DDDIVERTEXELEMENT *field = elements + i;
        if (field->Stream >= APP_RUNOS_ADDON_WDDM_STREAMS || field->Method || field->UsageIndex > MAXD3DDECLUSAGEINDEX ||
            field->Usage > MAXD3DDECLUSAGE || field->Type > D3DDECLTYPE_SHORT4N)
            return D3DERR_INVALIDCALL;
        if (field->Usage == D3DDECLUSAGE_POSITIONT) screen = TRUE;
        for (j = 0; j < i; ++j)
            if (app_runos_addon_wddm_semantic(elements + j) == app_runos_addon_wddm_semantic(field))
                return D3DERR_INVALIDCALL;
    }
    layout = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY,
        sizeof(*layout) + (screen ? sizeof(*layout->screen) : 0));
    if (!layout) return E_OUTOFMEMORY;
    __movsb((BYTE *)layout->fields, (const BYTE *)elements, sizeof(*elements) * args->NumVertexElements);
    layout->fields[args->NumVertexElements].Type = D3DDECLTYPE_UNUSED;
    if (screen) {
        layout->screen = (app_runos_addon_wddm_program_data *)(layout + 1);
        if (!app_runos_addon_wddm_screen(layout->screen, elements, args->NumVertexElements)) {
            HeapFree(GetProcessHeap(), 0, layout);
            return D3DERR_INVALIDCALL;
        }
    }
    args->ShaderHandle = layout;
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_bind_layout(HANDLE handle, HANDLE layout)
{
    app_runos_addon_wddm_client *device = handle;
    device->declaration = layout;
    return S_OK;
}

static HRESULT app_runos_addon_wddm_constants(VOID *data, UINT capacity,
    UINT first, UINT count, const VOID *src)
{
    if (first >= capacity || count > capacity - first) return D3DERR_INVALIDCALL;
    __movsb((BYTE *)data + first * sizeof(UINT[4]), (const BYTE *)src, count * sizeof(UINT[4]));
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_vs_const(HANDLE handle,
    const D3DDDIARG_SETVERTEXSHADERCONST *args, const VOID *data)
{
    app_runos_addon_wddm_client *device = handle;
    return app_runos_addon_wddm_constants(device->vs_constants, ARRAYSIZE(device->vs_constants),
        args->Register, args->Count, data);
}

static HRESULT APIENTRY app_runos_addon_wddm_ps_const(HANDLE handle,
    const D3DDDIARG_SETPIXELSHADERCONST *args, const FLOAT *data)
{
    app_runos_addon_wddm_client *device = handle;
    return app_runos_addon_wddm_constants(device->ps_constants, ARRAYSIZE(device->ps_constants),
        args->Register, args->Count, data);
}

typedef struct app_runos_addon_wddm_vertices {
    const app_runos_addon_wddm_program_data *program;
    UINT vertex[APP_RUNOS_BOARD_MESH_LIMIT * 4], count, groups, vector_width;
    UINT bytes, last_vertex, fields;
    UINT sources;
    BOOL depth;
    BYTE slot[APP_RUNOS_BOARD_SAMPLERS];
    UINT fixed_count;
    app_runos_board_instruction fixed[3 * APP_RUNOS_ADDON_WDDM_STAGES]; /* optional sample, RGB, alpha */
    struct { const BYTE *data; UINT slot, stride, bytes, type; } input[APP_RUNOS_ADDON_WDDM_VERTEX_INPUTS];
} app_runos_addon_wddm_vertices;

/* r0 holds this stage's sample. r1 carries CURRENT across stages.
 * RGB and alpha read only their own lanes, so both can update r1. */
static BOOL app_runos_addon_wddm_combine(app_runos_board_instruction *op,
    const BYTE *state, BYTE mask, UINT current)
{
    UINT i, count = state[0] == D3DTOP_MODULATE ? 2 : 1;
    BOOL samples = FALSE;
    op->opcode = count == 2 ? D3DSIO_MUL : D3DSIO_MOV;
    op->destination = 1;
    op->mask = mask;
    for (i = 0; i < count; ++i) {
        UINT arg = state[0] == D3DTOP_SELECTARG2 ? state[2] : state[i + 1];
        UINT slot = current;
        if (state[0] == D3DTOP_DISABLE) arg = D3DTA_CURRENT;
        if (arg == D3DTA_DIFFUSE) slot = app_runos_addon_wddm_pixel_input(D3DSPR_INPUT, 0);
        if (arg == D3DTA_TEXTURE) {
            samples = TRUE;
            slot = 0;
        }
        op->source[i].slot = (BYTE)slot;
        op->source[i].slot_hi = (BYTE)(slot >> 8);
        op->source[i].swizzle = D3DSP_NOSWIZZLE >> D3DSP_SWIZZLE_SHIFT;
    }
    return samples;
}

static UINT app_runos_addon_wddm_stage(const app_runos_addon_wddm_client *device,
    app_runos_addon_wddm_vertices *packet)
{
    app_runos_board_instruction *code = packet->fixed;
    UINT i, mask = 0, current = app_runos_addon_wddm_pixel_input(D3DSPR_INPUT, 0);
    for (i = 0; i < ARRAYSIZE(device->stage); ++i) {
        const BYTE *stage = device->stage[i];
        app_runos_board_instruction pair[2] = {0};
        BOOL samples;
        if (stage[D3DDDITSS_COLOROP] == D3DTOP_DISABLE) break;
        samples = app_runos_addon_wddm_combine(pair, stage + D3DDDITSS_COLOROP, 7, current);
        samples |= app_runos_addon_wddm_combine(pair + 1, stage + D3DDDITSS_ALPHAOP, 8, current);
        if (!device->texture[i] && (stage[D3DDDITSS_COLORARG1] == D3DTA_TEXTURE || samples)) break;
        if (samples) {
            UINT coord = app_runos_addon_wddm_pixel_input(D3DSPR_TEXTURE, i);
            SecureZeroMemory(code, sizeof(*code));
            code->opcode = D3DSIO_TEX;
            code->mask = 15;
            code->source[0].slot = (BYTE)coord;
            code->source[0].slot_hi = (BYTE)(coord >> 8);
            code->source[0].swizzle = D3DSP_NOSWIZZLE >> D3DSP_SWIZZLE_SHIFT;
            code->source[1].swizzle = (BYTE)i;
            ++code;
            mask |= 1u << i;
        }
        *code++ = pair[0];
        *code++ = pair[1];
        current = 1;
    }
    if (!i) {
        static const BYTE disabled[] = {D3DTOP_DISABLE, D3DTA_DIFFUSE, D3DTA_CURRENT};
        SecureZeroMemory(code, sizeof(*code));
        app_runos_addon_wddm_combine(code++, disabled, 15, current);
    } else code[-2].destination = APP_RUNOS_ADDON_WDDM_OUTPUT;
    code[-1].destination = APP_RUNOS_ADDON_WDDM_OUTPUT;
    packet->fixed_count = (UINT)(code - packet->fixed);
    return mask;
}

static BOOL app_runos_addon_wddm_uses_factor(const app_runos_addon_wddm_client *device)
{
    if (device->state.source >= D3DBLEND_BLENDFACTOR || device->state.destination >= D3DBLEND_BLENDFACTOR)
        return TRUE;
    return (device->state.blend & APP_RUNOS_BOARD_SEPARATE_ALPHA) &&
        (device->alpha_source >= D3DBLEND_BLENDFACTOR || device->alpha_destination >= D3DBLEND_BLENDFACTOR);
}

static BOOL app_runos_addon_wddm_long_program(const app_runos_addon_wddm_client *device,
    const app_runos_addon_wddm_program_data *vs)
{
    return vs->count > APP_RUNOS_BOARD_INSTRUCTIONS ||
        (device->pixel && device->pixel->count > APP_RUNOS_BOARD_INSTRUCTIONS) || vs->used > 32;
}

static UINT app_runos_addon_wddm_strip_bytes(const app_runos_addon_wddm_client *device,
    const app_runos_addon_wddm_program_data *vs)
{
    if (vs->input_mask & ~3u) return APP_RUNOS_BOARD_WIDE_BYTES;
    if (app_runos_addon_wddm_long_program(device, vs) || app_runos_addon_wddm_uses_factor(device))
        return APP_RUNOS_BOARD_EXTENDED_BYTES;
    return APP_RUNOS_ADDON_WDDM_DRAW_BYTES;
}

/* Resolve DCL usage pairs once per draw, including the byte limit for
 * a vertex at any index. A zero stride repeats one buffered vertex. */
static BOOL app_runos_addon_wddm_inputs(const app_runos_addon_wddm_client *device,
    app_runos_addon_wddm_vertices *packet)
{
    const app_runos_addon_wddm_program_data *vs = device->vertex;
    UINT i;
    if (!device->declaration) return FALSE;
    if (device->declaration->screen) vs = device->declaration->screen;
    if (!vs) return FALSE;
    packet->program = vs;
    packet->fields = 0;
    packet->last_vertex = MAXDWORD;
    for (i = 0; i < ARRAYSIZE(vs->semantics); ++i) {
        const D3DDDIVERTEXELEMENT *field = device->declaration->fields;
        const app_runos_addon_wddm_stream *stream;
        UINT semantic = vs->semantics[i], index, bytes, end;
        if (!(vs->input_mask & (1u << i))) continue;
        /* The decoder only permits undeclared v0/v1 in legacy programs. */
        if (!semantic) semantic = 0x80000000u | (i ? D3DDECLUSAGE_TEXCOORD : D3DDECLUSAGE_POSITION);
        while (field->Type != D3DDECLTYPE_UNUSED && app_runos_addon_wddm_semantic(field) != semantic) ++field;
        if (field->Type == D3DDECLTYPE_UNUSED) return FALSE;
        stream = device->stream + field->Stream;
        index = packet->fields++;
        packet->input[index].slot = i;
        packet->input[index].type = field->Type;
        bytes = app_runos_addon_wddm_field_bytes(field->Type);
        end = field->Offset + bytes;
        if (!stream->data || end > stream->available) return FALSE;
        if (stream->stride) {
            UINT last = (stream->available - end) / stream->stride;
            if (end > stream->stride) return FALSE;
            packet->last_vertex = min(packet->last_vertex, last);
        }
        packet->input[index].data = stream->data + field->Offset;
        packet->input[index].stride = stream->stride;
        packet->input[index].bytes = bytes;
    }
    return TRUE;
}

/* Packed declarations expand to the same four floats as FLOATn.
 * Only D3DCOLOR swaps red and blue. Signed minimum maps to -1. */
static void app_runos_addon_wddm_unpack(UINT *output, UINT type, const BYTE *data, UINT bytes)
{
    FLOAT values[4] = {0, 0, 0, 1};
    UINT i;
    if (type == D3DDECLTYPE_D3DCOLOR || type == D3DDECLTYPE_UBYTE4 || type == D3DDECLTYPE_UBYTE4N) {
        FLOAT divisor = type == D3DDECLTYPE_UBYTE4 ? 1.0f : 255.0f;
        values[0] = data[type == D3DDECLTYPE_D3DCOLOR ? 2 : 0] / divisor;
        values[1] = data[1] / divisor;
        values[2] = data[type == D3DDECLTYPE_D3DCOLOR ? 0 : 2] / divisor;
        values[3] = data[3] / divisor;
    } else {
        SHORT components[4];
        BOOL normalized = type == D3DDECLTYPE_SHORT2N || type == D3DDECLTYPE_SHORT4N;
        __movsb((BYTE *)components, data, bytes);
        for (i = 0; i < bytes / sizeof(SHORT); ++i)
            values[i] = normalized ? max(-32767, components[i]) / 32767.0f : (FLOAT)components[i];
    }
    CopyMemory(output, values, sizeof(values));
}

static BYTE app_runos_addon_wddm_opaque_factor(BYTE factor)
{
    if (factor == D3DBLEND_DESTALPHA) return D3DBLEND_ONE;
    if (factor == D3DBLEND_INVDESTALPHA) return D3DBLEND_ZERO;
    return factor;
}

static void app_runos_addon_wddm_pack_blend(const app_runos_addon_wddm_client *device,
    app_runos_board_draw_state *state)
{
    BYTE source = device->alpha_source, destination = device->alpha_destination;
    if (device->target->format == D3DDDIFMT_X8R8G8B8) {
        state->source = app_runos_addon_wddm_opaque_factor(state->source);
        state->destination = app_runos_addon_wddm_opaque_factor(state->destination);
        source = app_runos_addon_wddm_opaque_factor(source);
        destination = app_runos_addon_wddm_opaque_factor(destination);
    }
    if (state->blend & APP_RUNOS_BOARD_SEPARATE_ALPHA) {
        state->source |= (BYTE)(source << 4);
        state->destination |= (BYTE)(destination << 4);
        state->operation |= (BYTE)(device->alpha_operation << 4);
    }
}

static HRESULT APIENTRY app_runos_addon_wddm_vs_int(HANDLE handle,
    const D3DDDIARG_SETVERTEXSHADERCONSTI *args, const INT *values)
{
    app_runos_addon_wddm_client *device = handle;
    return app_runos_addon_wddm_constants(device->vs_int, ARRAYSIZE(device->vs_int),
        args->Register, args->Count, values);
}

static HRESULT APIENTRY app_runos_addon_wddm_vs_bool(HANDLE handle,
    const D3DDDIARG_SETVERTEXSHADERCONSTB *args, const BOOL *values)
{
    app_runos_addon_wddm_client *device = handle;
    UINT i;
    if (args->Register >= APP_RUNOS_ADDON_WDDM_BOOLS ||
        args->Count > APP_RUNOS_ADDON_WDDM_BOOLS - args->Register) return D3DERR_INVALIDCALL;
    for (i = 0; i < args->Count; ++i) {
        UINT bit = 1u << (args->Register + i);
        if (values[i]) device->vs_bool |= bit;
        else device->vs_bool &= ~bit;
    }
    return S_OK;
}

/* Static conditions are uniform for all vertices. The ranges are in
 * source order. Skipping an outer range also skips any nested ranges. */
static void app_runos_addon_wddm_pack_program(const app_runos_addon_wddm_program_data *program,
    UINT flags, app_runos_board_program *out, app_runos_board_instruction *tail)
{
    UINT i, first = 0;
    flags = (flags & ~program->defined_bool) | program->literal_bool;
    for (i = 0; i <= program->arms; ++i) {
        UINT end = program->count, head;
        if (i < program->arms) {
            const app_runos_addon_wddm_arm *arm = &program->arm[i];
            if (arm->first < first || (flags & arm->bit) == arm->value) continue;
            end = arm->first;
        }
        if (out->count < APP_RUNOS_BOARD_INSTRUCTIONS) {
            head = min(end - first, APP_RUNOS_BOARD_INSTRUCTIONS - out->count);
            __movsb((BYTE *)(out->code + out->count), (const BYTE *)(program->code + first),
                head * sizeof(*out->code));
            out->count += head;
            first += head;
        }
        if (end > first) {
            __movsb((BYTE *)(tail + (out->count - APP_RUNOS_BOARD_INSTRUCTIONS)),
                (const BYTE *)(program->code + first), (end - first) * sizeof(*tail));
            out->count += end - first;
        }
        if (i < program->arms) first = program->arm[i].end;
    }
}

/* Count each loop header at the enclosing frequency and each END at
 * the body frequency. The decoder already checked nesting and types. */
static BOOL app_runos_addon_wddm_pack_flow(const app_runos_addon_wddm_client *device,
    app_runos_board_strip *strip)
{
    const app_runos_addon_wddm_program_data *vs = device->vertex;
    struct { app_runos_board_instruction *header; UINT start, repeat; } stack[APP_RUNOS_BOARD_LOOP_DEPTH];
    UINT visits[APP_RUNOS_ADDON_WDDM_LABELS];
    BYTE target[APP_RUNOS_ADDON_WDDM_LABELS];
    app_runos_board_instruction *calls[APP_RUNOS_ADDON_WDDM_FLOW_LIMIT];
    UINT sites = 0, body = 0;
    UINT i, depth = 0, repeat = 1, budget = APP_RUNOS_BOARD_VERTEX_BUDGET;
    if (vs->calls) SecureZeroMemory(visits, sizeof(visits));
    for (i = 0; i < strip->vertex.count; ++i) {
        app_runos_board_instruction *op = i < APP_RUNOS_BOARD_INSTRUCTIONS ?
            &strip->vertex.code[i] : &strip->vertex_tail[i - APP_RUNOS_BOARD_INSTRUCTIONS];
        if (repeat > budget) return FALSE;
        budget -= repeat;
        if (op->opcode == D3DSIO_CALL) {
            if (sites == ARRAYSIZE(calls)) return FALSE;
            calls[sites++] = op;
            visits[op->destination] += repeat;
        } else if (op->opcode == D3DSIO_RET && i + 1 < strip->vertex.count) {
            target[body] = (BYTE)(i + 1);
            repeat = visits[body++];
        } else if (op->opcode == D3DSIO_LOOP) {
            UINT index = op->mask;
            const INT *value = vs->defined_int & (1u << index) ? vs->literal_int[index] : device->vs_int[index];
            if ((UINT)value[0] > 255) return FALSE;
            op->mask = (BYTE)value[0];
            if (op->source[0].swizzle) {
                if ((UINT)value[1] > 255 || value[2] < -128 || value[2] > 127) return FALSE;
                op->saturate = (BYTE)value[1];
                op->source[0].slot = (BYTE)value[2];
            }
            stack[depth].header = op;
            stack[depth].start = i + 1;
            stack[depth++].repeat = repeat;
            repeat *= op->mask;
        } else if (op->opcode == D3DSIO_ENDLOOP) {
            --depth;
            stack[depth].header->destination = (BYTE)(i - stack[depth].start);
            repeat = stack[depth].repeat;
        }
    }
    for (i = 0; i < sites; ++i) calls[i]->destination = target[calls[i]->destination];
    return TRUE;
}

static UINT *app_runos_addon_wddm_vector(app_runos_board_strip *strip,
    const app_runos_addon_wddm_vertices *vertices, UINT i, UINT slot)
{
    UINT *tail = (UINT *)((BYTE *)strip + APP_RUNOS_BOARD_COMPACT_BYTES);
    if (vertices->groups == 1)
        return slot < 2 ? strip->inputs[i][slot] : strip->extra_inputs[i][slot - 2];
    if (vertices->vector_width) return tail + (i * vertices->vector_width + slot) * 4;
    return tail + (i / 4) * (APP_RUNOS_BOARD_BATCH_STRIDE / sizeof(UINT)) + ((i % 4) * 3 + slot) * 4;
}

/* Undo only the viewport. The host VS applies the D3D9 half-pixel
 * correction and the rasterizer uses clip W for perspective interpolation. */
static BOOL app_runos_addon_wddm_clip_position(UINT *out, const app_runos_board_draw_state *state)
{
    FLOAT v[4], w;
    UINT i;
    CopyMemory(v, out, sizeof(v));
    if (!(v[3] > 0)) return FALSE;
    w = 1.0f / v[3];
    v[0] = ((v[0] - state->x) * 2 / state->width - 1) * w;
    v[1] = (1 - (v[1] - state->y) * 2 / state->height) * w;
    v[2] *= w;
    v[3] = w;
    CopyMemory(out, v, sizeof(v));
    /* Reject zero clip W and non-finite IEEE binary32 results. */
    if (!out[3]) return FALSE;
    for (i = 0; i < 4; ++i)
        if ((out[i] & 0x7f800000u) == 0x7f800000u) return FALSE;
    return TRUE;
}

static BOOL app_runos_addon_wddm_pack_strip(app_runos_addon_wddm_client *device,
    app_runos_board_strip *strip, const app_runos_addon_wddm_vertices *vertices)
{
    UINT i, j;
    SecureZeroMemory(strip, vertices->bytes);
    for (i = 0; i < 2; ++i) {
        const app_runos_addon_wddm_program_data *program = i ? device->pixel : vertices->program;
        app_runos_board_program *out = i ? &strip->pixel : &strip->vertex;
        const UINT (*values)[4] = i ? device->ps_constants : device->vs_constants;
        if (!program) {
            out->count = vertices->fixed_count;
            __movsb((BYTE *)out->code, (const BYTE *)vertices->fixed,
                out->count * sizeof(*out->code));
            continue;
        }
        app_runos_addon_wddm_pack_program(program, device->vs_bool, out,
            i ? strip->pixel_tail : strip->vertex_tail);
        if ((program->loops || program->calls) && !app_runos_addon_wddm_pack_flow(device, strip))
            return FALSE;
        for (j = 0; j < program->used; ++j) {
            UINT *dest = j < 32 ? strip->constants[i][j] : strip->vertex_constants[j - 32];
            UINT index = program->registers[j];
            const UINT *value = program->defined[index] ? program->literals[index] : values[index];
            CopyMemory(dest, value, sizeof(strip->constants[i][0]));
        }
    }
    strip->count = vertices->count;
    if (vertices->groups > 1 && vertices->vector_width) {
        strip->inputs[0][0][0] = vertices->groups;
        strip->inputs[0][0][1] = vertices->vector_width;
        if (device->abi >= APP_RUNOS_ADDON_WDDM_MESH_FACTOR_ABI)
            strip->inputs[0][0][2] = device->blend_factor;
    }
    strip->state = device->state;
    if (!vertices->depth) {
        strip->state.depth_func = 0;
        strip->state.depth_write = 0;
    } else if (!device->depth_enabled) {
        strip->state.depth_func = D3DCMP_ALWAYS;
        strip->state.depth_write = 0;
    } else if (vertices->count >= 3 && vertices->bytes >= APP_RUNOS_BOARD_EXTENDED_BYTES) {
        strip->depth_bias = device->depth_bias;
        strip->slope_bias = device->slope_bias;
    }
    if (vertices->depth && device->depth->format == D3DDDIFMT_D24S8) {
        if (device->stencil.enabled) strip->stencil = device->stencil;
        strip->stencil.d24s8 = 1;
    }
    strip->state.address_u = device->sampler[0].address_u;
    strip->state.address_v = (BYTE)(device->sampler[0].address_v & ~APP_RUNOS_BOARD_SRGB_READ);
    strip->state.min_filter = device->sampler[0].min_filter;
    strip->state.mag_filter = device->sampler[0].mag_filter;
    for (i = 0; i < vertices->sources; ++i) {
        UINT slot = vertices->slot[i];
        const app_runos_addon_wddm_resource *resource = device->texture[slot];
        UINT encoding = app_runos_addon_wddm_encoding(resource->format);
        BYTE address_v = device->sampler[slot].address_v;
        if (resource->autogen) address_v |= APP_RUNOS_BOARD_AUTOGEN;
        if (!app_runos_addon_wddm_srgb_read(resource->format))
            address_v = (BYTE)(address_v & ~APP_RUNOS_BOARD_SRGB_READ);
        if (slot) {
            app_runos_board_texture *texture = &strip->textures[slot - 1];
            *texture = device->sampler[slot];
            texture->address_v = address_v;
            texture->width = resource->width;
            texture->height = resource->height;
            texture->xrgb = encoding;
        } else {
            strip->state.address_v = address_v;
            strip->state.source_xrgb = (BYTE)encoding;
        }
    }
    app_runos_addon_wddm_pack_blend(device, &strip->state);
    if (vertices->groups == 1 && vertices->bytes >= APP_RUNOS_BOARD_EXTENDED_BYTES && device->abi >= APP_RUNOS_ADDON_WDDM_FACTOR_ABI)
        strip->blend_factor = device->blend_factor;
    if (!strip->state.width) {
        strip->state.width = device->target->width;
        strip->state.height = device->target->height;
    }
    if (device->declaration->screen) {
        strip->state.near_z = 0;
        strip->state.far_z = 1;
    }
    for (j = 0; j < vertices->fields; ++j) {
        UINT slot = vertices->input[j].slot;
        for (i = 0; i < strip->count * vertices->groups; ++i) {
            const BYTE *data = vertices->input[j].data + vertices->vertex[i] * vertices->input[j].stride;
            UINT *out = app_runos_addon_wddm_vector(strip, vertices, i, slot);
            if (vertices->input[j].type > D3DDECLTYPE_FLOAT4)
                app_runos_addon_wddm_unpack(out, vertices->input[j].type, data, vertices->input[j].bytes);
            else {
                out[3] = 0x3f800000u; /* float 1.0 */
                __movsb((BYTE *)out, data, vertices->input[j].bytes);
                if (!slot && device->declaration->screen &&
                    !app_runos_addon_wddm_clip_position(out, &strip->state)) return FALSE;
            }
        }
    }
    return TRUE;
}

static HRESULT APIENTRY app_runos_addon_wddm_delete_shader(HANDLE device, HANDLE shader)
{
    app_runos_addon_wddm_client *client = device;
    if (client->vertex == shader) client->vertex = NULL;
    if (client->pixel == shader) client->pixel = NULL;
    if (client->declaration == shader) client->declaration = NULL;
    HeapFree(GetProcessHeap(), 0, shader);
    return S_OK;
}
