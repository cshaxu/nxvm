if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/cpu_bus.c" core)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/runtime.c" runtime)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-whp/machine.c" whp)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/board_advance.c" board)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_board.c" creation)
foreach(forbidden "machine->shared_pic_master" "machine->shared_pic_slave"
    "machine->board->shared_pic_master" "machine->board->shared_pic_slave"
    "ibmpc_hardware_board_base_pic_scan_interrupt(" "ibmpc_hardware_board_base_pic_get_interrupt(")
    string(FIND "${core}${runtime}${whp}" "${forbidden}" position)
    if(NOT position LESS 0)
        message(FATAL_ERROR "CPU bus directly owns board PIC: ${forbidden}")
    endif()
endforeach()
foreach(required ".interrupt_pending = x86_core_base_machine_cpu_bus_interrupt_pending"
    "attachment.interrupt_acknowledge(machine->attachment.context)"
    "X86_CORE_BASE_MACHINE_TRANSACTION_CPU_INTERRUPT_ACKNOWLEDGE"
    "x86_core_base_machine_transaction_commit(" "x86_core_base_machine_external_cycle_invalidate(&machine->transaction.external_cycle)")
    string(FIND "${core}" "${required}" position)
    if(position LESS 0)
        message(FATAL_ERROR "Core PIC/CPU locality lacks ${required}")
    endif()
endforeach()
foreach(required "ibmpc_hardware_board_base_pic_pending(" "ibmpc_hardware_board_base_pic_acknowledge("
    "ibmpc_hardware_board_base_pic_scan_interrupt(" "ibmpc_hardware_board_base_pic_get_interrupt(")
    string(FIND "${board}" "${required}" position)
    if(position LESS 0)
        message(FATAL_ERROR "Board PIC signal lacks ${required}")
    endif()
endforeach()
foreach(required ".interrupt_pending = ibmpc_hardware_board_base_pic_pending"
    ".interrupt_acknowledge = ibmpc_hardware_board_base_pic_acknowledge")
    string(FIND "${creation}" "${required}" position)
    if(position LESS 0)
        message(FATAL_ERROR "Board PIC provider not bound: ${required}")
    endif()
endforeach()
message("BOARD-PIC-CPU-LOCALITY:OK")
