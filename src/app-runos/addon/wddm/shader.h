/* Decode arithmetic, static vertex choices and 2D sampling.
 * Registers are lowered to independent temporary, input, constant and
 * output slots. No original shader tokens cross the device boundary. */
enum {
    APP_RUNOS_ADDON_WDDM_VS_CONSTANTS = 256,
    APP_RUNOS_ADDON_WDDM_PS_CONSTANTS = 32,
    APP_RUNOS_ADDON_WDDM_VERTEX_INPUTS = 16,
    APP_RUNOS_ADDON_WDDM_INPUT = 12,
    APP_RUNOS_ADDON_WDDM_CONSTANT = 16,
    APP_RUNOS_ADDON_WDDM_EXTRA = APP_RUNOS_ADDON_WDDM_CONSTANT + APP_RUNOS_ADDON_WDDM_VS_CONSTANTS,
    APP_RUNOS_ADDON_WDDM_OUTPUT = 48,
    APP_RUNOS_ADDON_WDDM_ADDRESS = 50,
    APP_RUNOS_ADDON_WDDM_FOG = 60,
    APP_RUNOS_ADDON_WDDM_POINT_SIZE = 61,
    APP_RUNOS_ADDON_WDDM_DEPTH = 62,
    APP_RUNOS_ADDON_WDDM_BOOLS = 16,
    APP_RUNOS_ADDON_WDDM_INTS = 16,
    APP_RUNOS_ADDON_WDDM_FLOW_LIMIT = 16,
    APP_RUNOS_ADDON_WDDM_LABELS = 16,
    APP_RUNOS_ADDON_WDDM_WROTE_OUTPUT = 1u << 4,
    APP_RUNOS_ADDON_WDDM_HAS_AL = 1u << 5,
    APP_RUNOS_ADDON_WDDM_WROTE_DEPTH = 1u << 6
};

typedef struct app_runos_addon_wddm_arm {
    UINT first, end, bit, value;
} app_runos_addon_wddm_arm;

/* DEF overrides application constants only while this program is bound.
 * Keep literals on the client, outside the DMA command layout. */
