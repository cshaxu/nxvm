if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(GLOB_RECURSE consumers "${PROJECT_SOURCE_DIR}/src/app-*/*.[ch]"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/*.[ch]" "${PROJECT_SOURCE_DIR}/src/ibmpc-product/*.[ch]")
foreach(source IN LISTS consumers)
    file(READ "${source}" consumer)
    if(consumer MATCHES "x86-core-base/machine/(runtime|transaction)(_interface)?[.]h")
        message(FATAL_ERROR "Backend route access outside Core: ${source}")
    endif()
endforeach()

# The entire former App device root is retired, not just selected providers.
file(GLOB_RECURSE retired_devices "${PROJECT_SOURCE_DIR}/src/app-default/devices/*")
if(retired_devices)
    message(FATAL_ERROR "Shared IBM-PC provider has a duplicate App path: ${retired_devices}")
endif()
file(READ "${PROJECT_SOURCE_DIR}/cmake/nxvm/NxvmProduct.cmake" product_build)
if(product_build MATCHES "src/app-default/devices/")
    message(FATAL_ERROR "App build restores a Shared provider implementation")
endif()

set(machine_source "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_board.c")
set(machine_lifecycle_source "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/machine.c")
set(machine_plan_source "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_plan.c")
set(profile_plan_source "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/pc_at_preparation.c")
set(composition_source "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/machine.c")
set(fixture "${PROJECT_SOURCE_DIR}/test/ibmpc-hardware/board-base/board_controller_authority_smoke.c")
foreach(source IN ITEMS "${machine_source}" "${machine_lifecycle_source}" "${machine_plan_source}" "${profile_plan_source}" "${composition_source}" "${fixture}")
    if(NOT EXISTS "${source}")
        message(FATAL_ERROR "authority source missing: ${source}")
    endif()
endforeach()

file(READ "${machine_source}" machine_board_text)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/machine_interface.h" neutral_contract)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_board_interface.h" board_contract)
foreach(forbidden IN ITEMS "machine_board_interface.h" "controller_interface.h"
    "plan_topology_interface.h" "fdc_config_interface.h" "hdc_config_interface.h"
    "display_interface.h" "pic_bus_interface.h" "fdc_observation_interface.h"
    "ibmpc_hardware_board_base_config" "ibmpc_hardware_board_base_clock_plan" "ibmpc_hardware_board_base_plan_topology"
    "ibmpc_hardware_board_base_keyboard_topology" "ibmpc_hardware_board_base_display_config")
    if(forbidden MATCHES "^ibmpc_hardware_board_base_")
        string(REGEX MATCH "(^|[^A-Za-z0-9_])${forbidden}([^A-Za-z0-9_]|$)"
            forbidden_match "${neutral_contract}")
    else()
        string(FIND "${neutral_contract}" "${forbidden}" position)
        set(forbidden_match "")
        if(NOT position EQUAL -1)
            set(forbidden_match "${forbidden}")
        endif()
    endif()
    if(NOT forbidden_match STREQUAL "")
        message(FATAL_ERROR "Neutral public contract retains board dependency: ${forbidden}")
    endif()
endforeach()
foreach(required IN ITEMS "machine_interface.h" "ibmpc_hardware_board_base_config"
    "ibmpc_hardware_board_base_clock_plan" "ibmpc_hardware_board_base_plan_topology"
    "ibmpc_hardware_board_base_create(" "ibmpc_hardware_board_base_plan_create("
    "ibmpc_hardware_board_base_configure_display(" "ibmpc_hardware_board_base_configure_dma(")
    string(FIND "${board_contract}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Board public contract lacks migrated declaration: ${required}")
    endif()
endforeach()
set(runtime_source "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/runtime.c")
file(READ "${machine_lifecycle_source}" machine_lifecycle_text)
file(READ "${runtime_source}" runtime_text)
string(APPEND machine_lifecycle_text "\n${runtime_text}")
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/xt_binding_interface.h" xt_header)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/xt_binding.c" xt_source)
string(APPEND board_contract "\n${xt_header}")
string(APPEND machine_board_text "\n${xt_source}")
foreach(operation IN ITEMS keyboard_get_native_scan_set keyboard_receive_native_byte
    keyboard_receive_native_bytes set_xt_ppi_fault_input mouse_receive_relative)
    foreach(contract IN ITEMS board_contract machine_board_text)
        if(NOT "${${contract}}" MATCHES
            "ibmpc_hardware_board_base_${operation}\\((const )?ibmpc_hardware_board_base_state \\*board,")
            message(FATAL_ERROR "Board input operation lacks its actual board receiver: ${operation}")
        endif()
    endforeach()
endforeach()
string(FIND "${machine_board_text}" "lib_status ibmpc_hardware_board_base_keyboard_receive_native_byte(" input_begin)
string(FIND "${machine_board_text}"
    "static lib_u32 ibmpc_hardware_board_base_reset_rom_alias(x86_core_base_cpu_profile profile)\n{" input_end)
if(input_begin LESS 0 OR input_end LESS input_begin)
    message(FATAL_ERROR "Board input operation boundaries are missing or reversed")
endif()
math(EXPR input_length "${input_end} - ${input_begin}")
string(SUBSTRING "${machine_board_text}" ${input_begin} ${input_length} input_operations)
string(FIND "${xt_source}" "lib_status ibmpc_hardware_board_base_set_xt_ppi_fault_input(" xt_begin)
string(SUBSTRING "${xt_source}" ${xt_begin} -1 xt_input)
string(APPEND input_operations "\n${xt_input}")
if(input_operations MATCHES "->board" OR input_operations MATCHES "x86_core_base_machine_context \\*machine")
    message(FATAL_ERROR "Board input operations borrow the private Core board association")
endif()
string(FIND "${neutral_contract}"
    "lib_i32 x86_core_base_machine_mutable_operation_is_allowed(const x86_core_base_machine_context *machine);" input_guard)
if(input_guard EQUAL -1 OR NOT input_operations MATCHES
   "keyboard_receive_native_byte\\([^{}]+\\)[ \t\r\n]*\\{[ \t\r\n]*return ibmpc_hardware_board_base_keyboard_receive_native_bytes\\(board, &native_byte, 1u\\);[ \t\r\n]*\\}")
    message(FATAL_ERROR "Single byte must use the checked Board keyboard batch route")
endif()
foreach(operation IN ITEMS keyboard_receive_native_bytes set_xt_ppi_fault_input mouse_receive_relative)
    if(NOT input_operations MATCHES
       "lib_status ibmpc_hardware_board_base_${operation}\\([^{}]+\\)[ \t\r\n]*\\{[^{}]*!x86_core_base_machine_mutable_operation_is_allowed\\(board->core\\)")
        message(FATAL_ERROR "Board mutation bypasses Core guard: ${operation}")
    endif()
endforeach()
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/machine_scheduler.c" scheduler_text)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/scheduler.c" shared_scheduler)
string(APPEND scheduler_text "\n${shared_scheduler}")
foreach(signal IN ITEMS cpu dma)
    set(definition "lib_status x86_core_base_machine_set_${signal}_bus_ready(")
    string(FIND "${machine_board_text}" "${definition}" board_ready)
    string(FIND "${scheduler_text}" "${definition}" core_ready)
    if(NOT board_ready EQUAL -1 OR core_ready EQUAL -1)
        message(FATAL_ERROR "Bus READY operation must belong to the neutral scheduler: ${signal}")
    endif()
endforeach()
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/runtime.c" firmware_text)
string(FIND "${machine_board_text}" "lib_status x86_core_base_machine_bind_firmware_provider(" board_bind)
string(FIND "${firmware_text}" "lib_status x86_core_base_machine_bind_firmware_provider(" core_bind)
if(NOT board_bind EQUAL -1 OR core_bind EQUAL -1)
    message(FATAL_ERROR "Firmware publication transaction must belong only to Core")
endif()
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/firmware_bus.c" firmware_bus)
foreach(required IN ITEMS "x86_core_base_machine_firmware_bind(&machine->firmware_binding"
    "machine->attachment.firmware, machine->attachment.context")
    string(FIND "${firmware_text}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Firmware transaction lacks completion/rollback: ${required}")
    endif()
endforeach()
foreach(required IN ITEMS "status = complete(completion_owner)"
    "x86_core_base_machine_memory_map_rollback_rom(bus->memory, boundary)")
    string(FIND "${firmware_bus}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Shared firmware transaction lacks completion/rollback: ${required}")
    endif()
endforeach()
foreach(source IN ITEMS "${machine_source}" "${machine_plan_source}")
    file(READ "${source}" memory_construction_text)
    if(memory_construction_text MATCHES "core_machine_memory_(register_mapping|enable_parity|release_parity)[ \t\r\n]*\\(" OR
       memory_construction_text MATCHES "executor_(memory|port)")
        message(FATAL_ERROR "Board construction/reset must not borrow Core memory or port state: ${source}")
    endif()
endforeach()
file(GLOB_RECURSE nxvm_signal_sources "${PROJECT_SOURCE_DIR}/src/app-default/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-5170/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-5160/*.c"
    "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/*.c"
    "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/*.c"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/*.c"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-at/*.c"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-xt/*.c")
foreach(source IN LISTS nxvm_signal_sources)
    file(READ "${source}" source_text)
    if(source MATCHES "/src/(app-(default|5160|5170)|ibmpc-hardware/board-(base|at|xt))/" AND
       source_text MATCHES "#[ \t]*include[ \t]*[<\"]x86-core-soft/machine/(machine|memory|port|transaction|timeline)\\.h[>\"]")
        message(FATAL_ERROR "Board source imports private Core layout: ${source}")
    endif()
    if(source MATCHES "/board-base/(board[^/]*|machine_board[^/]*|machine_plan|machine_display)\\.c$" AND
       source_text MATCHES "->[ \t]*elapsed_ticks")
        message(FATAL_ERROR "Board must receive copied Core time: ${source}")
    endif()
    if(NOT source MATCHES "/x86-core-soft/machine/port\\.c$" AND
       source_text MATCHES "x86_core_(base_)?machine_port_read[ \t\r\n]*\\(")
        message(FATAL_ERROR "Production port reads require explicit Core time: ${source}")
    endif()
    if(source STREQUAL machine_lifecycle_source)
        continue()
    endif()
    if(source MATCHES "/board-base/(board[^/]*|machine_board[^/]*|machine_plan|machine_display)\\.c$" AND
       source_text MATCHES "(machine|mutable_machine)->(lifecycle|transaction_contract|cpu_cycle_bus_ready|dma_cycle_bus_ready)")
        message(FATAL_ERROR "Board borrows private Core lifecycle or READY state: ${source}")
    endif()
    if(NOT source MATCHES "/ibmpc-hardware/board-base/(machine_plan|board_deadline)\\.c$" AND
       source_text MATCHES "->[ \t]*(timing_declarations|timing_declarations_copied)")
        message(FATAL_ERROR "PC qualification state outside Board-Base ownership: ${source}")
    endif()
    if(NOT source MATCHES "/x86-core-base/machine/(runtime|machine_routes)\\.c$")
        foreach(forbidden IN ITEMS "machine->immutable_rom" "machine->firmware_provider"
            "machine->firmware_binding" "machine->firmware_operation_active"
            "x86_core_base_machine_memory_map_rollback_rom(machine->executor_memory")
            string(FIND "${source_text}" "${forbidden}" position)
            if(NOT position EQUAL -1)
                message(FATAL_ERROR "Private Core firmware/ROM state outside its owner: ${source}: ${forbidden}")
            endif()
        endforeach()
    endif()
    if(source_text MATCHES "core_machine_port_(registration_begin|registration_status|rollback_registration)[ \t\r\n]*\\(" AND
       NOT source MATCHES "/x86-core-soft/machine/port(_interface)?\\.c$")
        message(FATAL_ERROR "Port registry construction must stay in its Core owner: ${source}")
    endif()
    if(source_text MATCHES "core_machine_cpu_(request_nmi|execution_request_reset)[ \t\r\n]*\\(")
        message(FATAL_ERROR "CPU signals must use the opaque Core boundary: ${source}")
    endif()
    if(source_text MATCHES "core_machine_memory_(register_mapping|enable_parity|release_parity)[ \t\r\n]*\\(" AND
       NOT source MATCHES "/x86-core-base/machine/memory(_routes)?\\.c$")
        message(FATAL_ERROR "RAM construction must stay in its Core owner: ${source}")
    endif()
endforeach()
foreach(forbidden IN ITEMS "const ibmpc_hardware_board_base_config *"
    "config->clock_plan" "core_machine_create_internal("
    "ibmpc_hardware_board_base_attach_machine(machine, config)" "machine_board_state.h"
    "ibmpc_hardware_board_base_reset_devices(" "ibmpc_hardware_board_base_reset_clocks("
    "ibmpc_hardware_board_base_refresh_nmi(" "ibmpc_hardware_board_base_finalize_devices(")
    string(FIND "${machine_lifecycle_text}" "${forbidden}" position)
    if(NOT position EQUAL -1)
        message(FATAL_ERROR "Neutral constructor retains board input: ${forbidden}")
    endif()
endforeach()
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/runtime_interface.h" private_header)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/attachment_interface.h" attachment_contract)
file(GLOB neutral_policy_sources "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/*.[ch]"
    "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/*.[ch]")
foreach(source IN LISTS neutral_policy_sources)
    file(READ "${source}" neutral_policy_text)
    if(neutral_policy_text MATCHES "timing_declarations|timing_qualified|ibmpc_hardware_board_base_timing_|IBMPC_HARDWARE_BOARD_BASE_(TIMING_CAPABILITY|(DEFAULT|MINIMUM|MAXIMUM)_MEMORY_BYTES|TRACE_(PIT|PIC|RTC|KBC|VADP|FDC|HDC)_)|core_machine_board_timing_|CORE_MACHINE_(BOARD_)?TIMING_CAPABILITY|CORE_MACHINE_(BOARD_)?(DEFAULT|MINIMUM|MAXIMUM)_MEMORY_BYTES|CORE_MACHINE_(BOARD_)?TRACE_(PIT|PIC|RTC|KBC|VADP|FDC|HDC)_")
        message(FATAL_ERROR "Neutral executor retains PC qualification/default/trace policy: ${source}")
    endif()
endforeach()
string(FIND "${private_header}" "x86_core_base_machine_attachment attachment;" attachment_state)
if(attachment_state EQUAL -1)
    message(FATAL_ERROR "Core must own one copied attachment binding")
endif()
foreach(forbidden IN ITEMS "machine.h" "machine_board" "ibmpc_hardware_board_base_state")
    string(FIND "${attachment_contract}" "${forbidden}" private_dependency)
    if(NOT private_dependency EQUAL -1)
        message(FATAL_ERROR "Attachment public contract borrows private board/Core layout: ${forbidden}")
    endif()
endforeach()
foreach(callback IN ITEMS deadline refresh_request refresh_complete dma_ticks
    dma_request dma_advance interrupt_pending interrupt_acknowledge
    shutdown_reset before_internal_advance after_internal_advance reset_devices reset_clocks refresh_nmi
    finalize_devices firmware)
    string(FIND "${attachment_contract}" " ${callback};" declaration)
    string(FIND "${machine_board_text}" ".${callback} = ibmpc_hardware_board_base_" publication)
    if(declaration EQUAL -1 OR publication EQUAL -1)
        message(FATAL_ERROR "Attachment callback class is incomplete: ${callback}")
    endif()
endforeach()
foreach(required IN ITEMS "machine->attachment = *attachment;"
    "machine->attachment.context != LIB_NULL"
    "attachment->context == LIB_NULL" "attachment->finalize_devices == LIB_NULL")
    string(FIND "${machine_lifecycle_text}" "${required}" binding_guard)
    if(binding_guard EQUAL -1)
        message(FATAL_ERROR "Copied attachment publication lacks guard/commit: ${required}")
    endif()
endforeach()
foreach(required IN ITEMS ".context = board" "board->core = machine;")
    string(FIND "${machine_board_text}" "${required}" board_context)
    if(board_context EQUAL -1)
        message(FATAL_ERROR "Attachment must bind its own board allocation: ${required}")
    endif()
endforeach()
foreach(source IN ITEMS board_advance board_deadline)
    file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/${source}.c" callback_text)
    if(callback_text MATCHES "machine->|board->core->|x86_core_base_machine_context \\*machine = owner")
        message(FATAL_ERROR "Board callbacks borrow the Core layout: ${source}")
    endif()
endforeach()
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/board_advance.c" board_advance_text)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/board_deadline.c" board_deadline_text)
set(board_callbacks "${machine_board_text}${board_advance_text}${board_deadline_text}")
foreach(callback IN ITEMS deadline_observe refresh_request refresh_complete dma_ticks
    dma_request dma_advance before_internal_advance after_internal_advance pic_pending pic_acknowledge
    shutdown_resets reset_devices reset_clocks
    refresh_nmi finalize_devices register_reset_rom_alias)
    if(NOT board_callbacks MATCHES
       "ibmpc_hardware_board_base_${callback}\\(void \\*owner[^;{]*\\{[ \t\r\n]*(const )?ibmpc_hardware_board_base_state \\*board = owner;")
        message(FATAL_ERROR "Attachment callback does not receive board state: ${callback}")
    endif()
endforeach()
foreach(source IN LISTS nxvm_signal_sources)
    file(READ "${source}" attachment_source)
    if(attachment_source MATCHES "->board_([a-z_]+_provider|owner)")
        message(FATAL_ERROR "Old private attachment slot survives: ${source}")
    endif()
    if(NOT source STREQUAL runtime_source AND
       attachment_source MATCHES "->attachment(\\.[a-z_]+)?[ \t\r\n]*=[^=]")
        message(FATAL_ERROR "Attachment publication bypasses its Core owner: ${source}")
    endif()
    if(NOT source STREQUAL machine_source AND
       attachment_source MATCHES "x86_core_base_machine_bind_attachment[ \t\r\n]*\\(" AND
       NOT source STREQUAL runtime_source)
        message(FATAL_ERROR "Attachment has a second production publisher: ${source}")
    endif()
endforeach()
foreach(phase IN ITEMS reset_devices reset_clocks refresh_nmi finalize_devices)
    string(FIND "${machine_lifecycle_text}"
        "machine->attachment.${phase}(machine->attachment.context)" call_position)
    string(FIND "${machine_board_text}"
        ".${phase} = ibmpc_hardware_board_base_${phase}," bind_position)
    if(call_position EQUAL -1 OR bind_position EQUAL -1)
        message(FATAL_ERROR "Core board phase lacks its sole binding/call: ${phase}")
    endif()
endforeach()
string(FIND "${machine_board_text}"
    "x86_core_base_machine_bind_attachment(machine, &attachment)" finalize_binding)
string(FIND "${machine_board_text}"
    "ibmpc_hardware_board_base_initialize_clocks(" clock_initialization)
if(clock_initialization EQUAL -1 OR finalize_binding GREATER clock_initialization)
    message(FATAL_ERROR "Board cleanup must bind before fallible clock initialization")
endif()
string(REGEX MATCH "typedef struct x86_core_base_machine_executor_config \\{[^}]*\\}"
    executor_config "${neutral_contract}")
if(NOT executor_config)
    message(FATAL_ERROR "Neutral construction value is missing")
endif()
foreach(forbidden IN ITEMS "clock_plan" "pic_" "pit_" "dma_" "kbc_" "xt_")
    string(FIND "${executor_config}" "${forbidden}" position)
    if(NOT position EQUAL -1)
        message(FATAL_ERROR "Neutral construction value contains board field: ${forbidden}")
    endif()
endforeach()
file(READ "${machine_plan_source}" machine_plan_text)
foreach(required IN ITEMS "ibmpc_hardware_board_base_prepare_executor(config, &executor)"
    "x86_core_base_machine_neutral_create(&executor, &machine)"
    "ibmpc_hardware_board_base_attach_machine(machine, config, &board)"
    "*out_machine = machine;" "*out_board = board;")
    string(FIND "${machine_board_text}" "${required}" publication)
    if(publication EQUAL -1)
        message(FATAL_ERROR "Configuration factory lacks sole construction/publication: ${required}")
    endif()
endforeach()
foreach(forbidden IN ITEMS "ibmpc_hardware_board_base_state" "->board")
    string(FIND "${private_header}" "${forbidden}" private_board)
    if(NOT private_board EQUAL -1)
        message(FATAL_ERROR "Neutral Core retains a private board association: ${forbidden}")
    endif()
endforeach()
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_board_state.h" board_state)
set(board_headers "src/ibmpc-hardware/board-base/machine_board_state.h")
set(visited_headers)
while(board_headers)
    list(POP_FRONT board_headers header)
    if(header IN_LIST visited_headers)
        continue()
    endif()
    list(APPEND visited_headers "${header}")
    if(header MATCHES "/(machine|memory|port)\\.h$")
        message(FATAL_ERROR "Board header transitively imports private Core layout: ${header}")
    endif()
    file(READ "${PROJECT_SOURCE_DIR}/${header}" header_text)
    string(REGEX MATCHALL "#include[ \t]+\"[^\"]+\"" includes "${header_text}")
    foreach(include IN LISTS includes)
        string(REGEX REPLACE "^[^\"]*\"([^\"]+)\"$" "src/\\1" dependency "${include}")
        if(EXISTS "${PROJECT_SOURCE_DIR}/${dependency}")
            list(APPEND board_headers "${dependency}")
        endif()
    endforeach()
endwhile()
if(neutral_contract MATCHES "test_allocation|create_with_test_|machine_board_state")
    message(FATAL_ERROR "Neutral production contract exposes test or board layout")
endif()
foreach(board_source IN ITEMS "${machine_board_text}" "${board_state}")
    if(board_source MATCHES "#include[ \t]+\"(app-default/devices|ibmpc-hardware/x86|x86-core-soft/machine)/(machine|memory|port)\\.h\"" OR
       board_source MATCHES "core_machine_(neutral_create_with_test_allocation|create_internal|create_with_test_[a-z_]+)\\(")
        message(FATAL_ERROR "Production board construction borrows private Core/test layout")
    endif()
endforeach()
foreach(required IN ITEMS "ibmpc_hardware_board_base_state **out_board"
    "ibmpc_hardware_board_base_create(&plan->configuration, &machine, &board)"
    "x86_core_base_machine_destroy(machine);" "*out_machine = machine;"
    "*out_board = board;")
    string(FIND "${machine_plan_text}" "${required}" publication)
    if(publication EQUAL -1)
        message(FATAL_ERROR "Frozen plan lacks sole dual-handle publication: ${required}")
    endif()
endforeach()
foreach(forbidden IN ITEMS "core_machine_get_board(" "get_board_context("
    "(*out_machine)->board" "core_machine_create_internal(")
    string(FIND "${machine_plan_text}" "${forbidden}" private_bridge)
    if(NOT private_bridge EQUAL -1)
        message(FATAL_ERROR "Frozen plan retains a private publication bridge: ${forbidden}")
    endif()
endforeach()
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/configuration.c" configuration_text)
foreach(validator IN ITEMS neutral_config_is_valid retirement_time_contract_is_valid
    external_cycle_timing_is_valid
    external_access_wait_windows_are_valid transaction_contract_is_valid)
    set(symbol "x86_core_base_machine_${validator}(")
    if(validator STREQUAL "neutral_config_is_valid")
        set(definition "lib_i32 ${symbol}")
    else()
        set(definition "static lib_bool ${symbol}")
    endif()
    set(declaration "(lib_i32|lib_bool) +x86_core_base_machine_${validator}[(]")
    string(REGEX MATCH "${declaration}" board_definition "${machine_plan_text}")
    string(FIND "${configuration_text}" "${definition}" core_position)
    string(REGEX MATCH "${declaration}" soft_definition "${machine_lifecycle_text}")
    if(board_definition OR soft_definition OR core_position EQUAL -1)
        message(FATAL_ERROR "Neutral validator must belong to Base: ${validator}")
    endif()
endforeach()
string(FIND "${machine_plan_text}" "static lib_i32 ibmpc_hardware_board_base_timing_capability_is_valid(" board_qualification)
string(FIND "${machine_lifecycle_text}${configuration_text}" "timing_capability_is_valid(" neutral_qualification)
if(board_qualification EQUAL -1 OR NOT neutral_qualification EQUAL -1)
    message(FATAL_ERROR "PC qualification validator must belong to Board-Base")
endif()
set(machine_text "${machine_board_text}${machine_lifecycle_text}${machine_plan_text}")
foreach(required IN ITEMS "ibmpc_hardware_board_base_configure_fdc" "ibmpc_hardware_board_base_configure_hdc"
    "ibmpc_hardware_board_base_fdc_create" "ibmpc_hardware_board_base_fdc_configure"
    "ibmpc_hardware_board_base_hdc_create" "ibmpc_hardware_board_base_hdc_configure"
    "x86_core_base_machine_install_port_routes" "ibmpc_hardware_board_base_fdc_reset"
    "ibmpc_hardware_board_base_hdc_reset" "ibmpc_hardware_board_base_fdc_destroy"
    "ibmpc_hardware_board_base_hdc_destroy")
    string(FIND "${machine_text}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "core lifecycle route is incomplete: ${required}")
    endif()
endforeach()

file(GLOB_RECURSE vm_machine_sources
    "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/*.c"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/*.h")
foreach(source IN LISTS vm_machine_sources)
    file(READ "${source}" source_text)
    foreach(forbidden IN ITEMS "core_machine_configuration_fdc_borrow"
        "core_machine_configuration_hdc_borrow"
        "core_machine_configuration_shared_pic_master_borrow"
        "core_machine_configuration_shared_pic_slave_borrow"
        "core_machine_configuration_shared_dma_latch_borrow"
        "core_machine_configuration_shared_dma_primary_borrow"
        "core_machine_configuration_shared_dma_secondary_borrow"
        "core_machine_configuration_port_borrow"
        "ibmpc_hardware_board_base_fdc_connect" "ibmpc_hardware_board_base_fdc_initialize"
        "ibmpc_hardware_board_base_fdc_reset" "ibmpc_hardware_board_base_fdc_refresh"
        "ibmpc_hardware_board_base_fdc_finalize" "ibmpc_hardware_board_base_hdc_connect"
        "ibmpc_hardware_board_base_hdc_initialize" "ibmpc_hardware_board_base_hdc_reset"
        "core_machine_hdc_refresh" "core_machine_hdc_finalize"
        "ibmpc_hardware_board_base_hdc_port_provider" "x86_core_base_machine_install_port_provider"
        "x86_core_base_machine_install_port_routes")
        string(FIND "${source_text}" "${forbidden}" position)
        if(NOT position EQUAL -1)
            message(FATAL_ERROR "VM machine retains controller authority: ${source}: ${forbidden}")
        endif()
    endforeach()
endforeach()

file(READ "${profile_plan_source}" profile_plan_text)
foreach(required IN ITEMS "ibmpc_hardware_board_base_plan_configure_fdc"
    "ibmpc_hardware_board_base_plan_configure_hdc" "ibmpc_hardware_board_base_at_fdc_materialize")
    string(FIND "${profile_plan_text}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "typed controller submission is incomplete: ${required}")
    endif()
endforeach()
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/at_assembly.c" assembly_text)
foreach(required IN ITEMS "result.dor_port" "result.status_port" "result.data_port"
    "result.direction_port" "result.control_port" "result.irq" "result.dma_channel")
    string(FIND "${assembly_text}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "shared FDC projection is incomplete: ${required}")
    endif()
endforeach()
file(READ "${composition_source}" composition_text)
foreach(required IN ITEMS "ibmpc_hardware_board_base_media_registry_create"
    "ibmpc_hardware_board_base_plan_bind_media_registry"
    "&machine->x86_core_base_machine_context, &machine->board)" "machine->board = LIB_NULL;")
    string(FIND "${composition_text}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "composition plan submission is incomplete: ${required}")
    endif()
endforeach()

foreach(required IN ITEMS "topology->fdc_present" "ibmpc_hardware_board_base_configure_fdc"
    "topology->hdc_present" "ibmpc_hardware_board_base_configure_hdc")
    string(FIND "${machine_text}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Core plan materialization is incomplete: ${required}")
    endif()
endforeach()

file(READ "${fixture}" fixture_text)
foreach(required IN ITEMS "CONTROLLER-AUTHORITY:OK"
    "ibmpc_hardware_board_base_configure_fdc" "ibmpc_hardware_board_base_configure_hdc"
    "x86_core_base_machine_bus_write" "x86_core_base_machine_reset")
    string(FIND "${fixture_text}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "lifecycle fixture is incomplete: ${required}")
    endif()
endforeach()

# Pending operations must not borrow the next command's input buffer.
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/fdc.c" fdc_source)
string(FIND "${fdc_source}" "void ibmpc_hardware_board_base_fdc_advance_at(" fdc_advance_start)
string(FIND "${fdc_source}" "lib_status ibmpc_hardware_board_base_fdc_next_due_tick(" fdc_advance_end)
if(fdc_advance_start LESS 0 OR fdc_advance_end LESS fdc_advance_start)
    message(FATAL_ERROR "FDC advance ownership inspection range is missing")
endif()
math(EXPR fdc_advance_length "${fdc_advance_end} - ${fdc_advance_start}")
string(SUBSTRING "${fdc_source}" ${fdc_advance_start} ${fdc_advance_length} fdc_advance)
if(fdc_advance MATCHES "data\\.cmd")
    message(FATAL_ERROR "FDC pending completion reads the current command buffer")
endif()

message(STATUS "core FDC/HDC controller authority: OK")
