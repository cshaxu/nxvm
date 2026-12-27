/* Accept only arithmetic and 2D sampling with explicit operand lengths.
 * Registers are lowered to independent temporary, input, constant and
 * output slots. No original shader tokens cross the device boundary. */
enum {
    APP_RUNOS_ADDON_WDDM_INPUT = 12,
    APP_RUNOS_ADDON_WDDM_CONSTANT = 16,
    APP_RUNOS_ADDON_WDDM_OUTPUT = 48,
    APP_RUNOS_ADDON_WDDM_INSTRUCTIONS = 64
};

typedef struct app_runos_addon_wddm_instruction {
    BYTE opcode, destination, mask, saturate;
    struct { BYTE slot, swizzle, negate, reserved; } source[3];
} app_runos_addon_wddm_instruction;

typedef struct app_runos_addon_wddm_shader {
    UINT count;
    app_runos_addon_wddm_instruction code[APP_RUNOS_ADDON_WDDM_INSTRUCTIONS];
} app_runos_addon_wddm_shader;

/* DEF overrides application constants only while this program is bound.
 * Keep literals on the client, outside the DMA command layout. */
typedef struct app_runos_addon_wddm_program_data {
    app_runos_addon_wddm_shader shader;
    UINT defined;
    UINT literals[32][4];
} app_runos_addon_wddm_program_data;

static UINT app_runos_addon_wddm_register(UINT word)
{
    return ((word & D3DSP_REGTYPE_MASK) >> D3DSP_REGTYPE_SHIFT) |
        ((word & D3DSP_REGTYPE_MASK2) >> D3DSP_REGTYPE_SHIFT2);
}

static int app_runos_addon_wddm_slot(UINT word, BOOL pixel, BOOL write)
{
    UINT index = word & D3DSP_REGNUM_MASK;
    UINT type = app_runos_addon_wddm_register(word);
    if (type == D3DSPR_TEMP && index < APP_RUNOS_ADDON_WDDM_INPUT) return index;
    if (write) {
        if (type == (pixel ? D3DSPR_COLOROUT : D3DSPR_RASTOUT) && !index)
            return APP_RUNOS_ADDON_WDDM_OUTPUT;
        if (!pixel && type == D3DSPR_TEXCRDOUT && !index) return APP_RUNOS_ADDON_WDDM_OUTPUT + 1;
    } else {
        if (type == D3DSPR_CONST && index < 32) return APP_RUNOS_ADDON_WDDM_CONSTANT + index;
        if (type == (pixel ? D3DSPR_TEXTURE : D3DSPR_INPUT) && index < (pixel ? 1u : 2u))
            return APP_RUNOS_ADDON_WDDM_INPUT + index;
    }
    return -1;
}

static UINT app_runos_addon_wddm_operands(UINT opcode)
{
    switch (opcode) {
    case D3DSIO_RCP:
    case D3DSIO_RSQ:
    case D3DSIO_EXP:
    case D3DSIO_LOG:
    case D3DSIO_FRC:
    case D3DSIO_ABS:
    case D3DSIO_NRM:
    case D3DSIO_MOV: return 2;
    case D3DSIO_LRP:
    case D3DSIO_CMP:
    case D3DSIO_MAD: return 4;
    case D3DSIO_SLT:
    case D3DSIO_SGE:
    case D3DSIO_ADD:
    case D3DSIO_SUB:
    case D3DSIO_MUL:
    case D3DSIO_DP3:
    case D3DSIO_DP4:
    case D3DSIO_MIN:
    case D3DSIO_MAX:
    case D3DSIO_TEX: return 3;
    default: return 0;
    }
}

