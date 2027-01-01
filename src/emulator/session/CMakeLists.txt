add_library(emulator-session
    session.c
    presentation.c
    event_queue.c
    presentation_state.c)
target_include_directories(emulator-session PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../..)
target_link_libraries(emulator-session PUBLIC kvm-types emulator-machine kvm-session PRIVATE emulator-control lib-console-broker lib-base-core kvm-base)
