# types

`types` is the root component. It provides scalar aliases, generic status
values, portable atomic helpers, and one-to-one C-runtime or SDK vocabulary
wrappers.
Only `scalar_interface.h` declares raw fixed-width and pointer-width integer types.
`input_interface.h` defines neutral keys, mouse buttons, modifiers and physical
key events. A copied Console key record preserves every source field. A decoded input adds a Unicode scalar and a repeat count.
Every other component may depend on it; it has no component dependency,
resource policy, platform worker, or product behavior.

`types` is header-only. It centralizes external declarations and typed,
one-to-one wrappers, but does not compile a platform implementation. Each
owning component supplies its own selected `win32` or `linux` source behind a
uniform component-private contract: `base` owns synchronization; `console-broker` owns Console
native work, `storage` owns file native work, `audio` owns native PCM output,
and `kvm-base`/the KVM leaves own their own wake, input, and rendering work. `types` never interprets a
consumer's state machine or input protocol.

The layout has one rule:

- Top-level headers contain only common scalar/status, ISO C library, or
  compiler atomic vocabulary. They never select an operating system.
- Both platform directories own scalar, clock, file, memory, process and
  sync declarations in matching `*_interface.h` groups. Each native alias
  has one owner. Keep platform scalars in the platform scalar group,
  and callbacks and records in the group that uses them.
- Win32 also owns audio, console, input, SHA-256, text and window SDK
  declarations. Add a Linux counterpart only when a native consumer needs
  it. Shared behavior belongs in the consuming component.
- `test_interface.h` exposes C test vocabulary only to tests.
- `atomic_interface.h` may select MSVC intrinsics versus C atomics by `_MSC_VER`.
  This compiler-only exception does not select component behavior.

CMake exports the selected original declarations as `lib/types/os_<group>_interface.h` in the build tree. Only Types owns the platform directories. Consumers never name those directories.

Platform headers preserve SDK/POSIX signatures. Windows groups include the
SDK's common windows.h declaration source; repeated guarded SDK includes do
not create implementations or independent types. The groups name usage, not
a promise that windows.h hides unrelated SDK declarations.

Consumers use the `lib_win32_*`, `lib_linux_*` and `lib_c_*` aliases rather
than raw external identifiers. `win32/scalar_interface.h` owns shared SDK scalar and
handle aliases; purpose headers own the corresponding SDK operations and
records. Aliases preserve the original calling convention, return value and
error behavior. They do not add component semantics. The layout gate derives
forbidden raw tokens from these declarations and checks every consumer.

The number of consumers does not decide ownership: even a single-use original
SDK definition belongs here. Conversely, Console statuses, KVM modifier
mapping, storage open policy and worker state belong to their components.
`lib_text_length` has the same non-null precondition as `strlen`; nullable
input is validated by its consumer, not silently reinterpreted here.

`file_interface.h` contains common C stream declarations. `win32/file_interface.h` and
`linux/file_interface.h` add their platform declarations. File operations and ownership
remain in storage. Counter validation/composition and native input
normalization belong to base. KVM owns policy and
delivery, and Window key-state queries belong to kvm-window.
There is no runtime layer or zero-result
fallback pretending to implement another platform's input query.

The common scalar vocabulary is fixed-width signed and unsigned integers,
`lib_size`, `lib_iptr`, and `lib_uptr`. C language scalar keywords remain
direct ISO C at their actual C or SDK boundary; Types does not rename `char`,
`unsigned char`, `int`, `unsigned int`, `float`, or `double`. `lib_uptr` has
an explicit object-pointer round trip and an atomic counterpart for identity
tokens and lock-free publication. `types` does not define a product pointer
policy.

`lib_f32` and `lib_f64` are intentionally absent. A future floating-point
alias requires an explicit IEEE binary format contract and compile-time proof;
it must not merely rename C `float` or `double`.

Every public status is a portable outcome: invalid argument or state,
unsupported operation, allocation failure, I/O failure, internal error, or a
generic limit. Callers must translate a machine-specific detail into one of
these outcomes; a stale asynchronous delivery is a successful no-op, not a
public product-specific status.

Include `scalar_interface.h` for scalar values, pointer conversions and
comparison signs. Use `memory_interface.h` for byte operations and allocation,
`text_interface.h` for C strings, and `process_interface.h` for immediate
termination. Include `atomic_interface.h` for atomic objects and operations.
Each group is independent of its siblings and imports scalars as needed.
`file_interface.h` owns ISO C streams and formatted output. Wrappers
preserve C runtime preconditions without adding ownership rules.

`math_interface.h` optionally exports `lib_c_sin`, `lib_c_cos`, `lib_c_atan` and
`lib_c_sqrt`. Their ISO C domain and error behavior remain unchanged.
Consumers include it explicitly and supply any platform-required math link;
the Types interface target adds no math dependency.
