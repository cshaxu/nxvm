if(NOT DEFINED CORPUS_ROOT OR NOT DEFINED PROBE_ROOT)
    message(FATAL_ERROR "CORPUS_ROOT and PROBE_ROOT are required")
endif()
include("${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_diagnostic.cmake")
lib_test_forbidden_links("${CORPUS_ROOT}" "${PROBE_ROOT}/edges" "Forbidden ibmpc-product edge"
    "target_link_libraries(ibmpc-product-floppy PRIVATE x86-debug-product)"
    "target_link_libraries(ibmpc-product-entry PUBLIC ibmpc-product-floppy)"
    "target_link_libraries(ibmpc-product-entry PUBLIC emulator-product)"
    "target_link_libraries(ibmpc-product INTERFACE kvm-session)"
    "target_link_libraries(ibmpc-product INTERFACE lib-base)"
    "target_link_libraries(ibmpc-product-command PRIVATE ibmpc-product-hotkey)"
    "target_link_libraries(ibmpc-product-hotkey PRIVATE ibmpc-product-command)"
    "target_link_libraries(ibmpc-product-hotkey PRIVATE emulator-product)"
    "target_link_libraries(ibmpc-product-command PRIVATE emulator-product)"
    "target_link_libraries(ibmpc-product-hotkey PRIVATE ibmpc-product-entry)"
    "target_link_libraries(ibmpc-product-hotkey PRIVATE x86-debug-product)")
set(verifier "${CORPUS_ROOT}/verify_corpus.cmake")
function(ibmpc_product_test_reject expected)
    set(CORPUS_ROOT "${probe}")
    lib_test_verify("${expected}" include "${verifier}")
endfunction()
foreach(path IN ITEMS product/probe.c product/nested/probe.c)
    set(probe "${PROBE_ROOT}/layout")
    file(MAKE_DIRECTORY "${probe}/product/nested")
    file(WRITE "${probe}/CMakeLists.txt" "")
    file(WRITE "${probe}/${path}" "/* Unowned source must not be skipped. */\n")
    ibmpc_product_test_reject("Noncanonical ibmpc-product source")
    file(REMOVE "${probe}/${path}")
endforeach()

# Included and nested build descriptions obey the same package boundaries.
set(probe "${PROBE_ROOT}/build-bypass")
file(REMOVE_RECURSE "${probe}")
file(MAKE_DIRECTORY "${probe}/nested")
configure_file("${CORPUS_ROOT}/CMakeLists.txt" "${probe}/CMakeLists.txt" COPYONLY)
foreach(build_file IN ITEMS nested/CMakeLists.txt nested/links.cmake)
    file(APPEND "${probe}/CMakeLists.txt" "\ninclude(${build_file})\n")
    foreach(statement IN ITEMS
            "TaRgEt_LiNk_LiBrArIeS(ibmpc-product PRIVATE lib-base)"
            "LINK_LIBRARIES(lib-base)"
            "set_property(TARGET ibmpc-product APPEND PROPERTY LINK_LIBRARIES\n lib-base)"
            "set_target_properties(ibmpc-product PROPERTIES INTERFACE_LINK_LIBRARIES\n lib-base)")
        file(WRITE "${probe}/${build_file}" "${statement}\n")
        ibmpc_product_test_reject("Forbidden ibmpc-product edge|Use explicit ibmpc-product target_link_libraries")
    endforeach()
    file(REMOVE "${probe}/${build_file}")
endforeach()
set(probe "${PROBE_ROOT}/vocabulary")
file(MAKE_DIRECTORY "${probe}")
function(ibmpc_product_test_reject_source source expected)
    file(WRITE "${probe}/probe.c" "${source}\n")
    ibmpc_product_test_reject("${expected}")
endfunction()
ibmpc_product_test_reject_source("provider.handle_hotkey = dispatch;" "Only PC Entry")
ibmpc_product_test_reject_source("provider->handle_hotkey\n = dispatch;" "Only PC Entry")
ibmpc_product_test_reject_source("void *pointer = NULL;" "Raw CRT vocabulary")
ibmpc_product_test_reject_source("#include \"kvm/session/other_interface.h\"" "Forbidden ibmpc-product edge")
ibmpc_product_test_reject_source("#include SELECTED_HEADER" "Computed include")
string(CONCAT raw "int" "64_t")
ibmpc_product_test_reject_source("size_t count;" "Raw scalar size_t")
ibmpc_product_test_reject_source("unsigned flag = MEM_COMMIT;" "Platform implementation")
ibmpc_product_test_reject_source("HANDLE event;" "Platform implementation")
ibmpc_product_test_reject_source("void f(void) { fclose(0); }" "function/macro bypasses Types")
ibmpc_product_test_reject_source("${raw} value;" "Raw scalar ${raw}")
ibmpc_product_test_reject_source("#include \"lib/types/private.h\"" "Private dependency")

set(probe "${PROBE_ROOT}/policy")
file(MAKE_DIRECTORY "${probe}")
foreach(pair IN ITEMS "floppy.c entry_interface.h" "command.c floppy_interface.h"
        "hotkey.c entry_interface.h" "hotkey_interface.h command_interface.h"
        "hotkey_policy_interface.h extensions_interface.h" "floppy_interface.h hotkey_policy_interface.h"
        "command_extensions_interface.h hotkey_interface.h" "command_interface.h extensions_interface.h"
        "hotkey_policy.c command_interface.h" "extensions_interface.h entry_interface.h"
        "extensions_interface.h command_interface.h" "command.c entry_interface.h" "command_interface.h hotkey_interface.h")
    string(REPLACE " " ";" fields "${pair}")
    list(GET fields 0 source)
    list(GET fields 1 header)
    file(WRITE "${probe}/${source}" "#include \"ibmpc-product/${header}\"\n")
    ibmpc_product_test_reject("Forbidden PC policy include")
    file(REMOVE "${probe}/${source}")
endforeach()
file(WRITE "${probe}/hotkey.c" "#include \"x86-debug/product/debug_interface.h\"\n")
ibmpc_product_test_reject("Forbidden PC policy include")
file(REMOVE "${probe}/hotkey.c")
