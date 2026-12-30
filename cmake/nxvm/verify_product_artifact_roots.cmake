cmake_minimum_required(VERSION 4.4.1)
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
    set(${output} "${CMAKE_MATCH_1}[.]${CMAKE_MATCH_2}[.]${CMAKE_MATCH_3}" PARENT_SCOPE)
endfunction()

# Keep the installed matrix independent of candidate generation. A release
# must supply both hosts, every applicable backend and a single user INI.
product_version(src/nxvm-product/composition/version.h pc_version)
foreach(app IN ITEMS mynes myraidenii)
    product_version("src/app-${app}/product/version_interface.h" ${app}_version)
endforeach()
set(root "${PROJECT_SOURCE_DIR}/assets")
set(expected nxvm.ini nxvm32.exe nxvm64.exe runoswhp.dll)
set(apps nxvm my5160 my5170 myob300 mypc110 mynes myraidenii)
foreach(app IN LISTS apps)
    list(APPEND expected "${app}32.dll" "${app}64.dll")
    if(app IN_LIST repository_whp_products)
        list(APPEND expected "${app}whp.dll")
    endif()
endforeach()
file(GLOB actual LIST_DIRECTORIES false RELATIVE "${root}"
    "${root}/*.dll" "${root}/*.exe" "${root}/*.ini")
list(SORT actual)
list(SORT expected)
if(NOT actual STREQUAL expected OR IS_SYMLINK "${root}")
    message(FATAL_ERROR "Expected flat releases ${expected}, found ${actual}")
endif()
foreach(app IN LISTS apps ITEMS runos)
    file(GLOB old "${root}/${app}/*.exe" "${root}/${app}/*.dll")
    if(old OR (NOT app STREQUAL "runos" AND EXISTS "${root}/${app}/${app}.ini"))
        message(FATAL_ERROR "Legacy ${app} product image or configuration remains: ${old}")
    endif()
endforeach()

function(verify_image name)
    set(PROJECT_ARTIFACT_PATH "${root}/${name}")
    if(IS_SYMLINK "${PROJECT_ARTIFACT_PATH}")
        message(FATAL_ERROR "Redirected release: ${name}")
    endif()
    if(name STREQUAL "nxvm.ini")
        return()
    endif()
    if(name MATCHES "32[.]")
        set(PROJECT_ARTIFACT_ARCHITECTURE x86)
    else()
        set(PROJECT_ARTIFACT_ARCHITECTURE x64)
    endif()
    include("${PROJECT_SOURCE_DIR}/cmake/verify_artifact_architecture.cmake")
    # The verified PE signature starts the shared 26-byte header above.
    string(SUBSTRING "${pe_header}" 46 2 flags)
    math(EXPR dll "0x${flags} & 0x20")
    if((dll AND NOT name MATCHES "[.]dll$") OR (NOT dll AND name MATCHES "[.]dll$"))
        message(FATAL_ERROR "Wrong image type for ${name}")
    endif()
    if(dll)
        if(name MATCHES "^(mynes|myraidenii)")
            set(revision "${${CMAKE_MATCH_1}_version}")
        elseif(name STREQUAL "runoswhp.dll")
            set(revision "RunOS ")
        else()
            set(revision "${pc_version}")
        endif()
        file(STRINGS "${PROJECT_ARTIFACT_PATH}" stamp REGEX "${revision}" LIMIT_COUNT 1)
        if(NOT stamp)
            message(FATAL_ERROR "Missing product revision ${revision} in ${name}")
        endif()
    endif()
    file(STRINGS "${PROJECT_ARTIFACT_PATH}" entries REGEX "WHvRunVirtualProcessor" LIMIT_COUNT 1)
    if((name MATCHES "whp[.]dll$" AND NOT entries) OR
       (NOT name MATCHES "whp[.]dll$" AND entries))
        message(FATAL_ERROR "Unexpected VP entry status for ${name}")
    endif()
endfunction()

foreach(name IN LISTS expected)
    verify_image("${name}")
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
