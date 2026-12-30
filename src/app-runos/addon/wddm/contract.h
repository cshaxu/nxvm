#include "../../board/transfer_interface.h"

#define APP_RUNOS_ADDON_WDDM_DEPTH_ABI 14u
#define APP_RUNOS_ADDON_WDDM_RASTER_ABI 15u
#define APP_RUNOS_ADDON_WDDM_LINEAR_ABI 16u
#define APP_RUNOS_ADDON_WDDM_BIAS_ABI 17u
#define APP_RUNOS_ADDON_WDDM_STENCIL_ABI 18u
#define APP_RUNOS_ADDON_WDDM_LUMA_ABI 19u
#define APP_RUNOS_ADDON_WDDM_BC_ABI 20u
#define APP_RUNOS_ADDON_WDDM_GAMMA_ABI 21u
#define APP_RUNOS_ADDON_WDDM_MIP_ABI 22u
#define APP_RUNOS_ADDON_WDDM_CUBE_ABI 23u
#define APP_RUNOS_ADDON_WDDM_VOLUME_ABI 24u
#define APP_RUNOS_ADDON_WDDM_FORMAT_ABI 25u
#define APP_RUNOS_ADDON_WDDM_OUTPUT_ABI 26u
#define APP_RUNOS_ADDON_WDDM_RG16_ABI 27u
#define APP_RUNOS_ADDON_WDDM_BLEND_ABI 28u
#define APP_RUNOS_ADDON_WDDM_FACTOR_ABI 29u
#define APP_RUNOS_ADDON_WDDM_RGB565_ABI 30u
#define APP_RUNOS_ADDON_WDDM_BATCH_ABI 31u
#define APP_RUNOS_ADDON_WDDM_MESH_ABI 32u
#define APP_RUNOS_ADDON_WDDM_LIST_ABI 33u
#define APP_RUNOS_ADDON_WDDM_COPY_ABI 34u
#define APP_RUNOS_ADDON_WDDM_FILTER_ABI 35u
#define APP_RUNOS_ADDON_WDDM_LONG_ABI 36u
#define APP_RUNOS_ADDON_WDDM_MESH_FACTOR_ABI 37u
#define APP_RUNOS_ADDON_WDDM_ABI APP_RUNOS_ADDON_WDDM_MESH_FACTOR_ABI

typedef struct app_runos_addon_wddm_info {
    UINT version;
    UINT capacity;
} app_runos_addon_wddm_info;

/* Private data for one linear surface. */
typedef struct app_runos_addon_wddm_surface {
    UINT width, height;
    D3DDDIFORMAT format;
    D3DDDI_RATIONAL refresh;
    UINT shared : 8, cube : 8, extra_levels : 7, volume_depth : 9;
} app_runos_addon_wddm_surface;

static __inline int app_runos_addon_wddm_surface_format(D3DDDIFORMAT format)
{
    return format == D3DDDIFMT_A8R8G8B8 || format == D3DDDIFMT_X8R8G8B8;
}

static __inline int app_runos_addon_wddm_depth_format(D3DDDIFORMAT format)
{
    return format == D3DDDIFMT_D16 || format == D3DDDIFMT_D24S8;
}

static __inline int app_runos_addon_wddm_signed_format(D3DDDIFORMAT format)
{
    return format == D3DDDIFMT_V8U8 || format == D3DDDIFMT_V16U16 || format == D3DDDIFMT_Q8W8V8U8;
}

static __inline UINT app_runos_addon_wddm_encoding(D3DDDIFORMAT format)
{
    switch (format) {
    case D3DDDIFMT_V16U16: return APP_RUNOS_BOARD_V16U16;
    case D3DDDIFMT_V8U8: return APP_RUNOS_BOARD_V8U8;
    case D3DDDIFMT_Q8W8V8U8: return APP_RUNOS_BOARD_Q8W8V8U8;
    case D3DDDIFMT_DXT1: return APP_RUNOS_BOARD_BC1;
    case D3DDDIFMT_DXT2:
    case D3DDDIFMT_DXT3: return APP_RUNOS_BOARD_BC2;
    case D3DDDIFMT_DXT4:
    case D3DDDIFMT_DXT5: return APP_RUNOS_BOARD_BC3;
    case D3DDDIFMT_L8: return APP_RUNOS_BOARD_L8;
    case D3DDDIFMT_X8R8G8B8: return APP_RUNOS_BOARD_XRGB;
    default: return APP_RUNOS_BOARD_ARGB;
    }
}

static __inline int app_runos_addon_wddm_compressed(D3DDDIFORMAT format)
{
    return app_runos_board_block_format(app_runos_addon_wddm_encoding(format));
}

