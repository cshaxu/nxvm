#include "lib/types/memory_interface.h"
#include "nxvm-hardware/chips/hdc/hdc.h"

#define X86_HDC_COMMAND_SEEK_MASK 0xf0u
#define X86_HDC_COMMAND_SEEK_VALUE 0x70u
#define X86_HDC_IBM_RESTORE_STEP_LIMIT 1023u
static void x86_hdc_select_wd_step_rate(x86_hdc *hdc,
    lib_u8 selector, lib_u16 pulse_limit)
{
    hdc->data.step_rate_selector = selector;
    hdc->data.step_pulse_limit = pulse_limit;
    hdc->data.step_rate_ticks = hdc->config.step_ticks[selector];
}

static void wd_command(x86_hdc *hdc, lib_u8 command)
{
    lib_u16 cylinder;
    if (command == X86_HDC_COMMAND_FORMAT_TRACK) {
        x86_hdc_begin_format(hdc);
        return;
    }
    if (command == X86_HDC_COMMAND_EXECUTE_DIAGNOSTICS) {
        x86_hdc_select_wd_step_rate(hdc, 15u,
            X86_HDC_IBM_RESTORE_STEP_LIMIT);
        hdc->data.error = X86_HDC_ERROR_DIAGNOSTIC_OK;
        x86_hdc_complete(hdc, LIB_TRUE);
        return;
    }
    if ((command & X86_HDC_COMMAND_RECALIBRATE_MASK) ==
        X86_HDC_COMMAND_RECALIBRATE_VALUE) {
        x86_hdc_select_wd_step_rate(hdc, command & 0x0fu,
            X86_HDC_IBM_RESTORE_STEP_LIMIT);
        hdc->data.cylinder_low = 0u;
        hdc->data.cylinder_high = 0u;
        x86_hdc_complete(hdc, LIB_TRUE);
        return;
    }
    if ((command & X86_HDC_COMMAND_SEEK_MASK) ==
        X86_HDC_COMMAND_SEEK_VALUE) {
        x86_hdc_select_wd_step_rate(hdc, command & 0x0fu, 0u);
        cylinder = (lib_u16)hdc->data.cylinder_low |
            ((lib_u16)hdc->data.cylinder_high << 8u);
        if (cylinder > 1023u) {
            x86_hdc_fail(hdc, X86_HDC_ERROR_ID_NOT_FOUND);
        } else {
            x86_hdc_complete(hdc, LIB_TRUE);
        }
        return;
    }
    x86_hdc_fail(hdc, X86_HDC_ERROR_ABORT);
}

const x86_hdc_extension x86_hdc_wd1003 = {
    .protocol = X86_HDC_PROTOCOL_IBM_WD1003_ST506, .command = wd_command
};
