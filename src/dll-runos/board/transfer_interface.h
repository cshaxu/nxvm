#ifndef DLL_RUNOS_BOARD_TRANSFER_INTERFACE_H
#define DLL_RUNOS_BOARD_TRANSFER_INTERFACE_H

/* BAR3 belongs to the enhanced driver only after explicit negotiation.
 * One DMA list at a time. Completion remains latched until acknowledged. */
enum {
    DLL_RUNOS_BOARD_PROTOCOL = 1,
    DLL_RUNOS_BOARD_FOG_REVISION = 5,
    DLL_RUNOS_BOARD_STRETCH_CLIP_REVISION = 6,
    DLL_RUNOS_BOARD_FLIP_REVISION = 7,
    DLL_RUNOS_BOARD_XRGB_REVISION = 8,
    DLL_RUNOS_BOARD_DEPTH_REVISION = 9,
    DLL_RUNOS_BOARD_RASTER_REVISION = 10,
    DLL_RUNOS_BOARD_LINEAR_REVISION = 11,
    DLL_RUNOS_BOARD_BIAS_REVISION = 12,
    DLL_RUNOS_BOARD_STENCIL_REVISION = 13,
    DLL_RUNOS_BOARD_LUMA_REVISION = 14,
    DLL_RUNOS_BOARD_BC_REVISION = 15,
    DLL_RUNOS_BOARD_GAMMA_REVISION = 16,
    DLL_RUNOS_BOARD_MIP_REVISION = 17,
    DLL_RUNOS_BOARD_CUBE_REVISION = 18,
    DLL_RUNOS_BOARD_VOLUME_REVISION = 19,
    DLL_RUNOS_BOARD_FORMAT_REVISION = 20,
    DLL_RUNOS_BOARD_OUTPUT_REVISION = 21,
    DLL_RUNOS_BOARD_RG16_REVISION = 22,
    DLL_RUNOS_BOARD_BLEND_REVISION = 23,
    DLL_RUNOS_BOARD_FACTOR_REVISION = 24,
    DLL_RUNOS_BOARD_RGB565_REVISION = 25,
    DLL_RUNOS_BOARD_BATCH_REVISION = 26,
    DLL_RUNOS_BOARD_MESH_REVISION = 27,
    DLL_RUNOS_BOARD_LIST_REVISION = 28,
    DLL_RUNOS_BOARD_FILTER_LIST_REVISION = 29,
    DLL_RUNOS_BOARD_LONG_LIST_REVISION = 30,
    DLL_RUNOS_BOARD_MESH_FACTOR_REVISION = 31,
    DLL_RUNOS_BOARD_DRAW_REVISION = DLL_RUNOS_BOARD_MESH_FACTOR_REVISION,
    DLL_RUNOS_BOARD_STRETCH_LIMIT = 2048
};

/* BAR3 register indices in 32-bit words. */
enum {
    DLL_RUNOS_BOARD_CONTROL = 0,
    DLL_RUNOS_BOARD_MASK = 1,
    DLL_RUNOS_BOARD_PENDING = 2,
    DLL_RUNOS_BOARD_SUBMIT = 3,
    DLL_RUNOS_BOARD_FENCE = 4,
    DLL_RUNOS_BOARD_CAPACITY = 5,
    DLL_RUNOS_BOARD_PACKET_COUNT = 6,
    DLL_RUNOS_BOARD_SCANOUT = 7,
    DLL_RUNOS_BOARD_DMA_LIMIT = 8,
    DLL_RUNOS_BOARD_DRAW_LIMIT = 9,
    DLL_RUNOS_BOARD_DRAW_VERSION = 10,
    DLL_RUNOS_BOARD_NEXT_SCANOUT = 11,
    DLL_RUNOS_BOARD_FRAME_REMAINING = 12,
    DLL_RUNOS_BOARD_GAMMA_ENABLE = 13,
    DLL_RUNOS_BOARD_QUEUE_DEPTH = 14,
    DLL_RUNOS_BOARD_NEXT_COUNT = 15,
    DLL_RUNOS_BOARD_NEXT_SUBMIT = 16,
    DLL_RUNOS_BOARD_GAMMA_TABLE = 256,
    DLL_RUNOS_BOARD_GAMMA_ENTRIES = 256
};

enum {
    DLL_RUNOS_BOARD_UPLOAD = 1,
    DLL_RUNOS_BOARD_READBACK = 2,
    DLL_RUNOS_BOARD_FILL = 3,
    DLL_RUNOS_BOARD_BLIT = 4,
    DLL_RUNOS_BOARD_COLOR = 5,
    DLL_RUNOS_BOARD_RENDER_CLEAR = 6,
    DLL_RUNOS_BOARD_STRETCH = 7,
    DLL_RUNOS_BOARD_DRAW = 8,
    DLL_RUNOS_BOARD_STRETCH_XRGB = 9,
    DLL_RUNOS_BOARD_CLEAR_D16 = 10,
    DLL_RUNOS_BOARD_LINEAR = 11,
    DLL_RUNOS_BOARD_LINEAR_XRGB = 12,
    DLL_RUNOS_BOARD_CLEAR_DEPTH = 13,
    DLL_RUNOS_BOARD_CLEAR_STENCIL = 14,
    DLL_RUNOS_BOARD_DRAW_LIST = 15
};

