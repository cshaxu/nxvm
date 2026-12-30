if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/machine_scheduler.c" core)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/scheduler.c" shared_scheduler)
string(APPEND core "\n${shared_scheduler}")
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_board.c" board)
foreach(required "x86_core_base_machine_transaction_hold_request("
    "x86_core_base_machine_transaction_hold_acknowledge(" "x86_core_base_machine_transaction_begin("
    "x86_core_base_machine_transaction_commit(" "x86_core_base_machine_transaction_hold_release("
    "machine->attachment.refresh_request(machine->attachment.context,"
    "machine->attachment.refresh_complete(machine->attachment.context)")
    string(FIND "${core}" "${required}" position)
    if(position LESS 0)
        message(FATAL_ERROR "Core refresh transaction lacks ${required}")
    endif()
endforeach()
foreach(required "ibmpc_hardware_board_base_refresh_request(" "ibmpc_hardware_board_base_refresh_complete("
    "board->profile_binding.refresh_request(board->profile_binding.context, out_address)"
    "board->profile_binding.refresh_complete(board->profile_binding.context)")
    string(FIND "${board}" "${required}" position)
    if(position LESS 0)
        message(FATAL_ERROR "Board refresh completion lacks ${required}")
    endif()
endforeach()
foreach(binding "ibmpc_hardware_board_base_refresh_request" "ibmpc_hardware_board_base_refresh_complete")
    string(FIND "${board}" "${binding}" position)
    if(position LESS 0)
        message(FATAL_ERROR "Board refresh provider not bound: ${binding}")
    endif()
endforeach()
message("BOARD-REFRESH-REQUEST:OK")
