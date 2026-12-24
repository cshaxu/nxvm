#include "lib/types/file_interface.h"
#include "port_assembly_fixture_interface.h"
lib_i32 main(void)
{
    if (nxvm_hardware_test_board_base_composition_port_assembly_dma_byte_lanes() ||
        nxvm_hardware_test_board_base_composition_port_assembly_port_b_time() ||
        nxvm_hardware_test_board_base_composition_port_assembly_create_failure() || nxvm_hardware_test_board_base_composition_port_assembly_pit_transaction() ||
        nxvm_hardware_test_board_base_composition_port_assembly_pic_transaction()) return 1;
    lib_i32 failed = 0;
    failed |= nxvm_hardware_test_board_base_composition_port_assembly_fdc_transaction(LIB_TRUE) ||
        nxvm_hardware_test_board_base_composition_port_assembly_fdc_transaction(LIB_FALSE) ||
        nxvm_hardware_test_board_base_composition_port_assembly_rtc_transaction() || nxvm_hardware_test_board_base_composition_port_assembly_rtc_collision();
    failed |= nxvm_hardware_test_board_base_composition_port_assembly_port_b_transaction(LIB_NULL);
    for (lib_u32 protocol = NXVM_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO;
        protocol <= NXVM_HARDWARE_BOARD_BASE_HDC_PROTOCOL_XEBEC_XT; ++protocol) {
        failed |= nxvm_hardware_test_board_base_composition_port_assembly_hdc_transaction((nxvm_hardware_board_base_hdc_protocol)protocol,
            LIB_TRUE, LIB_FALSE, LIB_FALSE) ||
            nxvm_hardware_test_board_base_composition_port_assembly_hdc_transaction((nxvm_hardware_board_base_hdc_protocol)protocol,
                LIB_FALSE, LIB_FALSE, LIB_FALSE);
    }
    failed |= nxvm_hardware_test_board_base_composition_port_assembly_hdc_transaction(NXVM_HARDWARE_BOARD_BASE_HDC_PROTOCOL_XEBEC_XT,
        LIB_FALSE, LIB_TRUE, LIB_FALSE);
    failed |= nxvm_hardware_test_board_base_composition_port_assembly_hdc_transaction(NXVM_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO,
        LIB_FALSE, LIB_FALSE, LIB_TRUE);
    if (failed) return 1;
    lib_c_printf("%s\n", "CORE-PORT-ROLLBACK:OK");
    return 0;
}
