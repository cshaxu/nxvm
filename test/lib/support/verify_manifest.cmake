cmake_minimum_required(VERSION 3.23)

if(NOT DEFINED TEST_ROOT)
    message(FATAL_ERROR "TEST_ROOT is required")
endif()
set(LIBRARY_ROOT "${TEST_ROOT}")
set(LIB_MANIFEST_OWNER test)
include("${CMAKE_CURRENT_LIST_DIR}/../../../src/lib/verify_manifest.cmake")
