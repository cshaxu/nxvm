cmake_minimum_required(VERSION 3.23)
if(NOT DEFINED CORPUS_ROOT OR NOT DEFINED PROBE_ROOT)
    message(FATAL_ERROR "CORPUS_ROOT and PROBE_ROOT are required")
endif()
set(corpus_probe "${PROBE_ROOT}/corpus")
file(REMOVE_RECURSE "${corpus_probe}")
file(MAKE_DIRECTORY "${corpus_probe}")
include("${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_diagnostic.cmake")
set(real_root "${CORPUS_ROOT}")
set(CORPUS_ROOT "${corpus_probe}")
include("${real_root}/verify_corpus.cmake")
set(CORPUS_ROOT "${real_root}")

function(nxvm_hardware_test_expect_rejected layer appended)
    lib_test_verify("Forbidden ${layer} edge" nxvm_hardware_check_links "${layer}" "${appended}")
endfunction()
nxvm_hardware_test_expect_rejected(nxvm-machine "target_link_libraries(nxvm-machine-media PUBLIC nxvm-hardware-board-base)")
nxvm_hardware_test_expect_rejected(nxvm-hardware "target_link_libraries(nxvm-hardware-adapter PRIVATE x86-core-soft)")
nxvm_hardware_test_expect_rejected(nxvm-hardware "target_link_libraries(nxvm-hardware-chip-video PRIVATE x86-core-base)")
nxvm_hardware_test_expect_rejected(nxvm-product "target_link_libraries(nxvm-product PRIVATE x86-core-base)")
nxvm_hardware_test_expect_rejected(nxvm-product "target_link_libraries(nxvm-product PRIVATE x86-core-soft)")
nxvm_hardware_test_expect_rejected(nxvm-product "target_link_libraries(nxvm-product PRIVATE lib-console)")
nxvm_hardware_test_expect_rejected(nxvm-machine "target_link_libraries(nxvm-machine PRIVATE nxvm-product)")
nxvm_hardware_test_expect_rejected(nxvm-hardware "target_link_libraries(nxvm-machine PRIVATE lib-types)")
nxvm_hardware_test_expect_rejected(nxvm-hardware "target_link_libraries(nxvm-hardware-chip-video PRIVATE nxvm-product)")
nxvm_hardware_test_expect_rejected(nxvm-hardware "target_link_libraries(nxvm-hardware-chip-pit825x PRIVATE nxvm-hardware-chip-pic8259)")

nxvm_hardware_test_expect_rejected(nxvm-machine "target_link_libraries(nxvm-machine PRIVATE x86-core-soft)")
nxvm_hardware_test_expect_rejected(nxvm-hardware "target_link_libraries(nxvm-hardware-board-base PRIVATE x86-core-soft-observable)")
lib_test_verify("" nxvm_hardware_check_links nxvm-hardware
    "target_link_libraries(nxvm-hardware-board-base-observable PUBLIC x86-core-soft-observable)")
lib_test_verify("" nxvm_hardware_check_links nxvm-machine
    "target_link_libraries(nxvm-machine PUBLIC x86-core-machine-api)")

# Keep C semicolons intact across the variadic diagnostic helper.
function(nxvm_hardware_test_probe)
    nxvm_hardware_check_source("${owner}/probe.c" "${owner}" "${source}")
endfunction()
function(nxvm_hardware_test_source owner source expected)
    lib_test_verify("${expected}" nxvm_hardware_test_probe)
endfunction()
nxvm_hardware_test_source(chips/pit825x
    "#include COMPUTED_HEADER\n" "Computed include")
nxvm_hardware_test_source(chips/pit825x
    "#include \"nxvm-machine/runtime/machine_interface.h\"\n" "Forbidden nxvm-hardware edge")
nxvm_hardware_test_source(chips/pit825x
    "#include \"outer/product/main.c\"\n" "Noncanonical")
nxvm_hardware_test_source(chips/pit825x
    "void nxvm_machine_fdd_read_byte(void);\n" "Retired FDD access path")
nxvm_hardware_test_source(adapter
    "#include \"kvm/base/publisher_interface.h\"\n"
    "Machine may consume only KVM event and frame values")
nxvm_hardware_test_source(adapter
    "#include \"kvm/window/window_interface.h\"\n"
    "Forbidden nxvm-hardware edge: adapter -> kvm/")
nxvm_hardware_test_source(adapter
    "#include \"kvm/console/console_interface.h\"\n"
    "Forbidden nxvm-hardware edge: adapter -> kvm/")

