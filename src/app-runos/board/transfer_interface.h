#ifndef APP_RUNOS_BOARD_TRANSFER_INTERFACE_H
#define APP_RUNOS_BOARD_TRANSFER_INTERFACE_H

/* BAR3 belongs to the enhanced driver only after explicit negotiation.
 * One DMA list at a time. Completion remains latched until acknowledged. */
enum {
    APP_RUNOS_BOARD_PROTOCOL = 1,
    APP_RUNOS_BOARD_FOG_REVISION = 5,
    APP_RUNOS_BOARD_STRETCH_CLIP_REVISION = 6,
    APP_RUNOS_BOARD_FLIP_REVISION = 7,
    APP_RUNOS_BOARD_XRGB_REVISION = 8,
    APP_RUNOS_BOARD_DEPTH_REVISION = 9,
    APP_RUNOS_BOARD_RASTER_REVISION = 10,
    APP_RUNOS_BOARD_LINEAR_REVISION = 11,
    APP_RUNOS_BOARD_BIAS_REVISION = 12,
    APP_RUNOS_BOARD_STENCIL_REVISION = 13,
    APP_RUNOS_BOARD_LUMA_REVISION = 14,
    APP_RUNOS_BOARD_BC_REVISION = 15,
    APP_RUNOS_BOARD_GAMMA_REVISION = 16,
    APP_RUNOS_BOARD_MIP_REVISION = 17,
    APP_RUNOS_BOARD_CUBE_REVISION = 18,
    APP_RUNOS_BOARD_VOLUME_REVISION = 19,
    APP_RUNOS_BOARD_FORMAT_REVISION = 20,
    APP_RUNOS_BOARD_OUTPUT_REVISION = 21,
    APP_RUNOS_BOARD_RG16_REVISION = 22,
    APP_RUNOS_BOARD_BLEND_REVISION = 23,
    APP_RUNOS_BOARD_FACTOR_REVISION = 24,
    APP_RUNOS_BOARD_RGB565_REVISION = 25,
    APP_RUNOS_BOARD_BATCH_REVISION = 26,
    APP_RUNOS_BOARD_MESH_REVISION = 27,
    APP_RUNOS_BOARD_LIST_REVISION = 28,
    APP_RUNOS_BOARD_FILTER_LIST_REVISION = 29,
    APP_RUNOS_BOARD_LONG_LIST_REVISION = 30,
    APP_RUNOS_BOARD_MESH_FACTOR_REVISION = 31,
    APP_RUNOS_BOARD_DRAW_REVISION = APP_RUNOS_BOARD_MESH_FACTOR_REVISION,
    APP_RUNOS_BOARD_STRETCH_LIMIT = 2048
};

/* Aligned DMA uses the low address bits for the packet count. */
#define APP_RUNOS_BOARD_PACKET_MASK 0xfffu

/* BAR3 register indices in 32-bit words. */
enum {
    APP_RUNOS_BOARD_CONTROL = 0,
    APP_RUNOS_BOARD_MASK = 1,
    APP_RUNOS_BOARD_PENDING = 2,
    APP_RUNOS_BOARD_SUBMIT = 3,
    APP_RUNOS_BOARD_FENCE = 4,
    APP_RUNOS_BOARD_CAPACITY = 5,
    APP_RUNOS_BOARD_PACKET_COUNT = 6,
    APP_RUNOS_BOARD_SCANOUT = 7,
    APP_RUNOS_BOARD_DMA_LIMIT = 8,
    APP_RUNOS_BOARD_DRAW_LIMIT = 9,
    APP_RUNOS_BOARD_DRAW_VERSION = 10,
    APP_RUNOS_BOARD_NEXT_SCANOUT = 11,
    APP_RUNOS_BOARD_FRAME_REMAINING = 12,
    APP_RUNOS_BOARD_GAMMA_ENABLE = 13,
    APP_RUNOS_BOARD_QUEUE_DEPTH = 14,
    APP_RUNOS_BOARD_NEXT_COUNT = 15,
    APP_RUNOS_BOARD_NEXT_SUBMIT = 16,
    APP_RUNOS_BOARD_IRQ_SNAPSHOT = 17,
    APP_RUNOS_BOARD_PACKED_SUBMIT = 18,
    APP_RUNOS_BOARD_PACKED_NEXT = 19,
    APP_RUNOS_BOARD_GAMMA_TABLE = 256,
    APP_RUNOS_BOARD_GAMMA_ENTRIES = 256
};