/* One packet of per-draw lengths, in packets including the draw header.
 * Zero terminates a short list. All draws complete under one DMA fence. */
enum { DLL_RUNOS_BOARD_LIST_LIMIT = 6, DLL_RUNOS_BOARD_LONG_LIMIT = 2 * DLL_RUNOS_BOARD_LIST_LIMIT };
typedef struct dll_runos_board_list {
    unsigned int version, size, operation, length[DLL_RUNOS_BOARD_LIST_LIMIT];
} dll_runos_board_list;

/* A single draw fits in 16 bits of packet count. Revision 30 appends
 * slots in the unused high halves, preserving every short list byte. */
static __inline unsigned int dll_runos_board_list_length(const dll_runos_board_list *list, unsigned int index)
{
    unsigned int word = list->length[index % DLL_RUNOS_BOARD_LIST_LIMIT];
    return index < DLL_RUNOS_BOARD_LIST_LIMIT ? word & 0xffffu : word >> 16;
}

typedef struct dll_runos_board_packet {
    unsigned int version, size, operation;
    unsigned int source, offset, bytes, rows, pitch, source_pitch;
} dll_runos_board_packet;

/* Optional second STRETCH record. The packet names only writable pixels.
 * Sample them at (x,y) in the complete width x height scaled image. */
typedef struct dll_runos_board_stretch_clip {
    unsigned int x, y, width, height;
    unsigned int reserved[5];
} dll_runos_board_stretch_clip;

enum {
    DLL_RUNOS_BOARD_VIEWPORT = 1u,
    DLL_RUNOS_BOARD_COMPLETE = 2u,
    DLL_RUNOS_BOARD_FAULT = 4u,
    DLL_RUNOS_BOARD_VSYNC = 8u
};

#define DLL_RUNOS_BOARD_ACTIVE 0x80000000u

