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
    add_executable(app-mypc110-test-integration-dstn-firmware integration/dstn_firmware_smoke.c)
    target_include_directories(app-mypc110-test-integration-dstn-firmware PRIVATE "${CMAKE_SOURCE_DIR}/src")
    target_link_libraries(app-mypc110-test-integration-dstn-firmware PRIVATE app-mypc110-real-firmware-dstn app-mypc110-board)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(app-mypc110-test-integration-dstn-firmware PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
    endif()
    if(TARGET build-integration-tests)
        add_dependencies(build-integration-tests app-mypc110-test-integration-dstn-firmware)
    endif()
    add_test(NAME mypc110.integration/dstn-firmware COMMAND app-mypc110-test-integration-dstn-firmware)
    set_tests_properties(mypc110.integration/dstn-firmware PROPERTIES LABELS "integration;mypc110" TIMEOUT 30)
endif()

add_executable(app-mypc110-test-audio audio_smoke.c)
target_link_libraries(app-mypc110-test-audio PRIVATE app-mypc110-board)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(app-mypc110-test-audio PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
endif()
if(TARGET build-unit-tests)
    add_dependencies(build-unit-tests app-mypc110-test-audio)
endif()
add_test(NAME mypc110.unit/audio COMMAND app-mypc110-test-audio)
set_tests_properties(mypc110.unit/audio PROPERTIES LABELS "unit;mypc110" TIMEOUT 30)

add_executable(app-mypc110-test-config-route config_route_smoke.c)
target_link_libraries(app-mypc110-test-config-route PRIVATE app-mypc110-board)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(app-mypc110-test-config-route PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
endif()
if(TARGET build-unit-tests)
    add_dependencies(build-unit-tests app-mypc110-test-config-route)
endif()
add_test(NAME mypc110.unit/config-route COMMAND app-mypc110-test-config-route)
set_tests_properties(mypc110.unit/config-route PROPERTIES LABELS "unit;mypc110" TIMEOUT 30)

add_executable(app-mypc110-test-firmware-binding firmware_binding_smoke.c)
target_link_libraries(app-mypc110-test-firmware-binding PRIVATE app-mypc110-board)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(app-mypc110-test-firmware-binding PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
endif()
if(TARGET build-unit-tests)
    add_dependencies(build-unit-tests app-mypc110-test-firmware-binding)
endif()
add_test(NAME mypc110.unit/firmware-binding COMMAND app-mypc110-test-firmware-binding)
set_tests_properties(mypc110.unit/firmware-binding PROPERTIES LABELS "unit;mypc110" TIMEOUT 30)

add_executable(app-mypc110-test-font-rom font_rom_smoke.c)
target_link_libraries(app-mypc110-test-font-rom PRIVATE app-mypc110-board)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(app-mypc110-test-font-rom PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
endif()
if(TARGET build-unit-tests)
    add_dependencies(build-unit-tests app-mypc110-test-font-rom)
endif()
add_test(NAME mypc110.unit/font-rom COMMAND app-mypc110-test-font-rom)
set_tests_properties(mypc110.unit/font-rom PROPERTIES LABELS "unit;mypc110" TIMEOUT 30)

add_executable(app-mypc110-test-machine-construction machine_construction_smoke.c)
target_link_libraries(app-mypc110-test-machine-construction PRIVATE app-mypc110-board)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(app-mypc110-test-machine-construction PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
endif()
if(TARGET build-unit-tests)
    add_dependencies(build-unit-tests app-mypc110-test-machine-construction)
endif()
add_test(NAME mypc110.unit/machine-construction COMMAND app-mypc110-test-machine-construction)
set_tests_properties(mypc110.unit/machine-construction PROPERTIES LABELS "unit;mypc110" TIMEOUT 30)

add_executable(app-mypc110-test-lpt lpt_smoke.c)
target_link_libraries(app-mypc110-test-lpt PRIVATE app-mypc110-board)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(app-mypc110-test-lpt PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
endif()
if(TARGET build-unit-tests)
    add_dependencies(build-unit-tests app-mypc110-test-lpt)
endif()
add_test(NAME mypc110.unit/lpt COMMAND app-mypc110-test-lpt)
set_tests_properties(mypc110.unit/lpt PROPERTIES LABELS "unit;mypc110" TIMEOUT 30)

add_executable(app-mypc110-test-inking inking_smoke.c)
target_link_libraries(app-mypc110-test-inking PRIVATE app-mypc110-board)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(app-mypc110-test-inking PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
endif()
if(TARGET build-unit-tests)
    add_dependencies(build-unit-tests app-mypc110-test-inking)
endif()
add_test(NAME mypc110.unit/inking COMMAND app-mypc110-test-inking)
set_tests_properties(mypc110.unit/inking PROPERTIES LABELS "unit;mypc110" TIMEOUT 30)

add_executable(app-mypc110-test-pc110-pcic pc110_pcic_smoke.c)
target_link_libraries(app-mypc110-test-pc110-pcic PRIVATE app-mypc110-board)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(app-mypc110-test-pc110-pcic PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
endif()
if(TARGET build-unit-tests)
    add_dependencies(build-unit-tests app-mypc110-test-pc110-pcic)
endif()
add_test(NAME mypc110.unit/pcic COMMAND app-mypc110-test-pc110-pcic)
set_tests_properties(mypc110.unit/pcic PROPERTIES LABELS "unit;mypc110" TIMEOUT 30)

add_executable(app-mypc110-test-ec-mailbox ec_mailbox_smoke.c)
target_link_libraries(app-mypc110-test-ec-mailbox PRIVATE app-mypc110-board)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(app-mypc110-test-ec-mailbox PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
endif()
if(TARGET build-unit-tests)
    add_dependencies(build-unit-tests app-mypc110-test-ec-mailbox)
endif()
add_test(NAME mypc110.unit/ec-mailbox COMMAND app-mypc110-test-ec-mailbox)
set_tests_properties(mypc110.unit/ec-mailbox PROPERTIES LABELS "unit;mypc110" TIMEOUT 30)

add_executable(app-mypc110-test-ec-block ec_block_smoke.c)
target_link_libraries(app-mypc110-test-ec-block PRIVATE app-mypc110-board)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(app-mypc110-test-ec-block PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
endif()
if(TARGET build-unit-tests)
    add_dependencies(build-unit-tests app-mypc110-test-ec-block)
endif()
add_test(NAME mypc110.unit/ec-block COMMAND app-mypc110-test-ec-block)
set_tests_properties(mypc110.unit/ec-block PROPERTIES LABELS "unit;mypc110" TIMEOUT 30)

if(TARGET app-mypc110-whp)
    add_executable(app-mypc110-test-integration-service-admission integration/service_admission_smoke.c $<TARGET_OBJECTS:app-mypc110-test-product-fixture>)
    target_link_libraries(app-mypc110-test-integration-service-admission PRIVATE app-mypc110-product)
    x86_core_select_machine(app-mypc110-test-integration-service-admission x86-core-whp)
    set_property(TARGET app-mypc110-test-integration-service-admission PROPERTY
        NXVM_EXECUTION_REQUEST app-mypc110-product-service)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(app-mypc110-test-integration-service-admission PRIVATE
            -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
    endif()
    if(TARGET build-integration-tests)
        add_dependencies(build-integration-tests app-mypc110-test-integration-service-admission)
    endif()
    add_test(NAME mypc110.integration/service-admission COMMAND app-mypc110-test-integration-service-admission)
    add_test(NAME mypc110.integration/service-resume
        COMMAND app-mypc110-test-integration-service-admission --resume-boot)
    set_tests_properties(mypc110.integration/service-resume PROPERTIES
        LABELS "integration;mypc110" TIMEOUT 120 RUN_SERIAL TRUE)
    set_tests_properties(mypc110.integration/service-admission PROPERTIES
        LABELS "integration;mypc110" TIMEOUT 30)
endif()

if(TARGET app-mypc110-product)
    add_executable(app-mypc110-test-integration-product-composition integration/product_composition_smoke.c $<TARGET_OBJECTS:app-mypc110-test-product-fixture>)
    test_fixture_object(app-mypc110-test-product-fixture product_fixture.c app-mypc110-test-integration-product-composition)
    target_include_directories(app-mypc110-test-integration-product-composition PRIVATE "${CMAKE_SOURCE_DIR}")
    target_link_libraries(app-mypc110-test-integration-product-composition PRIVATE app-mypc110-product lib-ini)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(app-mypc110-test-integration-product-composition PRIVATE
            -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
        if(WIN32)
            target_compile_definitions(app-mypc110-test-integration-product-composition PRIVATE MYPC110_TEST_AUDIO_WRAP=1)
            target_link_options(app-mypc110-test-integration-product-composition PRIVATE
                -Wl,--wrap=lib_audio_pcm_stream_create -Wl,--wrap=lib_audio_pcm_stream_enqueue)
        endif()
    endif()
    if(TARGET build-integration-tests)
        add_dependencies(build-integration-tests app-mypc110-test-integration-product-composition)
    endif()
    add_test(NAME mypc110.integration/product-composition COMMAND app-mypc110-test-integration-product-composition)
    set_tests_properties(mypc110.integration/product-composition PROPERTIES
        LABELS "integration;mypc110" TIMEOUT 30)
endif()

if(WIN32 AND TARGET app-mypc110)
    add_executable(app-mypc110-test-integration-cmos-product
        integration/cmos_product_smoke.c)
    if(TARGET pc-fixture-console)
        target_sources(app-mypc110-test-integration-cmos-product PRIVATE $<TARGET_OBJECTS:pc-fixture-console>)
    else()
        target_sources(app-mypc110-test-integration-cmos-product PRIVATE "${CMAKE_SOURCE_DIR}/test/setup/console_process.c")
    endif()
    target_include_directories(app-mypc110-test-integration-cmos-product PRIVATE "${CMAKE_SOURCE_DIR}")
    target_link_libraries(app-mypc110-test-integration-cmos-product PRIVATE lib-storage)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(app-mypc110-test-integration-cmos-product PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    if(NOT "mypc110" IN_LIST native_only)
        add_dependencies(app-mypc110-test-integration-cmos-product app-mypc110)
    endif()
    if(TARGET build-integration-tests)
        add_dependencies(build-integration-tests app-mypc110-test-integration-cmos-product)
    endif()
    add_test(NAME mypc110.integration/dstn-cmos-product
        COMMAND app-mypc110-test-integration-cmos-product ${repository_test_host} $<TARGET_FILE:app-mypc110>
            "${NXVM_TEMP}/current")
    set_tests_properties(mypc110.integration/dstn-cmos-product PROPERTIES
        LABELS "integration;mypc110" TIMEOUT 30 RUN_SERIAL TRUE)
    if(TARGET app-mypc110-whp)
        if(NOT "mypc110" IN_LIST soft_only)
            add_dependencies(app-mypc110-test-integration-cmos-product app-mypc110-whp)
        endif()
        add_test(NAME mypc110.integration/dstn-cmos-host
            COMMAND app-mypc110-test-integration-cmos-product ${repository_test_host} $<TARGET_FILE:app-mypc110-whp>
                "${NXVM_TEMP}/current" host)
        set_tests_properties(mypc110.integration/dstn-cmos-host PROPERTIES
            LABELS "integration;mypc110" TIMEOUT 60 RUN_SERIAL TRUE)
    endif()
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        get_target_property(artifact app-mypc110 MYPC110_ARTIFACT_NAME)
        get_target_property(bios app-mypc110 MYPC110_DSTN_BIOS_PATH)
        get_target_property(font app-mypc110 MYPC110_FONT_PATH)
        function(app_mypc110_test_verify_firmware target suffix filename)
            set(check "mypc110.integration/artifact-firmware${suffix}")
            add_test(NAME "${check}"
                COMMAND "${CMAKE_COMMAND}"
                    "-DPROJECT_ARTIFACT_PATH=$<TARGET_FILE:${target}>"
                    "-DPROJECT_ARTIFACT_ARCHITECTURE=${PROJECT_ARTIFACT_ARCHITECTURE}"
                    "-DDEPLOYED_PATH=${NXVM_TEMP}/current/mypc110/${PROJECT_ARTIFACT_ARCHITECTURE}/artifact-firmware-positive/${filename}"
                    "-DEXPECTED_BIOS=${bios}"
                    "-DFONT_FILE=${font}"
                    "-DSOURCE_ROOT=${CMAKE_SOURCE_DIR}"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/integration/artifact_firmware.cmake")
            set_tests_properties("${check}" PROPERTIES LABELS "integration;mypc110" TIMEOUT 120)
        endfunction()
        app_mypc110_test_verify_firmware(app-mypc110 "" "${artifact}")
        if(TARGET app-mypc110-whp)
            app_mypc110_test_verify_firmware(app-mypc110-whp "-host" "mypc110whp.dll")
        endif()
        add_test(NAME mypc110.integration/artifact-wrong-firmware
            COMMAND "${CMAKE_COMMAND}"
                "-DPROJECT_ARTIFACT_PATH=$<TARGET_FILE:app-mypc110>"
                "-DPROJECT_ARTIFACT_ARCHITECTURE=${PROJECT_ARTIFACT_ARCHITECTURE}"
                "-DDEPLOYED_PATH=${NXVM_TEMP}/current/mypc110/${PROJECT_ARTIFACT_ARCHITECTURE}/artifact-firmware-negative/${artifact}"
                "-DFONT_FILE=${font}"
                "-DSOURCE_ROOT=${CMAKE_SOURCE_DIR}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/integration/artifact_firmware_negative.cmake")
        set_tests_properties(mypc110.integration/artifact-wrong-firmware PROPERTIES
            LABELS "integration;mypc110" TIMEOUT 120)
    endif()
endif()

if(TARGET app-mypc110-real-firmware-dstn)
    add_executable(app-mypc110-test-integration-real-firmware-post-integration
        integration/real_firmware_post_integration.c)
    target_link_libraries(app-mypc110-test-integration-real-firmware-post-integration PRIVATE
        app-mypc110-board app-mypc110-real-firmware-dstn nxvm-test-session)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(app-mypc110-test-integration-real-firmware-post-integration PRIVATE
            -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
    endif()
    if(TARGET build-integration-tests)
        add_dependencies(build-integration-tests app-mypc110-test-integration-real-firmware-post-integration)
    endif()
    # The firmware receiver covers the earlier timer/SMI prefixes and
    # the integrated controller's reset, IRQ and four SENSE results.
    add_test(NAME mypc110.integration/real-firmware-fdc-reset
        COMMAND app-mypc110-test-integration-real-firmware-post-integration --fdc-reset)
    set_tests_properties(mypc110.integration/real-firmware-fdc-reset PROPERTIES
        LABELS "integration;mypc110" TIMEOUT 180)
    # Original BIOS branch: retained power plus ordinary POST/INT19.
    # Keep this CPU-bound whole route isolated from other CTest workloads.
    add_test(NAME mypc110.integration/real-firmware-resume-boot-handoff
        COMMAND app-mypc110-test-integration-real-firmware-post-integration --resume-boot)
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
        COMMAND app-mypc110-test-integration-real-firmware-post-integration --cold-boot)
    set_tests_properties(mypc110.integration/real-firmware-cold-boot-handoff PROPERTIES
        LABELS "integration;mypc110" TIMEOUT ${mypc110_boot_timeout} RUN_SERIAL TRUE)
endif()
