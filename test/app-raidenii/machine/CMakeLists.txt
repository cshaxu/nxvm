app_raidenii_test_register_unit(app-raidenii-test-machine-audio audio_smoke.c
    app-raidenii-machine myraidenii.unit.machine.audio)
app_raidenii_test_register_unit(app-raidenii-test-machine-driver driver_smoke.c
    app-raidenii-machine myraidenii.unit.machine.driver)
app_raidenii_test_register_unit(app-raidenii-test-machine-input-fifo input_fifo_smoke.c
    app-raidenii-machine myraidenii.unit.machine.input-fifo)
target_link_libraries(app-raidenii-test-machine-input-fifo PRIVATE kvm-base)
app_raidenii_test_register_unit(app-raidenii-test-machine-image-hash image_hash_smoke.c
    app-raidenii-machine myraidenii.unit.machine.image-hash)
app_raidenii_test_register_unit(app-raidenii-test-machine-configuration configuration_smoke.c
    app-raidenii-machine myraidenii.unit.machine.configuration)
