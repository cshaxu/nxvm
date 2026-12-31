cmake_minimum_required(VERSION 3.23...3.29)
if(NOT DEFINED LIBRARY_ROOT OR NOT DEFINED TEST_WORK_DIR)
    message(FATAL_ERROR "LIBRARY_ROOT and TEST_WORK_DIR required")
endif()
file(LOCK "${TEST_WORK_DIR}/types-layout-selftest.lock" GUARD PROCESS TIMEOUT 180
    RESULT_VARIABLE lock_status)
if(NOT lock_status STREQUAL "0")
    message(FATAL_ERROR "Cannot acquire Types layout fixture lock: ${lock_status}")
endif()
set(fixture "${TEST_WORK_DIR}/types-layout-fixture")
file(REMOVE_RECURSE "${fixture}")
file(MAKE_DIRECTORY "${fixture}/types/win32")
set(probe "${fixture}/types/probe.h")
set(verifier "${LIBRARY_ROOT}/verify_types_layout.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/support/verify_diagnostic.cmake")
function(lib_test_check_layout expected)
    set(LIBRARY_ROOT "${fixture}")
    lib_test_verify("${expected}" include "${verifier}")
endfunction()

# Initialize the production checks and minimal vocabulary on an empty fixture.
set(real_root "${LIBRARY_ROOT}")
set(LIBRARY_ROOT "${fixture}")
include("${verifier}")
set(LIBRARY_ROOT "${real_root}")

# Keep semicolons inside C text rather than expanding them as CMake arguments.
function(lib_test_parse_source path)
    lib_component_source("${path}" "${library_body_${path}}")
    lib_check_source("${path}")
endfunction()
function(lib_test_source path source expected)
    set(library_body_${path} "${source}")
    lib_test_verify("${expected}" lib_test_parse_source "${path}")
endfunction()

file(WRITE "${fixture}/types/types_interface.h" "/* retired */\n")
lib_test_check_layout("Obsolete types umbrella")
file(REMOVE "${fixture}/types/types_interface.h")
file(WRITE "${fixture}/types/os_clock_interface.h" "")
lib_test_check_layout("Source shadows a selected Types header")
file(REMOVE "${fixture}/types/os_clock_interface.h")
file(WRITE "${probe}" "size_t count;\n")
# Exercise the standalone failure exit as well as the in-process cases.
execute_process(COMMAND "${CMAKE_COMMAND}" "-DLIBRARY_ROOT=${fixture}" -P "${verifier}"
    RESULT_VARIABLE status ERROR_VARIABLE error)
if(status EQUAL 0 OR NOT error MATCHES "Raw scalar size_t")
    message(FATAL_ERROR "Expected raw scalar rejection: ${error}")
endif()
lib_test_check_layout("Raw scalar size_t")
string(CONCAT raw_pointer "uint" "ptr_t")
file(WRITE "${probe}" "${raw_pointer} address;\n")
lib_test_check_layout("Raw scalar ${raw_pointer}")
file(WRITE "${fixture}/types/win32/scalar_interface.h" "${raw_pointer} address;\n")
file(WRITE "${probe}" "/* ${raw_pointer} */\n")
lib_test_check_layout("Raw scalar ${raw_pointer}")
file(REMOVE "${fixture}/types/win32/scalar_interface.h")
file(WRITE "${probe}" "#include <stdint.h>\n")
lib_test_check_layout("")
lib_component_source(types/probe.h "#include \"lib/types/peer.h\"\n")
foreach(separator IN ITEMS " " " /* edge */ " "\\\n" "\\\r\n")
    lib_component_source(types/peer.h "#include${separator}\"lib/types/probe.h\"\n")
    lib_test_verify("Lib header cycle" lib_check_header_cycles Lib types/probe.h types/peer.h)
endforeach()
foreach(line IN ITEMS "/* #include \"lib/types/probe.h\" */" "#include \"lib/types/scalar_interface.h\"")
    lib_component_source(types/peer.h "${line}\n")
    lib_test_verify("" lib_check_header_cycles Lib types/probe.h types/peer.h)
endforeach()
foreach(definition IN ITEMS "typedef lib_u32 base_key" "enum { BASE_MOUSE_BUTTON_LEFT = 1 }"
        "typedef struct base_key_input { lib_u32 key; } base_key_input")
    lib_test_source(types/probe.h "${definition};\n" "Retired Base input vocabulary")
