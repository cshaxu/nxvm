# Shared Lib tests

The PCM probe supplies a deterministic worker endpoint for client tests.
The Console Broker display probe belongs to its white-box owner and exposes
only its test interface to the outer desktop integration driver.

This suite requires only `src/lib`, `test/lib`, a C11 compiler and system
libraries. No product target, firmware, INI or media is required.

```text
cmake -S test/lib -B build/lib-tests -DCMAKE_BUILD_TYPE=Release
cmake --build build/lib-tests
ctest --test-dir build/lib-tests --output-on-failure
```

The suite owns test registration, fixtures, failure injection and its manifest.
Production verifiers remain in src/lib. Platform probes are selected explicitly
by CMake; Linux fakes test algorithms, not native Linux runtime availability.
Assertions remain enabled in Release. Scratch files stay in the build directory.
The shared file cleanup helper belongs to this suite's storage probes.

The two negative source fixtures are flat files in fixtures/. Configure copies
each into its required source-owner layout under the build directory. Each
negative test must still match its intended diagnostic, not merely fail.
Test targets use the complete relative test path; equal Win32/Linux leaf names
therefore remain distinct targets and working directories.

## Platform coverage

Matching capability tests use matching filenames. Owner-root suites are reused,
not copied into platform directories; adapter tests use controlled native calls.
Coverage alignment does not mean duplicating Windows-only behavior
for an unsupported backend, or making both platforms' source bodies identical.

| Owner | Common coverage | Platform coverage and intentional difference |
| --- | --- | --- |
| Types | Scalar/layout/atomic contracts and platform-header compilation gate | Header-only vocabulary, no backend runtime to duplicate. |
| Base | Clock arithmetic, text, UTF-16 decoding, sync arguments and cancellation priority. The process-directory test checks capacity and failures on both path leaves. | Both clock_failure and sync probes inject native failures; both keyboard_decode probes cover mapped identity, make/break and repetition. Windows also maps physical sides/keypad and host layout; Linux terminal identities have no physical scan or scalar-to-key mapping. |
| Storage | Binary writer, positions, UTF-8 paths, lock/mode and close contracts | Both file probes test open mode, seek/tell including sparse offsets, invalid encoding and failed-acquisition cleanup. Linux additionally checks flock via file_lock; Windows sharing is selected in file and exercised by common storage tests. |
| PCM | Shared FIFO, progress, cancellation and lifetime with a fake backend | Both stream probes execute their actual backend: Windows exercises native queue/initialization/failure; Linux proves public create rejects with UNSUPPORTED/null and checks stub output counts. |
| MIDI | Short/SysEx validation, capacity, cancellation with a fake backend | Both output probes execute their actual backend: Windows has native ownership/failure cases; Linux rejects acquisition and cannot send messages. |
| Console | Logical events, output and blocking gates | Windows covers native screen I/O, reader cancellation and focus. Linux probes verify unsupported operations and cancellation output. |
| Console broker | Binding, failed creation, input isolation and ownership transfer | The display fixture exercises real Console transitions through external desktop drivers. |
| Window | Native fixtures for KVM tests | Windows probes model input, capture, presentation and worker retirement. The KVM layer checks policy. |

Unit directories follow src/lib ownership: types, base, console,
console-broker, window, storage, ini and audio/{pcm,midi}. Tests use only their owner and its inward production dependencies;
assertions about independent inner contracts stay with the inner owner.
Using several components does not turn a unit into an integration test.

The shared suite registers units only. System threads and disposable
files are allowed. Real desktop and audio drivers run in the importing
repository. An endpoint availability result alone cannot prove playback.

Coverage: Types/atomic/clock, overlapping moves and text vocabulary; logical Console event/output gates;
Console broker, display and reader failure; Base sync lifetime and Linux waits; Storage
binary truncate/append writer, mode lock matrix, medium lease replacement/failure preservation and consumed-close
failure; Audio queue, cancellation, partial delivery and backend lifetime. Native GUI smoke does not prove
every terminal host or interactive product scenario.

## Complete shared suite

Copy only `lib`, `kvm`, `emulator`, `x86-debug` and `ibmpc-product` under both
`src/` and `test/`. Run from the new repository root without a desktop or audio device.

```text
cmake -G Ninja -S test/lib/support -B build/shared -DCMAKE_BUILD_TYPE=Release
cmake --build build/shared --parallel 8
ctest --test-dir build/shared --parallel 8 --no-tests=error --output-on-failure
```

The support directory owns registration and verification scripts. Its
standalone project composes the five suites without an application target.