# Test ownership includes nested registration files and component fixtures.
set(ownership_probe "${PROBE_ROOT}/test-ownership")
file(REMOVE_RECURSE "${ownership_probe}")
file(MAKE_DIRECTORY "${ownership_probe}/board-at" "${ownership_probe}/nested")
file(WRITE "${ownership_probe}/CMakeLists.txt" "include(\"\${CMAKE_CURRENT_LIST_DIR}/nested/tests.cmake\")\n")
foreach(build IN ITEMS
        "TARGET_LINK_LIBRARIES(probe PRIVATE app-probe)"
        "shared_test_suite(nxvm-hardware probe LINK app-probe CASES board-base/probe)"
        "lib_test_register(nxvm-hardware probe app-probe)")
    file(WRITE "${ownership_probe}/nested/tests.cmake" "${build}\n")
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DTEST_ROOT=${ownership_probe}" -DTEST_LAYER=nxvm-hardware
        -P "${CMAKE_CURRENT_LIST_DIR}/../verify_test_boundaries.cmake"
        RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
    if(result EQUAL 0 OR NOT "${output}${error}" MATCHES "Outward test link")
        message(FATAL_ERROR "Nested test link not rejected: ${output}${error}")
    endif()
endforeach()
file(WRITE "${ownership_probe}/nested/tests.cmake" "")
file(MAKE_DIRECTORY "${ownership_probe}/board-base")
file(WRITE "${ownership_probe}/board-base/pic_fixture.h" "")
foreach(header IN ITEMS nxvm-hardware/board-base/pic_bus_interface.h ../board-base/pic_fixture.h)
    file(WRITE "${ownership_probe}/board-at/probe.c" "#include \"${header}\"\n")
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DTEST_ROOT=${ownership_probe}" -DTEST_LAYER=nxvm-hardware
        -P "${CMAKE_CURRENT_LIST_DIR}/../verify_test_boundaries.cmake"
        RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
    if(result EQUAL 0 OR NOT "${output}${error}" MATCHES "Outward test component include")
        message(FATAL_ERROR "Outward fixture not rejected: ${output}${error}")
    endif()
endforeach()
file(REMOVE "${ownership_probe}/board-at/probe.c")

# Included and nested build descriptions obey the same package boundaries.
file(READ "${CORPUS_ROOT}/CMakeLists.txt" project)
string(REGEX MATCH "function\\(nxvm_hardware_add_chip[^)]*\\)[^#]*endfunction\\(\\)" corpus_probe_cmake "${project}")
set(build_probe "${PROBE_ROOT}/build-bypass")
file(REMOVE_RECURSE "${build_probe}")
file(MAKE_DIRECTORY "${build_probe}/nested")
foreach(build_file IN ITEMS nested/CMakeLists.txt nested/links.cmake)
    foreach(statement IN ITEMS
            "TaRgEt_LiNk_LiBrArIeS(nxvm-hardware-chip-video PRIVATE nxvm-product)"
            "LINK_LIBRARIES(nxvm-product)"
            "set_property(TARGET nxvm-hardware-chip-video APPEND PROPERTY LINK_LIBRARIES\n nxvm-product)"
            "set_target_properties(nxvm-hardware-chip-video PROPERTIES INTERFACE_LINK_LIBRARIES\n nxvm-product)")
        file(WRITE "${build_probe}/CMakeLists.txt" "${corpus_probe_cmake}\ninclude(${build_file})\n")
        file(WRITE "${build_probe}/${build_file}" "${statement}\n")
        execute_process(COMMAND "${CMAKE_COMMAND}" "-DCORPUS_ROOT=${build_probe}"
            -P "${CORPUS_ROOT}/verify_corpus.cmake" RESULT_VARIABLE result
            OUTPUT_VARIABLE output ERROR_VARIABLE error)
        if(result EQUAL 0 OR NOT "${output}${error}" MATCHES
                "Forbidden nxvm-hardware edge|Use explicit nxvm-hardware target_link_libraries")
            message(FATAL_ERROR "Build bypass not rejected: ${statement}: ${output}${error}")
        endif()
    endforeach()
    file(REMOVE "${build_probe}/${build_file}")
endforeach()
set(raw_null_probe "${PROBE_ROOT}/raw-null")
file(REMOVE_RECURSE "${raw_null_probe}")
file(MAKE_DIRECTORY "${raw_null_probe}/chips/video")
file(WRITE "${raw_null_probe}/chips/video/probe.c" "void *pointer = NULL;\n")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DCORPUS_ROOT=${raw_null_probe}"
    -P "${CORPUS_ROOT}/verify_corpus.cmake" RESULT_VARIABLE result
    OUTPUT_VARIABLE output ERROR_VARIABLE error)
if(result EQUAL 0 OR NOT "${output}${error}" MATCHES "Raw CRT vocabulary")
    message(FATAL_ERROR "Raw NULL not rejected: ${output}${error}")
endif()
message(STATUS "nxvm-hardware dependency negative coverage: OK")
