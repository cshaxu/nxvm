#include "dll-ob300/ob300_mouse.h"
#include "lib/types/input_interface.h"
#include <math.h>

/* OEM arm geometry. The host plane uses four working units per panel
 * pixel. These bounds include the travel needed by all sensitivity profiles.
 * They are input policy, not physical stops measured on an OB300. */
#define DLL_OB300_MOUSE_REST_RADIUS 8612
#define DLL_OB300_MOUSE_ANGLE_SCALE 5157
#define DLL_OB300_MOUSE_UNITS_PER_PIXEL 4

#define DLL_OB300_MOUSE_PORT 0x238u
#define DLL_OB300_MOUSE_IRQ 12u
#define DLL_OB300_MOUSE_COUNTER_MASK 0xfffu
#define DLL_OB300_MOUSE_BUTTON_IRQ 0x10u
#define DLL_OB300_MOUSE_MOTION_IRQ 0x20u
#define DLL_OB300_MOUSE_LEFT_RELEASED 0x80u
#define DLL_OB300_MOUSE_RIGHT_RELEASED 0x40u

void dll_ob300_mouse_reset(dll_ob300_mouse *mouse)
{
    ibmpc_hardware_board_base_pic_irq_source_deassert(mouse->irq);
    *mouse = (dll_ob300_mouse){.irq = mouse->irq};
}

static lib_status dll_ob300_mouse_read(void *owner, lib_u16 port,
    lib_u64 tick, lib_u32 *value)
{
    dll_ob300_mouse *mouse = owner;

    (void)tick;
    switch (port - DLL_OB300_MOUSE_PORT) {
    case 0u: *value = mouse->x & 0xffu; break;
    case 1u: *value = (mouse->x & DLL_OB300_MOUSE_COUNTER_MASK) >> 8u; break;
    case 2u: *value = mouse->y & 0xffu; break;
    case 3u:
        *value = ((mouse->y & DLL_OB300_MOUSE_COUNTER_MASK) >> 8u) |
            ((mouse->buttons & LIB_MOUSE_BUTTON_LEFT) == 0u ? DLL_OB300_MOUSE_LEFT_RELEASED : 0u) |
            ((mouse->buttons & LIB_MOUSE_BUTTON_RIGHT) == 0u ? DLL_OB300_MOUSE_RIGHT_RELEASED : 0u);
        ibmpc_hardware_board_base_pic_irq_source_deassert(mouse->irq);
        break;
    default: return LIB_STATUS_UNSUPPORTED;
    }
    return LIB_STATUS_OK;
}

static lib_status dll_ob300_mouse_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    dll_ob300_mouse *mouse = owner;

    if (access_bytes != 1u) return LIB_STATUS_UNSUPPORTED;
    if (port == DLL_OB300_MOUSE_PORT) {
        mouse->sensing = value != 0u;
        ibmpc_hardware_board_base_pic_irq_source_deassert(mouse->irq);
    } else {
        mouse->control = (lib_u8)value & (DLL_OB300_MOUSE_BUTTON_IRQ | DLL_OB300_MOUSE_MOTION_IRQ);
        if (mouse->control == 0u) ibmpc_hardware_board_base_pic_irq_source_deassert(mouse->irq);
    }
    return LIB_STATUS_OK;
}

lib_status dll_ob300_mouse_install(dll_ob300_mouse *mouse,
    const ibmpc_hardware_board_base_profile_services *services)
{
    const x86_core_base_machine_port_route routes[] = {
        {DLL_OB300_MOUSE_PORT, dll_ob300_mouse_read, dll_ob300_mouse_write, mouse, LIB_FALSE, 0u},
        {DLL_OB300_MOUSE_PORT + 1u, dll_ob300_mouse_read, LIB_NULL, mouse, LIB_FALSE, 0u},
        {DLL_OB300_MOUSE_PORT + 2u, dll_ob300_mouse_read, LIB_NULL, mouse, LIB_FALSE, 0u},
        {DLL_OB300_MOUSE_PORT + 3u, dll_ob300_mouse_read, dll_ob300_mouse_write, mouse, LIB_FALSE, 0u}
    };
    const lib_status status = ibmpc_hardware_board_base_pic_irq_source_bind(&mouse->irq,
        services->pic_master, services->pic_slave, DLL_OB300_MOUSE_IRQ);

    if (status != LIB_STATUS_OK) return status;
    return x86_core_base_machine_install_port_routes(services->core, routes,
        sizeof(routes) / sizeof(routes[0]));
}

static lib_i16 dll_ob300_mouse_move(lib_i16 position, lib_i32 delta,
    lib_i16 low, lib_i16 high)
{
    const lib_i64 next = (lib_i64)position + delta;

    if (next < low) return low;
    if (next > high) return high;
    return (lib_i16)next;
}

static lib_i32 dll_ob300_mouse_samples(lib_i32 delta, lib_i32 limit)
{
    const lib_i32 distance = delta < 0 ? -delta : delta;

    return (distance + limit - 1) / limit;
}

lib_bool dll_ob300_mouse_receive(dll_ob300_mouse *mouse, lib_i32 dx, lib_i32 dy, lib_u32 buttons)
{
    const lib_u8 next_buttons = (lib_u8)(buttons & (LIB_MOUSE_BUTTON_LEFT | LIB_MOUSE_BUTTON_RIGHT));
    lib_u8 causes = next_buttons != mouse->buttons ? DLL_OB300_MOUSE_BUTTON_IRQ : 0u;

    mouse->arm_x = dll_ob300_mouse_move(mouse->arm_x, dx, -312, 328);
    mouse->arm_y = dll_ob300_mouse_move(mouse->arm_y, dy, -240, 263);

    /* Invert the small-angle projection. Extension counts run backwards. */
    const lib_i32 x = DLL_OB300_MOUSE_REST_RADIUS + mouse->arm_x * DLL_OB300_MOUSE_UNITS_PER_PIXEL;
    const lib_i32 y = mouse->arm_y * DLL_OB300_MOUSE_UNITS_PER_PIXEL;
    const lib_i32 radius = (lib_i32)(sqrt(x * x + y * y) + 0.5);
    const lib_i32 angle = (DLL_OB300_MOUSE_ANGLE_SCALE * y +
        (y < 0 ? -radius / 2 : radius / 2)) / radius;
    const lib_i32 radial = DLL_OB300_MOUSE_REST_RADIUS - radius - mouse->x;
    const lib_i32 angular = angle - mouse->y;

    /* Split coalesced strokes without throwing away the rest of the travel. */
    const lib_i32 radial_parts = dll_ob300_mouse_samples(radial, 320);
    const lib_i32 angular_parts = dll_ob300_mouse_samples(angular, 240);
    const lib_i32 parts = radial_parts > angular_parts ? radial_parts : angular_parts;

    if (parts != 0) {
        mouse->x += (lib_i16)(radial / parts);
        mouse->y += (lib_i16)(angular / parts);
        causes |= DLL_OB300_MOUSE_MOTION_IRQ;
    }
    mouse->buttons = next_buttons;
    if (mouse->sensing && (mouse->control & causes) != 0u)
        ibmpc_hardware_board_base_pic_irq_source_assert(mouse->irq);
    return parts > 1 ? LIB_TRUE : LIB_FALSE;
}
