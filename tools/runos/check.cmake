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
