#include "../../board/transfer_interface.h"

#define APP_RUNOS_ADDON_WDDM_DEPTH_ABI 14u
#define APP_RUNOS_ADDON_WDDM_RASTER_ABI 15u
#define APP_RUNOS_ADDON_WDDM_LINEAR_ABI 16u
#define APP_RUNOS_ADDON_WDDM_BIAS_ABI 17u
#define APP_RUNOS_ADDON_WDDM_STENCIL_ABI 18u
#define APP_RUNOS_ADDON_WDDM_LUMA_ABI 19u
#define APP_RUNOS_ADDON_WDDM_ABI APP_RUNOS_ADDON_WDDM_LUMA_ABI

typedef struct app_runos_addon_wddm_info {
    UINT version;
    UINT capacity;
} app_runos_addon_wddm_info;

/* Private data for one linear surface. */
typedef struct app_runos_addon_wddm_surface {
    UINT width, height;
    D3DDDIFORMAT format;
    D3DDDI_RATIONAL refresh;
    UINT shared;
} app_runos_addon_wddm_surface;

static __inline int app_runos_addon_wddm_surface_format(D3DDDIFORMAT format)
{
    return format == D3DDDIFMT_A8R8G8B8 || format == D3DDDIFMT_X8R8G8B8;
}

static __inline int app_runos_addon_wddm_depth_format(D3DDDIFORMAT format)
{
    return format == D3DDDIFMT_D16 || format == D3DDDIFMT_D24S8;
}

static __inline int app_runos_addon_wddm_texture_format(D3DDDIFORMAT format)
{
    return format == D3DDDIFMT_L8 || app_runos_addon_wddm_surface_format(format);
}

static __inline UINT app_runos_addon_wddm_texel_bytes(D3DDDIFORMAT format)
{
    if (format == D3DDDIFMT_L8) return 1;
    return format == D3DDDIFMT_D16 ? 2 : 4;
}

static __inline UINT app_runos_addon_wddm_pitch(UINT width, D3DDDIFORMAT format)
{
    return (width * app_runos_addon_wddm_texel_bytes(format) + 3u) & ~3u;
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
    APP_RUNOS_ADDON_WDDM_CLEAR_STENCIL = 9
};
typedef struct app_runos_addon_wddm_command {
    UINT operation, color;
    LONG x, y, source_x, source_y;
    UINT width, height, source_width, source_height;
} app_runos_addon_wddm_command;

/* The legacy draw occupies 91 records. The extended form appends 200. */
enum { APP_RUNOS_ADDON_WDDM_DRAW_BYTES = APP_RUNOS_BOARD_COMPACT_BYTES };
