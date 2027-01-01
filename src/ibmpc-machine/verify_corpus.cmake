cmake_minimum_required(VERSION 3.23)
if(NOT DEFINED CORPUS_ROOT)
    set(CORPUS_ROOT "${CMAKE_CURRENT_LIST_DIR}")
endif()
set(NXVM_CHECK_PACKAGE ibmpc-machine)
set(owners runtime media backend)
# The leaf libraries use Board value declarations but no Board implementation.
set(edges_media lib/types lib/storage)
set(edges_runtime ibmpc-machine/media ibmpc-hardware/adapter lib/types lib/base lib/storage kvm/types kvm/base emulator/machine
    x86-core-base/machine x86-debug/product ibmpc-hardware/board-base ibmpc-hardware/chips/video)
set(edges_backend emulator/product lib/types lib/base lib/storage
    lib/ini ibmpc-product ibmpc-machine/runtime)
set(local_headers "ibmpc-machine/(runtime|media|backend)|")
set(edge_backend "exe-nxvm/nxvm_backend_interface.h")
set(edge_media "ibmpc-hardware/board-base/media_interface.h")
foreach(target IN ITEMS ibmpc-machine-backend ibmpc-machine-backend-exact)
    set(mapped_${target} ibmpc-machine/backend)
endforeach()
set(mapped_ibmpc-machine-media ibmpc-machine/media)
set(mapped_ibmpc-machine ibmpc-machine/runtime)
function(ibmpc_machine_build build)
    if(build STREQUAL "${CORPUS_ROOT}/backend/build.cmake")
        # These two App composition helpers link caller-owned targets, not
        # package libraries. All other links still pass the package edge gate.
        string(REPLACE "target_link_libraries(\${target} PRIVATE lib-types)" ""
            build_source "${build_source}")
        string(REPLACE "target_link_libraries(\${target} PRIVATE \${ARGN})" ""
            build_source "${build_source}")
        set(build_source "${build_source}" PARENT_SCOPE)
    endif()
endfunction()
set(build_policy ibmpc_machine_build)
include("${CMAKE_CURRENT_LIST_DIR}/../ibmpc-hardware/verify_corpus.cmake")
