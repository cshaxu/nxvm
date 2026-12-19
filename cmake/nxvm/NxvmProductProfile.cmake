# One product executable has one immutable board selection.  This file is the
# only CMake selection table; App INIs deliberately have no profile/firmware key.
set(NXVM_PRODUCT_PROFILE "default-pc-at-80386-1440k-hdd" CACHE STRING
    "One fixed NXVM product profile")
set_property(CACHE NXVM_PRODUCT_PROFILE PROPERTY STRINGS
    default-pc-at-80386-1440k-hdd ibm-5160-model-268-360k
    ibm-5170-model-339-1200k
    compaq-deskpro-386-model-40-1200k)
get_property(nxvm_supported_profiles CACHE NXVM_PRODUCT_PROFILE PROPERTY STRINGS)
if(NOT NXVM_PRODUCT_PROFILE IN_LIST nxvm_supported_profiles)
    message(FATAL_ERROR "Unsupported NXVM_PRODUCT_PROFILE: ${NXVM_PRODUCT_PROFILE}")
endif()

set(NXVM_PROFILE_FONT "${NXVM_PROFILE_ASSETS_ROOT}/ibm-mda/firmware/ibm-mda-cp437-character-generator.rom")
nxvm_require_manifest(ibm-mda)
nxvm_require_profile_asset("ibm-mda/firmware/ibm-mda-cp437-character-generator.rom" 8192
    "37527f661580e5a09710051cec67422abfadf31c61b841537a91e7f27be19304")

include("${CMAKE_SOURCE_DIR}/src/app-nxvm/CMakeLists.txt")
include("${CMAKE_SOURCE_DIR}/src/app-my5160/CMakeLists.txt")
include("${CMAKE_SOURCE_DIR}/src/app-my5170/CMakeLists.txt")
include("${CMAKE_SOURCE_DIR}/src/app-mydeskpro386/CMakeLists.txt")

if(NOT NXVM_PRODUCT_MACHINE_KEY)
    message(FATAL_ERROR "Unsupported NXVM_PRODUCT_PROFILE: ${NXVM_PRODUCT_PROFILE}")
endif()

include("${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_my5160_boundary.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_my5170_boundary.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_mydeskpro386_boundary.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_nxvm_app_boundary.cmake")

function(pc_product_firmware)
    get_filename_component(nxvm_product_directory "${NXVM_PRODUCT_ENTRY}" DIRECTORY)
    # An App entry may live in its root after flattening, or in its product
    # subdirectory while that App retains internal components.  The App root is
    # the directory that owns its CMakeLists.txt in either layout.
    if(EXISTS "${nxvm_product_directory}/CMakeLists.txt")
        set(nxvm_app_directory "${nxvm_product_directory}")
    else()
        get_filename_component(nxvm_app_directory "${nxvm_product_directory}" DIRECTORY)
    endif()
    get_filename_component(nxvm_generated_product "${nxvm_app_directory}" NAME)

    # Only products and external integration link this target; unit fixtures do not.
    ibmpc_embed_firmware(${pc_prefix}nxvm-product-firmware
        "${CMAKE_BINARY_DIR}/generated/${nxvm_generated_product}/product/firmware.c"
        "${NXVM_PROFILE_BIOS_0}" "${NXVM_PROFILE_BIOS_1}" "${NXVM_PROFILE_VIDEO}"
        "${NXVM_PROFILE_CMOS}" "${NXVM_PROFILE_FONT}")
endfunction()
pc_product_firmware()
