/* Accept only arithmetic and 2D sampling with explicit operand lengths.
 * Registers are lowered to independent temporary, input, constant and
 * output slots. No original shader tokens cross the device boundary. */
enum {
    APP_RUNOS_ADDON_WDDM_VS_CONSTANTS = 256,
    APP_RUNOS_ADDON_WDDM_PS_CONSTANTS = 32,
    APP_RUNOS_ADDON_WDDM_INPUT = 12,
    APP_RUNOS_ADDON_WDDM_CONSTANT = 16,
    APP_RUNOS_ADDON_WDDM_OUTPUT = 48
};

/* DEF overrides application constants only while this program is bound.
 * Keep literals on the client, outside the DMA command layout. */
typedef struct app_runos_addon_wddm_program_data {
    UINT count, limit;
    app_runos_board_instruction code[APP_RUNOS_BOARD_VERTEX_OPS];
    BOOL samples;
    UINT used;
    BYTE registers[256], defined[256];
    UINT literals[256][4];
} app_runos_addon_wddm_program_data;

static UINT app_runos_addon_wddm_register(UINT word)
{
    return ((word & D3DSP_REGTYPE_MASK) >> D3DSP_REGTYPE_SHIFT) |
        ((word & D3DSP_REGTYPE_MASK2) >> D3DSP_REGTYPE_SHIFT2);
}

/* Keep sparse high registers in the compact packet whenever possible. */
static int app_runos_addon_wddm_constant_slot(app_runos_addon_wddm_program_data *program,
    UINT index, BOOL pixel)
{
    UINT i;
    const UINT limit = pixel ? APP_RUNOS_ADDON_WDDM_PS_CONSTANTS : APP_RUNOS_ADDON_WDDM_VS_CONSTANTS;
    if (index >= limit) return -1;
    for (i = 0; i < program->used; ++i)
        if (program->registers[i] == index) return i;
    program->registers[program->used++] = (BYTE)index;
    return i;
}

static int app_runos_addon_wddm_slot(app_runos_addon_wddm_program_data *program,
    UINT word, BOOL pixel, BOOL write)
{
    UINT index = word & D3DSP_REGNUM_MASK;
    UINT type = app_runos_addon_wddm_register(word);
    if (type == D3DSPR_TEMP && index < APP_RUNOS_ADDON_WDDM_INPUT) return index;
    if (write) {
        if (type == (pixel ? D3DSPR_COLOROUT : D3DSPR_RASTOUT) && !index)
            return APP_RUNOS_ADDON_WDDM_OUTPUT;
        if (!pixel && type == D3DSPR_TEXCRDOUT && !index) return APP_RUNOS_ADDON_WDDM_OUTPUT + 1;
    } else {
        if (type == D3DSPR_CONST) {
            int slot = app_runos_addon_wddm_constant_slot(program, index, pixel);
            return slot < 0 ? -1 : APP_RUNOS_ADDON_WDDM_CONSTANT + slot;
        }
        if (type == (pixel ? D3DSPR_TEXTURE : D3DSPR_INPUT) && index < (pixel ? 1u : 2u))
            return APP_RUNOS_ADDON_WDDM_INPUT + index;
    }
    return -1;
}

/* Operand count includes the destination. Matrix rows, definitions
 * and declarations are decoded separately. */
static UINT app_runos_addon_wddm_operands(UINT opcode)
{
    static const BYTE arithmetic[] = {
        0, 2, 3, 3, 4, 3, 2, 2, 3, 3, /* NOP through DP4 */
        3, 3, 3, 3, 2, 2, 2, 3, 4, 2  /* MIN through FRC */
    };
    static const BYTE extended[] = {3, 3, 4, 2, 2, 4}; /* POW through SINCOS */
    if (opcode < ARRAYSIZE(arithmetic)) return arithmetic[opcode];
    if (opcode >= D3DSIO_POW && opcode <= D3DSIO_SINCOS) return extended[opcode - D3DSIO_POW];
    switch (opcode) {
    case D3DSIO_EXPP:
    case D3DSIO_LOGP: return 2;
    case D3DSIO_TEX: return 3;
    case D3DSIO_CMP:
    case D3DSIO_DP2ADD: return 4;
    default: return 0;
    }
}

