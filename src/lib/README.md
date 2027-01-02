# Shared Library

Standalone CMake projects are `shared-lib` (source) and `shared-test-lib` (tests).

This package selects C11 without extensions in standalone and embedded builds.
GNU/Clang builds enable -Wall -Wextra -Wpedantic -Werror in this package only.

The `lib-ini` target depends only on Types. Include `lib/ini/ini_interface.h`.
The caller owns the mutable text and returned fields borrow it. A leading
semicolon after whitespace starts a comment. Hash and inline semicolons are
data. Outer double quotes preserve value whitespace. Callers interpret
sections, keys, duplicates and errors.

Unit tests and fixtures live in `test/lib`, not in the production corpus.
Copied predicate fields use byte-sized `lib_bool` (`lib_u8`) and
`LIB_TRUE`/`LIB_FALSE`; numeric
indices, wire bytes, native results and atomic storage keep their own types.
Frames/events are in-process values, not a serialized or stable binary
ABI. Importers must rebuild all receivers together when their layouts change.
Configure `cmake -S test/lib -B build/lib-tests`, build that directory, then
run CTest there. The source-only CMake entry retains its manifest target;
the external suite owns all test registration and needs no product resources.

`src/lib` contains product-neutral platform capabilities. It has
no application state pointer, runtime queue, monitor command, lifecycle
policy, or native SDK type in a public API. `MANIFEST.sha256` lists every source file and
its exact corpus revision; `verify_manifest.cmake` rejects an unlisted, stale,
or changed library file.

## Header visibility

Base provides opaque blocking mutexes and separately owned conditions.
Wait with the mutex held and recheck the predicate after every wake.
Notify wakes one waiter. The caller owns the predicate and its lock.
Lock/unlock require a live object, same-thread ownership and no recursive
locking; destroy requires all users to have stopped. Platform implementations
own the allocation and native lock directly, without an outer pointer wrapper.

Service roots own logical events, state transitions, validation and portable
algorithms. Native providers own OS resources, ABI conversion and mandatory
native ordering. The shared layout gate checks both source trees without
requiring both toolchains. Extend its ownership probes whenever a service
introduces another control family or native operation.

Cross-component contracts live at the component root and are named
`*_interface.h`. All component `win32/` and `linux/` implementation files are
accessible only from that component's corresponding platform implementation,
not from a sibling component or a forwarding root header. Types exports selected declarations as `lib/types/os_<group>_interface.h`
for platform implementations and native tests. Application-facing
value and ownership APIs are distinct from the leaf-support contracts:
`base/input_adapter_interface.h` serves authorized native input producers;
`console/binding_interface.h` serves console-broker binding implementations.
Other component headers are exclusively component-local. They use short
names and live directly in their owning directory; no filename carries a
`_private`, `_internal`, or `_native` qualifier. Names describe the operation:
`sync.h`, `input.h`, and worker start/join/state. Application code may include
only application-facing `*_interface.h`, not the leaf-support contracts.
Types declaration headers are the explicit naming exception. Consumers include the Atomic
contract explicitly. Common scalar declarations import no platform SDK headers.

Types owns neutral input definitions. Base decodes native keys and UTF-16 into neutral
values. Console copies the original key records without expanding repeats.
Callers can query the Base layout for character-only keys. External
declarations remain types-owned; actual consumers declare OS link libraries.

## Component graph

An arrow means the component on the right may use the generic contract of the
component on the left:

```text
types -> base + window + console + console-broker + storage + audio/pcm + audio/midi
base -> window + console + console-broker + storage + audio/pcm
console -> console-broker
```

Console, storage and audio are independent services. Console Broker owns the
native binding above Console. No service depends on a presentation frontend.

- `types` is header-only and provides scalar aliases, status values, atomic
  helpers, and typed wrappers around C-runtime/SDK vocabulary. It owns no
  compiled platform worker, component state, or I/O policy. Every component's
  selected platform source supplies the same component-private operation shape
  to its platform-neutral base source. Common types headers contain no OS
  selection; platform declaration groups live in `types/win32` and
  `types/linux`. The compiler-only atomic adaptation remains common.
- `base` owns generic sync/time, input decoding and UTF-8 scalar validation and depends only on Types. Console reuses its blocking mutex.
- `console` provides the logical Console object and a separate native backend for Broker. The logical object is a neutral synchronous
  endpoint: it has no native handle, platform input mode, Window, raw Console,
  monitor, or product-lifecycle meaning.
- `window` supplies native message dispatch, geometry, pointer capture and
  pixel surfaces. The caller controls sizing, presentation and input policy.
  On Win32 the paint transaction covers the invalid region even when no erase
  was requested. Until the caller marks the surface valid, or when it declines
  a paint, that region is black.
- `console-broker` exposes an opaque `lib_console_broker` that binds one caller-owned
  logical Console to native I/O. A caller supplies its
  expected Current Console on every replacement or cooked-line request; the broker
  has no monitor, raw Console, prompt, or lifecycle vocabulary. A replacement first
  retires and confirms the old native reader, then activates the next binding;
  it uses the same transaction for every raw/cooked pair. If retirement cannot
  confirm thread exit, the process terminates without returning unsafe ownership.
  Errors after confirmed exit still stop replacement, but cannot block safe
  cleanup. Every normal broker destroy return consumes its object and reports
  the first cleanup error after releasing independent resources.
