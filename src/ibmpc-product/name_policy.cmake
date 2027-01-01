set(ibmpc-product_target_pattern "ibmpc-product(-(hotkey|command|entry|floppy))?")
set(ibmpc-product_flat_sources TRUE)
set(ibmpc-product_provider_hotkey_policy.c ibmpc-product-hotkey)
set(ibmpc-product_test_layers lib kvm emulator x86-debug ibmpc-product)
