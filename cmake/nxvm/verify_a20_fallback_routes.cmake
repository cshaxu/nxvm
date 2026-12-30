if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-at/kbc.c" kbc)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-at/kbc.h" kbc_header)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_board.c" board)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/machine.c" machine)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/configuration.c" configuration)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/memory_routes.c" routes)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/machine_routes.c" machine_routes)
set(core "${machine_routes}\n${routes}")

foreach(forbidden "flagA20" "t_ram" "connect.memory")
    string(FIND "${kbc}${kbc_header}" "${forbidden}" position)
    if(NOT position LESS 0)
        message(FATAL_ERROR "KBC still borrows raw memory: ${forbidden}")
    endif()
endforeach()

foreach(forbidden "flagA20" "x86_core_machine_memory_register_fallback_device_provider(")
    string(FIND "${board}" "${forbidden}" position)
    if(NOT position LESS 0)
        message(FATAL_ERROR "Board still bypasses Core memory route: ${forbidden}")
    endif()
endforeach()

foreach(required "x86_core_base_machine_signal_address_clear_mask(board->core"
    "x86_core_base_machine_observe_address_clear_mask(board->core"
    "ibmpc_hardware_board_base_apply_a20(board)"
    "*out_value = board->system_control"
    "ibmpc_hardware_board_base_kbc_signal_a20"
    "X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_FALLBACK"
    "x86_core_base_machine_install_memory_device_routes(board->core, &route, 1u")
    string(FIND "${board}" "${required}" position)
    if(position LESS 0)
        message(FATAL_ERROR "Board A20/fallback route is missing ${required}")
    endif()
endforeach()

string(REGEX MATCHALL "x86_core_base_machine_signal_address_clear_mask\\("
    a20_publications "${board}")
list(LENGTH a20_publications a20_publication_count)
if(NOT a20_publication_count EQUAL 1)
    message(FATAL_ERROR "Board A20 must have one effective-mask publication owner")
endif()

foreach(required "attachment->connect.set_a20"
    "x86_core_base_machine_signal_address_clear_mask(machine, clear_mask)"
    ".fallback = route->mode == X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_FALLBACK"
    "x86_core_base_machine_memory_register_device_route(memory, &routes[index], owner)")
    string(FIND "${kbc}${machine}${core}" "${required}" position)
    if(position LESS 0)
        message(FATAL_ERROR "Core A20/fallback operation is missing ${required}")
    endif()
endforeach()

file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/memory.c" memory)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/memory_interface.h" memory_contract)
if("${memory}${memory_contract}${configuration}${machine}${core}" MATCHES
   "flagA20|a20_wrap_policy|CORE_MACHINE_(BOARD_)?A20_WRAP_|VRAM_BIT_A20")
    message(FATAL_ERROR "Neutral address decoder retains PC A20 policy")
endif()
string(FIND "${configuration}" "config->address_decode.first <= config->address_decode.last" position)
if(position LESS 0)
    message(FATAL_ERROR "Base configuration must validate the neutral decode range")
endif()
foreach(required "config->address_decode, x86_core_soft_machine_cpu_bus_snoop_write"
    "ram->data.address_clear_mask = decode.reset_clear_mask")
    string(FIND "${machine}${memory}" "${required}" position)
    if(position LESS 0)
        message(FATAL_ERROR "Neutral address decoder lacks validation/publication: ${required}")
    endif()
endforeach()
message("A20-FALLBACK-ROUTES:OK")