endforeach()
foreach(definition IN ITEMS "typedef lib_u32 lib_key" "enum { LIB_KEY_ENTER = 1 }"
        "typedef struct lib_key_event { lib_u32 key; } lib_key_event" "#define LIB_MOUSE_BUTTON_LEFT 1")
    lib_test_source(types/probe.h "${definition};\n" "Input definitions belong to Types")
    lib_test_source(types/input_interface.h "${definition};\n" "")
endforeach()
file(WRITE "${probe}" "typedef int lib_int;\n")
lib_test_check_layout("types must not rename C scalar keywords")
file(REMOVE "${probe}")
# Path boundaries must not return to implicit native code pages.
foreach(path IN ITEMS base/win32/path_probe.c storage/win32/path_probe.c storage/file.c)
    if(path MATCHES "^base/")
        set(call lib_win32_get_module_file_name_a)
    else()
        set(call lib_c_fopen)
    endif()
    lib_test_source("${path}" "void lib_test_probe(void) { ${call}(0); }\n" "Narrow native path bypasses UTF-8 contract")
endforeach()

lib_test_source(consumer.c "/* Unowned source is not a component. */\n" "Unknown Library source component")

foreach(retired IN ITEMS host_sync_mutex host_clock_milliseconds console_mutex
        host_console_broker HOST_CONSOLE_RAW_EVENTS LIB_BASE_CONSOLE_INTERFACE_H
        KVM_LINKVM_KEY_ENTER kvm_linkvm_input KVM_HOTKEY_KEY_CONTROL KVM_HOTKEY_MODIFIER_ALT)
    lib_test_source(console/edge.h "void ${retired}(void);\n"
        "Generic synchronization/time must use Base without old aliases|Retired Host naming; use console-broker|Retired component/input owner naming")
endforeach()

foreach(owner IN ITEMS console-broker console)
    lib_test_source("${owner}/win32/lock_probe.c" "lib_win32_critical_section gate;\n" "Mutex implementation belongs to Base")
endforeach()
lib_test_source(console/lock_probe.c "lib_atomic_flag gate;\n" "Console/mailbox locks must use Base mutexes")

# Exhaust both production parsers with an independent expected DAG.
# File-backed layout probes below also exercise the scanner wiring.
set(components types base window console console-broker ini storage audio/pcm audio/midi)
set(allowed_types "")
set(allowed_base types)
set(allowed_window types base)
set(allowed_console types base)
set(allowed_console-broker types base console)
set(allowed_ini types)
set(allowed_storage types base)
set(allowed_audio-pcm types base)
set(allowed_audio-midi types)
foreach(owner IN LISTS components)
    string(REPLACE "/" "-" owner_target "${owner}")
    foreach(dependency IN LISTS components)
        string(REPLACE "/" "-" dependency_target "${dependency}")
        set(expected "Forbidden component edge: ${owner_target} -> ${dependency_target}")
        if(owner STREQUAL dependency OR dependency IN_LIST allowed_${owner_target})
            set(expected "")
        endif()
        lib_test_verify("${expected}" lib_component_source "${owner}/edge.h"
            "#include \"lib/${dependency}/probe_interface.h\"\n")
        lib_test_verify("${expected}" lib_component_links CMakeLists.txt lib_check_link
            "target_link_libraries(lib-${owner_target} INTERFACE lib-${dependency_target})\n")
    endforeach()
endforeach()

lib_test_source(audio/pcm/state.h "typedef struct lib_audio_pcm_stream lib_audio_pcm_stream;\n" "")
lib_test_source(audio/pcm/state.h "struct lib_audio_pcm_stream\n{ lib_bool active; };\n"
    "PCM stream state belongs to stream.c")
# A nested PCM owner has the same private/platform boundary as flat owners.
foreach(header IN ITEMS audio/pcm/stream.h types/os_audio_interface.h)
    lib_test_source(audio/pcm/win32/probe.c "#include \"lib/${header}\"\n" "")
endforeach()
foreach(header IN ITEMS audio/pcm/linux/stream.h types/linux/sync_interface.h types/win32/audio_interface.h)
    lib_test_source(audio/pcm/win32/probe.c "#include \"lib/${header}\"\n"
        "Platform implementation is component-local")
