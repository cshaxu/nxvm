# MyDeskPro386 owns its D4 hardware and fixed board composition.
set(MYDESKPRO386_D4_SOURCES
    src/app-mydeskpro386/d4_memory.c
    src/app-mydeskpro386/d4_platform.c)
add_library(mydeskpro386-d4-objects OBJECT ${MYDESKPRO386_D4_SOURCES})
target_link_libraries(mydeskpro386-d4-objects PRIVATE x86-nxvm-board-base x86-core-machine)
target_include_directories(mydeskpro386-d4-objects PRIVATE "${CMAKE_SOURCE_DIR}/src")
add_library(mydeskpro386-d4 STATIC $<TARGET_OBJECTS:mydeskpro386-d4-objects>)
target_include_directories(mydeskpro386-d4 PUBLIC "${CMAKE_SOURCE_DIR}/src")
target_link_libraries(mydeskpro386-d4 PUBLIC x86-nxvm-board-base x86-core-machine)

set(MYDESKPRO386_MACHINE_SOURCES
    src/app-mydeskpro386/machine_plan.c
    src/app-mydeskpro386/machine_config.c
    src/app-mydeskpro386/machine_construction.c
    src/app-mydeskpro386/firmware_map.c)
add_library(mydeskpro386-machine STATIC ${MYDESKPRO386_MACHINE_SOURCES})
target_include_directories(mydeskpro386-machine PUBLIC "${CMAKE_SOURCE_DIR}/src")
target_link_libraries(mydeskpro386-machine PUBLIC mydeskpro386-d4 x86-nxvm-machine x86-nxvm-board-base x86-core-machine)
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(mydeskpro386-d4-objects PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(mydeskpro386-machine PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

macro(mydeskpro386_profile)
    set(NXVM_PRODUCT_MACHINE_KEY model40)
    set(NXVM_PROFILE_BIOS_COUNT 2)
    set(NXVM_PROFILE_BIOS_0 "${NXVM_PROFILE_ASSETS_ROOT}/deskpro-386-model-40/firmware/compaq-deskpro-386-16-rev-e-1986-08-19-even-108285-001.rom")
    set(NXVM_PROFILE_BIOS_1 "${NXVM_PROFILE_ASSETS_ROOT}/deskpro-386-model-40/firmware/compaq-deskpro-386-16-rev-e-1986-08-19-odd-108284-001.rom")
    set(NXVM_PROFILE_VIDEO "${NXVM_PROFILE_ASSETS_ROOT}/deskpro-386-model-40/firmware/compaq-ega-108281-001.rom")
    set(NXVM_PROFILE_CMOS "${NXVM_PROFILE_ASSETS_ROOT}/deskpro-386-model-40/cmos/deskpro-386-model-40-default.cmos")
    nxvm_require_manifest(deskpro-386-model-40)
    nxvm_require_profile_asset("deskpro-386-model-40/firmware/compaq-deskpro-386-16-rev-e-1986-08-19-even-108285-001.rom" 16384 "15fa21fe2b57970f4223dd15996b28983e726f42dc5b508226327f44099f8c41")
    nxvm_require_profile_asset("deskpro-386-model-40/firmware/compaq-deskpro-386-16-rev-e-1986-08-19-odd-108284-001.rom" 16384 "00e5c4f74c7baabc283b996af2cf9d8538cab52b16c8758cb96b136935b42762")
    nxvm_require_profile_asset("deskpro-386-model-40/firmware/compaq-ega-108281-001.rom" 16384 "e3ce21b0b6c23e519d11568710ea59d669ab7167f75ece0dd68157e4508bb0d7")
    nxvm_require_profile_asset("deskpro-386-model-40/cmos/deskpro-386-model-40-default.cmos" 64 "0bae7ec0f94a611fb6e705597870b1871437dc784b63d9b4b2695198ddd43f48")
    set(NXVM_PRODUCT_ENTRY "${CMAKE_SOURCE_DIR}/src/app-mydeskpro386/main.c")
    set(NXVM_PRODUCT_ARTIFACT_NAME mydeskpro386)
    set(NXVM_PRODUCT_INI_NAME mydeskpro386.ini)
    set(NXVM_PRODUCT_BINDING src/app-mydeskpro386/product_binding.c)
    set(NXVM_PRODUCT_BINDING_HEADER app-mydeskpro386/product_binding_interface.h)
    set(NXVM_PRODUCT_ARTIFACT_ROOT "${CMAKE_SOURCE_DIR}/assets/mydeskpro386")
    set(NXVM_PRODUCT_ARTIFACT_DIRECTORY "${NXVM_PRODUCT_ARTIFACT_ROOT}")
endmacro()
if(NXVM_PRODUCT_PROFILE STREQUAL "compaq-deskpro-386-model-40-1200k")
    mydeskpro386_profile()
endif()
