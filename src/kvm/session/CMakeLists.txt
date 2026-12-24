add_library(kvm-session hotkey.c presentation.c session.c)
target_include_directories(kvm-session PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../..)
target_link_libraries(kvm-session PUBLIC console kvm-types kvm-base PRIVATE types kvm-window kvm-console)
