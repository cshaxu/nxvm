app_myraidenii_test_register_unit(app-myraidenii-test-core-board-bus board_bus_smoke.c
    app-myraidenii-core myraidenii.core/board-bus-smoke)
if(MINGW AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
    app_myraidenii_test_register_unit(app-myraidenii-test-core-release release_smoke.c
        app-myraidenii-core myraidenii.core/release-smoke)
    target_link_options(app-myraidenii-test-core-release PRIVATE
        LINKER:--wrap=x86_core_base_machine_destroy LINKER:--wrap=x86_core_base_machine_reset)
endif()
app_myraidenii_test_register_unit(app-myraidenii-test-core-graphics graphics_smoke.c
    app-myraidenii-core myraidenii.core/graphics-smoke)
app_myraidenii_test_register_unit(app-myraidenii-test-core-sprite-buffer sprite_buffer_smoke.c
    app-myraidenii-core myraidenii.core/sprite-buffer-smoke)
app_myraidenii_test_register_unit(app-myraidenii-test-core-sprite sprite_smoke.c
    app-myraidenii-core myraidenii.core/sprite-smoke)
app_myraidenii_test_register_unit(app-myraidenii-test-core-sound sound_smoke.c
    app-myraidenii-core myraidenii.core/sound-smoke)
