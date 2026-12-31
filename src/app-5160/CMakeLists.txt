# My5160 owns only its fixed XT composition and App binding. The family tools
# configure this entry; the production graph never links another PC App.
set(MY5160_MACHINE_SOURCES
    src/app-5160/machine_config.c
    src/app-5160/firmware_map.c
    src/app-5160/machine_plan.c)
add_library(app-5160-machine STATIC ${MY5160_MACHINE_SOURCES})
target_include_directories(app-5160-machine PUBLIC "${CMAKE_SOURCE_DIR}/src")
target_link_libraries(app-5160-machine PUBLIC ibmpc-machine ibmpc-hardware-xt-binding ibmpc-hardware-xebec ibmpc-hardware-cga ibmpc-hardware-board-base x86-core-soft)
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(app-5160-machine PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

macro(app_5160_profile)
    set(NXVM_PRODUCT_MACHINE_KEY xt)
    set(NXVM_PROFILE_BIOS_COUNT 1)
    set(NXVM_PROFILE_BIOS_0 "${NXVM_PROFILE_ASSETS_ROOT}/ibm-5160/firmware/ibm-5160-16aug82-logical-f0000-fffff.rom")
    set(NXVM_PROFILE_BIOS_1 LIB_NULL)
    set(NXVM_PROFILE_VIDEO LIB_NULL)
    set(NXVM_PROFILE_CMOS LIB_NULL)
    set(NXVM_PRODUCT_ENTRY "${CMAKE_SOURCE_DIR}/src/app-5160/main.c")
    set(NXVM_PRODUCT_ARTIFACT_NAME my5160)
    set(NXVM_APP_NAME 5160)
    set(NXVM_PRODUCT_BINDING src/app-5160/product_binding.c)
    set(NXVM_PRODUCT_BINDING_HEADER app-5160/product_binding_interface.h)
    set(NXVM_PRODUCT_FIXTURE "${CMAKE_SOURCE_DIR}/test/app-5160/integration")
    nxvm_require_manifest(ibm-5160)
    nxvm_require_profile_asset("ibm-5160/firmware/ibm-5160-16aug82-logical-f0000-fffff.rom" 65536 "becff9b23527e20cfb48c7362f315fd099723e9d1e371d2a782a1640a54e1a0a")
endmacro()
if(NXVM_PRODUCT_PROFILE STREQUAL "ibm-5160-model-268-360k")
    app_5160_profile()
endif()