typedef struct app_runos_addon_wddm_program_data {
    UINT count, limit;
    app_runos_board_instruction code[APP_RUNOS_BOARD_VERTEX_OPS];
    UINT samplers, sampler_2d, sampler_cube, sampler_volume;
    BOOL indexed;
    UINT input_mask, declared, semantics[APP_RUNOS_ADDON_WDDM_VERTEX_INPUTS];
    UINT written, defined_bool, literal_bool, arms;
    UINT defined_int, loop_depth, static_ops;
    BOOL loops, calls;
    INT literal_int[APP_RUNOS_ADDON_WDDM_INTS][4];
    app_runos_addon_wddm_arm arm[APP_RUNOS_ADDON_WDDM_FLOW_LIMIT];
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

static int app_runos_addon_wddm_output(UINT type, UINT index, BOOL pixel)
{
    if (pixel) {
        if (index) return -1;
        if (type == D3DSPR_DEPTHOUT) return APP_RUNOS_ADDON_WDDM_DEPTH;
        return type == D3DSPR_COLOROUT ? APP_RUNOS_ADDON_WDDM_OUTPUT : -1;
    }
    switch (type) {
    case D3DSPR_RASTOUT:
        if (index == D3DSRO_FOG) return APP_RUNOS_ADDON_WDDM_FOG;
        if (index == D3DSRO_POINT_SIZE) return APP_RUNOS_ADDON_WDDM_POINT_SIZE;
        return index == D3DSRO_POSITION ? APP_RUNOS_ADDON_WDDM_OUTPUT : -1;
    case D3DSPR_TEXCRDOUT:
        if (index >= 8) return -1;
        return index ? APP_RUNOS_ADDON_WDDM_ADDRESS + index : APP_RUNOS_ADDON_WDDM_OUTPUT + 1;
    case D3DSPR_ATTROUT: return index < 2 ? 58 + (int)index : -1;
    default: return -1;
    }
}

static int app_runos_addon_wddm_pixel_input(UINT type, UINT index)
{
    if (type == D3DSPR_INPUT && index < 2) return APP_RUNOS_ADDON_WDDM_EXTRA + 7 + index;
    if (type != D3DSPR_TEXTURE || index >= 8) return -1;
    return index ? APP_RUNOS_ADDON_WDDM_EXTRA + index - 1 : APP_RUNOS_ADDON_WDDM_INPUT;
}

static int app_runos_addon_wddm_vertex_input(UINT index)
{
    return index < 2 ? APP_RUNOS_ADDON_WDDM_INPUT + index : APP_RUNOS_ADDON_WDDM_EXTRA + index - 2;
}

static int app_runos_addon_wddm_slot(app_runos_addon_wddm_program_data *program,
    UINT word, BOOL pixel, BOOL write)
{
    UINT index = word & D3DSP_REGNUM_MASK;
    UINT type = app_runos_addon_wddm_register(word);
    if (type == D3DSPR_TEMP && index < APP_RUNOS_ADDON_WDDM_INPUT) return index;
    if (write) return app_runos_addon_wddm_output(type, index, pixel);
    if (type == D3DSPR_CONST) {
        int slot = app_runos_addon_wddm_constant_slot(program, index, pixel);
        return slot < 0 ? -1 : APP_RUNOS_ADDON_WDDM_CONSTANT + slot;
    }
    if (pixel) return app_runos_addon_wddm_pixel_input(type, index);
    if (type != D3DSPR_INPUT || index >= ARRAYSIZE(program->semantics)) return -1;
    if (program->declared ? !program->semantics[index] : index >= 2) return -1;
    program->input_mask |= 1u << index;
    return app_runos_addon_wddm_vertex_input(index);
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
    case D3DSIO_MOVA:
    case D3DSIO_EXPP:
    case D3DSIO_LOGP: return 2;
    case D3DSIO_TEXKILL: return 1;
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
    return op->source[i].slot + 256u * (op->source[i].slot_hi & 1u);
}

/* An indexed read may select any c register. Expand even earlier direct
 * references into register order once, when the shader is created. */
static void app_runos_addon_wddm_expand_constants(app_runos_addon_wddm_program_data *program)
{
    UINT i, j;
    for (i = 0; i < program->count; ++i) {
        app_runos_board_instruction *op = &program->code[i];
        for (j = 0; j < ARRAYSIZE(op->source); ++j) {
            UINT slot = app_runos_addon_wddm_source_slot(op, j);
            if (slot < APP_RUNOS_ADDON_WDDM_CONSTANT || slot >= APP_RUNOS_ADDON_WDDM_EXTRA) continue;
            slot = APP_RUNOS_ADDON_WDDM_CONSTANT + program->registers[slot - APP_RUNOS_ADDON_WDDM_CONSTANT];
            op->source[j].slot = (BYTE)slot;
            op->source[j].slot_hi = (BYTE)((op->source[j].slot_hi & ~1u) | (slot >> 8));
        }
    }
    program->used = APP_RUNOS_ADDON_WDDM_VS_CONSTANTS;
    for (i = 0; i < program->used; ++i) program->registers[i] = (BYTE)i;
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
            b >= APP_RUNOS_ADDON_WDDM_CONSTANT && b < APP_RUNOS_ADDON_WDDM_EXTRA &&
            c >= APP_RUNOS_ADDON_WDDM_CONSTANT && c < APP_RUNOS_ADDON_WDDM_EXTRA && b != c;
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

static int app_runos_addon_wddm_destination(app_runos_addon_wddm_program_data *program,
    UINT opcode, UINT dst, BOOL pixel)
{
    /* TEXKILL reads r# or t# encoded as a destination token. */
    if (opcode == D3DSIO_TEXKILL) {
        UINT type = app_runos_addon_wddm_register(dst);
        if (!pixel || (type != D3DSPR_TEMP && type != D3DSPR_TEXTURE) ||
            (dst & (D3DSP_WRITEMASK_ALL | D3DSPDM_SATURATE)) != D3DSP_WRITEMASK_ALL) return -1;
        if (type == D3DSPR_TEXTURE) {
            UINT index = dst & D3DSP_REGNUM_MASK;
            return index < 8 ? APP_RUNOS_ADDON_WDDM_INPUT + (int)index : -1;
        }
        return app_runos_addon_wddm_slot(program, dst, pixel, FALSE);
    }
    if (opcode != D3DSIO_MOVA) return app_runos_addon_wddm_slot(program, dst, pixel, TRUE);
    if (pixel || (dst & ~D3DSP_WRITEMASK_ALL) != (0x80000000u | (D3DSPR_ADDR << D3DSP_REGTYPE_SHIFT)))
        return -1;
    return APP_RUNOS_ADDON_WDDM_ADDRESS;
}

static BOOL app_runos_addon_wddm_sample(app_runos_addon_wddm_program_data *program,
    app_runos_board_instruction *op, const UINT *words)
{
    UINT sampler = words[3], coord = app_runos_addon_wddm_source_slot(op, 0);
    UINT control = words[0] & D3DSP_OPCODESPECIFICCONTROL_MASK;
    UINT index = sampler & D3DSP_REGNUM_MASK;
    if (index >= APP_RUNOS_BOARD_SAMPLERS || app_runos_addon_wddm_register(sampler) != D3DSPR_SAMPLER ||
        (sampler & ~(D3DSP_REGTYPE_MASK | D3DSP_REGTYPE_MASK2 | D3DSP_REGNUM_MASK)) !=
            (0x80000000u | D3DSP_NOSWIZZLE))
        return FALSE;
    op->source[1].swizzle = (BYTE)index;
    program->samplers |= 1u << index;
    if (!control) return TRUE;
    if (control != D3DSI_TEXLD_PROJECT && control != D3DSI_TEXLD_BIAS) return FALSE;
    if (op->destination >= APP_RUNOS_ADDON_WDDM_INPUT || op->mask != 15 || op->saturate ||
        (coord > APP_RUNOS_ADDON_WDDM_INPUT && coord - APP_RUNOS_ADDON_WDDM_EXTRA >= 7u) ||
        op->source[0].swizzle != 0xe4 || op->source[0].negate) return FALSE;
    op->source[1].slot = (BYTE)(control >> D3DSP_OPCODESPECIFICCONTROL_SHIFT);
    return TRUE;
}

/* oFog and oPts use x. PS2 permits a single unmodified scalar MOV
 * to oDepth, independent of whether a depth buffer is attached. */
static BOOL app_runos_addon_wddm_scalar_output(app_runos_addon_wddm_program_data *program,
    app_runos_board_instruction *op, UINT dst)
{
    if (dst & D3DSP_DSTMOD_MASK) return FALSE;
    if (op->destination == APP_RUNOS_ADDON_WDDM_DEPTH) {
        if (op->opcode != D3DSIO_MOV || op->mask != 15 || op->source[0].negate ||
            !app_runos_addon_wddm_scalar(op->source[0].swizzle) ||
            (program->written & APP_RUNOS_ADDON_WDDM_WROTE_DEPTH)) return FALSE;
        program->written |= APP_RUNOS_ADDON_WDDM_WROTE_DEPTH;
    } else if (op->mask != 1 && op->mask != 15) return FALSE;
    op->mask = 1;
    return TRUE;
}

static BOOL app_runos_addon_wddm_decode_op(app_runos_addon_wddm_program_data *program,
    app_runos_board_instruction *op,
    const UINT *words, UINT count, BOOL pixel, const BYTE *relative)
{
    const UINT reg = 0x80000000u | D3DSP_REGTYPE_MASK | D3DSP_REGTYPE_MASK2 | D3DSP_REGNUM_MASK;
    /* Partial precision is permission to reduce precision. The hardware
     * interpreter keeps full precision. TEXKILL has no result modifier. */
    const UINT precision = pixel && (words[0] & D3DSI_OPCODE_MASK) != D3DSIO_TEXKILL
        ? D3DSPDM_PARTIALPRECISION : 0;
    UINT i, dst = words[1];
    int slot = app_runos_addon_wddm_destination(program, words[0] & D3DSI_OPCODE_MASK, dst, pixel);
    if (slot < 0 || !(dst & 0x80000000u) ||
        (dst & ~(reg | D3DSP_WRITEMASK_ALL | D3DSPDM_SATURATE | precision))) return FALSE;
    op->opcode = (BYTE)words[0];
    op->destination = (BYTE)slot;
    op->mask = (BYTE)((dst & D3DSP_WRITEMASK_ALL) >> 16);
    op->saturate = !!(dst & D3DSPDM_SATURATE);
    if (!op->mask) return FALSE;
    if (op->opcode == D3DSIO_TEX) --count;
    for (i = 0; i < count - 1; ++i) {
        UINT src = words[2 + i];
        slot = app_runos_addon_wddm_slot(program, src, pixel, FALSE);
        if (slot < 0 || !(src & 0x80000000u) || (src & ~(reg | D3DSP_SWIZZLE_MASK | D3DSPSM_NEG)))
            return FALSE;
        op->source[i].slot = (BYTE)slot;
        op->source[i].slot_hi = (BYTE)((slot >> 8) | (relative[i] << 1));
        op->source[i].swizzle = (BYTE)(src >> D3DSP_SWIZZLE_SHIFT);
        op->source[i].negate = !!(src & D3DSPSM_NEG);
    }
    if (op->destination >= APP_RUNOS_ADDON_WDDM_FOG &&
        !app_runos_addon_wddm_scalar_output(program, op, dst)) return FALSE;
    if (op->opcode == D3DSIO_TEX) return pixel && app_runos_addon_wddm_sample(program, op, words);
    if (op->opcode == D3DSIO_MOVA) program->written |= op->mask;
    return app_runos_addon_wddm_arithmetic(op, pixel);
}

static BOOL app_runos_addon_wddm_vertex_semantic(app_runos_addon_wddm_program_data *program,
    UINT index, UINT usage)
{
    UINT i;
    if (index >= ARRAYSIZE(program->semantics) || program->semantics[index] ||
        (usage & ~(D3DSP_DCL_USAGE_MASK | D3DSP_DCL_USAGEINDEX_MASK)) != 0x80000000u ||
        (usage & D3DSP_DCL_USAGE_MASK) > MAXD3DDECLUSAGE) return FALSE;
    for (i = 0; i < ARRAYSIZE(program->semantics); ++i)
        if (program->semantics[i] == usage) return FALSE;
    program->semantics[index] = usage;
    program->declared |= 1u << index;
    return TRUE;
}

static BOOL app_runos_addon_wddm_declaration(app_runos_addon_wddm_program_data *program,
    const UINT *args, BOOL pixel)
{
    UINT dst = args[1], index = dst & D3DSP_REGNUM_MASK;
    UINT type = app_runos_addon_wddm_register(dst);
    /* The one-sample target uses the same interpolation point for
     * center and centroid. These modifiers apply to interpolants only. */
    if (pixel && type != D3DSPR_SAMPLER)
        dst &= ~(D3DSPDM_PARTIALPRECISION | D3DSPDM_MSAMPCENTROID);
    if ((dst & ~(D3DSP_REGTYPE_MASK | D3DSP_REGTYPE_MASK2 | D3DSP_REGNUM_MASK |
        D3DSP_WRITEMASK_ALL)) != 0x80000000u || !(dst & D3DSP_WRITEMASK_ALL)) return FALSE;
    if (!pixel) return type == D3DSPR_INPUT &&
        app_runos_addon_wddm_vertex_semantic(program, index, args[0]);
    if (type == D3DSPR_SAMPLER) {
        if (index >= APP_RUNOS_BOARD_SAMPLERS ||
            ((program->sampler_2d | program->sampler_cube | program->sampler_volume) & (1u << index)))
            return FALSE;
        if (args[0] == (0x80000000u | D3DSTT_2D)) program->sampler_2d |= 1u << index;
        else if (args[0] == (0x80000000u | D3DSTT_CUBE)) program->sampler_cube |= 1u << index;
        else if (args[0] == (0x80000000u | D3DSTT_VOLUME)) program->sampler_volume |= 1u << index;
        else return FALSE;
        return TRUE;
    }
    return args[0] == 0x80000000u && app_runos_addon_wddm_pixel_input(type, index) >= 0;
}

static BOOL app_runos_addon_wddm_define(app_runos_addon_wddm_program_data *program, const UINT *args, BOOL pixel)
{
    UINT index = args[0] & D3DSP_REGNUM_MASK;
    int slot = app_runos_addon_wddm_constant_slot(program, index, pixel);
    if (slot < 0 || args[0] != (0x80000000u | (D3DSPR_CONST << D3DSP_REGTYPE_SHIFT) |
        D3DSP_WRITEMASK_ALL | index) || program->defined[index]) return FALSE;
    program->defined[index] = 1;
    CopyMemory(program->literals[index], args + 1, sizeof(program->literals[index]));
    return TRUE;
}

/* A matrix instruction emits one masked dot per result component.
 * Remap each row independently: consecutive D3D registers need not
 * occupy consecutive packet slots after constant packing. */
static BOOL app_runos_addon_wddm_matrix(app_runos_addon_wddm_program_data *program,
    const UINT *words, UINT opcode, BOOL pixel, const BYTE *relative)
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
        if (!app_runos_addon_wddm_decode_op(program, op, dot, 3, pixel, relative)) return FALSE;
        /* Only temporary registers can alias a source across rows. */
        if (op->destination < APP_RUNOS_ADDON_WDDM_INPUT &&
            (op->destination == app_runos_addon_wddm_source_slot(op, 0) ||
             op->destination == app_runos_addon_wddm_source_slot(op, 1)))
            return FALSE;
    }
    return TRUE;
}

