#include "lib/types/file_interface.h"
#include "pic_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "cpu_pic_lifecycle_fixture.h"

lib_i32 main(void)
{
    ibmpc_hardware_board_base_config config = { .memory_bytes = 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK;
    if (failed || machine == LIB_NULL) return 1;
    failed |= x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_test_board_base_cpu_pic_binding_after_reset(machine);
    if (machine != LIB_NULL) {
        for (lib_u8 irq = 0u; irq < 16u; ++irq) {
            ibmpc_hardware_board_base_pic_irq_source *source = LIB_NULL;
            if (irq == 2u) continue;
            failed |= ibmpc_hardware_board_base_pic_irq_source_bind(&source,
                board->shared_pic_master, board->shared_pic_slave, irq) != LIB_STATUS_OK;
            ibmpc_hardware_board_base_pic_irq_source_assert(source);
            ibmpc_hardware_board_base_pic_irq_source_deassert(source);
        }
    }
    failed |= x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_test_board_base_cpu_pic_binding_after_reset(machine);
    failed |= machine == LIB_NULL || ibmpc_hardware_test_board_base_pic_read(board->shared_pic_master, 0x0au) != 0u ||
        ibmpc_hardware_test_board_base_pic_read(board->shared_pic_slave, 0x0au) != 0u;

    x86_core_base_machine_destroy(machine);
    if (failed != 0) return 1;
    lib_c_printf("CORE-CPU-PIC-LIFECYCLE:OK\n");
    return 0;
}
