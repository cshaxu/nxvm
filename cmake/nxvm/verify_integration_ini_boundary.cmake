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
        "nxvm_product_test_setup_ini_session_|nxvm_product_test_setup_ini_load|test_console_process_run")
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
   NOT product_cmake_text MATCHES "assets/[$]<TARGET_FILE_NAME:app-host>" OR
   NOT product_cmake_text MATCHES "assets/[$]<TARGET_FILE_NAME:[$][{]PROJECT_CURRENT_VM_ARTIFACT_TARGET[}]>" OR
   NOT product_cmake_text MATCHES "project_add_test[(][$][{]target[}] integration CMAKE_SCRIPT" OR
   NOT product_cmake_text MATCHES "-DINI=[$][{]NXVM_PRODUCT_FIXTURE[}]/nxvm[.]ini")
    message(FATAL_ERROR "Console integration must test the matched assets pair with its isolated INI.")
endif()
if(cmake_text MATCHES "project_add_test\\([^\\n]*integration[^\\n]*(PROJECT_FDD_SMOKE_IMAGE|PROJECT_M1_FDD_SMOKE_IMAGE|PROJECT_HDD_SMOKE_IMAGE)")
    message(FATAL_ERROR "Integration must be registered through the INI helper, not a media path.")
endif()
foreach(app IN ITEMS my5160 my5170 nxvm)
    file(READ "${PROJECT_SOURCE_DIR}/src/app-${app}/CMakeLists.txt" app_build)
    file(READ "${PROJECT_SOURCE_DIR}/src/app-${app}/main.c" app_entry)
    if(NOT app_build MATCHES "set[(]NXVM_PRODUCT_ARTIFACT_NAME ${app}[)]" OR
       NOT app_build MATCHES "test/app-${app}/integration" OR
       NOT app_entry MATCHES "NXVM_BACKEND_DEFINE[(]\"${app}\"" OR
       NOT app_entry MATCHES "nxvm_pc_backend_run[(]" OR app_entry MATCHES "[.]ini\"")
        message(FATAL_ERROR "Missing VM identity or unexpected local INI selection: ${app}")
    endif()
    file(GLOB retired "${PROJECT_SOURCE_DIR}/assets/${app}/*.ini"
        "${PROJECT_SOURCE_DIR}/assets/${app}/*/*.yaml")
    if(retired)
        message(FATAL_ERROR "Retired product configuration remains: ${retired}")
    endif()
    set(session_document "${PROJECT_SOURCE_DIR}/test/app-${app}/integration/nxvm.ini")
    file(READ "${session_document}" text)
    if(text MATCHES "(bios|video|cmos|font|profile|cpu|firmware)[ \t]*=" OR
       NOT text MATCHES "\\[vm\\]" OR NOT text MATCHES "backend=${app}64[.]dll" OR
       NOT text MATCHES "\\[machine\\]" OR NOT text MATCHES "floppy_disk0=" OR
       text MATCHES "\\[(media|presentation)\\]")
        message(FATAL_ERROR "Expected host and machine fields in ${session_document}")
    endif()
endforeach()
message(STATUS "INTEGRATION-INI-BOUNDARY:OK")