/* Scalar operands may use the x or identity swizzle. */
static BOOL app_runos_addon_wddm_operand(UINT word, UINT type, UINT limit)
{
    UINT swizzle = word & D3DSP_SWIZZLE_MASK;
    return (word & D3DSP_REGNUM_MASK) < limit && app_runos_addon_wddm_register(word) == type &&
        (word & ~(D3DSP_REGTYPE_MASK | D3DSP_REGTYPE_MASK2 | D3DSP_REGNUM_MASK |
            D3DSP_SWIZZLE_MASK)) == 0x80000000u && (!swizzle || swizzle == D3DSP_NOSWIZZLE);
}

/* SM2 appends a separate aL or scalar a0 component token to each relative
 * source. Keep the logical operand count independent of token length. */
static BOOL app_runos_addon_wddm_indexed_sources(app_runos_addon_wddm_program_data *program,
    const UINT *words, UINT count, UINT *decoded, UINT operands, BYTE *relative)
{
    UINT i, pos = 2;
    decoded[0] = words[0];
    decoded[1] = words[1];
    for (i = 2; i <= operands; ++i) {
        UINT address, component;
        if (pos > count) return FALSE;
        decoded[i] = words[pos++];
        if (!(decoded[i] & D3DVS_ADDRMODE_RELATIVE)) continue;
        if (pos > count || app_runos_addon_wddm_register(decoded[i]) != D3DSPR_CONST) return FALSE;
        address = words[pos++];
        decoded[i] &= ~D3DVS_ADDRMODE_RELATIVE;
        if (app_runos_addon_wddm_operand(address, D3DSPR_LOOP, 1)) {
            if (!(program->written & APP_RUNOS_ADDON_WDDM_HAS_AL)) return FALSE;
            relative[i - 2] = 5;
            continue;
        }
        component = (address >> D3DSP_SWIZZLE_SHIFT) & 3u;
        if (address != (0x80000000u | (D3DSPR_ADDR << D3DSP_REGTYPE_SHIFT) |
            (component * 0x55u << D3DSP_SWIZZLE_SHIFT)) || !(program->written & (1u << component)))
            return FALSE;
        relative[i - 2] = (BYTE)(component + 1);
    }
    program->indexed = TRUE;
    return pos == count + 1;
}

