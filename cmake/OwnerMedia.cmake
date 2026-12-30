# Real media checks are opt-in at configure time for the repository's
# qualification graph. Ordinary component builds do not require owner media.
function(owner_media app mode target probe helper deadline)
    set(name "${app}.integration/${mode}")
    string(REPLACE "/" "-" work "${name}")
    string(REGEX REPLACE "-whp$" "" receiver "${app}")
    owner_test(${receiver} "${name}" "${REPOSITORY_TEST_NODE}"
        "${CMAKE_SOURCE_DIR}/test/tools/owner_media.js" "${app}" "${mode}"
        "${REPOSITORY_QUALIFICATION_DIR}/${PROJECT_ARTIFACT_ARCHITECTURE}-${work}"
        "$<TARGET_FILE:${target}>" "$<TARGET_FILE:${probe}>" "$<TARGET_FILE:${helper}>"
        "$<TARGET_FILE:app-host>" ${ARGN})
    owner_properties("${name}" PROPERTIES LABELS "${app};integration"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}" TIMEOUT "${deadline}")
    # Each cartridge reads its own ROM and uses an isolated workspace.
    if(NOT app STREQUAL "mynes" OR mode STREQUAL "NROM")
        owner_properties("${name}" PROPERTIES RUN_SERIAL TRUE)
    endif()
endfunction()

if(REPOSITORY_BUILD_MYNES)
    add_dependencies(app-mynes-test-diagnostic-owner-rom-probe app-mynes-test-integration-product-console)
    owner_media(mynes NROM app-mynes app-mynes-test-diagnostic-owner-rom-probe
        app-mynes-test-diagnostic-controller-input-probe 600 "$<TARGET_FILE:app-mynes-test-integration-product-console>")
    foreach(cart IN ITEMS MMC1 UXROM MMC3 MMC3_SMB3 MMC3_TMNT3)
        owner_media(mynes ${cart} app-mynes
            app-mynes-test-diagnostic-owner-rom-probe app-mynes-test-diagnostic-controller-input-probe 600)
    endforeach()
endif()
if(REPOSITORY_BUILD_MYRAIDENII)
    owner_media(myraidenii window app-myraidenii app-myraidenii-test-integration-selected-set-startup-probe
        app-myraidenii-test-integration-selected-set-product-console 300)
endif()
if(REPOSITORY_BUILD_WHP)
    foreach(app IN ITEMS mypc110 myob300)
        if(TARGET app-${app}-whp)
            owner_media(${app} desktop app-${app}-whp app-myob300-test-integration-desktop-native app-myob300-test-integration-desktop-native 1620)
        endif()
    endforeach()
endif()
function(pc_profile_media)
    if(NOT REPOSITORY_BUILD_NXVM OR NOT PROJECT_ARTIFACT_ARCHITECTURE STREQUAL "x64")
        return()
    endif()
    owner_media(${NXVM_PRODUCT_ARTIFACT_NAME} setup ${PROJECT_CURRENT_VM_ARTIFACT_TARGET}
        app-nxvm-test-diagnostic-product-nxvm-deployed-boot-probe app-nxvm-test-diagnostic-product-private-desktop 202)
endfunction()

if(NXVM_PRODUCT_MACHINE_KEY STREQUAL "default")
    owner_media(nxvm window ${PROJECT_CURRENT_VM_ARTIFACT_TARGET}
        app-nxvm-test-diagnostic-product-nxvm-deployed-boot-probe app-nxvm-test-diagnostic-product-private-desktop 202)
    if(REPOSITORY_BUILD_WHP)
        foreach(mode IN ITEMS window dos)
            owner_media(nxvm-whp ${mode} ${PROJECT_CURRENT_VM_ARTIFACT_TARGET}-whp
                app-nxvm-test-diagnostic-product-nxvm-deployed-boot-probe app-nxvm-test-diagnostic-product-private-desktop 202)
        endforeach()
    endif()
else()
    pc_profile_media()
endif()
