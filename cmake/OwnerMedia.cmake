# Real media checks are opt-in at configure time for the repository's
# qualification graph. Ordinary component builds do not require owner media.
function(owner_media app mode target probe helper deadline)
    set(name "${app}.integration/${mode}")
    string(REPLACE "/" "-" work "${name}")
    add_test(NAME "${name}" COMMAND "${REPOSITORY_TEST_NODE}"
        "${CMAKE_SOURCE_DIR}/test/tools/owner_media.js" "${app}" "${mode}"
        "${REPOSITORY_QUALIFICATION_DIR}/${PROJECT_ARTIFACT_ARCHITECTURE}-${work}"
        "$<TARGET_FILE:${target}>" "$<TARGET_FILE:${probe}>" "$<TARGET_FILE:${helper}>")
    set_tests_properties("${name}" PROPERTIES LABELS "${app};integration"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}" TIMEOUT "${deadline}" RUN_SERIAL TRUE)
endfunction()

if(NXVM_PRODUCT_MACHINE_KEY STREQUAL "default")
    foreach(cart IN ITEMS NROM MMC1 UXROM MMC3 MMC3_SMB3 MMC3_TMNT3)
        owner_media(mynes ${cart} mynes-machine-owner-rom-probe
            mynes-machine-owner-rom-probe mynes-controller-input-probe 600)
    endforeach()
    owner_media(myraidenii window myraidenii-0-0-0007 myraidenii-selected-set-startup-probe
        myraidenii-selected-set-product-console-smoke 300)
    owner_media(nxvm window ${PROJECT_CURRENT_VM_ARTIFACT_TARGET}
        nxvm-deployed-boot-probe nxvm-private-desktop 202)
    if(REPOSITORY_BUILD_WHP)
        foreach(mode IN ITEMS window dos)
            owner_media(nxvm-whp ${mode} ${PROJECT_CURRENT_VM_ARTIFACT_TARGET}-whp
                nxvm-deployed-boot-probe nxvm-private-desktop 202)
        endforeach()
        foreach(app IN ITEMS mypc110 myob300)
            owner_media(${app} desktop ${app}-whp myob300-desktop-native myob300-desktop-native 1620)
        endforeach()
    endif()
elseif(PROJECT_ARTIFACT_ARCHITECTURE STREQUAL "x64")
    owner_media(${NXVM_PRODUCT_ARTIFACT_NAME} setup ${PROJECT_CURRENT_VM_ARTIFACT_TARGET}
        nxvm-deployed-boot-probe nxvm-private-desktop 202)
endif()