static BOOL app_runos_addon_wddm_emit(app_runos_addon_wddm_program_data *program,
    const UINT *words, UINT count, BOOL pixel)
{
    UINT opcode = words[0] & D3DSI_OPCODE_MASK, decoded[5];
    BOOL matrix = opcode >= D3DSIO_M4x4 && opcode <= D3DSIO_M3x2;
    UINT operands = matrix ? 3 : app_runos_addon_wddm_operands(opcode);
    BYTE relative[3] = {0};
    if (!operands || count < operands || program->count == program->limit) return FALSE;
    if (count != operands) {
        if (pixel || !app_runos_addon_wddm_indexed_sources(program, words, count, decoded, operands, relative))
            return FALSE;
        words = decoded;
    }
    if (matrix) return app_runos_addon_wddm_matrix(program, words, opcode, pixel, relative);
    return app_runos_addon_wddm_decode_op(program, &program->code[program->count++], words, operands, pixel, relative);
}

/* Track definite writes across both arms during shader creation. */
typedef struct app_runos_addon_wddm_choice {
    UINT kind, arm, before, taken;
    BOOL alternate;
} app_runos_addon_wddm_choice;

typedef struct app_runos_addon_wddm_flow {
    app_runos_addon_wddm_choice stack[APP_RUNOS_ADDON_WDDM_FLOW_LIMIT + APP_RUNOS_BOARD_LOOP_DEPTH];
    UINT depth;
} app_runos_addon_wddm_flow;

