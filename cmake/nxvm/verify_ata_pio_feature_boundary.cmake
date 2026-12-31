if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/chips/hdc/hdc.c" hdc_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/hdc.c" hdc_adapter)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/pc_at_profile_interface.h"
    profile_header)
file(READ "${PROJECT_SOURCE_DIR}/src/app-default/machine_config.c"
    profile_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/pc_at_preparation.c"
    plan_source)
file(READ "${PROJECT_SOURCE_DIR}/test/ibmpc-hardware/board-base/board_hdc_smoke.c"
    core_fixture)

if(hdc_source MATCHES "#include[ \t]+\"(vm|app-default)/")
    message(FATAL_ERROR "Shared HDC controller retains a product include")
endif()

if(core_fixture MATCHES "#include[ \t]+\"vm/")
    message(FATAL_ERROR "Core ATA fixture retains VM vocabulary")
endif()
foreach(required IN ITEMS "ibmpc_hardware_board_base_configure_hdc"
    "ibmpc_hardware_board_base_hdc_topology" "CORE-HDC-MEDIA:OK")
    string(FIND "${core_fixture}" "${required}" fixture_position)
    if(fixture_position EQUAL -1)
        message(FATAL_ERROR "Core ATA fixture is incomplete: ${required}")
    endif()
endforeach()

foreach(forbidden IN ITEMS "core_machine_memory_" "vm_profile_default_firmware"
    "time(" "localtime(" "GetTickCount" "QueryPerformanceCounter"
    "core_machine_pic_set_irq" "t_hdd" "ibmpc_machine_media_hdd" "pImgBase" "flagDiskExist"
    "flagReadOnly" "vm_machine_hdd_")
    string(FIND "${hdc_source}" "${forbidden}" position)
    if(NOT position EQUAL -1)
        message(FATAL_ERROR "ATA PIO crosses its owner boundary: ${forbidden}")
    endif()
endforeach()

foreach(required IN ITEMS "ibmpc_hardware_chips_hdc_resolve_sector"
    "ibmpc_hardware_chips_hdc_lba" "ibmpc_hardware_chips_hdc_selected_master"
    "IBMPC_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_NIEN" "IBMPC_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_SRST"
    "ibmpc_hardware_chips_hdc_clear_irq" "hdc->connect.query" "hdc->connect.read"
    "hdc->connect.write")
    string(FIND "${hdc_source}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "ATA PIO feature contract is incomplete: ${required}")
    endif()
endforeach()

foreach(required IN ITEMS "ibmpc_hardware_board_base_pic_irq_source_assert" "ibmpc_hardware_board_base_media_query"
    "ibmpc_hardware_board_base_media_read_record" "ibmpc_hardware_board_base_media_write_record" "ibmpc_hardware_chips_hdc_create"
    "ibmpc_hardware_chips_hdc_destroy" "ibmpc_hardware_chips_hdc_read" "ibmpc_hardware_chips_hdc_write")
    string(FIND "${hdc_adapter}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "HDC board attachment is incomplete: ${required}")
    endif()
endforeach()
foreach(forbidden IN ITEMS "x86_hdc_load_lba_sector"
    "x86_hdc_store_lba_sector" "x86_hdc_load_chs_sector"
    "x86_hdc_store_chs_sector")
    string(FIND "${hdc_source}" "${forbidden}" position)
    if(NOT position EQUAL -1)
        message(FATAL_ERROR "ATA PIO retains a duplicate sector path: ${forbidden}")
    endif()
endforeach()

foreach(required IN ITEMS "ibmpc_hardware_board_base_hdc_config hdc"
    "IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO" "lba28_supported")
    string(FIND "${profile_header}${profile_source}" "${required}" profile_position)
    if(profile_position EQUAL -1)
        message(FATAL_ERROR "ATA PIO personality declaration is incomplete: ${required}")
    endif()
endforeach()

string(FIND "${plan_source}" "ibmpc_hardware_board_base_plan_configure_hdc" lba_mapping_position)
if(lba_mapping_position EQUAL -1)
    message(FATAL_ERROR "ATA PIO composition omits the Core plan personality")
endif()
string(FIND "${plan_source}" "&profile->hdc" lba_mapping_position)
if(lba_mapping_position EQUAL -1)
    message(FATAL_ERROR "ATA PIO plan omits the copied profile personality")
endif()

foreach(required IN ITEMS "descriptor->hdc.protocol == IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO"
    "descriptor->hdc.bus.task_file.lba28_supported")
    string(FIND "${profile_source}" "${required}" profile_policy_position)
    if(profile_policy_position EQUAL -1)
        message(FATAL_ERROR "ATA PIO profile policy is incomplete: ${required}")
    endif()
endforeach()

message("ATA-PIO-FEATURE-BOUNDARY:OK")