/* One bounded draw extension, transferred immediately after its header. */
enum {
    DLL_RUNOS_BOARD_INSTRUCTIONS = 64,
    DLL_RUNOS_BOARD_VERTEX_OPS = 256,
    DLL_RUNOS_BOARD_LOOP_DEPTH = 4,
    DLL_RUNOS_BOARD_VERTEX_BUDGET = 65535,
    DLL_RUNOS_BOARD_PIXEL_OPS = 96,
    DLL_RUNOS_BOARD_COMPACT_BYTES = 3276,
    DLL_RUNOS_BOARD_BATCH_LIMIT = 32,
    DLL_RUNOS_BOARD_BATCH_STRIDE = 216, /* six packets, four vertices of three float4 inputs */
    DLL_RUNOS_BOARD_MESH_LIMIT = 128,
    DLL_RUNOS_BOARD_MESH_VECTORS = DLL_RUNOS_BOARD_MESH_LIMIT * DLL_RUNOS_BOARD_BATCH_STRIDE / 16,
    DLL_RUNOS_BOARD_EXTENDED_BYTES = 10476,
    DLL_RUNOS_BOARD_WIDE_BYTES = 11376,
    DLL_RUNOS_BOARD_SAMPLERS = 16,
    DLL_RUNOS_BOARD_DRAW_BYTES = 8 * 4096,
    DLL_RUNOS_BOARD_SHORT_DMA_BYTES = 2 * DLL_RUNOS_BOARD_DRAW_BYTES,
    DLL_RUNOS_BOARD_DMA_BYTES = 2 * DLL_RUNOS_BOARD_SHORT_DMA_BYTES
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
typedef struct dll_runos_board_instruction {
    unsigned char opcode, destination, mask, saturate;
    struct { unsigned char slot, swizzle, negate, slot_hi; } source[3];
} dll_runos_board_instruction;

typedef struct dll_runos_board_program {
    unsigned int count;
    dll_runos_board_instruction code[DLL_RUNOS_BOARD_INSTRUCTIONS];
} dll_runos_board_program;

/* Both the first sampler and the additional samplers use this encoding. */
enum {
    DLL_RUNOS_BOARD_ARGB = 0, DLL_RUNOS_BOARD_XRGB = 1, DLL_RUNOS_BOARD_L8 = 2,
    DLL_RUNOS_BOARD_BC1 = 3, DLL_RUNOS_BOARD_BC2 = 4, DLL_RUNOS_BOARD_BC3 = 5,
    DLL_RUNOS_BOARD_V8U8 = 6, DLL_RUNOS_BOARD_Q8W8V8U8 = 7,
    /* address_v holds V, W and texture flags. write_mask holds color channels and output transfer. */
    DLL_RUNOS_BOARD_AUTOGEN = 64, DLL_RUNOS_BOARD_SRGB_READ = 128,
    DLL_RUNOS_BOARD_SRGB_WRITE = 128,
    DLL_RUNOS_BOARD_V16U16 = 14, /* reserved V8U8 cube code, flat RG16 only */
    DLL_RUNOS_BOARD_CUBE = 8, DLL_RUNOS_BOARD_CUBE_FACES = 6, DLL_RUNOS_BOARD_VOLUME_LIMIT = 256
};

/* A batch replaces the extended shader tail after the compact prefix. */
static __inline unsigned int dll_runos_board_batch_count(unsigned int bytes)
{
    unsigned int tail = bytes - DLL_RUNOS_BOARD_COMPACT_BYTES;
    unsigned int n = tail / DLL_RUNOS_BOARD_BATCH_STRIDE;
    return n >= 2 && n <= DLL_RUNOS_BOARD_BATCH_LIMIT && !(tail % DLL_RUNOS_BOARD_BATCH_STRIDE) ? n : 0;
}

/* Four extra packets modulo six distinguish a dense batch from every
 * legacy layout, including wide and multi-texture draws. The unused inline inputs hold group count and width.
 * Revision 31 uses inline input [0][0][2] for packed ARGB blend factor.
 * The tail contains vertex-major float4 vectors, then alignment padding. */
static __inline unsigned int dll_runos_board_mesh_bytes(unsigned int vectors)
{
    return DLL_RUNOS_BOARD_COMPACT_BYTES + 4 * sizeof(dll_runos_board_packet) +
        (vectors * 16 + DLL_RUNOS_BOARD_BATCH_STRIDE - 1) /
        DLL_RUNOS_BOARD_BATCH_STRIDE * DLL_RUNOS_BOARD_BATCH_STRIDE;
}

static __inline int dll_runos_board_mesh_length(unsigned int bytes)
{
    return bytes >= dll_runos_board_mesh_bytes(1) &&
        bytes <= dll_runos_board_mesh_bytes(DLL_RUNOS_BOARD_MESH_VECTORS) &&
        !((bytes - DLL_RUNOS_BOARD_COMPACT_BYTES - 4 * sizeof(dll_runos_board_packet)) % DLL_RUNOS_BOARD_BATCH_STRIDE);
}

static __inline int dll_runos_board_block_format(unsigned int format)
{
    return format >= DLL_RUNOS_BOARD_BC1 && format <= DLL_RUNOS_BOARD_BC3;
}

static __inline unsigned int dll_runos_board_sample_bytes(unsigned int format)
{
    if (format == DLL_RUNOS_BOARD_L8) return 1;
    if (format == DLL_RUNOS_BOARD_V8U8) return 2;
    if (!dll_runos_board_block_format(format)) return 4;
    return format == DLL_RUNOS_BOARD_BC1 ? 8 : 16;
}

/* The low nibble selects a view. Two-channel signed formats are flat only. */
static __inline unsigned int dll_runos_board_sample_format(unsigned int code)
{
    return (code & 15u) == DLL_RUNOS_BOARD_V16U16 ? DLL_RUNOS_BOARD_V16U16 : code & 7u;
}

static __inline unsigned int dll_runos_board_sample_cube(unsigned int code)
{
    return (code & DLL_RUNOS_BOARD_CUBE) && (code & 15u) != DLL_RUNOS_BOARD_V16U16;
}

static __inline unsigned int dll_runos_board_sample_levels(unsigned int code)
{
    return 1u + ((code >> 4) & 15u);
}

/* Zero denotes a flat texture, including cube faces. */
static __inline unsigned int dll_runos_board_sample_depth(unsigned int code)
{
    return code >> 8;
}

static __inline unsigned int dll_runos_board_level_rows(unsigned int pixels, unsigned int format)
{
    return dll_runos_board_block_format(format) ? (pixels + 3u) / 4u : pixels;
}

static __inline unsigned int dll_runos_board_level_pitch(unsigned int width, unsigned int format)
{
    return (dll_runos_board_level_rows(width, format) * dll_runos_board_sample_bytes(format) + 3u) & ~3u;
}

static __inline unsigned int dll_runos_board_level_count(unsigned int width, unsigned int height)
{
    unsigned int levels = 0;
    unsigned int extent;
    for (extent = width | height; extent; extent >>= 1) ++levels;
    return levels;
}

/* Bounded by the 2048 texel limit at both allocation and packet ingress. */
static __inline unsigned int dll_runos_board_volume_bytes(unsigned int width, unsigned int height,
    unsigned int depth, unsigned int format, unsigned int levels)
{
    unsigned int bytes = 0;
    while (levels--) {
        bytes += dll_runos_board_level_pitch(width, format) * dll_runos_board_level_rows(height, format) * depth;
        if (depth > 1) depth >>= 1;
        if (width > 1) width >>= 1;
        if (height > 1) height >>= 1;
    }
    return bytes;
}

static __inline unsigned int dll_runos_board_chain_bytes(unsigned int width, unsigned int height,
    unsigned int format, unsigned int levels)
{
    return dll_runos_board_volume_bytes(width, height, 1, format, levels);
}

/* Multi-surface textures always use the canonical pitch. Both allocation
 * and command validation require a complete, bounded set of subresources. */
static __inline unsigned int dll_runos_board_texture_bytes(unsigned int width, unsigned int height,
    unsigned int depth, unsigned int cube, unsigned int format, unsigned int levels)
{
    const unsigned int limit = depth ? DLL_RUNOS_BOARD_VOLUME_LIMIT : 2048;
    if (!width || !height || width > limit || height > limit || depth > limit ||
        levels > dll_runos_board_level_count(width | depth, height)) return 0;
    if (cube && (depth || width != height || format == DLL_RUNOS_BOARD_V8U8 ||
        format == DLL_RUNOS_BOARD_V16U16)) return 0;
    if (depth && format > DLL_RUNOS_BOARD_L8) return 0;
    return dll_runos_board_volume_bytes(width, height, depth ? depth : 1, format, levels) *
        (cube ? DLL_RUNOS_BOARD_CUBE_FACES : 1);
}

enum {
    DLL_RUNOS_BOARD_BLEND = 1,
    DLL_RUNOS_BOARD_SEPARATE_ALPHA = 2,
    DLL_RUNOS_BOARD_MASK_SAMPLE = 4
};

/* With separate alpha, the upper nibbles of both factors and the
 * operation specify the alpha equation. Otherwise they are zero. */
typedef struct dll_runos_board_draw_state {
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
} dll_runos_board_draw_state;

/* Slot zero retains the packet source. Width zero omits an extra slot.
 * Only the kernel writes offsets and pitches from the allocation list. */
typedef struct dll_runos_board_texture {
    unsigned int offset, pitch, width, height;
    unsigned char address_u, address_v, min_filter, mag_filter;
    unsigned int xrgb;
} dll_runos_board_texture;

/* D24S8 uses the low 24 bits for depth. Faces use D3D stencil
 * operation and comparison values. Front is clockwise. */
typedef struct dll_runos_board_stencil_face {
    unsigned char fail, zfail, pass, func;
} dll_runos_board_stencil_face;

typedef struct dll_runos_board_stencil {
    unsigned char d24s8, enabled, reference, read_mask, write_mask, two_sided, reserved[2];
    dll_runos_board_stencil_face front, back;
} dll_runos_board_stencil;

static __inline int dll_runos_board_stencil_writes(const dll_runos_board_stencil *stencil)
{
    return stencil->enabled && stencil->write_mask;
}

typedef struct dll_runos_board_strip {
    dll_runos_board_program vertex, pixel;
    unsigned int constants[2][32][4];
    unsigned int inputs[4][2][4];
    unsigned int count;
    dll_runos_board_draw_state state;
    /* Optional tail. The first 91 records retain their original layout. */
    dll_runos_board_instruction vertex_tail[DLL_RUNOS_BOARD_VERTEX_OPS - DLL_RUNOS_BOARD_INSTRUCTIONS];
    dll_runos_board_instruction pixel_tail[DLL_RUNOS_BOARD_PIXEL_OPS - DLL_RUNOS_BOARD_INSTRUCTIONS];
    unsigned int vertex_constants[256 - 32][4];
    float depth_bias, slope_bias;
    dll_runos_board_stencil stencil;
    unsigned int volume_depth, blend_factor; /* packed ARGB in the former padding word */
    /* Only wide input draws append these 25 records. */
    unsigned int extra_inputs[4][14][4];
    unsigned int reserved;
    dll_runos_board_texture textures[DLL_RUNOS_BOARD_SAMPLERS - 1];
} dll_runos_board_strip;

static __inline int dll_runos_board_mesh_valid(const dll_runos_board_strip *strip, unsigned int bytes)
{
    unsigned int groups = strip->inputs[0][0][0], width = strip->inputs[0][0][1];
    return groups >= 2 && groups <= DLL_RUNOS_BOARD_MESH_LIMIT && width && width <= 16 &&
        (strip->count == 3 || strip->count == 4) && !strip->state.depth_func && !strip->state.depth_write &&
        groups * width * strip->count <= DLL_RUNOS_BOARD_MESH_VECTORS &&
        bytes == dll_runos_board_mesh_bytes(groups * width * strip->count);
}

#endif