static BOOL app_runos_addon_wddm_if(app_runos_addon_wddm_program_data *program,
    app_runos_addon_wddm_flow *flow, UINT source)
{
    app_runos_addon_wddm_choice *choice;
    app_runos_addon_wddm_arm *arm;
    UINT index = source & D3DSP_REGNUM_MASK;
    UINT modifier = source & D3DSP_SRCMOD_MASK;
    if (program->arms == ARRAYSIZE(program->arm) || (modifier && modifier != D3DSPSM_NOT) ||
        !app_runos_addon_wddm_operand(source & ~D3DSP_SRCMOD_MASK, D3DSPR_CONSTBOOL, APP_RUNOS_ADDON_WDDM_BOOLS))
        return FALSE;
    choice = &flow->stack[flow->depth++];
    choice->kind = D3DSIO_IF;
    choice->arm = program->arms++;
    choice->before = program->written;
    choice->alternate = FALSE;
    arm = &program->arm[choice->arm];
    arm->first = program->count;
    arm->bit = 1u << index;
    arm->value = modifier ? 0 : arm->bit;
    return TRUE;
}

static BOOL app_runos_addon_wddm_merge(app_runos_addon_wddm_program_data *program,
    app_runos_addon_wddm_flow *flow, UINT opcode)
{
    app_runos_addon_wddm_choice *choice;
    if (!flow->depth) return FALSE;
    choice = &flow->stack[flow->depth - 1];
    if (choice->kind != D3DSIO_IF) return FALSE;
    program->arm[choice->arm].end = program->count;
    if (opcode == D3DSIO_ELSE) {
        app_runos_addon_wddm_arm *arm;
        if (choice->alternate || program->arms == ARRAYSIZE(program->arm)) return FALSE;
        arm = &program->arm[program->arms];
        *arm = program->arm[choice->arm];
        arm->first = program->count;
        arm->value ^= arm->bit;
        choice->arm = program->arms++;
        choice->alternate = TRUE;
        choice->taken = program->written;
        program->written = choice->before;
    } else {
        /* Only writes on both paths are available after ENDIF. */
        program->written &= choice->alternate ? choice->taken : choice->before;
        --flow->depth;
    }
    return TRUE;
}

static BOOL app_runos_addon_wddm_define_bool(app_runos_addon_wddm_program_data *program,
    UINT dst, UINT value)
{
    UINT index = dst & D3DSP_REGNUM_MASK, bit;
    if (index >= APP_RUNOS_ADDON_WDDM_BOOLS || app_runos_addon_wddm_register(dst) != D3DSPR_CONSTBOOL ||
        (dst & ~(D3DSP_REGNUM_MASK | D3DSP_REGTYPE_MASK | D3DSP_REGTYPE_MASK2)) !=
            (0x80000000u | D3DSP_WRITEMASK_ALL)) return FALSE;
    bit = 1u << index;
    if (program->defined_bool & bit) return FALSE;
    program->defined_bool |= bit;
    if (value) program->literal_bool |= bit;
    return TRUE;
}

static BOOL app_runos_addon_wddm_define_int(app_runos_addon_wddm_program_data *program, const UINT *args)
{
    UINT index = args[0] & D3DSP_REGNUM_MASK;
    if (index >= APP_RUNOS_ADDON_WDDM_INTS || (program->defined_int & (1u << index)) ||
        args[0] != (0x80000000u | (D3DSPR_CONSTINT << D3DSP_REGTYPE_SHIFT) |
            D3DSP_WRITEMASK_ALL | index)) return FALSE;
    program->defined_int |= 1u << index;
    CopyMemory(program->literal_int[index], args + 1, sizeof(program->literal_int[index]));
    return TRUE;
}

/* Keep i# in the count byte until static branches have been pruned.
 * A loop can execute zero times, so it cannot add a definite write. */
static BOOL app_runos_addon_wddm_loop(app_runos_addon_wddm_program_data *program,
    app_runos_addon_wddm_flow *flow, const UINT *words, UINT count)
{
    UINT kind = words[0] & D3DSI_OPCODE_MASK;
    app_runos_addon_wddm_choice *choice;
    app_runos_board_instruction *op;
    if (program->count == program->limit) return FALSE;
    op = &program->code[program->count++];
    if (kind == D3DSIO_LOOP || kind == D3DSIO_REP) {
        UINT index = words[count] & D3DSP_REGNUM_MASK;
        BOOL counter = kind == D3DSIO_LOOP;
        if (count != (counter ? 2u : 1u) || program->loop_depth == APP_RUNOS_BOARD_LOOP_DEPTH ||
            (counter && !app_runos_addon_wddm_operand(words[1], D3DSPR_LOOP, 1)) ||
            !app_runos_addon_wddm_operand(words[count], D3DSPR_CONSTINT, APP_RUNOS_ADDON_WDDM_INTS))
            return FALSE;
        choice = &flow->stack[flow->depth++];
        choice->kind = kind;
        choice->before = program->written;
        if (counter) program->written |= APP_RUNOS_ADDON_WDDM_HAS_AL;
        ++program->static_ops;
        ++program->loop_depth;
        program->loops = TRUE;
        op->opcode = D3DSIO_LOOP;
        op->mask = (BYTE)index;
        op->source[0].swizzle = (BYTE)counter;
    } else {
        if (count || !flow->depth) return FALSE;
        choice = &flow->stack[--flow->depth];
        if (choice->kind != (kind == D3DSIO_ENDLOOP ? D3DSIO_LOOP : D3DSIO_REP)) return FALSE;
        --program->loop_depth;
        program->written = choice->before;
        op->opcode = D3DSIO_ENDLOOP;
    }
    return TRUE;
}