static __inline int app_runos_addon_wddm_aligned(UINT pixels, D3DDDIFORMAT format)
{
    return !(pixels & 3u) || !app_runos_addon_wddm_compressed(format);
}

static __inline UINT app_runos_addon_wddm_units(UINT pixels, D3DDDIFORMAT format)
{
    return app_runos_board_level_rows(pixels, app_runos_addon_wddm_encoding(format));
}

static __inline int app_runos_addon_wddm_texture_format(D3DDDIFORMAT format)
{
    return format == D3DDDIFMT_L8 || app_runos_addon_wddm_surface_format(format) ||
        app_runos_addon_wddm_signed_format(format) || app_runos_addon_wddm_compressed(format);
}

static __inline UINT app_runos_addon_wddm_block_bytes(D3DDDIFORMAT format)
{
    if (format == D3DDDIFMT_D16 || format == D3DDDIFMT_R5G6B5) return 2;
    return app_runos_board_sample_bytes(app_runos_addon_wddm_encoding(format));
}

static __inline UINT app_runos_addon_wddm_byte_offset(UINT x, UINT y, UINT pitch, D3DDDIFORMAT format)
{
    return app_runos_addon_wddm_units(y, format) * pitch +
        app_runos_addon_wddm_units(x, format) * app_runos_addon_wddm_block_bytes(format);
}

static __inline UINT app_runos_addon_wddm_pitch(UINT width, D3DDDIFORMAT format)
{
    UINT units = app_runos_addon_wddm_units(width, format);
    return (units * app_runos_addon_wddm_block_bytes(format) + 3u) & ~3u;
}

static __inline UINT app_runos_addon_wddm_extent(UINT pixels, UINT index)
{
    return (pixels >> index) ? pixels >> index : 1u;
}

static __inline UINT app_runos_addon_wddm_level_count(UINT width, UINT height)
{
    return app_runos_board_level_count(width, height);
}

static __inline UINT app_runos_addon_wddm_level_offset(UINT width, UINT height, D3DDDIFORMAT format, UINT index)
{
    return app_runos_board_chain_bytes(width, height, app_runos_addon_wddm_encoding(format), index);
}

static __inline UINT app_runos_addon_wddm_volume_offset(UINT width, UINT height, UINT depth,
    D3DDDIFORMAT format, UINT index)
{
    return app_runos_board_volume_bytes(width, height, depth, app_runos_addon_wddm_encoding(format), index);
}

/* Direct3D numbers all levels of each face before the next face. */
static __inline UINT app_runos_addon_wddm_subresource_offset(UINT width, UINT height,
    D3DDDIFORMAT format, UINT levels, UINT index)
{
    UINT offset = app_runos_addon_wddm_level_offset(width, height, format, index % levels);
    if (index < levels) return offset;
    return offset + (index / levels) * app_runos_addon_wddm_level_offset(width, height, format, levels);
}

/* Transfers cover a nonempty area. Each consumer checks bounds against
 * its own allocation. Scissor state can independently be empty. */
static __inline int app_runos_addon_wddm_valid_rect(const RECT *rect)
{
    return rect->left >= 0 && rect->top >= 0 &&
        rect->right > rect->left && rect->bottom > rect->top;
}

/* Index 0 is the destination. Copies additionally name source index 1.
 * Only allocation-relative coordinates cross the user/kernel boundary. */
enum {
    APP_RUNOS_ADDON_WDDM_CLEAR = 1,
    APP_RUNOS_ADDON_WDDM_COPY = 2,
    APP_RUNOS_ADDON_WDDM_DRAW = 3,
    APP_RUNOS_ADDON_WDDM_MARKER = 4,
    APP_RUNOS_ADDON_WDDM_COPY_XRGB = 5,
    APP_RUNOS_ADDON_WDDM_LINEAR = 6,
    APP_RUNOS_ADDON_WDDM_LINEAR_XRGB = 7,
    APP_RUNOS_ADDON_WDDM_CLEAR_DEPTH = 8,
    APP_RUNOS_ADDON_WDDM_CLEAR_STENCIL = 9,
    APP_RUNOS_ADDON_WDDM_LIST = 10
};
typedef struct app_runos_addon_wddm_command {
    UINT operation, color;
    LONG x, y, source_x, source_y;
    UINT width, height, source_width, source_height;
} app_runos_addon_wddm_command;

/* The legacy draw occupies 91 records. The extended form appends 200. */
enum { APP_RUNOS_ADDON_WDDM_DRAW_BYTES = APP_RUNOS_BOARD_COMPACT_BYTES };
