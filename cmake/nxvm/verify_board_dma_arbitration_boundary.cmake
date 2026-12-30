if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/machine_scheduler.c" core)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/scheduler.c" shared_scheduler)
string(APPEND core "\n${shared_scheduler}")
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/board_advance.c" board)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_board.c" creation)
foreach(forbidden "machine->dma_clock" "machine->board->dma_clock"
    "machine->shared_dma_primary"
    "machine->shared_dma_secondary" "machine->shared_dma_latch"
    "machine->board->shared_dma_primary" "machine->board->shared_dma_secondary"
    "machine->board->shared_dma_latch"
    "ibmpc_hardware_board_base_dma_has_pending_request(" "ibmpc_hardware_board_base_dma_advance_transaction(")
    string(FIND "${core}" "${forbidden}" position)
    if(NOT position LESS 0)
        message(FATAL_ERROR "Core scheduler directly owns board DMA: ${forbidden}")
    endif()
endforeach()
foreach(required "attachment.dma_ticks(machine->attachment.context, source_ticks)"
    "attachment.dma_request(machine->attachment.context)"
    "attachment.dma_advance(machine->attachment.context, dma_ticks)"
    "x86_core_base_machine_transaction_hold_request(" "x86_core_base_machine_transaction_hold_acknowledge("
    "x86_core_base_machine_transaction_hold_release("
    "x86_core_soft_cpu_execution_advance_prefetch_reservation(")
    string(FIND "${core}" "${required}" position)
    if(position LESS 0)
        message(FATAL_ERROR "Core DMA arbitration lacks ${required}")
    endif()
endforeach()
foreach(required "ibmpc_hardware_board_base_dma_ticks(" "ibmpc_hardware_board_base_dma_request("
    "ibmpc_hardware_board_base_dma_advance(" "x86_core_base_machine_clock_domain_advance(&board->dma_clock"
    "ibmpc_hardware_board_base_dma_has_pending_request(" "ibmpc_hardware_board_base_dma_advance_transaction(")
    string(FIND "${board}" "${required}" position)
    if(position LESS 0)
        message(FATAL_ERROR "Board DMA effect lacks ${required}")
    endif()
endforeach()
foreach(required ".dma_ticks = ibmpc_hardware_board_base_dma_ticks"
    ".dma_request = ibmpc_hardware_board_base_dma_request"
    ".dma_advance = ibmpc_hardware_board_base_dma_advance")
    string(FIND "${creation}" "${required}" position)
    if(position LESS 0)
        message(FATAL_ERROR "Board DMA provider not bound: ${required}")
    endif()
endforeach()
message("BOARD-DMA-ARBITRATION:OK")
