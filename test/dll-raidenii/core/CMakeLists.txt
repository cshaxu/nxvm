dll_raidenii_test_register_unit(dll-raidenii-test-core-board-bus board_bus_smoke.c
    dll-raidenii-core myraidenii.core/board-bus-smoke)
if(MINGW AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
    dll_raidenii_test_register_unit(dll-raidenii-test-core-release release_smoke.c
        dll-raidenii-core myraidenii.core/release-smoke)
    target_link_options(dll-raidenii-test-core-release PRIVATE
        LINKER:--wrap=x86_core_base_machine_destroy LINKER:--wrap=x86_core_base_machine_reset)
endif()
dll_raidenii_test_register_unit(dll-raidenii-test-core-graphics graphics_smoke.c
    dll-raidenii-core myraidenii.core/graphics-smoke)
dll_raidenii_test_register_unit(dll-raidenii-test-core-sprite-buffer sprite_buffer_smoke.c
    dll-raidenii-core myraidenii.core/sprite-buffer-smoke)
dll_raidenii_test_register_unit(dll-raidenii-test-core-sprite sprite_smoke.c
    dll-raidenii-core myraidenii.core/sprite-smoke)
dll_raidenii_test_register_unit(dll-raidenii-test-core-sound sound_smoke.c
    dll-raidenii-core myraidenii.core/sound-smoke)
