# Emulator corpus

Standalone CMake projects are `shared-emulator` (source) and `shared-test-emulator` (tests).

This package selects C11 without extensions in standalone and embedded builds.
GNU/Clang builds enable -Wall -Wextra -Wpedantic -Werror in this package only.

`src/emulator` contains shared, ISA-neutral virtual-machine coordination. It
uses public Lib and KVM contracts and accepts product behavior only through copied
options and injected callbacks.  It never includes app, host, or MVDM source.
Emulator has no platform directories, platform types, native calls or OS-selected
implementations. Base owns blocking mutex/event/task/wait; Types owns the atomic
vocabulary. Machine depends only on `kvm/types` within KVM.

Product owns the paired KVM Base publisher across view changes. On the
executor, Machine requests capture and invalidates on generation changes.
The driver fills both borrowed writers for text or only Window for graphics.
No output leaves the previous pair intact. Session reads publication metadata
without handling exchanges. Join Machine and retire readers before disposal.
Exchange creation allocates slot metadata only. Drivers prepare actual-size
leaf payloads on their unheld writer; equal specifications reuse storage.
Leaf retirement frees incompatible unheld storage without interpreting content
in Machine. The injected status-page builder also returns preparation errors.
Diagnostic copies own independent payloads and require explicit release.
Session treats events as hints: one bounded observation checks run, sequence
and graphics/text routing without copying payloads. It may observe a newer
publication than the notification. Session owns immutable status text and its pure
frame builder; composition injects that builder into the executor's existing
Console production flow for graphics mode. KVM Session borrows the publisher.
The publisher commits every produced frame without content comparison. Readiness
and optional dirty tracking belong to the driver; consumers optimize drawing.
Explicit diagnostic snapshot copies remain available, with the expected run and
unchanged destination on rejection; they are not the presentation transport.

Session constructs and destroys Presentation around its event queue.
A single consumer waits under the queue mutex until a record or latched
fault is available. Producers publish before notifying. Records preceding
the first fault remain ahead of both fault classes.

Product supplies one configuration callback. Embed the KVM Session options in presentation.kvm
including each input registry. Leave callback binding to Presentation. KVM Session selects surfaces and orders actions. Emulator Session owns the shared Broker and grants raw Console access against cooked demand. Its FIFO orders
mouse admission with Window creation and retirement. Host completions survive guest generation changes. Guest frames remain generation-scoped. A source handoff
releases any held drag. Keyboard and hotkeys remain available on both leaves.
KVM starts with the configured selection, defaulting to Console. Session offers queued hotkeys to KVM
before product dispatch. KVM Session classifies each identifier. A product
handler is required if either leaf registers an action KVM does not handle.
Only the current Window can request fullscreen. A new Window receives the
saved preference before creation is reported to Session. The control thread
owns the selection, lifecycle and frame deduplication. Native producers
must quiesce before the callback context or publisher is released.

Session expands KEY repeats for the running guest. When only a scalar is
available, Session queries the Base layout and releases only keys introduced
by that character. Unmapped scalars remain KEY with zero physical key.
The publisher requests the fixed Console explanation on the first graphics
frame after text or run invalidation. Subsequent graphics publications
retain that immutable Console frame for redraw and reattachment.
KVM Session submits the fixed graphical Console explanation only when entering that
content kind or creating a fresh Console. Text still follows frame sequences;
only successful submissions update these control-thread-local markers.
This raw Console explanation is a fixed 80x25 status surface, independent of
guest text frames (which may have up to 50 rows) and the cooked monitor.
Its injected text supports printable ASCII, ignores CR and starts a new row
on LF. Other bytes display as spaces; there is no UTF-8 decoding or automatic
line wrapping. Characters outside the 80x25 surface are omitted. Products
must supply status/help text within this existing bounded contract.

Session owns one pending cooked line until its normal/rejected event is consumed
or the broker confirms cancellation/handoff, plus the one lifecycle request in
flight, delayed monitor text and the next requested prompt. Frame events never
request input. Provider prompt readiness is level-triggered, not consumed by
notification; text, explicit requests and prompt admission use one result outlet.
While editing, notification text first cancels and joins the reader, discarding
the partial line. A completed queued line remains pending and is still consumed.
Control forwards that cancellation to its broker; it owns no second reader state
or editor. Providers hold no duplicate transition, prompt or monitor-text state.

Session command results may borrow additional text until the next provider
call. Session consumes it synchronously through its existing monitor transaction,
normalizing LF/CRLF in bounded chunks. No large result is silently truncated;
allocation/formatting and native write failures remain explicit.

