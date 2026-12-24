myraidenii_register_unit(myraidenii-core-board-bus-smoke board_bus_smoke.c
    app-myraidenii-core myraidenii.core/board-bus-smoke)
if(MINGW AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
    myraidenii_register_unit(myraidenii-core-release-smoke release_smoke.c
        app-myraidenii-core myraidenii.core/release-smoke)
    target_link_options(myraidenii-core-release-smoke PRIVATE
        LINKER:--wrap=x86_core_machine_destroy LINKER:--wrap=x86_core_machine_reset)
endif()
myraidenii_register_unit(myraidenii-core-graphics-smoke graphics_smoke.c
    app-myraidenii-core myraidenii.core/graphics-smoke)
myraidenii_register_unit(myraidenii-core-sprite-buffer-smoke sprite_buffer_smoke.c
    app-myraidenii-core myraidenii.core/sprite-buffer-smoke)
myraidenii_register_unit(myraidenii-core-sprite-smoke sprite_smoke.c
    app-myraidenii-core myraidenii.core/sprite-smoke)
myraidenii_register_unit(myraidenii-core-sound-smoke sound_smoke.c
    app-myraidenii-core myraidenii.core/sound-smoke)
