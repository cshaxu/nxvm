# T594 S46 lazy event access-timing isolation

## Scope and review

Baseline: pushed 2c0aef9ac. This implements the selected [S45 design](t594-s45-pc110-design.md)
in X86 Core, not a PC110 firmware shortcut. S45's unprofiled prototype pair
reached the actual pen-location screen in 95.350/87.594 seconds. Those observations
are not a claim about the separately trained release binaries.

Production delta: cpu/cpu_instructions.c +28/-15, net +13. Existing test code:
cpu_completion_smoke.c +35/-1 and cpu_bus_fixture.h +5/-1, net +38.
Two manifests update three hashes. No public interface, persistent state,
thread, second executor, App special case, Lib or Emulator change.

ExecInt remains the sole event dispatch. Its quiet preflight observes INTR once
only after excluding flush/SMI/debug/NMI/HALT; a true observation is consumed
without querying again. Actual event entry owns its access save/clear/restore
and all early event returns use one cleanup label. Retired 486 instructions
still set transfer allocation, keep their architectural checkpoint, and preserve
access records after event handling. The non-retired system-boundary caller
continues without a retired record to preserve. The prototype's redundant
cached-pending expression in HALT was removed: that branch is excluded from
preflight and retains its original fresh wake/delivery observations.

## Complete affected-path sweep

Read both ExecInt callers and all _e_begin_access/_e_end_access sites in the
actual source, including _e_intr_n, _e_except_n, _system_flush_pending,
_debug_deliver_trap, _system_poll_cycle and retirement. The scope dispositions:

- Quiet retired path: unconditional 96-byte save/zero/restore removed.
- Eventful dispatch: one local saved record, restored on flush hold, SMI,
  HALT/no-wake, debug stop, NMI stop, failed interrupt acknowledge and normal exit.
- Special-cycle polling: isolated only when a special cycle actually exists;
  transfer allocation and later entry accounting remain unchanged.
- Nested interrupt/exception entry: existing scopes retained, because their
  bus-access accounting is separate from the retired instruction and nested
  fault delivery. These are not duplicate quiet-boundary work.
- Architectural oldcpu and ordinary instruction access initialization: retained;
  they establish exception restart and per-instruction timing, outside this fix.
- Other profiles and HALT: existing event eligibility/order and fresh queries
  retained; no counter skip or host-timing substitution.

The existing completion fixture now checks four receiving cases: IF-enabled
quiet, accepted IRQ, failed acknowledge and IF-disabled quiet. A memory read
ensures the retired record is nonempty. Query/acknowledge counts, register result,
fault/stop status and the entire retired access record are checked. Existing
HALT/NMI/failure cases across all seven executable profiles remain in that same
test. Existing timing, SMM and debug coverage is reused, with no new test binary.

## Qualification

Both architectures pass all 716 repository unit and 48 external integration
cases: 1,528 executions, zero failed or skipped. Registration names match the
S44 qualification universe. The aggregate graphs are restored after per-product
publication and their registrations match the suites actually executed.
Source/test manifest, dependency/Types gates in the full suites, documentation,
line-ending and diff checks pass. No warning exemption, timeout or assertion was
relaxed. Existing compiler exceptions are not reclassified as strict-clean.

Full cached builds take 192.6 seconds x64 and 203.8 seconds x86; test times are
321.7/92.8 seconds x64 unit/integration and 106.8/108.3 seconds x86. Sixteen
product publications take 463.1 seconds including per-product reconfiguration,
build-time refresh, dependent links and deployment. Both profiled translation
units receive source-matched training on each architecture. Stable Ninja/cache
objects are retained; only superseded source-specific profile counters are
removed after qualification, with their hashes preserved.

All sixteen deployed EXEs pass final publication-hash, PE width and current
version checks. No stale parallel filename is introduced. Eleven owner INI/CMOS
files retain their hashes. The released PC110 endpoint observations are:

| Published architecture | Start to pen-location prompt | Receiving |
| --- | ---: | --- |
| x64 | 75.168 seconds | Same 640x475 CRC 68a22286; pause/resume/exit pass |
| x86 | 98.920 seconds | Same 640x475 CRC 68a22286; pause/resume/exit pass |

Each probe verifies original input hashes after normal exit. These PGO release
measurements are not paired source-speedup estimates; S45's no-PGO comparison
remains the algorithm evidence. Boot is still materially slow; this S does not
claim the general performance objective complete. The [receipt](t594-s46-event-access.json)
retains artifacts, source hashes, full suite results, scripts and actual review.

Owner INI/CMOS/media/snapshots are not production inputs to edit. Desktop probes
use private copies and preserve the genuine calibration wait, with no pen input.
No user RDP interaction, pen calibration completion or general gameplay claim
is made by this receiving check. T594 remains open.


After all native processes exited, preview-first cleanup removed 329 owned
scratch files (24,747,569 bytes). Four superseded source-specific profile
counter files were hash-checked and removed separately; current profiles,
Ninja intermediates and ccache remain. [Cleanup receipt](t594-s46-cleanup.json).


Shared source/test P1 is pushed as b28c26e36. MyNES and MyRaidenII receiving
pairs are pushed as 9047a5038 and 650b56275. NXVM P4 contains the twelve PC
publications and this complete qualification record; each artifact hash is
verified against the receipt immediately before commit.
