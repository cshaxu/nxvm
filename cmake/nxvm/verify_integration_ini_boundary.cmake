if(NOT DEFINED PROJECT_SOURCE_DIR OR NOT EXISTS "${PROJECT_SOURCE_DIR}/test/app-nxvm/integration")
    message(FATAL_ERROR "integration source root is required.")
endif()

file(GLOB_RECURSE integration_sources
    "${PROJECT_SOURCE_DIR}/test/app-nxvm/integration/*.c"
    "${PROJECT_SOURCE_DIR}/test/app-nxvm/integration/*.h"
    "${PROJECT_SOURCE_DIR}/test/app-my5160/integration/*.c"
    "${PROJECT_SOURCE_DIR}/test/app-my5160/integration/*.h"
    "${PROJECT_SOURCE_DIR}/test/app-my5170/integration/*.c"
    "${PROJECT_SOURCE_DIR}/test/app-my5170/integration/*.h")
foreach(source IN LISTS integration_sources)
    file(READ "${source}" text)
    if(text MATCHES "CopyFileA|session-floppy-[^\"]*\\.img|session-fixed-disk-[^\"]*\\.img|open_with_media_transform")
        message(FATAL_ERROR
            "integration must use the INI-declared VM media overlay, not copied media: ${source}")
    endif()
    # The session owner lives outside the App integration trees.
    if(text MATCHES "nxvm_machine_runtime_create[ \t\r\n]*\\(")
        message(FATAL_ERROR "integration must open only through the INI session owner: ${source}")
    endif()
    if(text MATCHES "nxvm_machine_runtime_config[ \t\r\n]")
        message(FATAL_ERROR "integration must not construct a session config: ${source}")
    endif()
    if(source MATCHES "\\.c$" AND NOT text MATCHES
        "nxvm_product_test_setup_ini_session_|nxvm_product_composition_ini_load|test_console_process_run")
        message(FATAL_ERROR "integration lacks an INI session consumer: ${source}")
    endif()
endforeach()
file(READ "${PROJECT_SOURCE_DIR}/test/app-nxvm/diagnostic/product/nxvm_deployed_boot_probe.c" probe)
if(NOT probe MATCHES "test_console_open\\(&child, argv\\[1\\], argv\\[2\\]\\)" OR
   probe MATCHES "nxvm_(hardware_board_base|machine_runtime)_create[ \t\r\n]*\\(|nxvm_product_test_setup_ini_session_")
    message(FATAL_ERROR "Deployed probe must launch the real product beside its INI.")
endif()
file(GLOB_RECURSE unit_sources
    "${PROJECT_SOURCE_DIR}/test/app-nxvm/*.c"
    "${PROJECT_SOURCE_DIR}/test/app-nxvm/*.h"
    "${PROJECT_SOURCE_DIR}/test/nxvm-machine/runtime/*.c"
    "${PROJECT_SOURCE_DIR}/test/nxvm-machine/runtime/*.h"
    "${PROJECT_SOURCE_DIR}/test/nxvm-hardware/board-base/*.c"
    "${PROJECT_SOURCE_DIR}/test/nxvm-hardware/board-base/*.h"
    "${PROJECT_SOURCE_DIR}/test/app-my5160/*.c"
    "${PROJECT_SOURCE_DIR}/test/app-my5160/*.h"
    "${PROJECT_SOURCE_DIR}/test/app-my5170/*.c"
    "${PROJECT_SOURCE_DIR}/test/app-my5170/*.h")
list(FILTER unit_sources EXCLUDE REGEX "/test/app-[^/]+/(integration|support|diagnostic)/")
foreach(source IN LISTS unit_sources)
    file(READ "${source}" text)
    if(text MATCHES "GetFileAttributesA|CopyFileA|CreateFile")
        message(FATAL_ERROR
            "Repository-only unit test must not load an external asset: ${source}")
    endif()
endforeach()
file(READ "${PROJECT_SOURCE_DIR}/CMakeLists.txt" cmake_text)
file(READ "${PROJECT_SOURCE_DIR}/cmake/nxvm/NxvmProduct.cmake" product_cmake_text)
if(product_cmake_text MATCHES "configure_file\\([^)]*NXVM\\.ini" OR
   NOT product_cmake_text MATCHES "set\\(directory \"\\$\\{NXVM_PRODUCT_ARTIFACT_DIRECTORY\\}\"\\)" OR
   NOT product_cmake_text MATCHES "set\\(PROJECT_CURRENT_VM_RUNTIME_PATH \"\\$\\{directory\\}/\\$\\{task_artifact_filename\\}\"" OR
   NOT product_cmake_text MATCHES "project_add_test\\(\\$\\{target\\} integration[ \t\r\n]+\"\\$\\{project_console_runtime_directory\\}\"")
    message(FATAL_ERROR
        "Console integration must launch the deployed EXE beside its owner INI, not a copied build-tree INI.")
endif()
if(cmake_text MATCHES "project_add_test\\([^\\n]*integration[^\\n]*(PROJECT_FDD_SMOKE_IMAGE|PROJECT_M1_FDD_SMOKE_IMAGE|PROJECT_HDD_SMOKE_IMAGE)")
    message(FATAL_ERROR
        "integration must be registered through the INI helper, not a media path.")
endif()
set(session_documents)
foreach(app IN ITEMS my5160 my5170 nxvm)
    file(READ "${PROJECT_SOURCE_DIR}/src/app-${app}/CMakeLists.txt" app_build)
    string(TOUPPER "${app}" app_id)
    file(READ "${PROJECT_SOURCE_DIR}/src/app-${app}/main.c" app_entry)
    if(NOT app_build MATCHES "set\\(NXVM_PRODUCT_ARTIFACT_NAME ${app}\\)" OR
       NOT app_build MATCHES "set\\(NXVM_PRODUCT_INI_NAME ${app}\\.ini\\)" OR
       NOT app_entry MATCHES "nxvm_product_composition_run\\(APP_${app_id}_PRODUCT_NAME, APP_${app_id}_PRODUCT_INI_NAME,")
        message(FATAL_ERROR "App must explicitly provide its publication/INI identity: ${app}")
    endif()
    file(GLOB app_ini_names RELATIVE "${PROJECT_SOURCE_DIR}/assets/${app}"
        "${PROJECT_SOURCE_DIR}/assets/${app}/*.ini")
    if(NOT app_ini_names STREQUAL "${app}.ini")
        message(FATAL_ERROR "Exactly one lowercase product INI is required: ${app}")
    endif()
    list(APPEND session_documents "${PROJECT_SOURCE_DIR}/assets/${app}/${app}.ini")
endforeach()
file(GLOB legacy_session_documents "${PROJECT_SOURCE_DIR}/assets/nxvm/*/*.yaml")
if(NOT legacy_session_documents STREQUAL "")
    message(FATAL_ERROR "YAML product-session variants must not remain.")
endif()
foreach(session_document IN LISTS session_documents)
    file(READ "${session_document}" text)
    if(text MATCHES "(bios|video|cmos|font|profile|cpu|firmware)[ 	]*=")
        message(FATAL_ERROR
            "INI must not select firmware or a machine profile: ${session_document}")
    endif()
    if(NOT text MATCHES "\\[media\\]")
        message(FATAL_ERROR "INI must have a media section: ${session_document}")
    endif()
endforeach()
message(STATUS "INTEGRATION-INI-BOUNDARY:OK")