endforeach()
lib_test_source(audio/pcm/probe_interface.h "#include \"lib/audio/pcm/win32/stream.h\"\n"
    "Platform implementation is component-local")
lib_test_source(audio/pcm/win32/probe_interface.h "/* invalid public location */\n"
    "Platform implementation cannot declare a public interface")
# Check file discovery once, then use the same production link parser directly.
file(WRITE "${fixture}/CMakeLists.txt" "TARGET_LINK_LIBRARIES(lib-console-broker PRIVATE lib-storage)\n")
lib_test_check_layout("Forbidden component edge: console-broker -> storage")
file(REMOVE "${fixture}/CMakeLists.txt")
lib_test_verify("" lib_component_links CMakeLists.txt lib_check_link
    "target_link_libraries (\n lib-base PRIVATE lib-types)\ncustom_target_link_libraries(lib-base PRIVATE lib-storage)\n")
lib_test_verify("Forbidden component edge: base -> storage" lib_component_links CMakeLists.txt lib_check_link
    "target_link_libraries (lib-base PRIVATE lib-storage)\n")
foreach(prohibited IN ITEMS "link_libraries (storage)" "set_property(TARGET base PROPERTY INTERFACE_LINK_LIBRARIES storage)")
    lib_test_verify("Use explicit target_link_libraries" lib_component_links CMakeLists.txt lib_check_link "${prohibited}\n")
endforeach()
file(WRITE "${probe}" "#ifdef _WIN32\n#endif\n")
lib_test_check_layout("types must not select an operating system")
file(WRITE "${probe}" "#if defined(__linux__)\n#endif\n")
lib_test_check_layout("types must not select an operating system")
file(WRITE "${probe}" "#include <windows.h>\n")
lib_test_check_layout("Non-C declaration in common types header")
file(WRITE "${probe}" "#include \"lib/types/win32/file_interface.h\"\n")
lib_test_check_layout("Common types header imports platform vocabulary")
file(REMOVE "${probe}")
file(WRITE "${fixture}/types/win32/probe_interface.h" "static inline int f(int x) { if (x) return 1; return 0; }\n")
lib_test_check_layout("Component control flow belongs outside types")
file(REMOVE "${fixture}/types/win32/probe_interface.h")
lib_test_source(base/consumer.c "#include \"lib/types/linux/file_interface.h\"\n" "Platform implementation is component-local")
lib_test_source(base/consumer.c "#include \"lib/types/os_file_interface.h\"\n" "Native Types require a platform consumer")
lib_test_source(base/consumer.c "#include <stdio.h>\n" "External declarations bypass types")
string(CONCAT fast "int" "_fast16_t")
lib_test_source(base/consumer.c "${fast} value;\n" "Raw scalar ${fast}")
lib_test_source(base/consumer.c "#include \"lib/console/console.h\"\n" "Forbidden component edge: base -> console")
lib_test_source(base/consumer.c "void lib_test_probe(void) { lib_win32_handle h; }\n" "Native vocabulary in portable Lib code")

lib_test_source(types/win32/probe_interface.h "#include <lib/console-broker/console_interface.h>\n" "Library includes require canonical quoted paths")
lib_test_source(types/win32/probe_interface.h "#include SELECTED_HEADER\n" "Computed include bypasses ownership check")

# Native character producers must not silently narrow Unicode records.
foreach(component IN ITEMS console window)
    set(encoding_probe "${component}/win32/encoding_probe.c")
    foreach(call IN ITEMS read_console_a write_console_a set_window_text_a read_console_input_a register_class_a create_window_ex_a dispatch_message_a peek_message_a)
        lib_test_source("${encoding_probe}" "void lib_test_probe(void) { lib_win32_${call}\n\t(0); }\n"
            "ANSI input bypasses Unicode record contract")
    endforeach()
    lib_test_source("${encoding_probe}" "void lib_test_probe(void) { lib_win32_read_console_input_w(0); }\n" "")
endforeach()

