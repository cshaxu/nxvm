cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-test-exe-nxvm LANGUAGES C)
    enable_testing()
    math(EXPR repository_width "8 * ${CMAKE_SIZEOF_VOID_P}")
    foreach(layer IN ITEMS lib kvm emulator exe-nxvm)
        add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../src/${layer}" "${layer}")
    endforeach()
endif()

add_executable(exe-nxvm-test-config config.c)
target_link_libraries(exe-nxvm-test-config PRIVATE exe-nxvm-config)
target_link_options(exe-nxvm-test-config PRIVATE -Wl,--wrap=fprintf,--wrap=fwrite)
add_test(NAME exe-nxvm.config COMMAND exe-nxvm-test-config)
set_tests_properties(exe-nxvm.config PROPERTIES LABELS "exe-nxvm;unit" TIMEOUT 30)

add_executable(exe-nxvm-test-presentation presentation.c)
target_link_libraries(exe-nxvm-test-presentation PRIVATE exe-nxvm-product)
add_test(NAME exe-nxvm.presentation COMMAND exe-nxvm-test-presentation)
set_tests_properties(exe-nxvm.presentation PROPERTIES LABELS "exe-nxvm;unit" TIMEOUT 30)

foreach(tree IN ITEMS src test)
    set(name exe-nxvm.manifest)
    if(tree STREQUAL "test")
        set(name exe-nxvm.test-manifest)
    endif()
    add_test(NAME ${name} COMMAND "${CMAKE_COMMAND}"
        "-DTEST_ROOT=${CMAKE_CURRENT_SOURCE_DIR}/../../${tree}/exe-nxvm"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/../lib/support/verify_manifest.cmake")
    set_tests_properties(${name} PROPERTIES LABELS "exe-nxvm;unit" TIMEOUT 30)
endforeach()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(elf_options -DELF=1 "-DNM=${CMAKE_NM}")
endif()
add_test(NAME exe-nxvm.services COMMAND "${CMAKE_COMMAND}" ${elf_options}
    "-DIMAGE=$<TARGET_FILE:exe-nxvm>" "-DOBJDUMP=${CMAKE_OBJDUMP}" "-DWIDTH=${repository_width}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_services.cmake")
set_tests_properties(exe-nxvm.services PROPERTIES LABELS "exe-nxvm;unit" TIMEOUT 30)

add_custom_target(shared-exe-nxvm-tests DEPENDS
    exe-nxvm exe-nxvm-test-config exe-nxvm-test-presentation)

include("${CMAKE_CURRENT_LIST_DIR}/../lib/support/register.cmake")
function(exe_nxvm_test_check_unit_links target)
    set(exe-nxvm-test-config exe-nxvm-config)
    set(exe-nxvm-test-presentation exe-nxvm-product)
    get_property(direct TARGET "${target}" PROPERTY LINK_LIBRARIES)
    get_property(exported TARGET "${target}" PROPERTY INTERFACE_LINK_LIBRARIES)
    if(NOT "${direct}" STREQUAL "${${target}}" OR exported)
        lib_reject("Unexpected host unit link: ${target} -> ${direct};${exported}")
    endif()
endfunction()
lib_test_verify_registration(exe-nxvm)
