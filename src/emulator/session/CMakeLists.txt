add_library(emulator-session
    session.c
    presentation.c
    presentation_plan.c
    control.c
    control_state.c)
target_include_directories(emulator-session PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../..)
target_link_libraries(emulator-session PUBLIC kvm-types emulator-machine kvm-session PRIVATE emulator-control console-broker base kvm-base)
