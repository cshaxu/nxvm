# IBM PC Product

Standalone CMake projects are `shared-ibmpc-product` (source) and `shared-test-ibmpc-product` (tests).

Entry assembles two peer policies. Command owns Monitor extensions and debugger
routing. Hotkey owns PC chords, help and guest key sequences. Link
`ibmpc-product` for the composed product. Independent consumers can link
`ibmpc-product-hotkey` and include `ibmpc-product/hotkey_interface.h`
for guest key sequences without linking the PC registration policy,
Monitor, Command or x86-debug. Set
`IBMPC_PRODUCT_BUILD_COMMAND=OFF` before adding the source directory when
only Hotkey is needed. Add `IBMPC_PRODUCT_BUILD_FLOPPY=ON` to expose Floppy alongside it. This requires Lib, KVM and Emulator but no x86-debug
source tree. Full products keep the default ON and configure the command
and hotkey branches of ibmpc_product_extensions independently.
Use extensions_interface.h for extension configuration and ui_interface.h
for startup display options. Neither exposes the debugger context.

For a product with drive A, explicitly link `ibmpc-product-floppy` and copy
`ibmpc_product_floppy` from `ibmpc-product/floppy_interface.h` into the command
extensions before assigning any snapshot callback. Products with additional
commands can delegate to its submit callback and include its help rows.
This optional target is excluded from the default build and never linked
by Entry, Command or Hotkey. The Machine driver owns media changes.

Emulator Product remains the sole neutral
composition/session lifetime owner. App supplies a composed machine and optional
command/snapshot callbacks. No machine information or speed policy is defined here.

Monitor routing passes whole lines to Emulator Product and forwards its borrowed
argument lists to App callbacks without reparsing. DEBUG routing retains its
independent grammar. Extension/snapshot callback consumers must migrate from raw
strings to the counted list; no compatibility callback is retained.