static BOOL app_runos_addon_wddm_scalar(BYTE swizzle)
{
    return swizzle == (swizzle & 3u) * 0x55u;
}

static UINT app_runos_addon_wddm_source_slot(const app_runos_board_instruction *op, UINT i)
{
    return op->source[i].slot + 256u * op->source[i].slot_hi;
}

/* The host uses native sign and sin/cos. Check the SM2 scratch and
 * approximation operands here even though the GPU needs only src0. */
static BOOL app_runos_addon_wddm_temporaries(app_runos_board_instruction *op, BOOL pixel)
{
    const UINT dst = op->destination;
    const UINT a = app_runos_addon_wddm_source_slot(op, 0);
    const UINT b = app_runos_addon_wddm_source_slot(op, 1);
    const UINT c = app_runos_addon_wddm_source_slot(op, 2);
    switch (op->opcode) {
    case D3DSIO_CRS:
        return dst < APP_RUNOS_ADDON_WDDM_INPUT && dst != a && dst != b && op->mask < 8 &&
            op->source[0].swizzle == 0xe4 && op->source[1].swizzle == 0xe4;
    case D3DSIO_SGN:
        return !pixel && b < APP_RUNOS_ADDON_WDDM_INPUT && c < APP_RUNOS_ADDON_WDDM_INPUT && b != c;
    case D3DSIO_SINCOS:
        return dst < APP_RUNOS_ADDON_WDDM_INPUT && op->mask <= 3 &&
            app_runos_addon_wddm_scalar(op->source[0].swizzle) &&
            b >= APP_RUNOS_ADDON_WDDM_CONSTANT && c >= APP_RUNOS_ADDON_WDDM_CONSTANT && b != c;
    case D3DSIO_NRM: return dst < APP_RUNOS_ADDON_WDDM_INPUT && dst != a;
    default: return TRUE;
    }
}

static BOOL app_runos_addon_wddm_arithmetic(app_runos_board_instruction *op, BOOL pixel)
{
    switch (op->opcode) {
    case D3DSIO_EXPP:
    case D3DSIO_LOGP:
        op->opcode = op->opcode == D3DSIO_EXPP ? D3DSIO_EXP : D3DSIO_LOG;
        return !pixel && app_runos_addon_wddm_scalar(op->source[0].swizzle);
    case D3DSIO_DST:
    case D3DSIO_LIT: return !pixel;
    case D3DSIO_CMP: return pixel;
    case D3DSIO_DP2ADD: return pixel && app_runos_addon_wddm_scalar(op->source[2].swizzle);
    case D3DSIO_POW:
        return app_runos_addon_wddm_scalar(op->source[0].swizzle) &&
            app_runos_addon_wddm_scalar(op->source[1].swizzle);
    default: return app_runos_addon_wddm_temporaries(op, pixel);
    }
}

static BOOL app_runos_addon_wddm_decode_op(app_runos_addon_wddm_program_data *program,
    app_runos_board_instruction *op,
    const UINT *words, UINT count, BOOL pixel)
{
    const UINT reg = 0x80000000u | D3DSP_REGTYPE_MASK | D3DSP_REGTYPE_MASK2 | D3DSP_REGNUM_MASK;
    UINT i, dst = words[1];
    int slot = app_runos_addon_wddm_slot(program, dst, pixel, TRUE);
    if (slot < 0 || !(dst & 0x80000000u) ||
        (dst & ~(reg | D3DSP_WRITEMASK_ALL | D3DSPDM_SATURATE))) return FALSE;
    op->opcode = (BYTE)words[0];
    op->destination = (BYTE)slot;
    op->mask = (BYTE)((dst & D3DSP_WRITEMASK_ALL) >> 16);
    op->saturate = !!(dst & D3DSPDM_SATURATE);
    if (!op->mask) return FALSE;
    if (op->opcode == D3DSIO_TEX) {
        UINT sampler = words[3];
        if (!pixel || app_runos_addon_wddm_register(sampler) != D3DSPR_SAMPLER ||
            (sampler & ~(D3DSP_REGTYPE_MASK | D3DSP_REGTYPE_MASK2)) != (0x80000000u | D3DSP_NOSWIZZLE))
            return FALSE;
        --count;
    }
    for (i = 0; i < count - 1; ++i) {
        UINT src = words[2 + i];
        slot = app_runos_addon_wddm_slot(program, src, pixel, FALSE);
        if (slot < 0 || !(src & 0x80000000u) || (src & ~(reg | D3DSP_SWIZZLE_MASK | D3DSPSM_NEG)))
            return FALSE;
        op->source[i].slot = (BYTE)slot;
        op->source[i].slot_hi = (BYTE)(slot >> 8);
        op->source[i].swizzle = (BYTE)(src >> D3DSP_SWIZZLE_SHIFT);
        op->source[i].negate = !!(src & D3DSPSM_NEG);
    }
    return app_runos_addon_wddm_arithmetic(op, pixel);
}

