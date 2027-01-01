# Shared Emulator tests

This package selects C11 without extensions in standalone and embedded builds.
GNU/Clang builds enable -Wall -Wextra -Wpedantic -Werror in this package only.

Use `src/lib`, `src/kvm`, `src/emulator`, `test/lib` and `test/emulator` in place.
The suite uses registration and verification scripts under
`test/lib/support` from the Lib test package. Each layer selects its own tests.

Unit directories mirror machine, snapshot, control, session and product. Each unit tests its
owner's responsibility using legal inward production dependencies; unrelated
inner-contract assertions belong to that inner owner. The importing application owns real desktop, audio and guest media
workflows. All Emulator units run without them.

```text
cmake -S test/emulator -B build/emulator-tests -DCMAKE_BUILD_TYPE=Release
cmake --build build/emulator-tests
ctest --test-dir build/emulator-tests --output-on-failure
```

Coverage: public Product construction/ordered teardown; atomic Session creation, first event order and destruction, copied presentation/runtime/frame ingress;
Session presentation initialization cleanup and monitor/control status propagation; publication
value copy and run identity; session FIFO/wake, derived presentation/state matrix, input admission
and retirement, source-local physical-key identity, machine input FIFO,
machine/executor/debug byte-transport lease contracts with a fake driver,
source manifests and dependency graphs. Emulator sync
tests use Base. The fake driver checks executor identity with C11 thread-local
storage. Windows runs provide no Linux execution evidence.

`product/machine_fixture.h` and `product/machine_fixture.c` own that neutral fake driver and its
Base synchronization resources. Emulator tests inject a token protocol; other
test packages own their own minimal drivers. No architecture
commands or registers belong to this fixture. The scripted `machine_wait` test
separately covers failure interleavings without scheduling or desktop input.

The Monitor unit links directly to emulator-product-monitor.
With `-DEMULATOR_BUILD_RUNTIME=OFF`, it runs with both manifests and
the Monitor test boundary check without KVM. Full builds also verify
the runtime corpus against the KVM action definitions.

Snapshot uses a Machine stub and real Storage files. It checks lazy truncation,
unsupported saves, close failure precedence and missing files.

CLI bindings, original machine execution, cooked/raw presentation, firmware
and media integration remain in the importing application's test suite. They
are not copied or weakened to turn them into Emulator unit tests.
