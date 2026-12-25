cmake_minimum_required(VERSION 3.23)
get_filename_component(REPOSITORY_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(PRODUCT runos)
include("${REPOSITORY_ROOT}/tools/shared/verify_documentation_governance.cmake")
foreach(path IN ITEMS src/app-runos/CMakeLists.txt docs/runos/README.md
        src/app-runos/README.md test/app-runos/CMakeLists.txt docs/runos/proposals/README.md
        docs/runos/history/README.md docs/runos/etc/operations/policy/source-policy.md)
    if(NOT EXISTS "${REPOSITORY_ROOT}/${path}" OR IS_DIRECTORY "${REPOSITORY_ROOT}/${path}")
        message(FATAL_ERROR "Missing runos file: ${path}")
    endif()
endforeach()

if(DEFINED RUNOS_MAP)
    file(STRINGS "${RUNOS_MAP}" product REGEX "ibmpc-product|x86-debug")
    if(NOT product MATCHES "libibmpc-product-hotkey[.]a[(]hotkey[.]c[.]obj[)]" OR
       NOT product MATCHES "libibmpc-product-hotkey[.]a[(]hotkey_policy[.]c[.]obj[)]" OR
       product MATCHES "libibmpc-product-(entry|command|floppy)|libx86-debug")
        message(FATAL_ERROR "Unexpected RunOS PC product dependency in ${RUNOS_MAP}")
    endif()
endif()
