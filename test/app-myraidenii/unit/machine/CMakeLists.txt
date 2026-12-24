app_myraidenii_test_register_unit(app-myraidenii-test-machine-audio audio_smoke.c
    app-myraidenii-machine myraidenii.unit.machine.audio)
app_myraidenii_test_register_unit(app-myraidenii-test-machine-driver driver_smoke.c
    app-myraidenii-machine myraidenii.unit.machine.driver)
app_myraidenii_test_register_unit(app-myraidenii-test-machine-input-fifo input_fifo_smoke.c
    app-myraidenii-machine myraidenii.unit.machine.input-fifo)
target_link_libraries(app-myraidenii-test-machine-input-fifo PRIVATE kvm-base)
app_myraidenii_test_register_unit(app-myraidenii-test-machine-image-hash image_hash_smoke.c
    app-myraidenii-machine myraidenii.unit.machine.image-hash)
app_myraidenii_test_register_unit(app-myraidenii-test-machine-configuration configuration_smoke.c
    app-myraidenii-machine myraidenii.unit.machine.configuration)