| Component | One responsibility | Public contract |
| --- | --- | --- |
| `machine` | executor, lifecycle/input queues, capture requests, optional paused debug adapter | `machine_interface.h` |
| `snapshot` | optional Machine state streams backed by Storage files | `snapshot_interface.h` |
| `session` | one control queue, completed-fact reduction and dispatch | `session_interface.h` |
| `control` | cooked Console and line operations | `control_interface.h` |
| `product` | publisher, composition and teardown | `composition_interface.h` |

Emulator Session coordinates Machine, Control and KVM Session. Product assembles the runtime
owners. Link `emulator-snapshot` separately to save or load Machine state through
Storage. Machine itself has no file adapter dependency. The driver owns the
format and the caller chooses the path and policy. Application and host code may
compose only the root `*_interface.h` contracts; implementation headers and
source files remain component-local. Importing products decide whether to inject
an adapter or expose a command. Emulator never depends on an outer component.
The machine debug contract is synchronous to the control-thread caller and
serviced by the existing paused executor.
Machine FIFO admission and push share one mutex. At a user pause/debug stop,
the executor closes admission and freezes pending input, then publishes PAUSED.
Genuine resume delivers pending input in order at the normal safe-point cadence.
Pending host input is not part of driver snapshots; a cold run or successful
state replacement clears the previous run's queue. Parked state-read continuation keeps guest
input closed; genuine running/resume opens it. Enqueue returns OK for acceptance,
INVALID_STATE for normal closed admission and LIMIT_EXCEEDED for overflow.
Neither rejected events nor accepted prefixes are replayed by Session.
Pause does not preserve ordinary host input transitions or resynchronize host
keys on resume. Session still handles source reset/retirement and keyboard
release bookkeeping, without injecting those releases into a paused machine.
Hotkeys and window-close control retain their existing admission. Mouse input
is admitted only while running. Session tracks the origin of each active drag
so that a synthesized release retains the device identity and source.
Machine copies opaque pointer-free request/response bytes with explicit lengths,
bounded by 128/1536 bytes in its single request slot. It does not interpret CPU
operations. Protocol vocabulary belongs to the requesting frontend and its
architecture-specific adapter, which use aligned typed copies.
Driver execution validates protocol-specific sizes and access constraints.
Failures return zero response length without changing caller output bytes.
Request admission and executor claiming share one lock. Failed completion reset
or command wake rejects admission without executing the request. Completion
notification failure permanently faults the executor; synchronous callers also
wait on its independent task cancellation and join before returning an error.
Commands are never replayed. The worker publishes retirement after its final
callback. If join fails, only confirmed retirement permits return. Otherwise
the process exits immediately to protect borrowed streams. Debug cancellation
clears frontend plans, not in-flight requests. Emulator builds only its five neutral components; products separately
select any architecture-specific frontend.

Machine shutdown synchronously joins its worker and all callbacks without
freeing the machine object. The serialized owner may then release callback
targets and finally destroy the machine/driver; destroy reuses shutdown.
Both return status. A returned failure retains ownership for cleanup retry.
Retirement ends callback access but does not release the worker handle.
Shutdown is permanent and idempotent, unlike the restartable product stop.
After Machine shutdown, presentation destruction quiesces all native inputs and consumes
the presentation on every normal return. Cleanup errors do not retain it or prevent Product
from releasing independent resources; private machine unbind/shutdown failures
still preserve their dependencies.

## Independent verification

Source-only Emulator needs src/emulator, src/kvm and src/lib. The neutral test suites
also need test/emulator and test/lib. Outer CLI/protocol
and assembly tests are not part of the neutral Emulator suite. No importing
application sources, configuration or resources are needed:

```text
cmake -S test/emulator -B build/emulator
cmake --build build/emulator
cmake --build build/emulator --target emulator-verify
ctest --test-dir build/emulator --output-on-failure
```

Production sources/verification and the external test suite have separate
LF-normalized MANIFEST.sha256 files. Verification rejects missing, extra,
changed or duplicate entries. The source/build DAG gate rejects platform
bypasses and sibling private includes; its negative tests live in test/emulator.
The source-only build still accepts an explicit EMULATOR_LIB_ROOT when configured
directly. It does not register or carry test code.
Emulator synchronization tests run against actual Base primitives without sleeps.
Platform backend availability does not imply complete native display parity.

Monitor lexes a bounded line once before dispatch. Fixed and extension callbacks
receive `emulator_product_monitor_arguments`; extensions also receive the command
name. Token storage is borrowed only for the synchronous callback. The former
raw-tail parse API is removed; consumers validate counts and meanings, not quotes.

Link emulator-product-monitor for parsing, help and lifecycle requests. Set
EMULATOR_BUILD_RUNTIME=OFF for a Monitor-only import with sibling Lib Types
headers and session/result_interface.h. The default emulator-product target
keeps composition and exports Monitor to existing consumers.
