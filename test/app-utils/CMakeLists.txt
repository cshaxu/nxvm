cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(app-utils-tests LANGUAGES C)
    enable_testing()
endif()
include("${CMAKE_CURRENT_LIST_DIR}/../lib/support/register.cmake")
get_filename_component(root "${CMAKE_CURRENT_LIST_DIR}/../../src/app-utils" ABSOLUTE)
shared_positive_check(app-utils.manifest app-utils "-DTEST_ROOT=${root}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_manifest.cmake")
shared_positive_check(app-utils.test-manifest app-utils "-DTEST_ROOT=${CMAKE_CURRENT_SOURCE_DIR}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_manifest.cmake")
shared_positive_check(app-utils.test-boundaries app-utils "-DTEST_ROOT=${CMAKE_CURRENT_SOURCE_DIR}"
    "-DTEST_SOURCE_ROOT=${root}" -DTEST_LAYER=app-utils -P "${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_test_boundaries.cmake")
shared_positive_check(app-utils.corpus app-utils "-DROOT=${root}"
    "-DPROBE=${CMAKE_CURRENT_BINARY_DIR}/probe" -P "${CMAKE_CURRENT_LIST_DIR}/verify_negative.cmake")
if(NOT TARGET app-utils-ini)
    add_subdirectory("${root}" app-utils)
endif()
shared_register_test(app-utils ini app-utils-ini)
if(TARGET app-utils-snapshot)
    shared_register_test(app-utils snapshot storage)
endif()
shared_verify_test_registration(app-utils)