enum {
    APP_RUNOS_BOARD_UPLOAD = 1,
    APP_RUNOS_BOARD_READBACK = 2,
    APP_RUNOS_BOARD_FILL = 3,
    APP_RUNOS_BOARD_BLIT = 4,
    APP_RUNOS_BOARD_COLOR = 5,
    APP_RUNOS_BOARD_RENDER_CLEAR = 6,
    APP_RUNOS_BOARD_STRETCH = 7,
    APP_RUNOS_BOARD_DRAW = 8,
    APP_RUNOS_BOARD_STRETCH_XRGB = 9,
    APP_RUNOS_BOARD_CLEAR_D16 = 10,
    APP_RUNOS_BOARD_LINEAR = 11,
    APP_RUNOS_BOARD_LINEAR_XRGB = 12,
    APP_RUNOS_BOARD_CLEAR_DEPTH = 13,
    APP_RUNOS_BOARD_CLEAR_STENCIL = 14,
    APP_RUNOS_BOARD_DRAW_LIST = 15
};

/* One packet of per-draw lengths, in packets including the draw header.
 * Zero terminates a short list. All draws complete under one DMA fence. */
enum { APP_RUNOS_BOARD_LIST_LIMIT = 6, APP_RUNOS_BOARD_LONG_LIMIT = 2 * APP_RUNOS_BOARD_LIST_LIMIT };
typedef struct app_runos_board_list {
    unsigned int version, size, operation, length[APP_RUNOS_BOARD_LIST_LIMIT];
} app_runos_board_list;

/* A single draw fits in 16 bits of packet count. Revision 30 appends
 * slots in the unused high halves, preserving every short list byte. */
static __inline unsigned int app_runos_board_list_length(const app_runos_board_list *list, unsigned int index)
{
    unsigned int word = list->length[index % APP_RUNOS_BOARD_LIST_LIMIT];
    return index < APP_RUNOS_BOARD_LIST_LIMIT ? word & 0xffffu : word >> 16;
}

typedef struct app_runos_board_packet {
    unsigned int version, size, operation;
    unsigned int source, offset, bytes, rows, pitch, source_pitch;
} app_runos_board_packet;

/* Optional second STRETCH record. The packet names only writable pixels.
 * Sample them at (x,y) in the complete width x height scaled image. */
typedef struct app_runos_board_stretch_clip {
    unsigned int x, y, width, height;
    unsigned int reserved[5];
} app_runos_board_stretch_clip;

enum {
    APP_RUNOS_BOARD_VIEWPORT = 1u,
    APP_RUNOS_BOARD_COMPLETE = 2u,
    APP_RUNOS_BOARD_FAULT = 4u,
    APP_RUNOS_BOARD_VSYNC = 8u,
    APP_RUNOS_BOARD_IRQ_CAUSES = APP_RUNOS_BOARD_VIEWPORT | APP_RUNOS_BOARD_COMPLETE |
        APP_RUNOS_BOARD_FAULT | APP_RUNOS_BOARD_VSYNC,
    APP_RUNOS_BOARD_SERIAL_SHIFT = 4
};

/* A zero serial with COMPLETE requires a full FENCE read, including wrap. */
#define APP_RUNOS_BOARD_SNAPSHOT_VALID 0x80000000u
#define APP_RUNOS_BOARD_SERIAL_MAX ((APP_RUNOS_BOARD_SNAPSHOT_VALID - 1u) >> APP_RUNOS_BOARD_SERIAL_SHIFT)
#define APP_RUNOS_BOARD_ACTIVE 0x80000000u

