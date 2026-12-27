if(NOT DEFINED CORPUS_ROOT OR NOT DEFINED PROBE_ROOT)
    message(FATAL_ERROR "CORPUS_ROOT and PROBE_ROOT are required")
endif()
set(corpus_probe "${PROBE_ROOT}/corpus")
file(REMOVE_RECURSE "${corpus_probe}")
# The positive nxvm-hardware.corpus gate checks every source and build file.
# Each mutation needs only the actual chip factory required at the root,
# its own injected edge and the real verifier. Never edit the real graph.
file(READ "${CORPUS_ROOT}/CMakeLists.txt" project)
string(REGEX MATCH "function\\(nxvm_hardware_add_chip[^)]*\\)[^#]*endfunction\\(\\)" corpus_probe_cmake "${project}")
file(MAKE_DIRECTORY "${corpus_probe}/chips/pit825x" "${corpus_probe}/adapter")

function(nxvm_hardware_test_restore_corpus_probe)
    file(WRITE "${corpus_probe}/CMakeLists.txt" "${corpus_probe_cmake}")
    file(REMOVE "${corpus_probe}/chips/pit825x/probe.c" "${corpus_probe}/adapter/probe.c")
endfunction()

function(nxvm_hardware_test_expect_rejected suffix appended)
    set(layer nxvm-hardware)
    if(ARGC GREATER 2)
        set(layer "${ARGV2}")
    endif()
    nxvm_hardware_test_restore_corpus_probe()
    if(NOT layer STREQUAL "nxvm-hardware")
        file(WRITE "${corpus_probe}/CMakeLists.txt" "")
    endif()
    file(APPEND "${corpus_probe}/CMakeLists.txt" "\n${appended}\n")
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DCORPUS_ROOT=${corpus_probe}"
        "-DNXVM_CHECK_PACKAGE=${layer}" -P "${CORPUS_ROOT}/verify_corpus.cmake" RESULT_VARIABLE result
        OUTPUT_QUIET ERROR_VARIABLE error)
    if(result EQUAL 0 OR NOT error MATCHES "Forbidden ${layer} edge")
        message(FATAL_ERROR "nxvm-hardware dependency gate accepted ${suffix}: ${error}")
    endif()
endfunction()
nxvm_hardware_test_expect_rejected("media-board" "target_link_libraries(nxvm-machine-media PUBLIC nxvm-hardware-board-base)" nxvm-machine)
nxvm_hardware_test_expect_rejected("conversion-machine" "target_link_libraries(nxvm-hardware-adapter PRIVATE x86-core-soft)")
nxvm_hardware_test_expect_rejected("chip-processor" "target_link_libraries(nxvm-hardware-chip-video PRIVATE x86-core-base)")
nxvm_hardware_test_expect_rejected("product-processor" "target_link_libraries(nxvm-product PRIVATE x86-core-base)" nxvm-product)
nxvm_hardware_test_expect_rejected("product-backend" "target_link_libraries(nxvm-product PRIVATE x86-core-soft)" nxvm-product)
nxvm_hardware_test_expect_rejected("console" "target_link_libraries(nxvm-product PRIVATE lib-console)" nxvm-product)
nxvm_hardware_test_expect_rejected("machine-product" "target_link_libraries(nxvm-machine PRIVATE nxvm-product)" nxvm-machine)
nxvm_hardware_test_expect_rejected("foreign-target" "target_link_libraries(nxvm-machine PRIVATE lib-types)")
nxvm_hardware_test_expect_rejected("chip-product" "target_link_libraries(nxvm-hardware-chip-video PRIVATE nxvm-product)")
nxvm_hardware_test_expect_rejected("chip-peer" "target_link_libraries(nxvm-hardware-chip-pit825x PRIVATE nxvm-hardware-chip-pic8259)")
function(nxvm_hardware_test_expect_source_rejected suffix source expected)
    nxvm_hardware_test_restore_corpus_probe()
    set(relative "chips/pit825x/probe.c")
    if(ARGC GREATER 3)
        set(relative "${ARGV3}")
    endif()
    file(WRITE "${corpus_probe}/${relative}" "${source}")
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DCORPUS_ROOT=${corpus_probe}"
        -P "${CORPUS_ROOT}/verify_corpus.cmake" RESULT_VARIABLE result
        OUTPUT_VARIABLE output ERROR_VARIABLE error)
    if(result EQUAL 0 OR NOT "${output}${error}" MATCHES "${expected}")
        message(FATAL_ERROR "Expected rejection ${expected}, got ${result}: ${output}${error}")
    endif()
endfunction()
nxvm_hardware_test_expect_source_rejected("computed-header"
    "#include COMPUTED_HEADER\n" "Computed include")
nxvm_hardware_test_expect_source_rejected("chip-machine"
    "#include \"nxvm-machine/runtime/machine_interface.h\"\n" "Forbidden nxvm-hardware edge")
nxvm_hardware_test_expect_source_rejected("outer-source"
    "#include \"outer/product/main.c\"\n" "Noncanonical")
nxvm_hardware_test_expect_source_rejected("retired-fdd"
    "void nxvm_machine_fdd_read_byte(void);\n" "Retired FDD access path")
nxvm_hardware_test_expect_source_rejected("machine-publisher-operations"
    "#include \"kvm/base/publisher_interface.h\"\n"
    "Machine may consume only KVM event and frame values" "adapter/probe.c")
nxvm_hardware_test_expect_source_rejected("machine-window-operations"
    "#include \"kvm/window/window_interface.h\"\n"
    "Forbidden nxvm-hardware edge: adapter -> kvm/" "adapter/probe.c")
nxvm_hardware_test_expect_source_rejected("machine-console-operations"
    "#include \"kvm/console/console_interface.h\"\n"
    "Forbidden nxvm-hardware edge: adapter -> kvm/" "adapter/probe.c")

# Test ownership includes nested registration files and component fixtures.
set(ownership_probe "${PROBE_ROOT}/test-ownership")
file(REMOVE_RECURSE "${ownership_probe}")
file(MAKE_DIRECTORY "${ownership_probe}/board-at" "${ownership_probe}/nested")
file(WRITE "${ownership_probe}/CMakeLists.txt" "include(\"\${CMAKE_CURRENT_LIST_DIR}/nested/tests.cmake\")\n")
foreach(build IN ITEMS
        "TARGET_LINK_LIBRARIES(probe PRIVATE app-probe)"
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
message(STATUS "nxvm-hardware dependency negative coverage: OK")

# Included and nested build descriptions obey the same package boundaries.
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
