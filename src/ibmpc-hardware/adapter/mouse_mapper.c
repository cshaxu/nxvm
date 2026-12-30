#include "lib/types/scalar_interface.h"

#include "ibmpc-hardware/adapter/mouse_mapper_interface.h"

static lib_i16 ibmpc_hardware_adapter_mouse_motion(lib_i32 delta)
{
    if (delta < LIB_INT16_MIN) return LIB_INT16_MIN;
    if (delta > LIB_INT16_MAX) return LIB_INT16_MAX;
    return (lib_i16)delta;
}

lib_status ibmpc_hardware_adapter_mouse_map_host_relative(lib_i32 host_delta_x,
    lib_i32 host_delta_y, lib_u8 host_buttons,
    ibmpc_hardware_adapter_mouse_report *out_report)
{
    if (out_report == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    const lib_i16 y = ibmpc_hardware_adapter_mouse_motion(host_delta_y);
    out_report->delta_x = ibmpc_hardware_adapter_mouse_motion(host_delta_x);
    /* Win32 and the retained host coordinate convention grow downward; PS/2
     * relative Y grows upward. LIB_INT16_MIN is clamped deterministically. */
    out_report->delta_y = y == LIB_INT16_MIN ? LIB_INT16_MAX :
        (lib_i16)-y;
    out_report->buttons = host_buttons & 0x07u;
    return LIB_STATUS_OK;
}
