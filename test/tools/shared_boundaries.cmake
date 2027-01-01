cmake_minimum_required(VERSION 3.23)
# The portable suites know only five layers. Exercise NXVM's extended policy
# on the same trees, including inactive CMake branches and private fixtures.
get_filename_component(tests "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
function(check_layer TEST_LAYER)
    # In joint runs each portable suite owns its source pass. Always check NXVM build edges.
    set(build_edges_only "$ENV{NXVM_COMMON_BOUNDARIES}")
    set(TEST_ROOT "${tests}/${TEST_LAYER}")
    set(TEST_SOURCE_ROOT "${tests}/../src/${TEST_LAYER}")
    include("${tests}/verify_test_boundaries.cmake")
endfunction()
foreach(layer IN ITEMS lib kvm emulator x86-debug ibmpc-product)
    check_layer("${layer}")
endforeach()
