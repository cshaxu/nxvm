if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(READ "${PROJECT_SOURCE_DIR}/cmake/nxvm/NxvmProduct.cmake" cmake_source)
file(READ "${PROJECT_SOURCE_DIR}/CMakePresets.json" presets_source)

foreach(forbidden "add_vm_task_artifact" "add_vm_version_artifact")
    string(FIND "${cmake_source}" "${forbidden}" position)
    if(NOT position EQUAL -1)
        message(FATAL_ERROR "Historical artifact target helper remains: ${forbidden}")
    endif()
endforeach()

if(NOT DEFINED PROJECT_CURRENT_ARTIFACT_GRAPH OR
        NOT EXISTS "${PROJECT_CURRENT_ARTIFACT_GRAPH}")
    message(FATAL_ERROR "The configured selected-product graph is required")
endif()
file(READ "${PROJECT_CURRENT_ARTIFACT_GRAPH}" graph)
string(REPLACE "\n" "" graph "${graph}")
set(current_targets)
foreach(target IN LISTS graph)
    if(target MATCHES "^dll-(nxvm|5160|5170)$")
        list(APPEND current_targets "${target}")
    endif()
endforeach()
list(LENGTH current_targets current_target_count)
if(NOT current_target_count EQUAL 1)
    message(FATAL_ERROR
        "Expected exactly one current artifact target; found ${current_target_count}")
endif()
list(GET current_targets 0 current_target)
file(STRINGS "${PROJECT_SOURCE_DIR}/src/nxvm_backend_interface.h"
    version_declaration REGEX "^#define NXVM_BACKEND_ABI ")
if(NOT version_declaration MATCHES "^#define NXVM_BACKEND_ABI \"([0-9]+)\\.([0-9]+)\\.([0-9]+)[.]([0-9]+)[.]([0-9]+)\"$")
    message(FATAL_ERROR "Invalid current product version declaration")
endif()
string(REGEX REPLACE "^my" "" stem "${PROJECT_CURRENT_APP}")
set(expected_target "dll-${stem}")
if(NOT current_target STREQUAL expected_target)
    message(FATAL_ERROR "Selected graph target disagrees with the product selection")
endif()
string(FIND "${cmake_source}"
    [=[add_current_vm_artifact("${PROJECT_CURRENT_VM_ARTIFACT_TARGET}" "${NXVM_PC_PRODUCT_VERSION}")]=]
    source_position)
if(source_position EQUAL -1)
    message(FATAL_ERROR "Selected graph target has no current artifact declaration")
endif()

# The repository's GCC presets select the default PC, not every custom App.
# Check their target against that configuration, not against the XT cutover.
if(PROJECT_CURRENT_PROFILE STREQUAL "default-pc-at-80386-1440k-hdd")
    string(FIND "${presets_source}" "\"targets\": [\"${current_target}\"]"
        preset_position)
    if(preset_position EQUAL -1)
        message(FATAL_ERROR "The current GCC preset does not name ${current_target}")
    endif()
endif()

message("CURRENT-ARTIFACT-TARGET:${current_target}:OK")