/* One bounded draw extension, transferred immediately after its header. */
enum {
    APP_RUNOS_BOARD_INSTRUCTIONS = 64,
    APP_RUNOS_BOARD_VERTEX_OPS = 256,
    APP_RUNOS_BOARD_LOOP_DEPTH = 4,
    APP_RUNOS_BOARD_VERTEX_BUDGET = 65535,
    APP_RUNOS_BOARD_PIXEL_OPS = 96,
    APP_RUNOS_BOARD_COMPACT_BYTES = 3276,
    APP_RUNOS_BOARD_BATCH_LIMIT = 32,
    APP_RUNOS_BOARD_BATCH_STRIDE = 216, /* six packets, four vertices of three float4 inputs */
    APP_RUNOS_BOARD_MESH_LIMIT = 128,
    APP_RUNOS_BOARD_MESH_VECTORS = APP_RUNOS_BOARD_MESH_LIMIT * APP_RUNOS_BOARD_BATCH_STRIDE / 16,
    APP_RUNOS_BOARD_EXTENDED_BYTES = 10476,
    APP_RUNOS_BOARD_WIDE_BYTES = 11376,
    APP_RUNOS_BOARD_SAMPLERS = 16,
    APP_RUNOS_BOARD_DRAW_BYTES = 8 * 4096,
    APP_RUNOS_BOARD_SHORT_DMA_BYTES = 2 * APP_RUNOS_BOARD_DRAW_BYTES,
    APP_RUNOS_BOARD_DMA_BYTES = 2 * APP_RUNOS_BOARD_SHORT_DMA_BYTES
};

/* slot_hi bit 0 extends the register index. Bits 1..3 select direct
 * access (0) or vertex constant indexing by a0.xyzw (1..4) or aL (5).
 * Vertex CALL (25) uses destination as the absolute post-selection
 * instruction index. RET (28) closes main and each subroutine.
 * Vertex loop (27) packs body length excluding END (29), iteration
 * count and initial aL in destination, mask and saturate. Source zero
 * contains a signed byte stride in slot and aL enable in swizzle.
 * REP leaves the enclosing aL untouched.
 * VS input 0/1 uses 12/13, input 2..15 uses 272..285. Pixel
 * sources t0, t1..7 and v0..1 use 12, 272..278 and 279..280.
 * VS outputs oT0, oT1..7 and oD0..1 use 49, 51..57 and 58..59.
 * MOVA (46) writes address destination 50, separate from outputs.
 * Pixel clip (65) reads r0..11 or t0..7 (12..19). For texture load (66),
 * source[1].slot selects ordinary (0), projected (1) or biased (2).
 * source[1].swizzle selects the texture and sampler pair. */
typedef struct app_runos_board_instruction {
    unsigned char opcode, destination, mask, saturate;
    struct { unsigned char slot, swizzle, negate, slot_hi; } source[3];
} app_runos_board_instruction;

typedef struct app_runos_board_program {
    unsigned int count;
    app_runos_board_instruction code[APP_RUNOS_BOARD_INSTRUCTIONS];
} app_runos_board_program;

/* Both the first sampler and the additional samplers use this encoding. */
enum {
    APP_RUNOS_BOARD_ARGB = 0, APP_RUNOS_BOARD_XRGB = 1, APP_RUNOS_BOARD_L8 = 2,
    APP_RUNOS_BOARD_BC1 = 3, APP_RUNOS_BOARD_BC2 = 4, APP_RUNOS_BOARD_BC3 = 5,
    APP_RUNOS_BOARD_V8U8 = 6, APP_RUNOS_BOARD_Q8W8V8U8 = 7,
    /* address_v holds V, W and texture flags. write_mask holds color channels and output transfer. */
    APP_RUNOS_BOARD_AUTOGEN = 64, APP_RUNOS_BOARD_SRGB_READ = 128,
    APP_RUNOS_BOARD_SRGB_WRITE = 128,
    APP_RUNOS_BOARD_V16U16 = 14, /* reserved V8U8 cube code, flat RG16 only */
    APP_RUNOS_BOARD_CUBE = 8, APP_RUNOS_BOARD_CUBE_FACES = 6, APP_RUNOS_BOARD_VOLUME_LIMIT = 256
};

/* A batch replaces the extended shader tail after the compact prefix. */
static __inline unsigned int app_runos_board_batch_count(unsigned int bytes)
{
    unsigned int tail = bytes - APP_RUNOS_BOARD_COMPACT_BYTES;
    unsigned int n = tail / APP_RUNOS_BOARD_BATCH_STRIDE;
    return n >= 2 && n <= APP_RUNOS_BOARD_BATCH_LIMIT && !(tail % APP_RUNOS_BOARD_BATCH_STRIDE) ? n : 0;
}

