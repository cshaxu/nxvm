if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/chips/video/video.c" vadp_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/chips/video/video.h" vadp_header)

string(FIND "${vadp_header}" "(IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_EGA_LAST + 1u)" count_position)
if(count_position EQUAL -1)
    message(FATAL_ERROR "CRTC storage must include the last supported EGA register")
endif()

string(FIND "${vadp_header}" "#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_EGA_LAST 0x18u" last_position)
if(last_position EQUAL -1)
    message(FATAL_ERROR "CRTC supported EGA range changed without boundary review")
endif()

foreach(required IN ITEMS
    "#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_OFFSET 0x13u"
    "_Static_assert(IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_TOP <"
    "IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_BOTTOM <"
    "IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_START_HIGH + 1u <"
    "IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_HIGH + 1u <"
    "IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_OFFSET < IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_REGISTER_COUNT"
    "index >= IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_REGISTER_COUNT) return LIB_FALSE;"
    "return index <= IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_EGA_LAST;"
    "adapter->data.crtc[high_index]"
    "adapter->data.crtc[low_index]"
    "adapter->data.crtc[adapter->data.crtc_index]")
    string(FIND "${vadp_source}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "CRTC boundary is missing ${required}")
    endif()
endforeach()

string(FIND "${vadp_source}" "!ibmpc_hardware_chips_video_supported_crtc_index(adapter,\n            high_index) ||" word_guard)
string(FIND "${vadp_source}" "!ibmpc_hardware_chips_video_supported_crtc_index(adapter, low_index)" low_guard)
if(word_guard EQUAL -1 OR low_guard EQUAL -1)
    message(FATAL_ERROR "CRTC word access is not predicate guarded")
endif()

string(FIND "${vadp_source}" "!ibmpc_hardware_chips_video_crtc_index_readable(adapter, adapter->data.crtc_index))" read_guard)
string(FIND "${vadp_source}" "!ibmpc_hardware_chips_video_crtc_index_writable(adapter, adapter->data.crtc_index))" write_guard)
if(read_guard EQUAL -1 OR write_guard EQUAL -1)
    message(FATAL_ERROR "port CRTC access is not predicate guarded")
endif()

set(known_bypass "adapter->data.crtc[index]")
if(NOT known_bypass MATCHES "crtc\\[[a-z][a-z_]*\\]")
    message(FATAL_ERROR "verifier self-test no longer recognizes a dynamic CRTC bypass")
endif()

set(dynamic_scan "${vadp_source}")
foreach(allowed IN ITEMS
    "adapter->data.crtc[high_index]"
    "adapter->data.crtc[low_index]"
    "adapter->data.crtc[adapter->data.crtc_index]")
    string(REPLACE "${allowed}" "" dynamic_scan "${dynamic_scan}")
endforeach()
if(dynamic_scan MATCHES "crtc\\[[a-z][a-z_]*\\]" OR
    dynamic_scan MATCHES "crtc\\[adapter")
    message(FATAL_ERROR "found an unclassified dynamic CRTC subscript")
endif()

message("EGA-CRTC-BOUNDARY:OK")
