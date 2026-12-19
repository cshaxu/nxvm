# Only the joint Windows build has an earlier, locked producer of this ABI.
# Independent configurations and standalone packages always own their objects.
if(NOT REPOSITORY_OBJECT_POOL)
    return()
endif()

function(repository_pool_target target)
    get_target_property(dir ${target} SOURCE_DIR)
    get_target_property(files ${target} SOURCES)
    set(local)
    set(shared)
    foreach(file IN LISTS files)
        get_filename_component(path "${file}" ABSOLUTE BASE_DIR "${dir}")
        get_property(options SOURCE "${path}" TARGET_DIRECTORY ${target} PROPERTY COMPILE_OPTIONS)
        get_property(deps SOURCE "${path}" TARGET_DIRECTORY ${target} PROPERTY OBJECT_DEPENDS)
        if(options OR deps OR path MATCHES "/(machine/memory|cpu/cpu_instructions)[.]c$" OR NOT path MATCHES "[.]c$")
            list(APPEND local "${path}")
        else()
            list(APPEND shared "${path}")
        endif()
    endforeach()
    set(contract "${target}|${shared}|${CMAKE_C_COMPILER}|${CMAKE_C_FLAGS}|${CMAKE_C_FLAGS_RELEASE}")
    foreach(prop IN ITEMS C_STANDARD C_EXTENSIONS INTERPROCEDURAL_OPTIMIZATION_RELEASE
            COMPILE_OPTIONS COMPILE_DEFINITIONS INCLUDE_DIRECTORIES)
        string(APPEND contract "|$<TARGET_PROPERTY:${target},${prop}>")
    endforeach()
    set_property(GLOBAL APPEND_STRING PROPERTY repository_contract "${contract}\n")
    set(index "${REPOSITORY_OBJECT_POOL}/objects-${target}.txt")
    if(CMAKE_BINARY_DIR STREQUAL REPOSITORY_OBJECT_POOL)
        file(GENERATE OUTPUT "${index}" CONTENT "$<JOIN:$<TARGET_OBJECTS:${target}>,\n>\n")
        add_dependencies(repository-producers ${target})
        return()
    endif()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${index}")
    file(STRINGS "${index}" objects)
    foreach(path IN LISTS local)
        get_filename_component(name "${path}" NAME)
        list(FILTER objects EXCLUDE REGEX "/${name}[.]obj$")
    endforeach()
    list(LENGTH shared expected)
    list(LENGTH objects actual)
    if(NOT actual EQUAL expected)
        message(FATAL_ERROR "Unmatched objects for ${target}")
    endif()
    set_source_files_properties(${objects} TARGET_DIRECTORY ${target} PROPERTIES EXTERNAL_OBJECT TRUE)
    set_target_properties(${target} PROPERTIES LINKER_LANGUAGE C SOURCES "${local};${objects}")
    add_dependencies(${target} repository-pool-check)
endfunction()

if(CMAKE_BINARY_DIR STREQUAL REPOSITORY_OBJECT_POOL)
    add_custom_target(repository-producers)
else()
    add_custom_target(repository-pool-check
        COMMAND "${CMAKE_COMMAND}" -E compare_files
            "${CMAKE_BINARY_DIR}/object-contract.txt" "${REPOSITORY_OBJECT_POOL}/object-contract.txt"
        VERBATIM)
endif()
foreach(target IN ITEMS base console kvm-base kvm-window kvm-console console-broker storage
        emulator-ui emulator-machine emulator-session emulator-product
        x86-debug-xasm32 x86-debug-product x86-ibmpc-product-keyboard
        x86-ibmpc-product-command x86-ibmpc-product-entry
        x86-core-base x86-core-soft-cpu x86-core-soft-fpu x86-core-machine
        x86-nxvm-chip-pit825x x86-nxvm-chip-rtc146818 x86-nxvm-chip-pic8259
        x86-nxvm-chip-dma8237 x86-nxvm-chip-fdc8272 x86-nxvm-chip-hdc
        x86-nxvm-chip-video x86-nxvm-chip-ps2mouse x86-nxvm-chip-keyboard
        x86-nxvm-chip-ppi8255 x86-nxvm-chip-xtkeyboard x86-nxvm-chip-kbc8042
        x86-nxvm-board-at x86-nxvm-board-xt x86-nxvm-board-support x86-nxvm-board-base
        x86-nxvm-machine-media x86-nxvm-machine-conversion x86-nxvm-machine
        x86-nxvm-product-exact x86-nxvm-product)
    repository_pool_target(${target})
endforeach()
get_property(contract GLOBAL PROPERTY repository_contract)
file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/object-contract.txt" CONTENT "${contract}")
