add_library(emulator-ui
    ui.c
    presentation_plan.c)
target_include_directories(emulator-ui PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../..)
target_link_libraries(emulator-ui PUBLIC
    console kvm-types kvm-base PRIVATE console-broker kvm-window kvm-console)
