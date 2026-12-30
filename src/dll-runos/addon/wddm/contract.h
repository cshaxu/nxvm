#include "../../board/transfer_interface.h"

#define DLL_RUNOS_ADDON_WDDM_DEPTH_ABI 14u
#define DLL_RUNOS_ADDON_WDDM_RASTER_ABI 15u
#define DLL_RUNOS_ADDON_WDDM_LINEAR_ABI 16u
#define DLL_RUNOS_ADDON_WDDM_BIAS_ABI 17u
#define DLL_RUNOS_ADDON_WDDM_STENCIL_ABI 18u
#define DLL_RUNOS_ADDON_WDDM_LUMA_ABI 19u
#define DLL_RUNOS_ADDON_WDDM_BC_ABI 20u
#define DLL_RUNOS_ADDON_WDDM_GAMMA_ABI 21u
#define DLL_RUNOS_ADDON_WDDM_MIP_ABI 22u
#define DLL_RUNOS_ADDON_WDDM_CUBE_ABI 23u
#define DLL_RUNOS_ADDON_WDDM_VOLUME_ABI 24u
#define DLL_RUNOS_ADDON_WDDM_FORMAT_ABI 25u
#define DLL_RUNOS_ADDON_WDDM_OUTPUT_ABI 26u
#define DLL_RUNOS_ADDON_WDDM_RG16_ABI 27u
#define DLL_RUNOS_ADDON_WDDM_BLEND_ABI 28u
#define DLL_RUNOS_ADDON_WDDM_FACTOR_ABI 29u
#define DLL_RUNOS_ADDON_WDDM_RGB565_ABI 30u
#define DLL_RUNOS_ADDON_WDDM_BATCH_ABI 31u
#define DLL_RUNOS_ADDON_WDDM_MESH_ABI 32u
#define DLL_RUNOS_ADDON_WDDM_LIST_ABI 33u
#define DLL_RUNOS_ADDON_WDDM_COPY_ABI 34u
#define DLL_RUNOS_ADDON_WDDM_FILTER_ABI 35u
#define DLL_RUNOS_ADDON_WDDM_LONG_ABI 36u
#define DLL_RUNOS_ADDON_WDDM_MESH_FACTOR_ABI 37u
#define DLL_RUNOS_ADDON_WDDM_ABI DLL_RUNOS_ADDON_WDDM_MESH_FACTOR_ABI

typedef struct dll_runos_addon_wddm_info {
    UINT version;
    UINT capacity;
} dll_runos_addon_wddm_info;

/* Private data for one linear surface. */
typedef struct dll_runos_addon_wddm_surface {
    UINT width, height;
    D3DDDIFORMAT format;
    D3DDDI_RATIONAL refresh;
    UINT shared : 8, cube : 8, extra_levels : 7, volume_depth : 9;
} dll_runos_addon_wddm_surface;

static __inline int dll_runos_addon_wddm_surface_format(D3DDDIFORMAT format)
{
    return format == D3DDDIFMT_A8R8G8B8 || format == D3DDDIFMT_X8R8G8B8;
}

static __inline int dll_runos_addon_wddm_depth_format(D3DDDIFORMAT format)
{
    return format == D3DDDIFMT_D16 || format == D3DDDIFMT_D24S8;
}

static __inline int dll_runos_addon_wddm_signed_format(D3DDDIFORMAT format)
{
    return format == D3DDDIFMT_V8U8 || format == D3DDDIFMT_V16U16 || format == D3DDDIFMT_Q8W8V8U8;
}

static __inline UINT dll_runos_addon_wddm_encoding(D3DDDIFORMAT format)
{
    switch (format) {
    case D3DDDIFMT_V16U16: return DLL_RUNOS_BOARD_V16U16;
    case D3DDDIFMT_V8U8: return DLL_RUNOS_BOARD_V8U8;
    case D3DDDIFMT_Q8W8V8U8: return DLL_RUNOS_BOARD_Q8W8V8U8;
    case D3DDDIFMT_DXT1: return DLL_RUNOS_BOARD_BC1;
    case D3DDDIFMT_DXT2:
    case D3DDDIFMT_DXT3: return DLL_RUNOS_BOARD_BC2;
    case D3DDDIFMT_DXT4:
    case D3DDDIFMT_DXT5: return DLL_RUNOS_BOARD_BC3;
    case D3DDDIFMT_L8: return DLL_RUNOS_BOARD_L8;
    case D3DDDIFMT_X8R8G8B8: return DLL_RUNOS_BOARD_XRGB;
    default: return DLL_RUNOS_BOARD_ARGB;
    }
}

static __inline int dll_runos_addon_wddm_compressed(D3DDDIFORMAT format)
{
    return dll_runos_board_block_format(dll_runos_addon_wddm_encoding(format));
}

