# IBM PC Product

Standalone CMake projects are `shared-ibmpc-product` (source) and `shared-test-ibmpc-product` (tests).

Entry assembles Command and Hotkey. Link ibmpc-product for this composition.
Command owns command routing and debugger state. Its extension contract in
command_extensions_interface.h also serves optional Floppy without Debug.
extensions_interface.h combines both policies for Entry. Startup UI options
remain independent.

For an independent product set IBMPC_PRODUCT_BUILD_COMMAND=OFF before adding
the directory. Link only ibmpc-product-hotkey and include
ibmpc-product/hotkey_policy_interface.h. Supply the shared Lib, KVM and
Emulator source packages. The library also exports the smaller sequence API
in hotkey_interface.h. Static linking extracts policy and Monitor code only
when referenced. Both PC policies use emulator-product-monitor. Only Entry
needs the full emulator-product composition target.

Keep the context and borrowed extension rows alive through Session teardown.
Configure after setting up the product's own Monitor. For example, given
caller-owned storage and a live Machine, initialize both registries as follows.

    *keys = (ibmpc_product_hotkey_context){.machine = machine};
    lib_status status = ibmpc_product_hotkey_configure(keys, monitor);
    if (status != LIB_STATUS_OK) return status;
    options->presentation.kvm.window.component.hotkeys = keys->registry;
    options->presentation.kvm.console.hotkeys = keys->registry;

Use the registry and Monitor help map only after successful configuration.
A failed registration can leave a partial registry and help rows in the
context. The product's handle_hotkey callback calls
ibmpc_product_hotkey_dispatch(keys, monitor, state, identifier, out_result).
KVM consumes interface, fullscreen and mouse identifiers before this callback.
If a product changes its capture source instead of toggling KVM selection,
assign its own unique identifier to the interface registration in the
product's copy before binding either leaf. Handle that identifier locally
and dispatch the rest normally. Keep window close and runtime policy local.

With Command off set IBMPC_PRODUCT_BUILD_FLOPPY=ON to expose Floppy.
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
