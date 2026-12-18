include("${CMAKE_SOURCE_DIR}/src/x86-nxvm/product/build.cmake")
set(pc_product_version_header "${CMAKE_SOURCE_DIR}/src/x86-nxvm/product/version.h")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${pc_product_version_header}")
file(STRINGS "${pc_product_version_header}" pc_product_version_declaration
    REGEX "^#define X86_NXVM_PRODUCT_VERSION ")
string(REGEX REPLACE "^#define X86_NXVM_PRODUCT_VERSION \"([^\"]+)\"$" "\\1"
    NXVM_PC_PRODUCT_VERSION "${pc_product_version_declaration}")

function(nxvm_product_request target)
    target_link_libraries(${target} INTERFACE
        "$<IF:$<BOOL:$<TARGET_PROPERTY:X86_NXVM_EXECUTION_REQUEST>>,$<TARGET_PROPERTY:X86_NXVM_EXECUTION_REQUEST>,x86-nxvm-product-exact>")
endfunction()

function(nxvm_select_service target policy source)
    add_library(${policy} STATIC "${source}")
    target_link_libraries(${policy} PRIVATE types)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${policy} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    x86_core_select_machine(${target} x86-core-whp)
    set_target_properties(${target} PROPERTIES
        X86_NXVM_EXECUTION_REQUEST ${policy}
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/whp")
endfunction()
