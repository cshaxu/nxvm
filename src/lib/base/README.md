# base

`base` owns blocking mutexes, events, tasks, wait/cancellation, sleep/yield,
monotonic clock composition, UTF-8 validation, current-executable directory discovery and native
keyboard decoding. It depends only on header-only `types`; no Console,
KVM, storage or application dependency is permitted. The build selects same-shape
Win32/Linux implementations. Their headers remain component-local.

A platform operation with no shared work implements its public signature
directly (A). Shared validation, result handling, lifetime or conversion
belongs in the common implementation (B), with only the underlying
operations declared in private headers. Both hosts implement the same
signatures. A private platform call alone cannot justify a common wrapper.

Use `sync_interface.h`, `clock_interface.h` and `process_interface.h`.
`base_process_executable_directory` copies the actual host executable directory
into a caller buffer; callers append their own product configuration name.
The output is UTF-8; capacity includes NUL and must fit the full executable
path. On failure the buffer contents are unspecified. Native root/separator rules belong to the selected platform leaf.
`text_interface.h` provides stateless UTF-8 scalar validation, shared by native
directory and file boundaries. It does not normalize paths or own allocations.
Mutexes require a live object,
same-thread unlock and no recursion; destroy requires no owner or waiters.
Events select manual or automatic reset at creation. Signal/reset require a live event and report native
failure; auto-reset coalesces signals and wakes one waiter. Manual-reset stays
signaled until reset. Task cancellation retains manual reset and wins wait-any ties.
Task fields are embedded in one platform allocation, with one native entry
trampoline and the existing separate cancellation Event. Task destroy cancels
and joins before disposal. Cancellation, join and destroy return status;
failed destroy retains the task and requires its context to remain alive.
The owner serializes these operations and never joins from the task itself.
These are the existing primitives,
not forwarding aliases for another component. Caller-owned locks retain their
existing lock order and callback non-reentry requirements.

`input_adapter_interface.h` is internal Lib native-producer support, not an
application event API. One source-local decoder maps native key records and
combines UTF-16 pairs before emitting neutral `lib_key_event` values. Definitions
live in `lib/types/input_interface.h`. Base interprets the native fields and
returns physical keys or Unicode scalars without hotkey or held-key state.
Console transports the intact record. The decoding view projects extended
and modifier bits without altering the original control state or character.
The selected layout query returns neutral
physical identity or failure, leaving any unmapped scalar on KEY.
Decoder reset discards an unfinished prefix; repeated characters are expanded
by the consumer only after complete scalar decoding. Linux terminal keys may
have no physical identity; no missing presenter is implemented by this decoder.

`sha256_interface.h` accepts chunks of bytes. Finish consumes the stream
and can discard a partial digest. Windows uses CNG via bcrypt. Linux
selects the portable root provider in `sha256.c` with no extra package dependency.
