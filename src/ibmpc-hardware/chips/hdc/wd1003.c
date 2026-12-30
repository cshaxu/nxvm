#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/chips/hdc/hdc.h"

#define IBMPC_HARDWARE_CHIPS_HDC_COMMAND_SEEK_MASK 0xf0u
#define IBMPC_HARDWARE_CHIPS_HDC_COMMAND_SEEK_VALUE 0x70u
#define IBMPC_HARDWARE_CHIPS_HDC_IBM_RESTORE_STEP_LIMIT 1023u
static void ibmpc_hardware_chips_hdc_select_wd_step_rate(ibmpc_hardware_chips_hdc_device *hdc,
    lib_u8 selector, lib_u16 pulse_limit)
{
    hdc->data.step_rate_selector = selector;
    hdc->data.step_pulse_limit = pulse_limit;
    hdc->data.step_rate_ticks = hdc->config.step_ticks[selector];
}

static void ibmpc_hardware_chips_hdc_wd_command(ibmpc_hardware_chips_hdc_device *hdc, lib_u8 command)
{
    lib_u16 cylinder;
    if (command == IBMPC_HARDWARE_CHIPS_HDC_COMMAND_FORMAT_TRACK) {
        ibmpc_hardware_chips_hdc_begin_format(hdc);
        return;
    }
    if (command == IBMPC_HARDWARE_CHIPS_HDC_COMMAND_EXECUTE_DIAGNOSTICS) {
        ibmpc_hardware_chips_hdc_select_wd_step_rate(hdc, 15u,
            IBMPC_HARDWARE_CHIPS_HDC_IBM_RESTORE_STEP_LIMIT);
        hdc->data.error = IBMPC_HARDWARE_CHIPS_HDC_ERROR_DIAGNOSTIC_OK;
        ibmpc_hardware_chips_hdc_complete(hdc, LIB_TRUE);
        return;
    }
    if ((command & IBMPC_HARDWARE_CHIPS_HDC_COMMAND_RECALIBRATE_MASK) ==
        IBMPC_HARDWARE_CHIPS_HDC_COMMAND_RECALIBRATE_VALUE) {
        ibmpc_hardware_chips_hdc_select_wd_step_rate(hdc, command & 0x0fu,
            IBMPC_HARDWARE_CHIPS_HDC_IBM_RESTORE_STEP_LIMIT);
        hdc->data.cylinder_low = 0u;
        hdc->data.cylinder_high = 0u;
        ibmpc_hardware_chips_hdc_complete(hdc, LIB_TRUE);
        return;
    }
    if ((command & IBMPC_HARDWARE_CHIPS_HDC_COMMAND_SEEK_MASK) ==
        IBMPC_HARDWARE_CHIPS_HDC_COMMAND_SEEK_VALUE) {
        ibmpc_hardware_chips_hdc_select_wd_step_rate(hdc, command & 0x0fu, 0u);
        cylinder = (lib_u16)hdc->data.cylinder_low |
            ((lib_u16)hdc->data.cylinder_high << 8u);
        if (cylinder > 1023u) {
            ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND);
        } else {
            ibmpc_hardware_chips_hdc_complete(hdc, LIB_TRUE);
        }
        return;
    }
    ibmpc_hardware_chips_hdc_fail(hdc, IBMPC_HARDWARE_CHIPS_HDC_ERROR_ABORT);
}

const ibmpc_hardware_chips_hdc_extension ibmpc_hardware_chips_hdc_wd1003 = {
    .protocol = IBMPC_HARDWARE_CHIPS_HDC_PROTOCOL_IBM_WD1003_ST506, .command = ibmpc_hardware_chips_hdc_wd_command
};
