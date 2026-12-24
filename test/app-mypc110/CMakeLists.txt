cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(mypc110-tests LANGUAGES C)
    enable_testing()
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../src/lib" lib)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../src/x86-core-soft" x86-core-soft)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../src/nxvm-hardware" nxvm-hardware)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../src/app-mypc110" mypc110)
endif()

if(TARGET app-mypc110-real-firmware-dstn)
    add_executable(mypc110-dstn-firmware-smoke integration/dstn_firmware_smoke.c)
    target_include_directories(mypc110-dstn-firmware-smoke PRIVATE "${CMAKE_SOURCE_DIR}/src")
    target_link_libraries(mypc110-dstn-firmware-smoke PRIVATE app-mypc110-real-firmware-dstn app-mypc110-board)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(mypc110-dstn-firmware-smoke PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
    endif()
    if(TARGET build-integration-tests)
        add_dependencies(build-integration-tests mypc110-dstn-firmware-smoke)
    endif()
    add_test(NAME mypc110.integration/dstn-firmware COMMAND mypc110-dstn-firmware-smoke)
    set_tests_properties(mypc110.integration/dstn-firmware PROPERTIES LABELS "integration;mypc110" TIMEOUT 30)
endif()

add_executable(mypc110-audio-smoke unit/audio_smoke.c)
target_link_libraries(mypc110-audio-smoke PRIVATE app-mypc110-board)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mypc110-audio-smoke PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
endif()
if(TARGET build-unit-tests)
    add_dependencies(build-unit-tests mypc110-audio-smoke)
endif()
add_test(NAME mypc110.unit/audio COMMAND mypc110-audio-smoke)
set_tests_properties(mypc110.unit/audio PROPERTIES LABELS "unit;mypc110" TIMEOUT 30)

add_executable(mypc110-config-route-smoke unit/config_route_smoke.c)
target_link_libraries(mypc110-config-route-smoke PRIVATE app-mypc110-board)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mypc110-config-route-smoke PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
endif()
if(TARGET build-unit-tests)
    add_dependencies(build-unit-tests mypc110-config-route-smoke)
endif()
add_test(NAME mypc110.unit/config-route COMMAND mypc110-config-route-smoke)
set_tests_properties(mypc110.unit/config-route PROPERTIES LABELS "unit;mypc110" TIMEOUT 30)

add_executable(mypc110-firmware-binding-smoke unit/firmware_binding_smoke.c)
target_link_libraries(mypc110-firmware-binding-smoke PRIVATE app-mypc110-board)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mypc110-firmware-binding-smoke PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
endif()
if(TARGET build-unit-tests)
    add_dependencies(build-unit-tests mypc110-firmware-binding-smoke)
endif()
add_test(NAME mypc110.unit/firmware-binding COMMAND mypc110-firmware-binding-smoke)
set_tests_properties(mypc110.unit/firmware-binding PROPERTIES LABELS "unit;mypc110" TIMEOUT 30)

add_executable(mypc110-font-rom-smoke unit/font_rom_smoke.c)
target_link_libraries(mypc110-font-rom-smoke PRIVATE app-mypc110-board)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mypc110-font-rom-smoke PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
endif()
if(TARGET build-unit-tests)
    add_dependencies(build-unit-tests mypc110-font-rom-smoke)
endif()
add_test(NAME mypc110.unit/font-rom COMMAND mypc110-font-rom-smoke)
set_tests_properties(mypc110.unit/font-rom PROPERTIES LABELS "unit;mypc110" TIMEOUT 30)

add_executable(mypc110-machine-construction-smoke unit/machine_construction_smoke.c)
target_link_libraries(mypc110-machine-construction-smoke PRIVATE app-mypc110-board)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mypc110-machine-construction-smoke PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
endif()
if(TARGET build-unit-tests)
    add_dependencies(build-unit-tests mypc110-machine-construction-smoke)
endif()
add_test(NAME mypc110.unit/machine-construction COMMAND mypc110-machine-construction-smoke)
set_tests_properties(mypc110.unit/machine-construction PROPERTIES LABELS "unit;mypc110" TIMEOUT 30)

add_executable(mypc110-lpt-smoke unit/lpt_smoke.c)
target_link_libraries(mypc110-lpt-smoke PRIVATE app-mypc110-board)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mypc110-lpt-smoke PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
endif()
if(TARGET build-unit-tests)
    add_dependencies(build-unit-tests mypc110-lpt-smoke)
endif()
add_test(NAME mypc110.unit/lpt COMMAND mypc110-lpt-smoke)
set_tests_properties(mypc110.unit/lpt PROPERTIES LABELS "unit;mypc110" TIMEOUT 30)

add_executable(mypc110-inking-smoke unit/inking_smoke.c)
target_link_libraries(mypc110-inking-smoke PRIVATE app-mypc110-board)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mypc110-inking-smoke PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
endif()
if(TARGET build-unit-tests)
    add_dependencies(build-unit-tests mypc110-inking-smoke)
endif()
add_test(NAME mypc110.unit/inking COMMAND mypc110-inking-smoke)
set_tests_properties(mypc110.unit/inking PROPERTIES LABELS "unit;mypc110" TIMEOUT 30)

add_executable(mypc110-pcic-smoke unit/pc110_pcic_smoke.c)
target_link_libraries(mypc110-pcic-smoke PRIVATE app-mypc110-board)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mypc110-pcic-smoke PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
endif()
if(TARGET build-unit-tests)
    add_dependencies(build-unit-tests mypc110-pcic-smoke)
endif()
add_test(NAME mypc110.unit/pcic COMMAND mypc110-pcic-smoke)
set_tests_properties(mypc110.unit/pcic PROPERTIES LABELS "unit;mypc110" TIMEOUT 30)

add_executable(mypc110-ec-mailbox-smoke unit/ec_mailbox_smoke.c)
target_link_libraries(mypc110-ec-mailbox-smoke PRIVATE app-mypc110-board)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mypc110-ec-mailbox-smoke PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
endif()
if(TARGET build-unit-tests)
    add_dependencies(build-unit-tests mypc110-ec-mailbox-smoke)
endif()
add_test(NAME mypc110.unit/ec-mailbox COMMAND mypc110-ec-mailbox-smoke)
set_tests_properties(mypc110.unit/ec-mailbox PROPERTIES LABELS "unit;mypc110" TIMEOUT 30)

add_executable(mypc110-ec-block-smoke unit/ec_block_smoke.c)
target_link_libraries(mypc110-ec-block-smoke PRIVATE app-mypc110-board)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mypc110-ec-block-smoke PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
endif()
if(TARGET build-unit-tests)
    add_dependencies(build-unit-tests mypc110-ec-block-smoke)
endif()
add_test(NAME mypc110.unit/ec-block COMMAND mypc110-ec-block-smoke)
set_tests_properties(mypc110.unit/ec-block PROPERTIES LABELS "unit;mypc110" TIMEOUT 30)

if(TARGET app-mypc110-whp)
    add_executable(mypc110-service-admission integration/service_admission_smoke.c $<TARGET_OBJECTS:mypc110-test-product>)
    target_link_libraries(mypc110-service-admission PRIVATE app-mypc110-product)
    x86_core_select_machine(mypc110-service-admission x86-core-whp)
    set_property(TARGET mypc110-service-admission PROPERTY
        NXVM_EXECUTION_REQUEST app-mypc110-product-service)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(mypc110-service-admission PRIVATE
            -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
    endif()
    if(TARGET build-integration-tests)
        add_dependencies(build-integration-tests mypc110-service-admission)
    endif()
    add_test(NAME mypc110.integration/service-admission COMMAND mypc110-service-admission)
    add_test(NAME mypc110.integration/service-resume
        COMMAND mypc110-service-admission --resume-boot)
    set_tests_properties(mypc110.integration/service-resume PROPERTIES
        LABELS "integration;mypc110" TIMEOUT 120 RUN_SERIAL TRUE)
    set_tests_properties(mypc110.integration/service-admission PROPERTIES
        LABELS "integration;mypc110" TIMEOUT 30)
endif()

if(TARGET app-mypc110-product)
    add_executable(mypc110-product-composition-smoke integration/product_composition_smoke.c $<TARGET_OBJECTS:mypc110-test-product>)
    test_fixture_object(mypc110-test-product unit/product_fixture.c mypc110-product-composition-smoke)
    target_link_libraries(mypc110-product-composition-smoke PRIVATE app-mypc110-product)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(mypc110-product-composition-smoke PRIVATE
            -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
        if(WIN32)
            target_compile_definitions(mypc110-product-composition-smoke PRIVATE MYPC110_TEST_AUDIO_WRAP=1)
            target_link_options(mypc110-product-composition-smoke PRIVATE
                -Wl,--wrap=lib_audio_pcm_stream_create -Wl,--wrap=lib_audio_pcm_stream_enqueue)
        endif()
    endif()
    if(TARGET build-integration-tests)
        add_dependencies(build-integration-tests mypc110-product-composition-smoke)
    endif()
    add_test(NAME mypc110.integration/product-composition COMMAND mypc110-product-composition-smoke)
    set_tests_properties(mypc110.integration/product-composition PROPERTIES
        LABELS "integration;mypc110" TIMEOUT 30)
endif()

if(WIN32 AND TARGET app-mypc110)
    add_executable(mypc110-cmos-product-smoke
        integration/cmos_product_smoke.c)
    if(TARGET pc-fixture-console)
        target_sources(mypc110-cmos-product-smoke PRIVATE $<TARGET_OBJECTS:pc-fixture-console>)
    else()
        target_sources(mypc110-cmos-product-smoke PRIVATE "${CMAKE_SOURCE_DIR}/test/setup/console_process.c")
    endif()
    target_include_directories(mypc110-cmos-product-smoke PRIVATE "${CMAKE_SOURCE_DIR}")
    target_link_libraries(mypc110-cmos-product-smoke PRIVATE lib-storage)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(mypc110-cmos-product-smoke PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    if(NOT "mypc110" IN_LIST native_only)
        add_dependencies(mypc110-cmos-product-smoke app-mypc110)
    endif()
    if(TARGET build-integration-tests)
        add_dependencies(build-integration-tests mypc110-cmos-product-smoke)
    endif()
    add_test(NAME mypc110.integration/dstn-cmos-product
        COMMAND mypc110-cmos-product-smoke $<TARGET_FILE:app-mypc110>
            "${CMAKE_BINARY_DIR}")
    set_tests_properties(mypc110.integration/dstn-cmos-product PROPERTIES
        LABELS "integration;mypc110" TIMEOUT 30 RUN_SERIAL TRUE)
    if(TARGET app-mypc110-whp)
        if(NOT "mypc110" IN_LIST soft_only)
            add_dependencies(mypc110-cmos-product-smoke app-mypc110-whp)
        endif()
        add_test(NAME mypc110.integration/dstn-cmos-host
            COMMAND mypc110-cmos-product-smoke $<TARGET_FILE:app-mypc110-whp>
                "${CMAKE_BINARY_DIR}" host)
        set_tests_properties(mypc110.integration/dstn-cmos-host PROPERTIES
            LABELS "integration;mypc110" TIMEOUT 60 RUN_SERIAL TRUE)
    endif()
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        get_target_property(artifact app-mypc110 MYPC110_ARTIFACT_NAME)
        get_target_property(bios app-mypc110 MYPC110_DSTN_BIOS_PATH)
        get_target_property(font app-mypc110 MYPC110_FONT_PATH)
        function(mypc110_verify_firmware target suffix filename)
            set(check "mypc110.integration/artifact-firmware${suffix}")
            add_test(NAME "${check}"
                COMMAND "${CMAKE_COMMAND}"
                    "-DPROJECT_ARTIFACT_PATH=$<TARGET_FILE:${target}>"
                    "-DPROJECT_ARTIFACT_ARCHITECTURE=${PROJECT_ARTIFACT_ARCHITECTURE}"
                    "-DDEPLOYED_PATH=${CMAKE_CURRENT_BINARY_DIR}/artifact-firmware-positive/${filename}"
                    "-DEXPECTED_BIOS=${bios}"
                    "-DFONT_FILE=${font}"
                    "-DSOURCE_ROOT=${CMAKE_SOURCE_DIR}"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/integration/artifact_firmware.cmake")
            set_tests_properties("${check}" PROPERTIES LABELS "integration;mypc110" TIMEOUT 120)
        endfunction()
        mypc110_verify_firmware(app-mypc110 "" "${artifact}")
        if(TARGET app-mypc110-whp)
            mypc110_verify_firmware(app-mypc110-whp "-host" "mypc110_whp.exe")
        endif()
        add_test(NAME mypc110.integration/artifact-wrong-firmware
            COMMAND "${CMAKE_COMMAND}"
                "-DPROJECT_ARTIFACT_PATH=$<TARGET_FILE:app-mypc110>"
                "-DPROJECT_ARTIFACT_ARCHITECTURE=${PROJECT_ARTIFACT_ARCHITECTURE}"
                "-DDEPLOYED_PATH=${CMAKE_CURRENT_BINARY_DIR}/artifact-firmware-negative/${artifact}"
                "-DFONT_FILE=${font}"
                "-DSOURCE_ROOT=${CMAKE_SOURCE_DIR}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/integration/artifact_firmware_negative.cmake")
        set_tests_properties(mypc110.integration/artifact-wrong-firmware PROPERTIES
            LABELS "integration;mypc110" TIMEOUT 120)
    endif()
endif()

if(TARGET app-mypc110-real-firmware-dstn)
    add_executable(mypc110-real-firmware-post-integration
        integration/real_firmware_post_integration.c)
    target_link_libraries(mypc110-real-firmware-post-integration PRIVATE
        app-mypc110-board app-mypc110-real-firmware-dstn nxvm-test-session)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(mypc110-real-firmware-post-integration PRIVATE
            -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
    endif()
    if(TARGET build-integration-tests)
        add_dependencies(build-integration-tests mypc110-real-firmware-post-integration)
    endif()
    # The firmware receiver covers the earlier timer/SMI prefixes and
    # the integrated controller's reset, IRQ and four SENSE results.
    add_test(NAME mypc110.integration/real-firmware-fdc-reset
        COMMAND mypc110-real-firmware-post-integration --fdc-reset)
    set_tests_properties(mypc110.integration/real-firmware-fdc-reset PROPERTIES
        LABELS "integration;mypc110" TIMEOUT 180)
    # Original BIOS branch: retained power plus ordinary POST/INT19.
    # Keep this CPU-bound whole route isolated from other CTest workloads.
    add_test(NAME mypc110.integration/real-firmware-resume-boot-handoff
        COMMAND mypc110-real-firmware-post-integration --resume-boot)
    # The optimized x86 guest handoff measured 356 seconds; retain bounded
    # host headroom without changing the guest or the x64 budget.
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
        set(mypc110_boot_timeout 600)
    else()
        set(mypc110_boot_timeout 360)
    endif()
    set_tests_properties(mypc110.integration/real-firmware-resume-boot-handoff PROPERTIES
        LABELS "integration;mypc110" TIMEOUT ${mypc110_boot_timeout} RUN_SERIAL TRUE)
    add_test(NAME mypc110.integration/real-firmware-cold-boot-handoff
        COMMAND mypc110-real-firmware-post-integration --cold-boot)
    set_tests_properties(mypc110.integration/real-firmware-cold-boot-handoff PROPERTIES
        LABELS "integration;mypc110" TIMEOUT ${mypc110_boot_timeout} RUN_SERIAL TRUE)
endif()
