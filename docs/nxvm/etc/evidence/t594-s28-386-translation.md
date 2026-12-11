# T594 S28: CPU-owned 386 translation reuse

Status: implementation qualification complete; coordinator acceptance follows the pushed delivery.
The baseline is pushed `2ea95877f`. The [S27 research](t594-s27-desktop-attribution.md)
retains primary-source provenance and the selected contract. This work changes
X86 Core production, its existing tests and one existing X86-NXVM board
test fixture, three manifests and NXVM task evidence.

## Mechanism and ownership

80386 and AM386SXLV now use the existing CPU-owned 32-entry TLB. Stable repeated
page accesses reuse the translation; a miss still uses the one existing walker.
No host pointer, new cache, allocation, public interface, context field, thread
or App-specific branch is added. Capacity and lookup remain bounded; for a stable
resident mapping, repeated page-table transactions change from work proportional
to accesses to the initial fill only. Thrashing can still miss on every access;
this is not an unconditional worst-case complexity improvement.

Cached permissions preserve the 386 supervisor rule and 486 CR0.WP distinction.
The first write to a clean entry returns to the walker to publish Dirty. Failed
walks do not install a negative translation. Explicit MOV CR3 always invalidates;
386 task switches invalidate only for a changed CR3. TR6/TR7 share the actual
cache, with 486-only cacheability/replacement fields kept separate. Defined
386 test-register pairs are tested; undefined combinations are not promised.

Preview now borrows the live cache read-only for all applicable profiles; its
selective context copy intentionally omits cache contents. Debug preflight
continues to invalidate only its private candidate, with live invalidation on
successful commit. Existing reset, PG transitions and SMM entry/return already
invalidate at their owner. The existing AMD SMM executor tests run the real
entry/RES3 route; source review verifies both routes call the same invalidator.
No separate AMD warm-cache fixture or new SMM production path is introduced.

Receiving exposed an older 386 GDT/IDT physical-address bypass. Intel 80386 PRM
LGDT/LIDT, printed pages 17-94/17-95, defines their bases as linear. Existing
read/write table helpers now use the existing linear route on 386 as on 486.
The task regression remaps the incoming GDT and checks the actual descriptor
and data result. The older profiles retain their physical route.

## Regression review

The first complete Core run failed three tests that required old behavior:
physical GDT access, missing descriptor pages not faulting on 386, and page-table
writes taking immediate effect without invalidation. Those assertions were
replaced by architectural ones: translated GDT Accessed writes, supervisor
page-fault/double-fault delivery, and stale data until MOV CR3. Failure checks
were retained, not disabled. Both widths then pass all 196 Core tests.

Existing TLB tests cover 386/AMD/486 capacity, defined test-register operations,
preview isolation, successful/failed Debug edits, reset, first-write publication,
non-present recovery and cached permission combinations. Existing task tests
cover same/different CR3 and incoming descriptors. No new registered test target
or fixture framework was added.

A five-pair alternating no-PGO microbenchmark initially showed approximately
6 percent slower x86-host 486 reads. Review found a redundant profile check
inside the already-enabled paging path. Removing that conditional preserves
one owner and reduces nesting. Both widths again pass all 196 Core tests.
The final alternating medians no longer reproduce that x86 regression; exact
results and the smaller x64 variation are retained in the receiving receipt.

## Native receiving boundary

Native checks use an unswitched private desktop, the same approved card/disk
and CMOS seed copied into owned scratch, the same 640x480 icon-region hash
`a28eca09`, and pause/resume/exit. Original media and published assets are not
modified by receiving. The probe records process CPU time and cycles as well
as wall time. These are native-window tests, not physical RDP interaction.

The initial comparison deliberately records the existing PGO release against
a no-PGO candidate as an asymmetric observation, not a performance ratio. Both
reach complete icons, but candidate pause receiving exits at stage 5 without
sufficient substage diagnostics. Subsequent matched no-PGO receiving adds
substage diagnostics and both products pass pause/resume/exit. The earlier
failure is retained; a successful repeat does not identify its cause.

The first matched pair reduced icon-phase CPU time from 16.687 to 14.437 seconds
and startup-to-complete-icons CPU time from 75.265 to 61.343 seconds. This pair
preceded removal of the redundant profile check and is intermediate evidence,
not the final release result. Final-source receiving and publication qualification
are recorded below. No 70-80 percent microbenchmark improvement is presented
as a desktop improvement.

## Final-source no-PGO receiving

