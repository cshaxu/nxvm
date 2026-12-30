if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(READ "${PROJECT_SOURCE_DIR}/cmake/nxvm/NxvmProduct.cmake" project_cmake)
file(READ "${PROJECT_SOURCE_DIR}/src/lib/CMakeLists.txt" library_cmake)
file(READ "${PROJECT_SOURCE_DIR}/src/nxvm-product/composition/build.cmake" product_build)

foreach(forbidden "VM_RUNTIME_SOURCES")
    string(FIND "${project_cmake}" "${forbidden}" position)
    if(NOT position EQUAL -1)
        message(FATAL_ERROR "build ownership retains forbidden ${forbidden}")
    endif()
endforeach()

string(REGEX MATCH
    "target_link_libraries\\(vm-machine PUBLIC[^\\)]*(user32|gdi32|vm-platform)"
    composition_native "${project_cmake}")
if(composition_native)
    message(FATAL_ERROR "vm-machine must not propagate a host-native dependency")
endif()

string(FIND "${library_cmake}" "target_link_libraries(lib-window PRIVATE user32 gdi32)"
    native_owner)
if(native_owner EQUAL -1)
    message(FATAL_ERROR "requires Lib Window to own Win32 GUI libraries")
endif()
string(FIND "${project_cmake}"
    "target_link_libraries(vm-platform PUBLIC ux-win32-native)"
    vm_native_bypass)
if(NOT vm_native_bypass EQUAL -1)
    message(FATAL_ERROR "vm-platform must consume only neutral UX contracts")
endif()

# Both links must consume one object built only from the selected App entry.
foreach(required IN ITEMS
        [=[add_library(app-${NXVM_PRODUCT_ARTIFACT_NAME}-entry OBJECT EXCLUDE_FROM_ALL "${NXVM_PRODUCT_ENTRY}")]=]
        [=[nxvm_product_add_product(${target} "$<TARGET_OBJECTS:app-${NXVM_PRODUCT_ARTIFACT_NAME}-entry>"]=]
        [=[nxvm_product_add_product(${target}-whp "$<TARGET_OBJECTS:app-${NXVM_PRODUCT_ARTIFACT_NAME}-entry>"]=])
    string(FIND "${project_cmake}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Product entry ownership is missing: ${required}")
    endif()
endforeach()
string(FIND "${product_build}"
    [=[add_library(${target} MODULE EXCLUDE_FROM_ALL "${entry}")]=] entry_position)
if(entry_position EQUAL -1)
    message(FATAL_ERROR "The product helper may compile only the supplied entry")
endif()

message("BUILD-OWNERSHIP:OK")
