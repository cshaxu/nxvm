file(GLOB_RECURSE my5170_sources "${CMAKE_SOURCE_DIR}/src/app-my5170/*.c"
    "${CMAKE_SOURCE_DIR}/src/app-my5170/*.h")
foreach(source IN LISTS my5170_sources)
    file(READ "${source}" text)
    if(text MATCHES "#[ \t]*include[^\n]*app-(nxvm|my5160)/")
        message(FATAL_ERROR "My5170 includes a peer App: ${source}")
    endif()
endforeach()
set(PROJECT_APP_TEST_OWNER "app-my5170")
include("${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_app_test_support_boundary.cmake")
unset(PROJECT_APP_TEST_OWNER)
if(NXVM_PRODUCT_MACHINE_KEY STREQUAL "at" AND
        (NOT NXVM_PRODUCT_ARTIFACT_NAME STREQUAL "my5170" OR
         NOT NXVM_PRODUCT_FIXTURE STREQUAL "${CMAKE_SOURCE_DIR}/test/app-my5170/integration"))
    message(FATAL_ERROR "Wrong my5170 artifact or fixture owner")
endif()
message(STATUS "My5170 independent App boundary: OK")
