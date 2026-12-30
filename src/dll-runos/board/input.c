#include "input_interface.h"
#include "ibmpc-hardware/adapter/keyboard_mapper_interface.h"
#include "ibmpc-hardware/adapter/mouse_mapper_interface.h"

lib_status dll_runos_board_input(ibmpc_hardware_board_base_state *board, const kvm_types_input_event *event)
{
    if (event->type == KVM_TYPES_EVENT_KEY) {
        lib_u8 scan_set;
        lib_status status = ibmpc_hardware_board_base_keyboard_get_native_scan_set(board, &scan_set);
        if (status != LIB_STATUS_OK) return status;
        ibmpc_hardware_adapter_keyboard_sequence sequence;
        status = ibmpc_hardware_adapter_keyboard_map_kvm_event_for_scan_set(event, scan_set, &sequence);
        /* A host key outside this keyboard layout produces no guest bytes. */
        if (status == LIB_STATUS_UNSUPPORTED) return LIB_STATUS_OK;
        if (status != LIB_STATUS_OK || sequence.count == 0u) return status;
        return ibmpc_hardware_board_base_keyboard_receive_native_bytes(board, sequence.bytes, sequence.count);
    }
    if (event->type == KVM_TYPES_EVENT_MOUSE && event->data.mouse.relative) {
        ibmpc_hardware_adapter_mouse_report report;
        lib_status status = ibmpc_hardware_adapter_mouse_map_host_relative(
            event->data.mouse.delta_x, event->data.mouse.delta_y,
            (lib_u8)event->data.mouse.buttons, &report);
        if (status != LIB_STATUS_OK) return status;
        /* The executor owns a live AT board here. With AUX or PS/2 reporting
         * disabled, host motion has no guest packet to deliver. */
        status = ibmpc_hardware_board_base_mouse_receive_relative(board, report.delta_x, report.delta_y,
            report.buttons);
        return status == LIB_STATUS_INVALID_STATE ? LIB_STATUS_OK : status;
    }
    return LIB_STATUS_UNSUPPORTED;
}