/* Four extra packets modulo six distinguish a dense batch from every
 * legacy layout, including wide and multi-texture draws. The unused inline inputs hold group count and width.
 * Revision 31 uses inline input [0][0][2] for packed ARGB blend factor.
 * The tail contains vertex-major float4 vectors, then alignment padding. */
static __inline unsigned int app_runos_board_mesh_bytes(unsigned int vectors)
{
    return APP_RUNOS_BOARD_COMPACT_BYTES + 4 * sizeof(app_runos_board_packet) +
        (vectors * 16 + APP_RUNOS_BOARD_BATCH_STRIDE - 1) /
        APP_RUNOS_BOARD_BATCH_STRIDE * APP_RUNOS_BOARD_BATCH_STRIDE;
}

static __inline int app_runos_board_mesh_length(unsigned int bytes)
{
    return bytes >= app_runos_board_mesh_bytes(1) &&
        bytes <= app_runos_board_mesh_bytes(APP_RUNOS_BOARD_MESH_VECTORS) &&
        !((bytes - APP_RUNOS_BOARD_COMPACT_BYTES - 4 * sizeof(app_runos_board_packet)) % APP_RUNOS_BOARD_BATCH_STRIDE);
}

static __inline int app_runos_board_block_format(unsigned int format)
{
    return format >= APP_RUNOS_BOARD_BC1 && format <= APP_RUNOS_BOARD_BC3;
}

static __inline unsigned int app_runos_board_sample_bytes(unsigned int format)
{
    if (format == APP_RUNOS_BOARD_L8) return 1;
    if (format == APP_RUNOS_BOARD_V8U8) return 2;
    if (!app_runos_board_block_format(format)) return 4;
    return format == APP_RUNOS_BOARD_BC1 ? 8 : 16;
}

/* The low nibble selects a view. Two-channel signed formats are flat only. */
static __inline unsigned int app_runos_board_sample_format(unsigned int code)
{
    return (code & 15u) == APP_RUNOS_BOARD_V16U16 ? APP_RUNOS_BOARD_V16U16 : code & 7u;
}

static __inline unsigned int app_runos_board_sample_cube(unsigned int code)
{
    return (code & APP_RUNOS_BOARD_CUBE) && (code & 15u) != APP_RUNOS_BOARD_V16U16;
}

static __inline unsigned int app_runos_board_sample_levels(unsigned int code)
{
    return 1u + ((code >> 4) & 15u);
}

/* Zero denotes a flat texture, including cube faces. */
static __inline unsigned int app_runos_board_sample_depth(unsigned int code)
{
    return code >> 8;
}

static __inline unsigned int app_runos_board_level_rows(unsigned int pixels, unsigned int format)
{
    return app_runos_board_block_format(format) ? (pixels + 3u) / 4u : pixels;
}

static __inline unsigned int app_runos_board_level_pitch(unsigned int width, unsigned int format)
{
    return (app_runos_board_level_rows(width, format) * app_runos_board_sample_bytes(format) + 3u) & ~3u;
}

static __inline unsigned int app_runos_board_level_count(unsigned int width, unsigned int height)
{
    unsigned int levels = 0;
    unsigned int extent;
    for (extent = width | height; extent; extent >>= 1) ++levels;
    return levels;
}

/* Bounded by the 2048 texel limit at both allocation and packet ingress. */
static __inline unsigned int app_runos_board_volume_bytes(unsigned int width, unsigned int height,
    unsigned int depth, unsigned int format, unsigned int levels)
{
    unsigned int bytes = 0;
    while (levels--) {
        bytes += app_runos_board_level_pitch(width, format) * app_runos_board_level_rows(height, format) * depth;
        if (depth > 1) depth >>= 1;
        if (width > 1) width >>= 1;
        if (height > 1) height >>= 1;
    }
    return bytes;
}

static __inline unsigned int app_runos_board_chain_bytes(unsigned int width, unsigned int height,
    unsigned int format, unsigned int levels)
{
    return app_runos_board_volume_bytes(width, height, 1, format, levels);
}

/* Multi-surface textures always use the canonical pitch. Both allocation
 * and command validation require a complete, bounded set of subresources. */
