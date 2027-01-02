cmake_minimum_required(VERSION 3.28)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-test-exe-nxvm LANGUAGES C)
    enable_testing()
    math(EXPR repository_width "8 * ${CMAKE_SIZEOF_VOID_P}")
endif()
include("${CMAKE_CURRENT_LIST_DIR}/../lib/support/register.cmake")
lib_test_package(exe-nxvm)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    foreach(layer IN LISTS exe-nxvm_test_layers)
        add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../src/${layer}" "${layer}")
    endforeach()
endif()

add_executable(exe-nxvm-test-config config.c)
target_link_libraries(exe-nxvm-test-config PRIVATE exe-nxvm-config)
target_compile_definitions(exe-nxvm-test-config PRIVATE EXE_NXVM_TEST_SUFFIX="${CMAKE_SHARED_LIBRARY_SUFFIX}")
target_link_options(exe-nxvm-test-config PRIVATE -Wl,--wrap=fprintf,--wrap=fwrite)
if(MINGW AND CMAKE_SIZEOF_VOID_P EQUAL 8)
    # MinGW may route formatted diagnostics through its own stdio entry.
    target_link_options(exe-nxvm-test-config PRIVATE
        -Wl,--wrap=__mingw_fprintf,--defsym=__wrap___mingw_fprintf=__wrap_fprintf)
endif()
add_test(NAME exe-nxvm.config COMMAND exe-nxvm-test-config)
set_tests_properties(exe-nxvm.config PROPERTIES LABELS "exe-nxvm;unit" TIMEOUT 30)

add_executable(exe-nxvm-test-presentation presentation.c)
target_link_libraries(exe-nxvm-test-presentation PRIVATE emulator-product lib-window lib-console)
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

lib_test_sources(exe-nxvm-test-config base/path_probe.c storage/document.c)
include("${CMAKE_CURRENT_LIST_DIR}/verify_links.cmake")
foreach(unit IN ITEMS config presentation)
    set_property(TARGET exe-nxvm-test-${unit} PROPERTY SHARED_TEST_KIND unit)
    set_property(TEST exe-nxvm.${unit} PROPERTY SHARED_TEST_TARGET exe-nxvm-test-${unit})
endforeach()
lib_test_symbols(exe-nxvm)
lib_test_verify_registration(exe-nxvm)
