myraidenii_register_unit(myraidenii-unit-machine-audio-smoke audio_smoke.c
    app-myraidenii-machine myraidenii.unit.machine.audio)
myraidenii_register_unit(myraidenii-unit-machine-driver-smoke driver_smoke.c
    app-myraidenii-machine myraidenii.unit.machine.driver)
myraidenii_register_unit(myraidenii-unit-machine-input-fifo-smoke input_fifo_smoke.c
    app-myraidenii-machine myraidenii.unit.machine.input-fifo)
target_link_libraries(myraidenii-unit-machine-input-fifo-smoke PRIVATE kvm-base)
myraidenii_register_unit(myraidenii-unit-machine-image-hash-smoke image_hash_smoke.c
    app-myraidenii-machine myraidenii.unit.machine.image-hash)
myraidenii_register_unit(myraidenii-unit-machine-configuration-smoke configuration_smoke.c
    app-myraidenii-machine myraidenii.unit.machine.configuration)
