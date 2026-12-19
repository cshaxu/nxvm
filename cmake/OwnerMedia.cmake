# Real media checks are opt-in at configure time for the repository's
# qualification graph. Ordinary component builds do not require owner media.
function(owner_media app mode target probe helper deadline)
    set(name "${app}.integration/${mode}")
    string(REPLACE "/" "-" work "${name}")
    string(REGEX REPLACE "-whp$" "" receiver "${app}")
    owner_test(${receiver} "${name}" "${REPOSITORY_TEST_NODE}"
        "${CMAKE_SOURCE_DIR}/test/tools/owner_media.js" "${app}" "${mode}"
        "${REPOSITORY_QUALIFICATION_DIR}/${PROJECT_ARTIFACT_ARCHITECTURE}-${work}"
        "$<TARGET_FILE:${target}>" "$<TARGET_FILE:${probe}>" "$<TARGET_FILE:${helper}>")
    owner_properties("${name}" PROPERTIES LABELS "${app};integration"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}" TIMEOUT "${deadline}")
    # Each cartridge reads its own ROM and uses an isolated workspace.
    if(NOT app STREQUAL "mynes")
        owner_properties("${name}" PROPERTIES RUN_SERIAL TRUE)
    endif()
endfunction()

if(REPOSITORY_BUILD_MYNES)
    foreach(cart IN ITEMS NROM MMC1 UXROM MMC3 MMC3_SMB3 MMC3_TMNT3)
        owner_media(mynes ${cart} mynes-machine-owner-rom-probe
            mynes-machine-owner-rom-probe mynes-controller-input-probe 600)
    endforeach()
endif()
if(REPOSITORY_BUILD_MYRAIDENII)
    owner_media(myraidenii window myraidenii-0-0-0007 myraidenii-selected-set-startup-probe
        myraidenii-selected-set-product-console-smoke 300)
endif()
if(REPOSITORY_BUILD_WHP)
    foreach(app IN ITEMS mypc110 myob300)
        if(TARGET ${app}-whp)
            owner_media(${app} desktop ${app}-whp myob300-desktop-native myob300-desktop-native 1620)
        endif()
    endforeach()
endif()
function(pc_profile_media)
    if(NOT REPOSITORY_BUILD_NXVM OR NOT PROJECT_ARTIFACT_ARCHITECTURE STREQUAL "x64")
        return()
    endif()
    owner_media(${NXVM_PRODUCT_ARTIFACT_NAME} setup ${PROJECT_CURRENT_VM_ARTIFACT_TARGET}
        nxvm-deployed-boot-probe nxvm-private-desktop 202)
    if(NXVM_PRODUCT_MACHINE_KEY STREQUAL "model40")
        # Within the scheduler's PC media lease, overlap the one turbo boot
        # with Standard Setup on its private desktop. Both disks use overlays.
        owner_properties("integration.vm-profile-floppy-boot-matrix.${NXVM_PRODUCT_PROFILE}.ini"
            mydeskpro386.integration/setup PROPERTIES RUN_SERIAL FALSE)
        owner_properties(integration.vm-model40-console-ini-smoke
            integration.vm-model40-frame-start-smoke integration.vm-ini-cmos-seed-smoke
            integration.session-ini-status-smoke PROPERTIES RUN_SERIAL TRUE)
    endif()
endfunction()

if(NXVM_PRODUCT_MACHINE_KEY STREQUAL "default")
    owner_media(nxvm window ${PROJECT_CURRENT_VM_ARTIFACT_TARGET}
        nxvm-deployed-boot-probe nxvm-private-desktop 202)
    if(REPOSITORY_BUILD_WHP)
        foreach(mode IN ITEMS window dos)
            owner_media(nxvm-whp ${mode} ${PROJECT_CURRENT_VM_ARTIFACT_TARGET}-whp
                nxvm-deployed-boot-probe nxvm-private-desktop 202)
        endforeach()
    endif()
else()
    pc_profile_media()
endif()
