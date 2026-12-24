cmake_minimum_required(VERSION 3.23)
if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

include("${PROJECT_SOURCE_DIR}/cmake/PublishProducts.cmake")

function(product_version header output)
    file(READ "${PROJECT_SOURCE_DIR}/${header}" text)
    set(marker "_PRODUCT_VERSION")
    if(header STREQUAL "src/nxvm-product/composition/version.h")
        set(marker "#define NXVM_PRODUCT_COMPOSITION_VERSION")
    endif()
    if(NOT text MATCHES "${marker} \"([0-9]+)\\.([0-9]+)\\.([0-9][0-9][0-9][0-9])\"")
        message(FATAL_ERROR "Missing release version in ${header}")
    endif()
    set(${output} "${CMAKE_MATCH_1}_${CMAKE_MATCH_2}_${CMAKE_MATCH_3}" PARENT_SCOPE)
endfunction()

function(verify_product app stem)
    set(root "${PROJECT_SOURCE_DIR}/assets/${app}")
    file(GLOB actual RELATIVE "${root}" "${root}/*.exe")
    set(variants x86 x64)
    if(app IN_LIST repository_whp_products)
        list(APPEND variants whp)
    endif()
    set(expected "")
    foreach(variant IN LISTS variants)
        set(name "${stem}_${variant}.exe")
        list(APPEND expected "${name}")
        set(PROJECT_ARTIFACT_PATH "${root}/${name}")
        set(PROJECT_ARTIFACT_ARCHITECTURE "${variant}")
        if(variant STREQUAL "whp")
            set(PROJECT_ARTIFACT_ARCHITECTURE x64)
        endif()
        include("${PROJECT_SOURCE_DIR}/cmake/verify_artifact_architecture.cmake")
        file(STRINGS "${PROJECT_ARTIFACT_PATH}" entries REGEX "WHvRunVirtualProcessor" LIMIT_COUNT 1)
        if((variant STREQUAL "whp" AND NOT entries) OR
           (NOT variant STREQUAL "whp" AND entries))
            message(FATAL_ERROR "Unexpected VP entry status for ${name}")
        endif()
    endforeach()
    list(SORT actual)
    list(SORT expected)
    if(NOT actual STREQUAL expected)
        message(FATAL_ERROR "Expected ${expected} for ${app}, found ${actual}")
    endif()
endfunction()

product_version(src/nxvm-product/composition/version.h pc_version)
foreach(app IN ITEMS my5160 my5170 nxvm myob300)
    verify_product(${app} "${app}_${pc_version}")
endforeach()
verify_product(mypc110 mypc110)
foreach(app IN ITEMS mynes myraidenii)
    product_version("src/app-${app}/product/version_interface.h" version)
    verify_product(${app} "${app}_${version}")
endforeach()

foreach(retired_artifact_root IN ITEMS "assets/binary-nxvm" "assets/binary-mynes")
    if(EXISTS "${PROJECT_SOURCE_DIR}/${retired_artifact_root}")
        message(FATAL_ERROR "Retired product artifact root remains: ${retired_artifact_root}")
    endif()
endforeach()

set(project_live_path_authorities
    ".gitignore"
    "cmake/nxvm/NxvmProduct.cmake"
    "cmake/PublishProduct.cmake"
    "src/nxvm-product/composition/verify_artifact_optimized.cmake"
    "cmake/nxvm/verify_integration_ini_boundary.cmake"
    "src/app-mynes/product/CMakeLists.txt"
    "tools/nxvm/README.md"
    "docs/rules/DOCUMENT.md"
    "docs/rules/EXECUTION.md"
    "docs/nxvm/design/ARCHITECTURE.md"
    "docs/nxvm/design/CODING.md")
foreach(project_live_path_authority IN LISTS project_live_path_authorities)
    file(READ "${PROJECT_SOURCE_DIR}/${project_live_path_authority}" project_live_path_content)
    if(project_live_path_content MATCHES "assets/binary-(nxvm|mynes)")
        message(FATAL_ERROR "Retired artifact path remains in ${project_live_path_authority}")
    endif()
endforeach()

file(READ "${PROJECT_SOURCE_DIR}/cmake/PublishProduct.cmake" project_deployment)
if(project_deployment MATCHES "file\\([ \t\r\n]*(WRITE|APPEND)[ \t\r\n]")
    message(FATAL_ERROR "EXE deployment must not write owner configuration files")
endif()

message(STATUS "PRODUCT-ARTIFACT-ROOTS:OK")