static __inline unsigned int app_runos_board_texture_bytes(unsigned int width, unsigned int height,
    unsigned int depth, unsigned int cube, unsigned int format, unsigned int levels)
{
    const unsigned int limit = depth ? APP_RUNOS_BOARD_VOLUME_LIMIT : 2048;
    if (!width || !height || width > limit || height > limit || depth > limit ||
        levels > app_runos_board_level_count(width | depth, height)) return 0;
    if (cube && (depth || width != height || format == APP_RUNOS_BOARD_V8U8 ||
        format == APP_RUNOS_BOARD_V16U16)) return 0;
    if (depth && format > APP_RUNOS_BOARD_L8) return 0;
    return app_runos_board_volume_bytes(width, height, depth ? depth : 1, format, levels) *
        (cube ? APP_RUNOS_BOARD_CUBE_FACES : 1);
}

enum {
    APP_RUNOS_BOARD_BLEND = 1,
    APP_RUNOS_BOARD_SEPARATE_ALPHA = 2,
    APP_RUNOS_BOARD_MASK_SAMPLE = 4
};

/* With separate alpha, the upper nibbles of both factors and the
 * operation specify the alpha equation. Otherwise they are zero. */
typedef struct app_runos_board_draw_state {
    unsigned char source, destination, operation, write_mask;
    unsigned char cull, clip, blend, source_xrgb;
    unsigned char address_u, address_v, min_filter, mag_filter;
    int scissor[4];
    unsigned int x, y, width, height;
    float near_z, far_z;
    unsigned int fog; /* zero disables blending, otherwise opaque RGB */
    unsigned int depth_offset;
    unsigned short depth_pitch;
    unsigned char depth_func, depth_write; /* zero disables depth, otherwise D3DCMP 1..8 */
} app_runos_board_draw_state;

/* Slot zero retains the packet source. Width zero omits an extra slot.
 * Only the kernel writes offsets and pitches from the allocation list. */
typedef struct app_runos_board_texture {
    unsigned int offset, pitch, width, height;
    unsigned char address_u, address_v, min_filter, mag_filter;
    unsigned int xrgb;
} app_runos_board_texture;

/* D24S8 uses the low 24 bits for depth. Faces use D3D stencil
 * operation and comparison values. Front is clockwise. */
typedef struct app_runos_board_stencil_face {
    unsigned char fail, zfail, pass, func;
} app_runos_board_stencil_face;

typedef struct app_runos_board_stencil {
    unsigned char d24s8, enabled, reference, read_mask, write_mask, two_sided, reserved[2];
    app_runos_board_stencil_face front, back;
} app_runos_board_stencil;

static __inline int app_runos_board_stencil_writes(const app_runos_board_stencil *stencil)
{
    return stencil->enabled && stencil->write_mask;
}

typedef struct app_runos_board_strip {
    app_runos_board_program vertex, pixel;
    unsigned int constants[2][32][4];
    unsigned int inputs[4][2][4];
    unsigned int count;
    app_runos_board_draw_state state;
    /* Optional tail. The first 91 records retain their original layout. */
    app_runos_board_instruction vertex_tail[APP_RUNOS_BOARD_VERTEX_OPS - APP_RUNOS_BOARD_INSTRUCTIONS];
    app_runos_board_instruction pixel_tail[APP_RUNOS_BOARD_PIXEL_OPS - APP_RUNOS_BOARD_INSTRUCTIONS];
    unsigned int vertex_constants[256 - 32][4];
    float depth_bias, slope_bias;
    app_runos_board_stencil stencil;
    unsigned int volume_depth, blend_factor; /* packed ARGB in the former padding word */
    /* Only wide input draws append these 25 records. */
    unsigned int extra_inputs[4][14][4];
    unsigned int reserved;
    app_runos_board_texture textures[APP_RUNOS_BOARD_SAMPLERS - 1];
} app_runos_board_strip;

static __inline int app_runos_board_mesh_valid(const app_runos_board_strip *strip, unsigned int bytes)
{
    unsigned int groups = strip->inputs[0][0][0], width = strip->inputs[0][0][1];
    return groups >= 2 && groups <= APP_RUNOS_BOARD_MESH_LIMIT && width && width <= 16 &&
        (strip->count == 3 || strip->count == 4) && !strip->state.depth_func && !strip->state.depth_write &&
        groups * width * strip->count <= APP_RUNOS_BOARD_MESH_VECTORS &&
        bytes == app_runos_board_mesh_bytes(groups * width * strip->count);
}

#endif
