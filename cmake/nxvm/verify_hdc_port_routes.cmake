if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_board.c" board_source)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/port_interface.c" port_source)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/machine.h" machine_header)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_board_state.h" board_header)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/machine_scheduler.c" scheduler_source)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/scheduler.c" shared_scheduler)
string(APPEND scheduler_source "\n${shared_scheduler}")
if(machine_header MATCHES "ibmpc_hardware_board_base_hdc[ \t]+\\*?[ \t]*hdc;" OR
    NOT board_header MATCHES "ibmpc_hardware_board_base_hdc[ \t]+\\*hdc;" OR
    scheduler_source MATCHES "board->hdc|core_machine_hdc_")
    message(FATAL_ERROR "HDC controller must have one board owner")
endif()
string(FIND "${board_source}" "lib_status ibmpc_hardware_board_base_configure_hdc(" first)
if(first LESS 0)
    message(FATAL_ERROR "HDC construction is missing")
endif()
string(SUBSTRING "${board_source}" ${first} -1 construction)
foreach(required "ibmpc_hardware_board_base_hdc_port_addresses(" "x86_core_base_machine_install_port_routes("
    "provider->write, board->hdc, LIB_FALSE, 0u" "ibmpc_hardware_board_base_dma_bind_channel("
    "x86_core_base_machine_remove_port_routes(board->core, board->hdc)"
    "ibmpc_hardware_board_base_hdc_clear_configuration(board->hdc)")
    string(FIND "${construction}" "${required}" position)
    if(position LESS 0)
        message(FATAL_ERROR "HDC atomic route boundary is missing ${required}")
    endif()
endforeach()
foreach(forbidden "executor_port" "x86_core_machine_port_registration_begin"
    "x86_core_machine_port_rollback_registration" "x86_core_machine_port_add_read_provider"
    "x86_core_machine_port_add_write_provider" "x86_core_machine_port_add_read_wired_or_provider"
    "core_machine_controller_ports_are_available")
    string(FIND "${construction}" "${forbidden}" position)
    if(NOT position LESS 0)
        message(FATAL_ERROR "HDC retains raw port registration: ${forbidden}")
    endif()
endforeach()
string(FIND "${port_source}" "x86_core_base_machine_port_map_remove(machine->executor_port, owner);" position)
if(position LESS 0)
    message(FATAL_ERROR "Core owner-scoped route removal is missing")
endif()

message("HDC-PORT-ROUTES:OK")