static BOOL app_runos_addon_wddm_literal(app_runos_addon_wddm_program_data *program,
    const UINT *words, UINT count, BOOL pixel)
{
    UINT opcode = words[0] & D3DSI_OPCODE_MASK;
    if (program->count || program->arms) return FALSE;
    if (opcode == D3DSIO_DEFB)
        return !pixel && count == 2 && app_runos_addon_wddm_define_bool(program, words[1], words[2]);
    if (count != 5) return FALSE;
    if (opcode == D3DSIO_DEFI)
        return !pixel && app_runos_addon_wddm_define_int(program, words + 1);
    return app_runos_addon_wddm_define(program, words + 1, pixel);
}

static BOOL app_runos_addon_wddm_statement(app_runos_addon_wddm_program_data *program,
    app_runos_addon_wddm_flow *flow, const UINT *words, UINT count, BOOL pixel)
{
    UINT first = program->count;
    switch (words[0] & D3DSI_OPCODE_MASK) {
    case D3DSIO_LOOP: case D3DSIO_ENDLOOP:
    case D3DSIO_REP: case D3DSIO_ENDREP:
        return !pixel && app_runos_addon_wddm_loop(program, flow, words, count);
    case D3DSIO_IF:
        return !pixel && count == 1 && app_runos_addon_wddm_if(program, flow, words[1]);
    case D3DSIO_ELSE:
    case D3DSIO_ENDIF:
        return !count && app_runos_addon_wddm_merge(program, flow, words[0]);
    case D3DSIO_DEFI:
    case D3DSIO_DEFB:
    case D3DSIO_DEF:
        return app_runos_addon_wddm_literal(program, words, count, pixel);
    case D3DSIO_DCL:
        return !first && count == 2 && !flow->depth && app_runos_addon_wddm_declaration(program, words + 1, pixel);
    default:
        if (!app_runos_addon_wddm_emit(program, words, count, pixel)) return FALSE;
        if (program->code[first].destination == APP_RUNOS_ADDON_WDDM_OUTPUT)
            program->written |= APP_RUNOS_ADDON_WDDM_WROTE_OUTPUT;
        return TRUE;
    }
}

/* A call refers to the ordinal of its label. The byte offset cannot
 * be fixed until the device's static choices are known. */
typedef struct app_runos_addon_wddm_routines {
    UINT body[APP_RUNOS_ADDON_WDDM_LABELS], start;
    BYTE ordinal[APP_RUNOS_ADDON_WDDM_LABELS];
} app_runos_addon_wddm_routines;

static int app_runos_addon_wddm_label(UINT word)
{
    if (!app_runos_addon_wddm_operand(word, D3DSPR_LABEL, APP_RUNOS_ADDON_WDDM_LABELS)) return -1;
    return word & D3DSP_REGNUM_MASK;
}

static UINT app_runos_addon_wddm_length(UINT word)
{
    if ((word & D3DSI_OPCODE_MASK) == D3DSIO_COMMENT)
        return (word & D3DSI_COMMENTSIZE_MASK) >> D3DSI_COMMENTSIZE_SHIFT;
    return (word & D3DSI_INSTLENGTH_MASK) >> D3DSI_INSTLENGTH_SHIFT;
}

static BOOL app_runos_addon_wddm_labels(app_runos_addon_wddm_routines *table,
    const UINT *words, UINT pos, UINT size)
{
    BOOL returned = FALSE;
    BYTE ordinal = 0;
    SecureZeroMemory(table->body, sizeof(table->body));
    while (pos < size) {
        UINT word = words[pos], length = app_runos_addon_wddm_length(word);
        if (length >= size - pos) return FALSE;
        if (word == D3DSIO_END) return returned && pos + 1 == size;
        if ((word & D3DSI_OPCODE_MASK) != D3DSIO_COMMENT) {
            if (returned) {
                int label;
                if (word != (0x01000000u | D3DSIO_LABEL)) return FALSE;
                label = app_runos_addon_wddm_label(words[pos + 1]);
                if (label < 0 || table->body[label]) return FALSE;
                table->body[label] = pos + 2;
                table->ordinal[label] = ordinal++;
            } else if ((word & D3DSI_OPCODE_MASK) == D3DSIO_LABEL) return FALSE;
            returned = word == D3DSIO_RET;
            if (returned && !table->start) table->start = pos;
        }
        pos += 1 + length;
    }
    return FALSE;
}

static BOOL app_runos_addon_wddm_step(app_runos_addon_wddm_program_data *program,
    app_runos_addon_wddm_flow *flow, const UINT *words, UINT count, BOOL pixel)
{
    UINT opcode = *words & D3DSI_OPCODE_MASK;
    UINT allowed = D3DSI_INSTLENGTH_MASK | D3DSI_OPCODE_MASK;
    if (*words == D3DSIO_NOP || opcode == D3DSIO_COMMENT) return TRUE;
    if (opcode == D3DSIO_TEX) allowed |= D3DSP_OPCODESPECIFICCONTROL_MASK;
    return !(*words & ~allowed) && app_runos_addon_wddm_statement(program, flow, words, count, pixel);
}

