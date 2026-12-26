# Shared KVM

KVM provides a reusable frontend over Lib. It requires no machine, guest
runtime or command parser. The source project is `shared-kvm`. Configure
`cmake -S src/kvm -B build/kvm -DKVM_LIB_ROOT=<absolute-path-to-src/lib>`
and build that tree. For native integration coverage use the shared-test-kvm
project in test/kvm.

## Component responsibilities

- `kvm-types` defines the frame, output and event contracts without implementation dependencies inside KVM.
- `kvm-base` provides paired publication, source-local registered-hotkey
  matching, source identities, and private mailbox mechanics.
- `kvm-window` owns one Window lifecycle; `kvm-console` owns one raw-Console
  lifecycle and its logical Console object. Both report copied KVM input only;
  neither makes product decisions.
- `kvm-session` owns interface selection and desired fullscreen state. It
  stores the preference in window.full_screen and passes it directly to each new Window.
  Initial placement precedes first show. Only later toggles use the control FIFO. Title and frozen state are supplied
  at each Window creation. It creates and retires leaves on a serialized control
  thread, binds borrowed
  frame readers and dispatches frontend hotkeys. A caller detaches the
  native broker before destroying the raw Console.

The direct dependency map is in component_dependencies.cmake. Both leaves
share KVM Base and Types. Lib Window and Lib Console provide the native operations.
KVM owns frame selection, scaling, capture decisions and event handling. They never call each other. Only leaf implementations
use Base worker, mailbox and input support contracts. Generic keyboard and
mouse values belong to Lib Types. Native keyboard decoding belongs to Lib Base.

## KVM mailbox and lifetime contract

Synchronous request rejection returns `lib_status`; normal wait outcomes are
separate values. Pure value/predicate helpers and copied-input acceptance
callbacks retain their value/boolean protocols. Once a KVM mailbox owns a copied
request, it is accepted: a later wake failure reports once through the existing
component failure sink and is never replayed.

A successful public create returns one complete object; a failed create leaves
its output null. KVM destruction consumes the object on every normal return,
including post-join cleanup errors. If KVM cannot establish worker exit, it
terminates the process without application cleanup callbacks.

Every `kvm-window` and `kvm-console` instance owns a separate, private pair of
mailboxes. Callers never share or address a mailbox directly.

Win32 Window fits its first frame to the work area. Later frame size/type
changes retain the user-selected scale; natural-size restore and manual sizing
may exceed the desktop, while maximize fits it. Captured motion uses the
actual host clipping bounds, not an assumed full client rectangle.

- The frame mailbox borrows a producer exchange. Publication replaces
  pending references while the reader retains its own immutable view.
  Window derives changed regions by comparing complete frames with its RGB
  surface on consumption; no producer damage or merge callback crosses Base.
  Console reads characters from the same pinned text, never graphics pixels.
- Both leaves accept FIFO acknowledgement requests. Match `KVM_TYPES_EVENT_ACK`
  by source and request order. The barrier covers earlier controls and the
  latest pending frame, without waiting for physical paint. An idle barrier
  can succeed. A skipped Console frame reports `LIB_STATUS_INVALID_STATE`
  until a current binding consumes it. Failures and retirement cancel waits.
  The sink may receive reader and worker events concurrently. After timeout
  consume the outstanding result or retire the source before waiting again.
- The control mailbox is FIFO. It accepts up to 32 ordinary control records;
  enqueue beyond that limit returns `LIB_STATUS_LIMIT_EXCEEDED` without
  overwriting an existing record. Closure is idempotent and consumes no slot.
  Once closed, later frame and control requests return
  `LIB_STATUS_INVALID_STATE`. Each call admits one control record. A
  rejected control enqueue is returned to its caller without faulting the
  component. Notification failure after acceptance is terminal and also
  reported through the component failure sink; it is not permission to replay.
