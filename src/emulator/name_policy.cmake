set(emulator_target_pattern "emulator-(machine|snapshot|control|session|product(-monitor)?)")
set(emulator_provider_product/monitor.c emulator-product-monitor)
set(emulator_test_layers lib kvm emulator)
set(emulator_test_objects emulator-test-machine-input-probe emulator-test-session-composition-probe)
