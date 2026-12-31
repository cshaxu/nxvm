if(NOT DEFINED CORPUS_ROOT OR NOT DEFINED PROBE_ROOT)
    message(FATAL_ERROR "CORPUS_ROOT and PROBE_ROOT are required")
endif()
include("${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_diagnostic.cmake")
include("${CORPUS_ROOT}/verify_corpus.cmake")
lib_test_forbidden_links(x86_debug_check_corpus "${CORPUS_ROOT}" "${PROBE_ROOT}/edges" "Forbidden x86-debug edge"
    "target_link_libraries(x86-debug-product-linear PRIVATE emulator-machine)"
    "target_link_libraries(x86-debug-xasm32 PRIVATE x86-debug-product)"
    "target_link_libraries(x86-debug-xasm32 PRIVATE kvm-base)"
    "target_link_libraries(x86-debug-xasm32 PRIVATE emulator-machine)")
function(x86_debug_test_reject expected)
    lib_test_verify("${expected}" x86_debug_check_corpus "${probe}")
endfunction()
foreach(path IN ITEMS probe.c xasm32/nested/probe.c)
    set(probe "${PROBE_ROOT}/layout")
    file(MAKE_DIRECTORY "${probe}/xasm32/nested")
    file(WRITE "${probe}/${path}" "/* Unowned source must not be skipped. */\n")
    x86_debug_test_reject("Noncanonical x86-debug source")
    file(REMOVE "${probe}/${path}")
endforeach()
message(STATUS "x86-debug dependency negative coverage: OK")

# Included and nested build descriptions obey the same package boundaries.
set(probe "${PROBE_ROOT}/build-bypass")
file(REMOVE_RECURSE "${probe}")
file(MAKE_DIRECTORY "${probe}/nested")
foreach(build_file IN ITEMS nested/CMakeLists.txt nested/links.cmake)
    file(WRITE "${probe}/CMakeLists.txt" "include(${build_file})\n")
    foreach(statement IN ITEMS
            "TaRgEt_LiNk_LiBrArIeS(x86-debug-xasm32 PRIVATE emulator-machine)"
            "LINK_LIBRARIES(emulator-machine)"
            "set_property(TARGET x86-debug-xasm32 APPEND PROPERTY LINK_LIBRARIES\n emulator-machine)"
            "set_target_properties(x86-debug-xasm32 PROPERTIES INTERFACE_LINK_LIBRARIES\n emulator-machine)")
        file(WRITE "${probe}/${build_file}" "${statement}\n")
        x86_debug_test_reject("Forbidden x86-debug edge|Use explicit x86-debug target_link_libraries")
    endforeach()
    file(REMOVE "${probe}/${build_file}")
endforeach()
set(probe "${PROBE_ROOT}/vocabulary")
file(MAKE_DIRECTORY "${probe}/xasm32")
function(x86_debug_test_reject_source source expected)
    file(WRITE "${probe}/xasm32/probe.c" "${source}\n")
    x86_debug_test_reject("${expected}")
endfunction()
x86_debug_test_reject_source("void *pointer = NULL;" "Raw CRT vocabulary")
x86_debug_test_reject_source("#include SELECTED_HEADER" "Computed include")
string(CONCAT raw "int" "64_t")
x86_debug_test_reject_source("size_t count;" "Raw scalar size_t")
x86_debug_test_reject_source("unsigned flag = MEM_COMMIT;" "Platform implementation")
x86_debug_test_reject_source("HANDLE event;" "Platform implementation")
x86_debug_test_reject_source("void f(void) { fclose(0); }" "function/macro bypasses Types")
x86_debug_test_reject_source("${raw} value;" "Raw scalar ${raw}")
x86_debug_test_reject_source("#include \"lib/types/private.h\"" "Private dependency")

file(REMOVE "${probe}/xasm32/probe.c")
file(MAKE_DIRECTORY "${probe}/product")
file(WRITE "${probe}/product/linear.c" "#include \"x86-debug/product/debug_interface.h\"")
x86_debug_test_reject("Forbidden Linear dependency")
file(REMOVE "${probe}/product/linear.c")