static __inline int dll_runos_addon_wddm_aligned(UINT pixels, D3DDDIFORMAT format)
{
    return !(pixels & 3u) || !dll_runos_addon_wddm_compressed(format);
}

static __inline UINT dll_runos_addon_wddm_units(UINT pixels, D3DDDIFORMAT format)
{
    return dll_runos_board_level_rows(pixels, dll_runos_addon_wddm_encoding(format));
}

static __inline int dll_runos_addon_wddm_texture_format(D3DDDIFORMAT format)
{
    return format == D3DDDIFMT_L8 || dll_runos_addon_wddm_surface_format(format) ||
        dll_runos_addon_wddm_signed_format(format) || dll_runos_addon_wddm_compressed(format);
}

static __inline UINT dll_runos_addon_wddm_block_bytes(D3DDDIFORMAT format)
{
    if (format == D3DDDIFMT_D16 || format == D3DDDIFMT_R5G6B5) return 2;
    return dll_runos_board_sample_bytes(dll_runos_addon_wddm_encoding(format));
}

static __inline UINT dll_runos_addon_wddm_byte_offset(UINT x, UINT y, UINT pitch, D3DDDIFORMAT format)
{
    return dll_runos_addon_wddm_units(y, format) * pitch +
        dll_runos_addon_wddm_units(x, format) * dll_runos_addon_wddm_block_bytes(format);
}

static __inline UINT dll_runos_addon_wddm_pitch(UINT width, D3DDDIFORMAT format)
{
    UINT units = dll_runos_addon_wddm_units(width, format);
    return (units * dll_runos_addon_wddm_block_bytes(format) + 3u) & ~3u;
}

static __inline UINT dll_runos_addon_wddm_extent(UINT pixels, UINT index)
{
    return (pixels >> index) ? pixels >> index : 1u;
}

static __inline UINT dll_runos_addon_wddm_level_count(UINT width, UINT height)
{
    return dll_runos_board_level_count(width, height);
}

static __inline UINT dll_runos_addon_wddm_level_offset(UINT width, UINT height, D3DDDIFORMAT format, UINT index)
{
    return dll_runos_board_chain_bytes(width, height, dll_runos_addon_wddm_encoding(format), index);
}

static __inline UINT dll_runos_addon_wddm_volume_offset(UINT width, UINT height, UINT depth,
    D3DDDIFORMAT format, UINT index)
{
    return dll_runos_board_volume_bytes(width, height, depth, dll_runos_addon_wddm_encoding(format), index);
}

/* Direct3D numbers all levels of each face before the next face. */
static __inline UINT dll_runos_addon_wddm_subresource_offset(UINT width, UINT height,
    D3DDDIFORMAT format, UINT levels, UINT index)
{
    UINT offset = dll_runos_addon_wddm_level_offset(width, height, format, index % levels);
    if (index < levels) return offset;
    return offset + (index / levels) * dll_runos_addon_wddm_level_offset(width, height, format, levels);
}

/* Transfers cover a nonempty area. Each consumer checks bounds against
 * its own allocation. Scissor state can independently be empty. */
static __inline int dll_runos_addon_wddm_valid_rect(const RECT *rect)
{
    return rect->left >= 0 && rect->top >= 0 &&
        rect->right > rect->left && rect->bottom > rect->top;
}

/* Index 0 is the destination. Copies additionally name source index 1.
 * Only allocation-relative coordinates cross the user/kernel boundary. */
enum {
    DLL_RUNOS_ADDON_WDDM_CLEAR = 1,
    DLL_RUNOS_ADDON_WDDM_COPY = 2,
    DLL_RUNOS_ADDON_WDDM_DRAW = 3,
    DLL_RUNOS_ADDON_WDDM_MARKER = 4,
    DLL_RUNOS_ADDON_WDDM_COPY_XRGB = 5,
    DLL_RUNOS_ADDON_WDDM_LINEAR = 6,
    DLL_RUNOS_ADDON_WDDM_LINEAR_XRGB = 7,
    DLL_RUNOS_ADDON_WDDM_CLEAR_DEPTH = 8,
    DLL_RUNOS_ADDON_WDDM_CLEAR_STENCIL = 9,
    DLL_RUNOS_ADDON_WDDM_LIST = 10
};
typedef struct dll_runos_addon_wddm_command {
    UINT operation, color;
    LONG x, y, source_x, source_y;
    UINT width, height, source_width, source_height;
} dll_runos_addon_wddm_command;

/* The legacy draw occupies 91 records. The extended form appends 200. */
enum { DLL_RUNOS_ADDON_WDDM_DRAW_BYTES = DLL_RUNOS_BOARD_COMPACT_BYTES };
