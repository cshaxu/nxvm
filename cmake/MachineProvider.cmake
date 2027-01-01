# Static consumers inherit headers and one trace ABI. Resolve the provider
# in the final executable's context, including through intermediate archives.
add_library(x86-core-machine-api INTERFACE)
# Resolving the fallback on an intermediate archive also creates Ninja
# order-only dependencies on Soft, even for a WHP-only final link.
set(machine_link "$<IN_LIST:$<TARGET_PROPERTY:TYPE>,EXECUTABLE;MODULE_LIBRARY;SHARED_LIBRARY>")
target_link_libraries(x86-core-machine-api INTERFACE lib-types
    "$<${machine_link}:$<IF:$<BOOL:$<TARGET_PROPERTY:X86_MACHINE_PROVIDER>>,$<TARGET_PROPERTY:X86_MACHINE_PROVIDER>,x86-core-soft>>")
unset(machine_link)
target_compile_definitions(x86-core-machine-api INTERFACE
    X86_CORE_BASE_MACHINE_RUNTIME_TRACE_ENABLED=$<IF:$<CONFIG:Debug>,1,0>)

function(x86_core_select_machine target provider)
    if(NOT TARGET "${provider}" OR NOT provider MATCHES "^(x86-core-soft|x86-core-whp)$")
        message(FATAL_ERROR "Unavailable Machine provider: ${provider}")
    endif()
    # Keep compatibility checking active through intermediate targets.
    set_target_properties(${target} PROPERTIES X86_MACHINE_PROVIDER "${provider}"
        X86_MACHINE_IMPLEMENTATION "${provider}")
endfunction()