static BOOL app_runos_addon_wddm_decode_op(app_runos_addon_wddm_instruction *op,
    const UINT *words, UINT count, BOOL pixel)
{
    const UINT reg = 0x80000000u | D3DSP_REGTYPE_MASK | D3DSP_REGTYPE_MASK2 | D3DSP_REGNUM_MASK;
    UINT i, dst = words[1];
    int slot = app_runos_addon_wddm_slot(dst, pixel, TRUE);
    if (slot < 0 || !(dst & 0x80000000u) ||
        (dst & ~(reg | D3DSP_WRITEMASK_ALL | D3DSPDM_SATURATE))) return FALSE;
    op->opcode = (BYTE)words[0];
    op->destination = (BYTE)slot;
    op->mask = (BYTE)((dst & D3DSP_WRITEMASK_ALL) >> 16);
    op->saturate = !!(dst & D3DSPDM_SATURATE);
    if (!op->mask || (op->opcode == D3DSIO_CMP && !pixel)) return FALSE;
    if (op->opcode == D3DSIO_NRM && (op->destination >= APP_RUNOS_ADDON_WDDM_INPUT ||
        slot == app_runos_addon_wddm_slot(words[2], pixel, FALSE))) return FALSE;
    if (op->opcode == D3DSIO_TEX) {
        UINT sampler = words[3];
        if (!pixel || app_runos_addon_wddm_register(sampler) != D3DSPR_SAMPLER ||
            (sampler & ~(D3DSP_REGTYPE_MASK | D3DSP_REGTYPE_MASK2)) != (0x80000000u | D3DSP_NOSWIZZLE))
            return FALSE;
        --count;
    }
    for (i = 0; i < count - 1; ++i) {
        UINT src = words[2 + i];
        slot = app_runos_addon_wddm_slot(src, pixel, FALSE);
        if (slot < 0 || !(src & 0x80000000u) || (src & ~(reg | D3DSP_SWIZZLE_MASK | D3DSPSM_NEG)))
            return FALSE;
        op->source[i].slot = (BYTE)slot;
        op->source[i].swizzle = (BYTE)(src >> D3DSP_SWIZZLE_SHIFT);
        op->source[i].negate = !!(src & D3DSPSM_NEG);
    }
    return TRUE;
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

static BOOL app_runos_addon_wddm_define(app_runos_addon_wddm_program_data *program, const UINT *args)
{
    UINT index = args[0] & D3DSP_REGNUM_MASK;
    if (index >= 32 || args[0] != (0x80000000u | (D3DSPR_CONST << D3DSP_REGTYPE_SHIFT) |
        D3DSP_WRITEMASK_ALL | index) || (program->defined & (1u << index))) return FALSE;
    program->defined |= 1u << index;
    CopyMemory(program->literals[index], args + 1, sizeof(program->literals[index]));
    return TRUE;
}

static BOOL app_runos_addon_wddm_decode(app_runos_addon_wddm_program_data *program,
    const UINT *words, UINT bytes, BOOL pixel)
{
    app_runos_addon_wddm_shader *shader = &program->shader;
    UINT pos = 1, size = bytes / sizeof(*words);
    BOOL output = FALSE;
    if (bytes % sizeof(*words) || size < 2 ||
        words[0] != (pixel ? D3DPS_VERSION(2, 0) : D3DVS_VERSION(2, 0))) return FALSE;
    while (pos < size) {
        UINT word = words[pos], opcode = word & D3DSI_OPCODE_MASK;
        UINT count = (word & D3DSI_INSTLENGTH_MASK) >> D3DSI_INSTLENGTH_SHIFT;
        if (word == D3DSIO_END) return output && pos == size - 1;
        if (opcode == D3DSIO_COMMENT) {
            count = (word & D3DSI_COMMENTSIZE_MASK) >> D3DSI_COMMENTSIZE_SHIFT;
        } else {
            if ((word & ~(D3DSI_INSTLENGTH_MASK | D3DSI_OPCODE_MASK)) ||
                count >= size - pos || !count) return FALSE;
            if (opcode == D3DSIO_DEF) {
                if (count != 5 || shader->count || !app_runos_addon_wddm_define(program, words + pos + 1))
                    return FALSE;
            } else if (opcode == D3DSIO_DCL) {
                if (count != 2 || !app_runos_addon_wddm_declaration(words + pos + 1, pixel))
                    return FALSE;
            } else {
                app_runos_addon_wddm_instruction *op;
                if (shader->count == APP_RUNOS_ADDON_WDDM_INSTRUCTIONS ||
                    count != app_runos_addon_wddm_operands(opcode)) return FALSE;
                op = &shader->code[shader->count++];
                if (!app_runos_addon_wddm_decode_op(op, words + pos, count, pixel)) return FALSE;
                if (op->destination == APP_RUNOS_ADDON_WDDM_OUTPUT) output = TRUE;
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
