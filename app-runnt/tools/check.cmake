cmake_minimum_required(VERSION 3.23)
get_filename_component(REPOSITORY_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(PRODUCT runnt)
include("${REPOSITORY_ROOT}/tools/shared/verify_documentation_governance.cmake")
foreach(path IN ITEMS app-runnt/src/README.md app-runnt/test/CMakeLists.txt
        app-runnt/cmake/RunntChecks.cmake docs/runnt/proposals/README.md
        docs/runnt/history/README.md docs/runnt/etc/operations/policy/source-policy.md)
    if(NOT EXISTS "${REPOSITORY_ROOT}/${path}")
        message(FATAL_ERROR "Missing runnt file: ${path}")
    endif()
endforeach()