- `storage` provides file and byte-medium primitives. Medium, reader and writer
  embed a private file. Owned-byte reads use a stack file. Private close
  consumes only the stream. Public close and destroy consume the whole
  object and clear its owner even on failure. Failed opens leave no object.
  File paths and Base executable directories use UTF-8, not a host code page.
  Windows converts paths at its native boundary; POSIX names with non-UTF-8
  bytes are outside the contract. File contents remain arbitrary bytes.
  Writer progress reports the accepted prefix even on failure; flush makes
  buffered output visible without claiming durable-media persistence. Neither
  flush failure nor close failure makes accepted bytes safe to replay.
  Base directory capacity counts UTF-8 bytes including NUL and must fit the
  full executable path. Use the directory only on success. Each native
  implementation interprets roots and separators.
- `audio/pcm` (target `lib-audio-pcm`) provides bounded copied PCM playback. The Windows delivery worker
  owns one shared WASAPI endpoint from COM initialization through release and
  waits on its endpoint event without invoking producer code; one concurrent
  waiter may be cancelled without touching queued PCM. Linux explicitly reports
  unsupported. Producers own synthesis, pacing and guest-device semantics.
- `audio/midi` (target `lib-audio-midi`) sends complete short messages and copied
  SysEx through the host default MIDI output. Four 4096-byte slots retain native
  header ownership until completion; event waits do not require a future
  submission. Ordinary short messages preserve long-message ordering; realtime
  messages may interleave. Reset stops notes and terminates interrupted SysEx.
  Optional device volume can affect other clients. Linux reports unsupported.
Unexpected native Console reader errors emit `LIB_CONSOLE_EVENT_IO_FAILURE`.
Before native activation, after old input quiesces, the broker delivers INPUT_RESET
synchronously through the logical Console. Consumers clear local input history
before the next reader starts; this is distinct from successful ACTIVATED and
permanent source retirement. Rollback uses the same reset-before-reader path.
Normal replacement cancellation is not failure.
Broker replacement holds its transaction lock through old output-sink cleanup;
the backend output lock is released first so in-flight writes can complete.

## Platform scope

Linux event waits share one base-sync mutex/condition, so a waiter on multiple
events sleeps until a predicate can change instead of polling. Auto-reset
consumption occurs under the same lock. Timed waits use a monotonic deadline;
infinite waits have no deadline. Callers must join all waiters before destroying
their event objects. The shared wait primitive has process lifetime and
contains no application context.

Console callback/output gates use Base blocking mutexes; broker replacement
retains backend-owned blocking locks. No Console-to-Broker dependency exists. Native
I/O lock ordering and detach barriers are unchanged. Callbacks must not
synchronously reenter binding replacement or destruction on the same owner.


Win32 cooked input emits only complete bounded lines. Overflow drains through
LF, emits one REJECTED_LINE, and never submits a truncated tail. Binding either
reader leaves focus alone. Only lib_console_request_focus requests it. The reader's
confirmed retirement, not focus, establishes the input handoff.

Cooked-line cancellation uses the same retirement/join as replacement, without
changing the logical binding. It reports cancelled versus already completed;
completed copied events survive cancellation. Native leftover records are flushed
after join. Callbacks may not synchronously cancel their own reader. Cancellation
does not print or rearm; the caller owns those decisions. Linux Console remains
unsupported through the same API, as for its existing activation contract.

The Win32 Console backend keeps stream output in the original screen buffer and frame output
in one lazily allocated alternate buffer, both owned by that backend.
Selection and display-metadata restoration are inside the existing output
transaction, before the next reader starts. Same-mode replacement does not
switch screens. Raw frame output preserves the native window extent rather
than shrinking it to the frame; cooked cells, cursor and scrollback therefore
survive the roundtrip. Native palette/geometry snapshots are restored on switch
and rollback; an incomplete restore never replaces a saved snapshot. Destruction
restores the original buffer before closing the alternate. No new public API,
input owner, reader, or command-specific clearing is involved.

Each logical Console cell holds one UTF-16 unit. A surrogate pair occupies
adjacent cells in the same row. No Lib component owns a PC code page.
Palette caches advance only after successful native palette application;
unavailable palette support may retry without terminating text output. Text
and cursor I/O failures remain explicit.
Nonempty native text writes invalidate the prior frame cache, even on partial
failure; an unchanged subsequent frame must overwrite those intervening cells.
Frame writes likewise invalidate the old cache before touching native cells;
only a successful write of the entire requested rectangle commits the cache.
Clipped native success is incomplete output and returns IO_ERROR.
Surface size is established after palette application, which can change native
buffer geometry; output does not rely on a precondition invalidated by metadata.
Text frames carry producer-selected columns, rows, cell stride and capacity;
there is no fixed public grid limit. Zero dimensions, insufficient stride or
capacity, and arithmetic overflow are rejected.
Raw host buffer size events invalidate native cell reuse and request a redraw
of the latest frame. The reader coalesces changes until the next frame write.
The reader neither paints nor takes the output gate held during handoff.
Raw output grows only native backing storage to the frame's actual extent,
preserving the host viewport, font fit and scroll position. Old right/bottom
tails are cleared when a frame shrinks. Win32's signed 16-bit native cell extent
is a backend limit (UNSUPPORTED), not a shared frame limit. A failed or silently
ineffective backing resize returns IO_ERROR, not success.

The broker alone sequences deactivation, including failed initial activation.
Backend disposal frees inactive resources without repeating mode restoration
or reader retirement.

Win32 cooked handoff verifies saved capacity after the final viewport operation.
Raw handoff restores native metadata, then signals activation for redraw
through ordinary output. That path establishes required capacity
after palette/viewport operations and writes cells and cursor. No native screen
backup or additional frame storage is used. Traditional Console can retain a
narrow viewport over a wider buffer; pseudoconsole activation may clip it.
