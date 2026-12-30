if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

set(obsolete_adapter
    "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/console_machine_adapter.c")
if(EXISTS "${obsolete_adapter}")
    message(FATAL_ERROR "Retired Console-to-composition adapter remains")
endif()

file(READ "${PROJECT_SOURCE_DIR}/src/emulator/product/composition.c" composition_source)
file(READ "${PROJECT_SOURCE_DIR}/src/emulator/session/session.c" session_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-product/command.c" product_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/debug_adapter.c"
    debug_source)

foreach(obsolete_helper
    "vm_machine_provider_selected"
    "core_product_session_manager_borrow_selected"
    "vm_machine_borrow_selected"
    "vm_machine_selection"
    "selected_session.h")
    string(FIND "${composition_source}\n${product_source}\n${debug_source}" "${obsolete_helper}" obsolete_position)
    if(NOT obsolete_position EQUAL -1)
        message(FATAL_ERROR "Console adapter retained obsolete selected-session wrapper")
    endif()
endforeach()

foreach(removed_file
    "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/selected_session.c"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/selected_session.h")
    if(EXISTS "${removed_file}")
        message(FATAL_ERROR "Console selected-session helper remains unnecessarily split")
    endif()
endforeach()

foreach(required
    "x86_debug_submit_line"
    "x86_debug_open"
    "ibmpc_machine_runtime_debug_execute")
    string(FIND "${composition_source}\n${product_source}\n${debug_source}" "${required}" debug_position)
    if(debug_position EQUAL -1)
        message(FATAL_ERROR "Console debugger callback lost required behavior: ${required}")
    endif()
endforeach()

foreach(action create destroy)
    if(NOT composition_source MATCHES "emulator_session_${action}[(]")
        message(FATAL_ERROR "Composition lost Session ${action}")
    endif()
    set(call "emulator_session_presentation_${action}[(]")
    if(NOT session_source MATCHES "${call}" OR composition_source MATCHES "${call}" OR
       product_source MATCHES "${call}")
        message(FATAL_ERROR "Session must own Presentation ${action}")
    endif()
endforeach()

message("PRODUCT-DEBUGGER-ADAPTER-CLOSURE:OK")
