#include "lib/types/memory_interface.h"
#include "nxvm-hardware/chips/hdc/hdc.h"

#define NXVM_HARDWARE_CHIPS_HDC_COMMAND_SEEK_MASK 0xf0u
#define NXVM_HARDWARE_CHIPS_HDC_COMMAND_SEEK_VALUE 0x70u
#define NXVM_HARDWARE_CHIPS_HDC_IBM_RESTORE_STEP_LIMIT 1023u
static void nxvm_hardware_chips_hdc_select_wd_step_rate(nxvm_hardware_chips_hdc_device *hdc,
    lib_u8 selector, lib_u16 pulse_limit)
{
    hdc->data.step_rate_selector = selector;
    hdc->data.step_pulse_limit = pulse_limit;
    hdc->data.step_rate_ticks = hdc->config.step_ticks[selector];
}

static void nxvm_hardware_chips_hdc_wd_command(nxvm_hardware_chips_hdc_device *hdc, lib_u8 command)
{
    lib_u16 cylinder;
    if (command == NXVM_HARDWARE_CHIPS_HDC_COMMAND_FORMAT_TRACK) {
        nxvm_hardware_chips_hdc_begin_format(hdc);
        return;
    }
    if (command == NXVM_HARDWARE_CHIPS_HDC_COMMAND_EXECUTE_DIAGNOSTICS) {
        nxvm_hardware_chips_hdc_select_wd_step_rate(hdc, 15u,
            NXVM_HARDWARE_CHIPS_HDC_IBM_RESTORE_STEP_LIMIT);
        hdc->data.error = NXVM_HARDWARE_CHIPS_HDC_ERROR_DIAGNOSTIC_OK;
        nxvm_hardware_chips_hdc_complete(hdc, LIB_TRUE);
        return;
    }
    if ((command & NXVM_HARDWARE_CHIPS_HDC_COMMAND_RECALIBRATE_MASK) ==
        NXVM_HARDWARE_CHIPS_HDC_COMMAND_RECALIBRATE_VALUE) {
        nxvm_hardware_chips_hdc_select_wd_step_rate(hdc, command & 0x0fu,
            NXVM_HARDWARE_CHIPS_HDC_IBM_RESTORE_STEP_LIMIT);
        hdc->data.cylinder_low = 0u;
        hdc->data.cylinder_high = 0u;
        nxvm_hardware_chips_hdc_complete(hdc, LIB_TRUE);
        return;
    }
    if ((command & NXVM_HARDWARE_CHIPS_HDC_COMMAND_SEEK_MASK) ==
        NXVM_HARDWARE_CHIPS_HDC_COMMAND_SEEK_VALUE) {
        nxvm_hardware_chips_hdc_select_wd_step_rate(hdc, command & 0x0fu, 0u);
        cylinder = (lib_u16)hdc->data.cylinder_low |
            ((lib_u16)hdc->data.cylinder_high << 8u);
        if (cylinder > 1023u) {
            nxvm_hardware_chips_hdc_fail(hdc, NXVM_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND);
        } else {
            nxvm_hardware_chips_hdc_complete(hdc, LIB_TRUE);
        }
        return;
    }
    nxvm_hardware_chips_hdc_fail(hdc, NXVM_HARDWARE_CHIPS_HDC_ERROR_ABORT);
}

const nxvm_hardware_chips_hdc_extension nxvm_hardware_chips_hdc_wd1003 = {
    .protocol = NXVM_HARDWARE_CHIPS_HDC_PROTOCOL_IBM_WD1003_ST506, .command = nxvm_hardware_chips_hdc_wd_command
};
