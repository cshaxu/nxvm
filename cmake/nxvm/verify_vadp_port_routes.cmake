if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/vadp.c" source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/vadp.h" header)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/CMakeLists.txt" targets)
file(READ "${PROJECT_SOURCE_DIR}/cmake/nxvm/NxvmProduct.cmake" app_targets)

foreach(required "ibmpc_hardware_board_base_append_ports(routes, 0u, ibmpc_hardware_board_base_cga_ports"
    "ibmpc_hardware_board_base_append_ports(routes, route_count, ibmpc_hardware_board_base_generic_ports"
    "route_count = ibmpc_hardware_board_base_append_ports(routes, route_count, ibmpc_hardware_board_base_vga_ports"
    "x86_core_base_machine_install_port_routes(machine, routes"
    "x86_core_base_machine_install_port_routes(adapter->machine, routes, route_count)"
    "x86_core_base_machine_remove_port_routes(adapter->machine, adapter)")
    string(FIND "${source}" "${required}" position)
    if(position LESS 0)
        message(FATAL_ERROR "VADP Core-owned route boundary is missing ${required}")
    endif()
endforeach()

foreach(forbidden "t_port" "core_machine_port_add_"
    "x86_core_machine_port_registration_begin" "x86_core_machine_port_rollback_registration"
    "x86_core_machine_port_unregister_owner" "adapter->port")
    string(FIND "${source}${header}" "${forbidden}" position)
    if(NOT position LESS 0)
        message(FATAL_ERROR "VADP retains raw port access: ${forbidden}")
    endif()
endforeach()

if(NOT targets MATCHES "board-base/fdc\\.c board-base/hdc\\.c board-base/vadp\\.c" OR
    NOT targets MATCHES "add_library\\(ibmpc-hardware-board-base STATIC" OR
    app_targets MATCHES "src/dll-[^/]+/.*/vadp\\.c")
    message(FATAL_ERROR "VADP must be built once by the Shared board source list, not App")
endif()

message("VADP-PORT-ROUTES:OK")
