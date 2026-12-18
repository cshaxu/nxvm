# Build coverage never depends on the requested execution scope.
if(key STREQUAL "default" OR (pc AND arch STREQUAL "x64"))
    list(APPEND tests nxvm-private-desktop nxvm-deployed-boot-probe)
endif()
if(key STREQUAL "default")
    list(APPEND tests build-unit-tests build-integration-tests
        myraidenii-selected-set-startup-probe myraidenii-selected-set-product-console-smoke
        mynes-machine-owner-rom-probe mynes-controller-input-probe mynes-performance-probe)
    if(arch STREQUAL "x64")
        list(APPEND tests myob300-desktop-native)
    endif()
elseif(key STREQUAL "runos")
    foreach(kind IN ITEMS scanout soft cleanup service control probe resources monitor memory vhd mount native)
        list(APPEND tests runos-${kind}-check)
    endforeach()
elseif(arch STREQUAL "x64")
    list(APPEND tests vm-profile-floppy-boot-matrix pc-product-ini-identity-smoke session-ini-status-smoke)
    if(key STREQUAL "model")
        list(APPEND tests vm-model40-console-ini-smoke vm-model40-frame-start-smoke
            vm-ini-cmos-seed-smoke vm-model40-byob-retirement-capture vm-model40-byob-dos-boot-probe)
    elseif(key STREQUAL "at")
        list(APPEND tests my5170-console-lifecycle-smoke vm-ini-cmos-seed-smoke)
    endif()
endif()