static BOOL app_runos_addon_wddm_declaration(const UINT *args, BOOL pixel)
{
    UINT dst = args[1], index = dst & D3DSP_REGNUM_MASK;
    UINT type = app_runos_addon_wddm_register(dst);
    if ((dst & ~(D3DSP_REGTYPE_MASK | D3DSP_REGTYPE_MASK2 | D3DSP_REGNUM_MASK |
        D3DSP_WRITEMASK_ALL)) != 0x80000000u || !(dst & D3DSP_WRITEMASK_ALL)) return FALSE;
    if (!pixel)
        return type == D3DSPR_INPUT && index < 2 &&
            args[0] == (0x80000000u | (index ? D3DDECLUSAGE_TEXCOORD : D3DDECLUSAGE_POSITION));
    if (index) return FALSE;
    return (type == D3DSPR_TEXTURE && args[0] == 0x80000000u) ||
        (type == D3DSPR_SAMPLER && args[0] == (0x80000000u | D3DSTT_2D));
}

static BOOL app_runos_addon_wddm_define(app_runos_addon_wddm_program_data *program, const UINT *args, BOOL pixel)
{
    UINT index = args[0] & D3DSP_REGNUM_MASK;
    int slot = app_runos_addon_wddm_constant_slot(program, index, pixel);
    if (slot < 0 || args[0] != (0x80000000u | (D3DSPR_CONST << D3DSP_REGTYPE_SHIFT) |
        D3DSP_WRITEMASK_ALL | index) || program->defined[slot]) return FALSE;
    program->defined[slot] = 1;
    CopyMemory(program->literals[slot], args + 1, sizeof(program->literals[slot]));
    return TRUE;
}

/* A matrix instruction emits one masked dot per result component.
 * Remap each row independently: consecutive D3D registers need not
 * occupy consecutive packet slots after constant packing. */
static BOOL app_runos_addon_wddm_matrix(app_runos_addon_wddm_program_data *program,
    const UINT *words, UINT opcode, BOOL pixel)
{
    static const BYTE rows[] = {4, 3, 4, 3, 2}; /* M4x4 through M3x2 */
    UINT count = rows[opcode - D3DSIO_M4x4], i;
    UINT dot[4] = {opcode <= D3DSIO_M4x3 ? D3DSIO_DP4 : D3DSIO_DP3, 0, words[2], 0};
    if (count > program->limit - program->count ||
        (words[1] & D3DSP_WRITEMASK_ALL) != ((1u << count) - 1u) << 16 ||
        (words[3] & (D3DSP_SWIZZLE_MASK | D3DSP_SRCMOD_MASK)) != D3DSP_NOSWIZZLE)
        return FALSE;
    for (i = 0; i < count; ++i) {
        app_runos_board_instruction *op = &program->code[program->count++];
        dot[1] = (words[1] & ~D3DSP_WRITEMASK_ALL) | (D3DSP_WRITEMASK_0 << i);
        dot[3] = words[3] + i;
        if (!app_runos_addon_wddm_decode_op(program, op, dot, 3, pixel) ||
            op->destination == app_runos_addon_wddm_source_slot(op, 0) ||
            op->destination == app_runos_addon_wddm_source_slot(op, 1))
            return FALSE;
    }
    return TRUE;
}

