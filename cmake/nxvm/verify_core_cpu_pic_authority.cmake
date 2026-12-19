if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(READ "${PROJECT_SOURCE_DIR}/src/x86-nxvm/machine/machine.c"
    machine_source)

set(forbidden_vm_cpu_pic_wiring
    "core_machine_(configuration_cpu_execution_borrow|configuration_shared_pic_(master|slave)_borrow|cpu_execution_context_bind_pic)[ \\t\\r\\n]*\\(")
string(REGEX MATCH "${forbidden_vm_cpu_pic_wiring}" vm_cpu_pic_wiring
    "${machine_source}")
if(vm_cpu_pic_wiring)
    message(FATAL_ERROR
        "VM machine retains CPU/PIC initialization wiring: ${vm_cpu_pic_wiring}")
endif()

file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/machine.c" core_source)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/cpu_bus.c" bus_source)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/runtime.c" runtime_source)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-whp/machine.c" whp_source)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-nxvm/board-base/board_advance.c"
    board_source)
string(FIND "${core_source}"
    "x86_core_cpu_create(&x86_core_machine_cpu_bus," core_cpu_bus_bind)
if(core_cpu_bus_bind EQUAL -1)
    message(FATAL_ERROR "Core board does not bind the CPU bus provider")
endif()
if(NOT runtime_source MATCHES "attachment[.]interrupt_pending[(]machine->attachment[.]context[)]" OR
   NOT whp_source MATCHES "x86_core_machine_cpu_bus_interrupt_pending")
    message(FATAL_ERROR "Core interrupt query lacks the shared attachment path")
