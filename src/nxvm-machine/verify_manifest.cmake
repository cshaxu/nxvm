if(NOT DEFINED CORPUS_ROOT)
    set(CORPUS_ROOT "${CMAKE_CURRENT_LIST_DIR}")
endif()
include("${CMAKE_CURRENT_LIST_DIR}/../nxvm-hardware/verify_manifest.cmake")