static BOOL app_runos_addon_wddm_emit(app_runos_addon_wddm_program_data *program,
    const UINT *words, UINT count, BOOL pixel)
{
    UINT opcode = words[0] & D3DSI_OPCODE_MASK;
    if (opcode >= D3DSIO_M4x4 && opcode <= D3DSIO_M3x2)
        return count == 3 && app_runos_addon_wddm_matrix(program, words, opcode, pixel);
    if (program->count == program->limit ||
        count != app_runos_addon_wddm_operands(opcode)) return FALSE;
    if (opcode == D3DSIO_TEX) program->samples = TRUE;
    return app_runos_addon_wddm_decode_op(program, &program->code[program->count++], words, count, pixel);
}

static BOOL app_runos_addon_wddm_decode(app_runos_addon_wddm_program_data *program,
    const UINT *words, UINT bytes, BOOL pixel)
{
    UINT pos = 1, size = bytes / sizeof(*words);
    BOOL output = FALSE;
    program->limit = pixel ? APP_RUNOS_BOARD_PIXEL_OPS : APP_RUNOS_BOARD_VERTEX_OPS;
    if (bytes % sizeof(*words) || size < 2 ||
        words[0] != (pixel ? D3DPS_VERSION(2, 0) : D3DVS_VERSION(2, 0))) return FALSE;
    while (pos < size) {
        UINT word = words[pos], opcode = word & D3DSI_OPCODE_MASK;
        UINT count = (word & D3DSI_INSTLENGTH_MASK) >> D3DSI_INSTLENGTH_SHIFT;
        if (word == D3DSIO_END) return output && pos == size - 1;
        if (word == D3DSIO_NOP) {
            ++pos;
            continue;
        }
        if (opcode == D3DSIO_COMMENT) {
            count = (word & D3DSI_COMMENTSIZE_MASK) >> D3DSI_COMMENTSIZE_SHIFT;
        } else {
            if ((word & ~(D3DSI_INSTLENGTH_MASK | D3DSI_OPCODE_MASK)) ||
                count >= size - pos || !count) return FALSE;
            if (opcode == D3DSIO_DEF) {
                if (count != 5 || program->count || !app_runos_addon_wddm_define(program, words + pos + 1, pixel))
                    return FALSE;
            } else if (opcode == D3DSIO_DCL) {
                if (count != 2 || !app_runos_addon_wddm_declaration(words + pos + 1, pixel))
                    return FALSE;
            } else {
                if (!app_runos_addon_wddm_emit(program, words + pos, count, pixel)) return FALSE;
                if (program->code[program->count - 1].destination == APP_RUNOS_ADDON_WDDM_OUTPUT)
                    output = TRUE;
            }
        }
        pos += count + 1;
    }
    return FALSE;
}

static HRESULT app_runos_addon_wddm_program(HANDLE *result, const UINT *words, UINT bytes, BOOL pixel)
{
    app_runos_addon_wddm_program_data *shader = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*shader));
    if (!shader) return E_OUTOFMEMORY;
    if (!app_runos_addon_wddm_decode(shader, words, bytes, pixel)) {
        HeapFree(GetProcessHeap(), 0, shader);
        return D3DERR_INVALIDCALL;
    }
    *result = shader;
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_vertex(HANDLE device,
    D3DDDIARG_CREATEVERTEXSHADERFUNC *args, const UINT *words)
{
    UNREFERENCED_PARAMETER(device);
    return app_runos_addon_wddm_program(&args->ShaderHandle, words, args->Size, FALSE);
}

static HRESULT APIENTRY app_runos_addon_wddm_pixel(HANDLE device,
    D3DDDIARG_CREATEPIXELSHADER *args, const UINT *words)
{
    UNREFERENCED_PARAMETER(device);
    return app_runos_addon_wddm_program(&args->ShaderHandle, words, args->CodeSize, TRUE);
}