# Retired SDK tokens must be rejected even with no alias declarations.
foreach(token IN ITEMS GetStdHandle CancelIoEx CancelSynchronousIo CoTaskMemFree
        IAudioCaptureClient IAudioCaptureClient_GetNextPacketSize IAudioCaptureClient_GetBuffer
        IAudioCaptureClient_ReleaseBuffer IAudioCaptureClient_Release IAudioClient_GetMixFormat
        AUDCLNT_STREAMFLAGS_LOOPBACK WM_NULL LPOVERLAPPED)
    lib_test_source(base/consumer.c "void lib_test_probe(void) { ${token}; }\n"
        "External vocabulary bypasses types|Unwrapped external vocabulary")
endforeach()
lib_test_source(base/consumer.c "#ifdef _WIN32\n#endif\n" "Platform selection in neutral Base")
foreach(path IN ITEMS console/probe_interface.h console-broker/probe_interface.h)
    lib_test_source("${path}" [[#include "lib/console/binding_interface.h"]] "Unauthorized Console binding")
endforeach()

# Check real providers in place. Only missing-name tests need a directory.
include("${LIBRARY_ROOT}/verify_types_pairs.cmake")
lib_verify_native_types("${LIBRARY_ROOT}/types")
foreach(platform IN ITEMS linux win32)
    file(MAKE_DIRECTORY "${fixture}/types/${platform}")
    foreach(group IN LISTS types_groups_${platform})
        file(TOUCH "${fixture}/types/${platform}/${group}_interface.h")
    endforeach()
endforeach()
lib_verify_native_types("${fixture}/types")
foreach(platform IN ITEMS linux win32)
    set(memory "${platform}/memory_interface.h")
    file(RENAME "${fixture}/types/${memory}" "${fixture}/types/${memory}.missing")
    lib_test_verify("Missing paired Types header: ${memory}" lib_verify_native_types "${fixture}/types")
    file(RENAME "${fixture}/types/${memory}.missing" "${fixture}/types/${memory}")
endforeach()
file(REMOVE_RECURSE "${fixture}/types")
# Duplicate both a macro and typedef in an otherwise minimal native header set.
file(WRITE "${fixture}/types/win32/aliases_interface.h"
    "#define LIB_WIN32_WAIT_FAILED WAIT_FAILED\ntypedef SYSTEM_INFO lib_win32_system_info;\n")
foreach(platform IN ITEMS linux win32)
    file(WRITE "${fixture}/types/${platform}/probe.h" "/* native */\n")
    lib_test_check_layout("Native Types headers require the interface suffix")
    file(REMOVE "${fixture}/types/${platform}/probe.h")
endforeach()
set(native_probe "${fixture}/types/win32/probe_interface.h")
file(WRITE "${native_probe}" "#define LIB_WIN32_WAIT_FAILED WAIT_FAILED\n")
lib_test_check_layout("Duplicate native Types alias")
file(WRITE "${native_probe}" "typedef SYSTEM_INFO lib_win32_system_info;\n")
lib_test_check_layout("Duplicate native Types alias")
file(WRITE "${native_probe}" "#define lib_win32_example FutureExternalAlias\n")
file(WRITE "${fixture}/base/consumer.c" "void lib_test_probe(void) { FutureExternalAlias(); }\n")
lib_test_check_layout("External vocabulary bypasses types.*FutureExternalAlias")
file(REMOVE "${fixture}/base/consumer.c")
file(REMOVE "${native_probe}")
lib_test_check_layout("")
foreach(header IN ITEMS test_interface.h TEST_INTERFACE.H)
    lib_test_source(base/consumer.c "#include \"lib/types/${header}\"\n" "Test declarations in production")
endforeach()
lib_test_source(base/consumer.c "#include \"lib/types/scalar_interface.h\"\n" "")
# Collect the real aliases once for the independent external vocabulary cases.
lib_types_alias_pattern(native_pattern)
string(APPEND external_pattern "|${native_pattern}")
foreach(token IN ITEMS HANDLE CreateEventA FILE fread pthread_mutex_t pthread_create VK_CONTROL KVM_WIN32_KEY_CONTROL UINT64_MAX UINT_FAST16_MAX pthread_condattr_t VK_UNKNOWN_UNWRAPPED)
    lib_test_source(base/consumer.c "void lib_test_probe(void) { ${token}; }\n"
        "External vocabulary bypasses types|Unwrapped external vocabulary")
endforeach()
foreach(call IN ITEMS realloc memmove GetUnwrappedOperation pthread_cond_timedwait)
    lib_test_source(base/consumer.c "void lib_test_probe(void) { ${call}(0); }\n"
        "External vocabulary bypasses types|Unwrapped external vocabulary")
endforeach()
lib_test_source(base/order_interface.h
    "void item_create(lib_size count, item **out_item);\nvoid put(input_sink sink, void *context);\nvoid read_data(void *out_data, lib_size byte_count);\n" "")
foreach(signature IN ITEMS "item_create(item **out_item, lib_size count)"
        "put(void *context, input_sink sink)" "encode(lib_size *out_count, lib_bool wide)")
    lib_test_source(base/order_interface.h "void ${signature};\n" "Noncanonical interface parameter order")
endforeach()
lib_test_source(base/order_interface.h
    "typedef struct item { void (*run)(void *context); void *context; } item;\nvoid take(const void **out_previous);\n" "")
foreach(invalid IN ITEMS "void (*run)(void *context)" "item_submit submit")
    lib_test_source(base/order_interface.h "typedef struct item { void *context; ${invalid}; } item;\n"
        "Noncanonical interface parameter order")
endforeach()
lib_test_source(base/order_interface.h "void take(const void **previous);\n" "Noncanonical interface parameter order")

# Exercise both native providers without re-reading the entire fixture per symbol.
foreach(host IN ITEMS win32 linux)
    set(path "window/${host}/policy.h")
    lib_test_source("${path}" "/* KVM_TYPES_EVENT_HOTKEY */ const char *s = \"KVM_TYPES_WINDOW_CONTENT_SCALE\";\n" "")
    lib_test_source("${path}" "int value = KVM_WINDOW_CON\\\nTROL_SET_FULLSCREEN;\n" "Service policy in native provider")
    lib_test_verify("" lib_check_platform_owner "${path}" "${host}/policy.h" "pending_mouse_dx2 cursor_blink_due_extra myviewport_pending")
    foreach(policy IN ITEMS kvm_window_motion kvm_window_take_viewport kvm_base_component_retire
            kvm_base_component_mailboxes_select_notify "state->logic.mode.fullscreen" "state->frozen"
            "context->logic.scale_pixels" "state->motion" "state->keyboard_normalizer" "state->mode"
            "state->frame" kvm_window_remember_scale kvm_window_adaptive kvm_window_render_frame
            kvm_window_cursor_visible kvm_window_keep_capture_on_unfocus KVM_TYPES_CURSOR_HOST KVM_TYPES_EVENT_WINDOW_CLOSE
            kvm_base_component_mailboxes_finish_frame pending_mouse_dx cursor_blink_due viewport_pending
            KVM_WINDOW_CONTROL_SET_FROZEN KVM_WINDOW_CONTROL_SET_FULLSCREEN KVM_TYPES_EVENT_ACK
            kvm_base_component_mailboxes_take_control kvm_window_should_capture lib_console_set_event_sink
            kvm_console_worker_start LIB_CONSOLE_EVENT_REJECTED_LINE lib_console_deliver_event
            restore_cooked_request "lib_audio_pcm_stream_set_gain()" lib_audio_pcm_platform_stream_set_gain
            lib_audio_midi_output_send_short lib_audio_midi_short_pack KVM_TYPES_WINDOW_CONTENT_SCALE
            KVM_HOTKEY_PAUSE KVM_TYPES_EVENT_HOTKEY LIB_AUDIO_PCM_STREAM_CONTROL_CLEAR LIB_STORAGE_MEDIUM_DIRECT)
        lib_test_verify("Service policy in native provider" lib_check_platform_owner
            "${path}" "${host}/policy.h" "${policy}")
    endforeach()
    lib_test_verify("" lib_check_platform_owner "${path}" "${host}/policy.h" "lib_audio_pcm_stream_options options")
endforeach()

# Discover service names from the declarations, without cloning their tree.
set(library_headers console-broker/future_interface.h ini/ini_interface.h)
set(library_body_console-broker/future_interface.h "lib_status lib_console_broker_future(void);\n")
file(READ "${LIBRARY_ROOT}/ini/ini_interface.h" library_body_ini/ini_interface.h)
include("${LIBRARY_ROOT}/verify_platform.cmake")
foreach(host IN ITEMS win32 linux)
    set(probe "console/${host}/policy.h")
    string(CONCAT body "#include \"lib/console/backend_interface.h\"\n"
        "#include \"lib/console/${host}/backend.h\"\n"
        "/* lib_console_broker_future() */\nconst char *s = \"lib_console_broker_future\";\n")
    lib_test_source("${probe}" "${body}" "")
    foreach(header IN ITEMS console/state.h console/future_interface.h base/clock_interface.h)
        lib_test_source("${probe}" "#include \"lib/${header}\"\n" "Unexpected platform contract")
    endforeach()
    foreach(use IN ITEMS "lib_console_broker_future()" "&lib_console_broker_future" "#define alias lib_console_broker_future" "&lib_ini_trim")
        lib_test_source("${probe}" "${use}\n" "Service policy in native provider")
    endforeach()
endforeach()

foreach(host IN ITEMS win32 linux)
    set(probe "console/${host}/policy.c")
    lib_test_source("${probe}" "cursor.bVisible = frame->cursor_visible;\n" "")
    foreach(condition IN ITEMS "frame->cursor_phase" "frame->cursor_column >= 0" "frame->cursor_row < rows")
        lib_test_source("${probe}" "cursor.bVisible = ${condition};\n" "Service policy in native provider")
    endforeach()
    lib_test_source("audio/midi/${host}/policy.c" "int realtime = bytes[0] >= 0xf8;\n" "Service policy in native provider")
    lib_test_source("audio/pcm/${host}/policy.c" "int sample = value * gain / 65535;\n" "Service policy in native provider")
endforeach()
lib_test_source(base/linux/mixed.c "lib_win32_handle handle;\n" "Wrong native provider")

include("${LIBRARY_ROOT}/base_sources.cmake")
# Validate both real signature sets. Missing-provider checks only consume paths.
file(MAKE_DIRECTORY "${fixture}/base/linux" "${fixture}/base/win32")
foreach(host IN ITEMS linux win32)
    lib_base_sources("${LIBRARY_ROOT}/base" ${host} selected)
    set(expected base/${host}/clock.c base/${host}/input.c base/${host}/process.c base/${host}/sync.c)
    if(host STREQUAL "linux")
        list(APPEND expected base/sha256.c)
    else()
        list(APPEND expected base/win32/sha256.c)
    endif()
    list(SORT expected)
    list(SORT selected)
    if(NOT selected STREQUAL expected)
        message(FATAL_ERROR "Wrong Base sources for ${host}: ${selected}")
    endif()
    set(providers_${host} ${selected})
    foreach(provider IN LISTS selected)
        file(TOUCH "${fixture}/${provider}")
    endforeach()
endforeach()
foreach(host IN ITEMS linux win32)
    foreach(provider IN LISTS providers_${host})
        file(RENAME "${fixture}/${provider}" "${fixture}/${provider}.missing")
        lib_test_verify("Base provider mismatch for ${host}" lib_base_sources "${fixture}/base" ${host} unused)
        file(RENAME "${fixture}/${provider}.missing" "${fixture}/${provider}")
    endforeach()
endforeach()

set(clock "${fixture}/base/linux/clock.c")
set(original "lib_status lib_base_clock_monotonic_counter(lib_u64 *out_units, lib_u64 *out_units_per_second)")
file(WRITE "${fixture}/base/clock_interface.h" "${original};\n")
file(WRITE "${fixture}/base/win32/clock.c" "${original} {}\n")
file(WRITE "${clock}" "${original} {}\n")
lib_base_sources("${fixture}/base" win32 unused)
string(REPLACE "lib_u64 *out_units" "lib_u32 *out_units" wrong "${original}")
file(WRITE "${clock}" "${wrong} {}\n")
lib_test_verify("Base signature mismatch for linux" lib_base_sources "${fixture}/base" win32 unused)
file(WRITE "${clock}" "${original} {}\n")
file(WRITE "${fixture}/base/clock.c"
    "lib_status base_probe(void) { return lib_base_sync_platform_task_join(task); }\n")
lib_test_verify("Pure Base platform forwarder" lib_base_sources "${fixture}/base" win32 unused)
file(REMOVE_RECURSE "${fixture}")
