#include "ibmpc-hardware/adapter/mouse_mapper_interface.h"

lib_i32 main(void)
{
    static const struct {
        lib_i32 x;
        lib_i32 y;
        lib_u8 buttons;
        lib_i16 expected_x;
        lib_i16 expected_y;
        lib_u8 expected_buttons;
    } cases[] = {
        {0, 0, 0u, 0, 0, 0u}, {7, 8, 0xffu, 7, -8, 7u},
        {-7, -8, 2u, -7, 8, 2u},
        {LIB_INT16_MIN, LIB_INT16_MIN, 0u, LIB_INT16_MIN, LIB_INT16_MAX, 0u},
        {32768, -32769, 1u, LIB_INT16_MAX, LIB_INT16_MAX, 1u},
        {-32769, 32768, 4u, LIB_INT16_MIN, -LIB_INT16_MAX, 4u},
        {LIB_INT32_MIN, LIB_INT32_MAX, 3u, LIB_INT16_MIN, -LIB_INT16_MAX, 3u},
        {LIB_INT32_MAX, LIB_INT32_MIN, 5u, LIB_INT16_MAX, LIB_INT16_MAX, 5u}
    };
    ibmpc_hardware_adapter_mouse_report report;

    if (ibmpc_hardware_adapter_mouse_map_host_relative(0, 0, 0u, LIB_NULL) !=
        LIB_STATUS_INVALID_ARGUMENT) return 1;
    for (lib_size index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        if (ibmpc_hardware_adapter_mouse_map_host_relative(cases[index].x,
                cases[index].y, cases[index].buttons, &report) != LIB_STATUS_OK ||
            report.delta_x != cases[index].expected_x ||
            report.delta_y != cases[index].expected_y ||
            report.buttons != cases[index].expected_buttons) return 1;
    }
    return 0;
}