endif()
foreach(token IN ITEMS
    ".interrupt_pending = x86_core_machine_cpu_bus_interrupt_pending"
    ".acknowledge_interrupt = x86_core_machine_cpu_bus_acknowledge_interrupt"
    "attachment.interrupt_acknowledge(machine->attachment.context)"
    "X86_CORE_MACHINE_TRANSACTION_CPU_INTERRUPT_ACKNOWLEDGE")
    string(FIND "${bus_source}" "${token}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "CPU/PIC board bus contract is missing: ${token}")
    endif()
endforeach()
foreach(token IN ITEMS
    "x86_nxvm_board_pic_scan_interrupt(board->shared_pic_master,"
    "x86_nxvm_board_pic_get_interrupt(board->shared_pic_master,"
    "board->shared_pic_slave)")
    string(FIND "${board_source}" "${token}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Board PIC signal contract is missing: ${token}")
    endif()
endforeach()
foreach(cpu_file cpu.c cpu.h cpu_interface.h cpu_instructions.c cpu_instructions.h
        cpu_timing.c cpu_timing.h cpu_timing_model.c cpu_trace.h)
    file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-soft/cpu/${cpu_file}" contents)
    if(contents MATCHES "core_machine_pic_|x86_nxvm_board_pic_|shared_pic_|bind_pic|pic8259/")
        message(FATAL_ERROR "CPU retains a concrete PIC dependency: ${cpu_file}")
    endif()
    foreach(forbidden_dependency IN ITEMS t_ram t_port core_machine_transaction
            firmware_interrupt software_interrupt)
        string(FIND "${contents}" "${forbidden_dependency}" dependency_position)
        if(NOT dependency_position EQUAL -1)
            message(FATAL_ERROR "CPU retains a board or firmware dependency: ${cpu_file}")
        endif()
    endforeach()
    string(REGEX MATCHALL "#[ \t]*include[ \t]*[<\"][^>\"]+[>\"]" cpu_includes "${contents}")
    foreach(cpu_include IN LISTS cpu_includes)
        if(cpu_file STREQUAL "cpu_instructions.h" AND
           cpu_include MATCHES "[<\"]x86-core-base/cpu/decode_interface[.]h[>\"]$")
            continue()
        endif()
        if(cpu_file STREQUAL "cpu_timing_model.c" AND
           cpu_include MATCHES "[<\"]x86-core-base/cpu/control_interface[.]h[>\"]$")
            continue()
        endif()
        if(cpu_file STREQUAL "cpu_instructions.c" AND
           cpu_include MATCHES "[<\"]x86-core-base/cpu/(address|alu|control|data|decode|shift|string|wide)_interface[.]h[>\"]$")
            continue()
        endif()
        if(cpu_file STREQUAL "cpu_interface.h" AND
           cpu_include MATCHES "[<\"]x86-core-base/(port|processor)_interface[.]h[>\"]$")
            continue()
        endif()
        if(NOT cpu_include MATCHES "[<\"](lib/types/[^>\"]+|x86-core-soft/fpu/fpu_interface\\.h|x86-core-soft/cpu/cpu(_interface|_instructions|_timing|_trace)?\\.h)[>\"]$")
            message(FATAL_ERROR "CPU imports outside its neutral boundary: ${cpu_file}: ${cpu_include}")
        endif()
    endforeach()
endforeach()

foreach(old_file pic.c pic.h pic_interface.h)
    if(EXISTS "${PROJECT_SOURCE_DIR}/src/app-nxvm/devices/${old_file}")
        message(FATAL_ERROR "Duplicate pre-extraction PIC path: ${old_file}")
    endif()
endforeach()
foreach(old_file cpu.c cpu.h cpu_interface.h cpu_instructions.c cpu_instructions.h
        cpu_timing.c cpu_timing.h cpu_timing_model.c cpu_trace.h)
    if(EXISTS "${PROJECT_SOURCE_DIR}/src/app-nxvm/devices/${old_file}")
        message(FATAL_ERROR "Duplicate pre-extraction CPU path: ${old_file}")
    endif()
endforeach()
file(GLOB_RECURSE board_sources "${PROJECT_SOURCE_DIR}/src/app-nxvm/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-my5170/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-my5160/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-nxvm/*.h"
    "${PROJECT_SOURCE_DIR}/src/app-my5170/*.h"
    "${PROJECT_SOURCE_DIR}/src/app-my5160/*.h"
    "${PROJECT_SOURCE_DIR}/src/app-mydeskpro386/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-mydeskpro386/*.h"
    "${PROJECT_SOURCE_DIR}/src/x86-nxvm/board-base/*.c"
    "${PROJECT_SOURCE_DIR}/src/x86-nxvm/board-base/*.h"
    "${PROJECT_SOURCE_DIR}/src/x86-nxvm/board-at/*.c"
    "${PROJECT_SOURCE_DIR}/src/x86-nxvm/board-at/*.h"
    "${PROJECT_SOURCE_DIR}/src/x86-nxvm/board-xt/*.c"
    "${PROJECT_SOURCE_DIR}/src/x86-nxvm/board-xt/*.h")
list(APPEND board_sources "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/cpu_bus.c")
foreach(board_source IN LISTS board_sources)
    file(READ "${board_source}" contents)
    if(contents MATCHES "executor_cpu(_instructions|_execution)?[ \t\r\n]*(\\.|->)[ \t\r\n]*[a-zA-Z_]")
        message(FATAL_ERROR "Board bypasses copied CPU operations: ${board_source}")
    endif()
    # CPU storage is private to cpu.c; no board header imports its layout.
    if(NOT board_source STREQUAL "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/machine.h" AND
       contents MATCHES "#[ \t]*include[ \t]*[<\"]x86-core-soft/cpu/cpu(_instructions)?\\.h[>\"]")
        message(FATAL_ERROR "Board imports private CPU layout: ${board_source}")
    endif()
endforeach()
foreach(board_test board_lea_smoke.c board_movx_smoke.c
        board_bit_scan_smoke.c
        board_bit_test_smoke.c
        board_double_shift_smoke.c board_imul2_smoke.c
        board_setcc_smoke.c
        board_sign_extend_smoke.c
        board_gpr_mov_smoke.c board_moffs_smoke.c board_xchg_smoke.c
        board_gpr_push_pop_smoke.c board_push_immediate_smoke.c board_pusha_popa_smoke.c
        board_enter_leave_smoke.c board_fs_gs_stack_smoke.c
        board_legacy_sreg_stack_smoke.c
        board_les_lds_board_smoke.c board_les_lds_smoke.c
        board_lss_lfs_lgs_smoke.c board_segment_selector_smoke.c
        board_sreg_mov_smoke.c
        board_operand_address_smoke.c board_prefix_attributes_smoke.c)
    set(board_test_path "${PROJECT_SOURCE_DIR}/test/x86-nxvm/board-base/${board_test}")
    if(NOT EXISTS "${board_test_path}")
        set(board_test_path "${PROJECT_SOURCE_DIR}/test/x86-nxvm/board-base/composition/${board_test}")
    endif()
    file(READ "${board_test_path}" contents)
    if(contents MATCHES "executor_cpu|machine_cpu_fixture|x86-core-soft/cpu/cpu(_instructions)?\\.h")
        message(FATAL_ERROR "Migrated board test bypasses CPU boundary: ${board_test}")
    endif()
endforeach()
file(GLOB_RECURSE pic_consumers
    "${PROJECT_SOURCE_DIR}/src/app-nxvm/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-my5170/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-my5160/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-nxvm/*.h"
    "${PROJECT_SOURCE_DIR}/src/app-my5170/*.h"
    "${PROJECT_SOURCE_DIR}/src/app-my5160/*.h"
    "${PROJECT_SOURCE_DIR}/test/app-nxvm/*.c"
    "${PROJECT_SOURCE_DIR}/test/app-mydeskpro386/*.c"
    "${PROJECT_SOURCE_DIR}/test/app-my5170/*.c"
    "${PROJECT_SOURCE_DIR}/test/app-my5160/*.c"
    "${PROJECT_SOURCE_DIR}/test/app-nxvm/*.h"
    "${PROJECT_SOURCE_DIR}/test/app-mydeskpro386/*.h"
    "${PROJECT_SOURCE_DIR}/test/app-my5170/*.h"
    "${PROJECT_SOURCE_DIR}/test/app-my5160/*.h"
    "${PROJECT_SOURCE_DIR}/src/x86-nxvm/board-base/*.c"
    "${PROJECT_SOURCE_DIR}/src/x86-nxvm/board-base/*.h"
    "${PROJECT_SOURCE_DIR}/src/x86-nxvm/board-at/*.c"
    "${PROJECT_SOURCE_DIR}/src/x86-nxvm/board-at/*.h"
    "${PROJECT_SOURCE_DIR}/src/x86-nxvm/board-xt/*.c"
    "${PROJECT_SOURCE_DIR}/src/x86-nxvm/board-xt/*.h")
foreach(consumer IN LISTS pic_consumers)
    if(consumer MATCHES "/src/x86-nxvm/board-base/pic_bus\\.(c|h)$")
        continue()
    endif()
    file(READ "${consumer}" contents)
    if(contents MATCHES "x86-nxvm/chips/pic8259/pic\\.h" OR
       contents MATCHES "x86-nxvm/board-base/pic_bus\\.h" OR
       contents MATCHES "(shared_pic_(master|slave)|pic_(master|slave))[ \\t]*(\\.|->)device" OR
       contents MATCHES "irq[0-9]*_source[ \\t]*(\\.|->)(master|slave|irq|asserted)" OR
       contents MATCHES "(shared_pic_(master|slave)|pic_(master|slave))[ \\t]*(\\.|->)data" OR
       contents MATCHES "app-nxvm/devices/pic(_interface)?\\.h")
        message(FATAL_ERROR "Private/old PIC dependency: ${consumer}")
    endif()
endforeach()
message(STATUS "CPU/PIC lifecycle and chip boundary: OK")
