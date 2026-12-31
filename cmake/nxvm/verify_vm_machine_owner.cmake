if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(READ "${PROJECT_SOURCE_DIR}/CMakeLists.txt" cmake_text)
file(GLOB old_machine_sources "${PROJECT_SOURCE_DIR}/src/app-default/machine/*.[ch]")
if(old_machine_sources)
    message(FATAL_ERROR "obsolete App Machine implementation remains")
endif()
file(GLOB_RECURSE shared_machine_sources
    "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/*.c"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/*.h")
foreach(source IN LISTS shared_machine_sources)
    file(READ "${source}" shared_source)
    if(shared_source MATCHES "#[ \t]*include[ \t]*[\"](app-|exe-)")
        message(FATAL_ERROR "Shared Machine includes App source: ${source}")
    endif()
endforeach()
if(cmake_text MATCHES "vm-composition" OR
        cmake_text MATCHES "src/(vm|app-default/machine)/composition/session")
    message(FATAL_ERROR "obsolete VM composition executor route remains in CMake")
endif()
if(EXISTS "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/composition/session")
    message(FATAL_ERROR "obsolete VM composition executor source root remains")
endif()

file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/machine_interface.h" event_header)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/lifecycle.c" lifecycle_source)
file(READ "${PROJECT_SOURCE_DIR}/src/emulator/product/composition.c" composition_source)

# Common owns the sole lifecycle queue and worker. Product composition constructs
# it from the machine driver, then forwards copied facts to Common Session.
foreach(required IN ITEMS
    "emulator_machine_start"
    "emulator_machine_pause"
    "emulator_machine_reset"
    "emulator_machine_resume"
    "emulator_machine_stop")
    string(FIND "${lifecycle_source}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "VM machine Common lifecycle route lacks ${required}")
    endif()
endforeach()

foreach(required IN ITEMS
    "emulator_machine_create"
    "product->machine.bind")
    string(FIND "${composition_source}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Product Common composition lacks ${required}")
    endif()
endforeach()

string(FIND "${lifecycle_source}" "emulator_machine_create" position)
if(NOT position EQUAL -1)
    message(FATAL_ERROR "ibmpc-hardware/core still constructs Common")
endif()

foreach(required IN ITEMS
    "emulator_machine_set_state_sink"
    "emulator_machine_set_frame_sink"
    "emulator_session_enqueue_runtime_completed"
    "emulator_session_enqueue_frame_completed")
    string(FIND "${composition_source}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Product does not forward Common fact ${required}")
    endif()
endforeach()

foreach(forbidden IN ITEMS "vm_machine_result" "vm_machine_set_result_sink"
    "vm_machine_publish_result" "HWND" "HANDLE")
    string(FIND "${event_header}${lifecycle_source}" "${forbidden}" position)
    if(NOT position EQUAL -1)
        message(FATAL_ERROR "obsolete VM result or native-handle route remains: ${forbidden}")
    endif()
endforeach()

foreach(forbidden IN ITEMS "set_lifecycle_reporter" "set_display_reporter")
    string(FIND "${lifecycle_source}" "${forbidden}" position)
    if(NOT position EQUAL -1)
        message(FATAL_ERROR "obsolete split result callback remains: ${forbidden}")
    endif()
endforeach()

file(GLOB_RECURSE app_sources
    "${PROJECT_SOURCE_DIR}/src/app-default/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-default/*.h"
    "${PROJECT_SOURCE_DIR}/src/app-5160/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-5160/*.h"
    "${PROJECT_SOURCE_DIR}/src/app-5170/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-5170/*.h")
foreach(source IN LISTS app_sources)
    file(RELATIVE_PATH relative "${PROJECT_SOURCE_DIR}/src/app-default" "${source}")
    file(READ "${source}" source_text)
    if(source_text MATCHES "core_machine_(create|destroy|reset|run|request_stop|capture_display_snapshot)")
        message(FATAL_ERROR "direct Core runtime access outside ibmpc-machine/runtime: ${relative}")
    endif()
endforeach()

# A fixed product has one constructor supplied by its build. Cross-profile
# fixture selection must not recreate a production plan registry or union.
file(GLOB_RECURSE profile_plans
    "${PROJECT_SOURCE_DIR}/src/app-default/machine_plan.[ch]"
    "${PROJECT_SOURCE_DIR}/src/app-default/machine_plan.c"
    "${PROJECT_SOURCE_DIR}/src/app-5160/machine_plan.c"
    "${PROJECT_SOURCE_DIR}/src/app-5170/machine_plan.c")
foreach(source IN LISTS profile_plans)
    file(READ "${source}" plan_text)
    if(plan_text MATCHES "union[ \t\r\n]*\\{|VM_PROFILE_MACHINE_PLAN_(DEFAULT|IBM|XT)|config->profile_kind")
        message(FATAL_ERROR "Fixed composition retains model dispatch/storage: ${source}")
    endif()
endforeach()
file(READ "${PROJECT_SOURCE_DIR}/src/app-default/product_binding.c" factory_text)
set(binding_apps app-default app-5160 app-5170)
set(binding_constructors app_default_machine_plan_create_default
    app_5160_machine_plan_create_xt app_5170_machine_plan_create_5170)
foreach(app constructor IN ZIP_LISTS binding_apps binding_constructors)
    file(READ "${PROJECT_SOURCE_DIR}/src/${app}/product_binding.c" binding)
    if(NOT binding MATCHES "\\.prepare = ${constructor}([ \t\r\n]|$)" OR
            binding MATCHES "config->profile_kind|vm_profile_machine_plan_create\\(")
        message(FATAL_ERROR "${app} does not bind its fixed ${constructor} constructor")
    endif()
    if(app STREQUAL "app-5160" AND
            NOT binding MATCHES "\\.name = \"ibm-5160-model-268\"")
        message(FATAL_ERROR "XT fixed Product identity is not preserved")
    endif()
endforeach()

file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/input_interface.h" input_contract)
if(input_contract MATCHES "profile_kind|VM_MACHINE_PROFILE_(DEFAULT|IBM)|app-default/")
    message(FATAL_ERROR "Machine value contract retains identity or model-specific observations")
endif()

foreach(retired IN ITEMS machine_plan.h machine_plan_interface.h selection_interface.h)
    if(EXISTS "${PROJECT_SOURCE_DIR}/src/app-default/profiles/${retired}")
        message(FATAL_ERROR "Generic App construction mechanism remains: ${retired}")
    endif()
endforeach()
file(GLOB_RECURSE app_profile_sources
    "${PROJECT_SOURCE_DIR}/src/app-default/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-default/*.h"
    "${PROJECT_SOURCE_DIR}/src/app-5160/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-5160/*.h"
    "${PROJECT_SOURCE_DIR}/src/app-5170/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-5170/*.h")
foreach(source IN LISTS app_profile_sources)
    file(READ "${source}" source_text)
    if(source_text MATCHES "image\\[index \\* 2u\\]|even_bytes\\[logical >> 1u\\]")
        message(FATAL_ERROR "App retains duplicate ROM byte interleave: ${source}")
    endif()
    if(source_text MATCHES "vm_profile_machine_plan_(validate|publish|destroy|describe|core_config_get|timing_rules_get|topology_get|firmware_provider_get|firmware_context_get|materialize\\(|hdc_present|external_firmware)|vm_profile_name\\(")
        message(FATAL_ERROR "Retired shared App plan path remains: ${source}")
    endif()
endforeach()
if(EXISTS "${PROJECT_SOURCE_DIR}/src/app-default/config.c" OR
        EXISTS "${PROJECT_SOURCE_DIR}/src/app-default/profiles/machine_factory.c" OR
        EXISTS "${PROJECT_SOURCE_DIR}/src/app-default/profiles/machine_factory_interface.h" OR
        factory_text MATCHES "ibmpc_machine_runtime_create|vm_machine_runtime_config|vm_app_read_(information|speed)")
    message(FATAL_ERROR "App retains shared factory/Product adaptation")
endif()

message(STATUS "M5 NXVM machine Common-owner and copied-fact boundary verified")