static BOOL app_runos_addon_wddm_call(app_runos_addon_wddm_program_data *program,
    app_runos_addon_wddm_flow *flow, const UINT *words, UINT pos, UINT size,
    app_runos_addon_wddm_routines *table)
{
    app_runos_addon_wddm_flow local;
    UINT first, arms, static_ops;
    BOOL conditional = words[pos] == (0x02000000u | D3DSIO_CALLNZ);
    int label;
    if (!conditional && words[pos] != (0x01000000u | D3DSIO_CALL)) return FALSE;
    label = app_runos_addon_wddm_label(words[pos + 1]);
    if (label < 0) return FALSE;
    if (!table->start && !app_runos_addon_wddm_labels(table, words, pos, size)) return FALSE;
    if (!table->body[label] || program->count == program->limit) return FALSE;
    if (conditional && !app_runos_addon_wddm_if(program, flow, words[pos + 2])) return FALSE;
    /* Check definite a0, aL and output writes in the caller's context.
     * Only the CALL is retained here. Each body is emitted once after
     * the main RET regardless of how many sites reference it. */
    first = program->count;
    arms = program->arms;
    static_ops = program->static_ops;
    local.depth = 0;
    pos = table->body[label];
    while (words[pos] != D3DSIO_RET) {
        UINT count = app_runos_addon_wddm_length(words[pos]);
        UINT opcode = words[pos] & D3DSI_OPCODE_MASK;
        if (opcode == D3DSIO_DEF || opcode == D3DSIO_DEFB || opcode == D3DSIO_DEFI ||
            opcode == D3DSIO_DCL) return FALSE;
        if (!app_runos_addon_wddm_step(program, &local, words + pos, count, FALSE)) return FALSE;
        pos += count + 1;
    }
    if (local.depth) return FALSE;
    SecureZeroMemory(program->code + first, (program->count - first) * sizeof(*program->code));
    program->count = first;
    program->arms = arms;
    /* CALLNZ already consumes a Boolean arm. Count the body once at emission. */
    program->static_ops = static_ops + !conditional;
    program->code[first].opcode = D3DSIO_CALL;
    program->code[first].destination = table->ordinal[label];
    ++program->count;
    program->calls = TRUE;
    return !conditional || app_runos_addon_wddm_merge(program, flow, D3DSIO_ENDIF);
}

static BOOL app_runos_addon_wddm_bodies(app_runos_addon_wddm_program_data *program,
    const UINT *words, UINT pos)
{
    app_runos_addon_wddm_flow flow;
    flow.depth = 0;
    /* The label scan checked lengths and RET boundaries. All call
     * sites already validated any inherited address registers. */
    while (words[pos] != D3DSIO_END) {
        UINT word = words[pos], count = app_runos_addon_wddm_length(word);
        if (word == D3DSIO_RET) {
            if (flow.depth || program->count == program->limit) return FALSE;
            program->code[program->count++].opcode = D3DSIO_RET;
            program->written = APP_RUNOS_ADDON_WDDM_HAS_AL | 15u;
        } else if (word != (0x01000000u | D3DSIO_LABEL) &&
            !app_runos_addon_wddm_step(program, &flow, words + pos, count, FALSE)) return FALSE;
        pos += count + 1;
    }
    return TRUE;
}

/* VS 1.1 has implicit operand counts. Only accept the stateless subset
 * that lowers through the same declarations and arithmetic as VS 2.0. */
static UINT app_runos_addon_wddm_vs11_length(UINT word)
{
    UINT op = word & D3DSI_OPCODE_MASK;
    if (op == D3DSIO_COMMENT) return app_runos_addon_wddm_length(word);
    if (word != op) return MAXDWORD;
    if (op == D3DSIO_END) return 0;
    if (op == D3DSIO_DCL) return 2;
    if (op == D3DSIO_DEF) return 5;
    if (op >= D3DSIO_M4x4 && op <= D3DSIO_M3x2) return 3;
    if (op <= D3DSIO_FRC && op != D3DSIO_LRP && op != D3DSIO_EXP && op != D3DSIO_LOG)
        return app_runos_addon_wddm_operands(op);
    return MAXDWORD;
}

/* PS 1.1 TEX overwrites tN and implicitly samples stage N. Keep these
 * results separate from r0/r1, then expose r0 as the color output. */
static BOOL app_runos_addon_wddm_tex11(app_runos_addon_wddm_program_data *program, UINT dst)
{
    UINT unit = dst & 3u;
    UINT args[] = {D3DSIO_TEX, 0x800f0008u + unit, 0xb0e40000u + unit, 0xa0e40800u + unit};
    if ((dst & ~3u) != 0xb00f0000u || (program->samplers & (1u << unit))) return FALSE;
    return app_runos_addon_wddm_emit(program, args, 3, TRUE);
}