- A worker drains control records in FIFO order before it considers the latest
  frame. On normal close it drains accepted controls including barriers.
  On fault it aborts the drain. At exit it retires native
  input/output, emits exactly one `KVM_TYPES_EVENT_SOURCE_RETIRED`, and exits.
  Post-start Window failures use that same cleanup path, reporting the fault;
  a failure before native preparation completes emits no retirement.
  A failure signalling readiness after activation retires the live source
  even when creation reports failure to its caller.

Unexpected native Console reader errors emit `LIB_CONSOLE_EVENT_IO_FAILURE`.
Before native activation, after old input quiesces, the broker delivers INPUT_RESET
synchronously through the logical Console. Consumers clear local input history
before the next reader starts; this is distinct from successful ACTIVATED and
permanent KVM source retirement. Rollback uses the same reset-before-reader path.
Normal replacement cancellation is not failure. A KVM Console reports genuine
input/output errors through its failure sink and retires; an inactive binding
returns INVALID_STATE and the worker retains the frame for redraw. Neither path makes application decisions.
Broker replacement holds its transaction lock through old output-sink cleanup;
the backend output lock is released first so in-flight writes can complete.

Each component receives a process-wide monotonic, never-reused
`origin.identity`. Every `kvm_types_input_event` carries the leaf kind in `origin.source`
and this identity through a shared delivery contract. The identity remains
unambiguous when component storage is reused. `KVM_TYPES_EVENT_SOURCE_RETIRED`
ends the source lifetime and lets the application clear its pressed keys.
Products injecting keys directly use zero origin (synthetic, identity zero).
Frame publication takes a kvm_session_frame_publication value. Pass the actual frame
kind and raw Console grant. A displayed Window can also show text.

Default mailbox waits reuse a Base auto-reset
Event per mailbox; no separate KVM condition implementation remains.

The public component contracts are cross-platform. Lib supplies the native
operations. Windows is supported. Linux presentation remains deferred.

Unrecoverable input delivery rejection closes the source immediately; the
detecting thread reports the first failure once independently of wake success;
the worker quiesces input and retires once. Pending
keyboard replay is never retried after a partial sink failure. Mouse/close
records do not flush keyboard prefixes; only keyboard order, not key/mouse
interleaving, is retained while a prefix is pending.

## Frame storage

Leaf prepare operations allocate
only the active text/map/font or graphics payload on first use, then reuse equal
specifications. Standalone readers have four slots. Two readers share six primary slots
and an independent graphics status stream. Slots start with metadata only. Unheld incompatible
payloads retire on publication or reader release; held inputs remain immutable.
Prepare failure never changes a held frame. Producers must not shallow-copy
owning storage and must release standalone diagnostic copies explicitly.
Window bitmap fonts use two copied banks of 256 fixed 32-byte glyph slots.
The active glyph height is 1--32; zero uses the KVM Types-owned
`KVM_TYPES_TEXT_FONT_DEFAULT_HEIGHT` (16), also consumed by Console.
Glyph slot stride is always 32, independent of active height. Producers pad
unused rows; the renderer reads only the active rows. Only Window reads the bitmaps.
Use with_font for a banked VGA or mixed frame. Direct scalars need only
four bytes per cell. The producer supplies a wide scalar and a zero-symbol,
zero-attribute continuation in the same row. Window can reuse a valid
surface across cursor changes when all immutable image inputs match.

### Windows native input integration

Window capture reserves the process-wide raw mouse registration before focus
or clipping changes. Lib Window serializes registration query/update across its Windows;
release removes only its own binding, after native capture/clipping cleanup.
The lock is never held across focus/capture calls that can dispatch messages.
Third-party code using Raw Input directly must not concurrently replace/remove
that registration during KVM capture/release. Such code does not participate in
KVM's lock; KVM cannot synchronize arbitrary native calls. An existing foreign
binding prevents capture, and release does not remove a foreign replacement.
