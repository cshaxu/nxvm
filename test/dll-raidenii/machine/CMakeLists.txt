dll_raidenii_test_register_unit(dll-raidenii-test-machine-audio audio_smoke.c
    dll-raidenii-machine myraidenii.unit.machine.audio)
dll_raidenii_test_register_unit(dll-raidenii-test-machine-driver driver_smoke.c
    dll-raidenii-machine myraidenii.unit.machine.driver)
dll_raidenii_test_register_unit(dll-raidenii-test-machine-input-fifo input_fifo_smoke.c
    dll-raidenii-machine myraidenii.unit.machine.input-fifo)
target_link_libraries(dll-raidenii-test-machine-input-fifo PRIVATE kvm-base)
dll_raidenii_test_register_unit(dll-raidenii-test-machine-image-hash image_hash_smoke.c
    dll-raidenii-machine myraidenii.unit.machine.image-hash)
dll_raidenii_test_register_unit(dll-raidenii-test-machine-configuration configuration_smoke.c
    dll-raidenii-machine myraidenii.unit.machine.configuration)