static BOOL app_runos_addon_wddm_color11(app_runos_addon_wddm_program_data *program,
    const UINT *words, UINT n)
{
    UINT i, args[5];
    if (app_runos_addon_wddm_register(words[1]) != D3DSPR_TEMP ||
        (words[1] & D3DSP_REGNUM_MASK) > 1) return FALSE;
    args[0] = words[0];
    args[1] = words[1];
    for (i = 2; i <= n; ++i) {
        UINT src = words[i], index = src & D3DSP_REGNUM_MASK;
        UINT type = app_runos_addon_wddm_register(src);
        if (type == D3DSPR_TEXTURE) {
            if (index >= 4 || !(program->samplers & (1u << index))) return FALSE;
            src = (src & ~D3DSP_REGTYPE_MASK) + 8u;
        } else if ((type == D3DSPR_TEMP && index > 1) || (type == D3DSPR_CONST && index >= 8))
            return FALSE;
        args[i] = src;
    }
    return app_runos_addon_wddm_emit(program, args, n, TRUE);
}

static BOOL app_runos_addon_wddm_ps11(app_runos_addon_wddm_program_data *program,
    const UINT *words, UINT size)
{
    const UINT color[] = {D3DSIO_MOV, 0x800f0800u, 0x80e40000u}; /* mov oC0, r0 */
    UINT pos = 1, instructions = 0, output = 0;
    while (pos < size) {
        UINT op = words[pos], n;
        if (op == D3DSIO_END)
            return pos + 1 == size && output == D3DSP_WRITEMASK_ALL &&
                app_runos_addon_wddm_emit(program, color, 2, TRUE);
        if ((op & D3DSI_OPCODE_MASK) == D3DSIO_COMMENT) {
            n = app_runos_addon_wddm_length(op);
        } else if (op == D3DSIO_TEX) {
            if (instructions || pos + 1 >= size || !app_runos_addon_wddm_tex11(program, words[pos + 1]))
                return FALSE;
            n = 1;
        } else {
            if (op < D3DSIO_MOV || op > D3DSIO_MUL) return FALSE;
            n = app_runos_addon_wddm_operands(op);
            if (++instructions > 8 || n >= size - pos ||
                !app_runos_addon_wddm_color11(program, words + pos, n)) return FALSE;
            if (!(words[pos + 1] & D3DSP_REGNUM_MASK)) output |= words[pos + 1] & D3DSP_WRITEMASK_ALL;
        }
        pos += n + 1;
    }
    return FALSE;
}

static BOOL app_runos_addon_wddm_decode(app_runos_addon_wddm_program_data *program,
    const UINT *words, UINT bytes, BOOL pixel)
{
    UINT pos = 1, size = bytes / sizeof(*words);
    app_runos_addon_wddm_flow flow;
    app_runos_addon_wddm_routines table;
    BOOL legacy;
    table.start = 0;
    flow.depth = 0;
    program->limit = pixel ? APP_RUNOS_BOARD_PIXEL_OPS : APP_RUNOS_BOARD_VERTEX_OPS;
    if (bytes % sizeof(*words) || size < 2) return FALSE;
    if (pixel && words[0] == D3DPS_VERSION(1, 1)) return app_runos_addon_wddm_ps11(program, words, size);
    legacy = !pixel && words[0] == D3DVS_VERSION(1, 1);
    if (!legacy && words[0] != (pixel ? D3DPS_VERSION(2, 0) : D3DVS_VERSION(2, 0))) return FALSE;
    while (pos < size) {
        UINT word = words[pos], opcode = word & D3DSI_OPCODE_MASK;
        UINT count = legacy ? app_runos_addon_wddm_vs11_length(word) : app_runos_addon_wddm_length(word);
        if (count >= size - pos) return FALSE;
        if (word == D3DSIO_END || (!pixel && word == D3DSIO_RET)) {
            if (flow.depth || !(program->written & APP_RUNOS_ADDON_WDDM_WROTE_OUTPUT)) return FALSE;
            if (word == D3DSIO_END) return !table.start && pos + 1 == size;
            if (!table.start) return pos + 2 == size && words[pos + 1] == D3DSIO_END;
            return pos == table.start && app_runos_addon_wddm_bodies(program, words, pos);
        }
        if (opcode == D3DSIO_CALL || opcode == D3DSIO_CALLNZ) {
            if (pixel || !app_runos_addon_wddm_call(program, &flow, words, pos, size, &table)) return FALSE;
        } else if (!app_runos_addon_wddm_step(program, &flow, words + pos, count, pixel)) return FALSE;
        pos += count + 1;
    }
    return FALSE;
}

static HRESULT app_runos_addon_wddm_program(HANDLE *result, const UINT *words, UINT bytes, BOOL pixel, BYTE abi)
{
    app_runos_addon_wddm_program_data *shader = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*shader));
    if (!shader) return E_OUTOFMEMORY;
    if (!app_runos_addon_wddm_decode(shader, words, bytes, pixel) ||
        (shader->sampler_cube && abi < APP_RUNOS_ADDON_WDDM_CUBE_ABI) ||
        (shader->sampler_volume && abi < APP_RUNOS_ADDON_WDDM_VOLUME_ABI) ||
        shader->arms + shader->static_ops > APP_RUNOS_ADDON_WDDM_FLOW_LIMIT) {
        HeapFree(GetProcessHeap(), 0, shader);
        return D3DERR_INVALIDCALL;
    }
    if (shader->indexed) app_runos_addon_wddm_expand_constants(shader);
    *result = shader;
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_vertex(HANDLE device,
    D3DDDIARG_CREATEVERTEXSHADERFUNC *args, const UINT *words)
{
    UNREFERENCED_PARAMETER(device);
    return app_runos_addon_wddm_program(&args->ShaderHandle, words, args->Size, FALSE, 0);
}
