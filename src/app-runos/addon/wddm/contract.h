#define APP_RUNOS_ADDON_WDDM_ABI 5u

typedef struct app_runos_addon_wddm_info {
    UINT version;
    UINT capacity;
} app_runos_addon_wddm_info;

/* Private data for one linear, CPU-visible standard surface. */
typedef struct app_runos_addon_wddm_surface {
    UINT width, height;
    D3DDDIFORMAT format;
    D3DDDI_RATIONAL refresh;
} app_runos_addon_wddm_surface;

/* Index 0 is the destination. Copies additionally name source index 1.
 * Only allocation-relative coordinates cross the user/kernel boundary. */
enum { APP_RUNOS_ADDON_WDDM_CLEAR = 1, APP_RUNOS_ADDON_WDDM_COPY = 2, APP_RUNOS_ADDON_WDDM_DRAW = 3, APP_RUNOS_ADDON_WDDM_MARKER = 4 };
typedef struct app_runos_addon_wddm_command {
    UINT operation, color;
    LONG x, y, source_x, source_y;
    UINT width, height, source_width, source_height;
} app_runos_addon_wddm_command;

/* Draw-only extension, exactly 91 additional DMA records. */
enum { APP_RUNOS_ADDON_WDDM_DRAW_BYTES = 3276 };