Five alternating pairs of fixed two-million-byte reads preserve the checksum
180,000,000 and exactly two million data reads. Median host cycles decrease
69.73/71.49 percent for 386 and 79.57/81.91 percent for AMD on x64/x86 hosts.
The unchanged 486 mechanism measures +2.69/-1.84 percent; no 486 speedup is
claimed. AMD page-table callbacks fall from eight million reads and writes
each to four each, without adding storage. These are repeated-page mechanism
measurements, not instruction-throughput or desktop percentages.

The final matched native pair reaches the same complete-icon hash and passes
pause/resume/exit on both sides. Icon-phase CPU time is 16.140 versus 13.359
seconds (-17.23 percent); startup-to-complete-icons CPU time is 71.765 versus
57.140 seconds (-20.38 percent). Icon wall time is 17.813 versus 13.781 seconds;
total wall time is 90.516 versus 60.188 seconds. Wall-time variability across
the two pairs is retained, not attributed entirely to the source change.
Both binaries are no-PGO: the reference replaces only the CPU instruction
object with the pushed baseline, retaining the same other objects and link
options. The separate refreshed-PGO user release receiving is recorded below.

Production C changes are +59/-54, net +5; test C changes +206/-58, net +148 (including the two-line board fixture fix).
README changes are +9/-0, and the three manifests only refresh file hashes.
There are no new production helpers, interfaces or state, and no test target
or fixture framework. New parameterized test helpers cover the permission
matrix and actual same/different-directory task transition.

## Full-suite board receiving

The first x64 repository unit run passes 714/716. Both failures register the
same existing Board-Base task-switch fixture. Its incoming directory mapped
the code page but omitted page zero containing the GDT, relying on the removed
physical descriptor bypass. Adding that legal mapping preserves all success
and fault assertions; no board production behavior changes. Both registrations
and the changed test manifest then pass on both widths (3/3 each).
The 714 unchanged x64 passes and these targeted repeats form cumulative unit
qualification, not a claim that the original 716-test invocation passed.

## Publication and actual-change review

Refreshed release PGO completed on both widths, followed by cached build and
publication of all sixteen EXEs. The full x86 unit invocation passes 716/716.
Both architectures pass all 48 integration tests, including native audio/MIDI
and existing product routes. All 196 Core tests passed separately on the final
source before release. X64 cumulative unit qualification is explicitly
recorded above: 714 initial passes plus the repaired two-test repeat. The
original failed invocation is retained rather than presented as a clean run.

The final default NXVM pair was redeployed from the qualified build by the
formal publisher without another rebuild. All sixteen PE widths, identities
and hashes are retained in the [receipt](t594-s28-386-translation.json).
All forty non-EXE assets remain unchanged. App source, Lib and Emulator are
unchanged. No public ABI, owner, second executor, host-pointer shortcut or
parallel page-walk path was introduced. Existing 486-only WP, cacheability,
replacement report and access-timing behavior remains deliberately separate.
The decoder still owns valid test-register forms. Actual source/test diff and
all CR3 mutations/invalidation callers were reviewed, not only test counts.

The matched final PGO release pair reaches the same icon hash and passes
pause/resume/exit. Reference/candidate icon CPU time is 14.219/11.500 seconds
(about -19.1 percent); total startup CPU time is 58.984/49.562 seconds.
Wall time to complete icons is 68.875/58.516 seconds. This one release pair
is distinct from the five-pair fixed-work study and matched no-PGO desktop
results; it is not a statistical guarantee across machines. Physical RDP and
native x86 Windows desktop timing remain unverified. The original asymmetric
stage-5 pause observation remains unresolved and explicitly archived; later
matched native runs all pass, without asserting its cause.

After actual process inventory found all owned workers exited, the formal
preview/apply cleanup removed 225 scratch files, 58,400,110 bytes. The
[cleanup receipt](t594-s28-cleanup.json) records exact hashes and ownership.
Only generated probe configurations and copies were removed; original media,
older explicitly retained receiver inputs and stable Ninja/ccache caches
remain. Documentation governance and diff whitespace checks pass.

The owner confirms visibly improved desktop population. The next planned
research uses Intel-manual mechanisms and the supported opcode matrix to find
other missed reuse. It is S29 research, not additional S28 production scope;
T594's broader latency objective remains open.

Shared source delivery is `e9d2108e0`; receiver artifact deliveries are
MyNES `dc808b4e5` and MyRaidenII `96e5e1b21`, all pushed. The NXVM
product-artifact/evidence delivery follows in the next scoped P.
