# T594 S31 - Current desktop receiving and execution reassessment

Status: coordinator-accepted and closed at pushed research `7d9afeac2`; no production change.
Baseline is pushed S30 closure `28a036725`; Shared source is `3ef403e6c`.

## Initial unchanged-release receiving

The retained project native-window harness was adapted in owned scratch to
require complete icon-region digest `a28eca09`, rather than merely waiting
thirty seconds after the Program Manager first appeared. It uses a private,
unswitched desktop, disposable copies of the approved system card, disk and
CMOS seed, a separate observer processor and one guest processor. It does not
change the user's desktop or original media. The sixteen published artifact
hashes remain unchanged. This is native receiving, not physical RDP validation.

| Current release | First graphics wall / CPU ms | Program Manager wall / CPU ms | Complete icons wall / CPU ms | Icon interval CPU ms |
| --- | ---: | ---: | ---: | ---: |
| x64 | 34016 / 28093 | 60375 / 51625 | 76563 / 66218 | 14593 |
| x86 | 49265 / 37421 | 89703 / 69234 | 133547 / 92156 | 22922 |

Both runs reach the same complete digest, preserve the original window across
pause/resume and exit with status zero. The complete-icon process cycle counts
are 131508815046 and 183352295893 respectively. Counters are sampled around
native captures; these are phase observations, not exact instruction timestamps.
Polling every 300 ms also limits phase precision. The wall/CPU differences must
not be attributed entirely to guest execution or compared as an architectural
speed ratio between host widths.

These runs observe the unchanged PGO releases. They do not establish S30's
source-level desktop gain against S28. That comparison still requires matched
no-PGO binaries and identical inputs. The separate sampled run below must not
contaminate the unprofiled observations above.

## Exact-release sampling checkpoint

The current x64 local executable's extracted text matches the published text
byte for byte (SHA-256
`0c2b98940aaa3d582939a6e6ed92dd013119fdd67d9f1a01cd064151507d3ec9`).
The initial symbol parser rejected native CRLF output; correcting that scratch
parser recovered the existing symbols. This was not a missing-symbol or product
failure and required no executable rebuild.

The sampler collected 3,684 program-counter observations with zero reported
sampling failures and 0.680144 seconds of cumulative suspension. Of these,
1,548 precede the first graphics checkpoint, 1,223 lie between graphics and
Program Manager, and 822 lie in the icon interval. The other 91 occur after
the complete-icon checkpoint and are excluded from phase rankings.

Icon samples include ExecIns 75, scheduler advance 30, primary dispatch 30,
Machine run 29, execution refresh 27, keyboard-input adaptation 22, memory route
resolution 20, clock-domain advance 19 and RTC deadline query 19. Twelve lie
outside executable text. These are periodic PC locations, not inclusive costs
or evidence that a named operation is redundant. LTO also merges/inlines work;
function names are not independent cost buckets.

The sampled run again reaches `a28eca09` and passes pause/resume/exit. Its icon
CPU interval is 12,875 ms; the different unprofiled interval is preserved, not
treated as a sampling-induced improvement. Guest asynchronous scheduling and
host variation prevent an isolated wall-time claim. The current evidence
prioritizes common execution, memory-routing and device-deadline owners for
inspection rather than an App-specific icon shortcut. Full raw observations,
rankings and artifact identities are in the
[checkpoint receipt](t594-s31-desktop-reassessment.json).

## Matched no-PGO source comparison

The existing Ninja commands compile three isolated override objects, retaining
O3/LTO and all unrelated release inputs. Both arms remove PGO from instruction
execution and Machine memory. The reference takes only `cpu_instructions.c`
and `cpu_timing_model.c` from `4b1e4b691`; current memory and every other object
are identical. The Ninja graph's only two profiled compilation units are
checked before the experiment. No stable configuration or cache is replaced.

| Host | Arm | Complete icons wall ms | Complete icons CPU ms | Icon interval CPU ms | Complete process cycles |
| --- | --- | ---: | ---: | ---: | ---: |
| x64 | Reference | 68547 | 59156 | 13766 | 117592662553 |
| x64 | Current | 66641 | 56890 | 14140 | 114449633904 |
| x86 | Reference | 99656 | 76750 | 19563 | 153155720194 |
| x86 | Current | 80937 | 72531 | 17781 | 145403811046 |

All four reach the same complete icon digest, pause/resume the original window
and exit successfully. Every run starts from the same copied inputs. The
current total CPU observation is lower in both widths, but x64's icon interval
is 374 ms higher. Keep that unfavorable result: one pair per architecture is
not a stable percentage estimate or proof of uniform improvement. Unlike the
bounded S30 instruction probe, this display endpoint does not count identical
guest instructions or ticks; S30 also deliberately corrected duplicate cold
descriptor bus charges. The runtime comparison does not isolate those charges
from host-work reduction or certify instruction equivalence by image alone.

Sixteen published hashes and original input hashes remain unchanged. Native
compile and link steps succeeded; the existing serial-LTO warning remains.
PGO release observations and these no-PGO pairs are separate experiments.

## Bounded next design: reuse a read-proven live route for writes

Inspection of `x86-core/machine/memory.c` finds an asymmetric consumer of the
existing page proof. Reads pass a LIVE provider hint to `resolve_span`; writes
call the same page-proof operation but consume only its RAM result, discarding
a warm LIVE result and repeating geometry resolution. This is new evidence
about an existing consumer, not a proposal to enlarge the cache or remember
a device's dynamic acceptance.

The candidate retains the valid-boolean guard, saves the returned route byte,
uses the existing RAM branch, and supplies a LIVE provider to the existing
span resolver. ROM proofs are not used to authorize writes. Cold writes retain
their current classification policy. No helper, state, API or alternate memory
path is added. Production scope is one function in one file, approximately
+5/-3 lines. Existing registration/boundary tests should gain roughly 20-40
lines for warmed-write outcomes and invalidation; no new test target is needed.

The proof contract already excludes raw providers, nonidentity address decode,
aliases, overlapping page providers and CPU-only routes. Its full page key and
single-page bound remain checked. The resolver still issues the live query
with WRITE access, propagates errors, retains partial-claim splitting and uses
ordinary backing on UNSUPPORTED. Provider write, snoop, parity and observer
tails remain unchanged. Existing reset/range/decode/removal invalidators remain
the only owners. This therefore removes route lookup work without suppressing
a required device operation.

A scratch experiment reuses the entire existing memory-device registration
test and adds a warmed-page write loop with query/fallback/failure checks.
Instrumentation counts route-candidate lookup and known-provider entry; it is
not proposed production state. Both host widths pass the original complete
registration test and the added bounded experiment. One million warmed writes
retain one million live queries and writes, but candidate-route lookup falls
from one million to zero; known-provider entry rises from zero to one million.
The query-error case performs no write, and UNSUPPORTED still writes backing
without changing the device. This proves work reduction and these local
failure contracts, not a whole-machine throughput percentage.

The instrumented one-million-write elapsed times are x64 0.046231/0.043418
seconds and x86 0.052032/0.029923 seconds (reference/candidate). These short,
single windows are supporting observations only; instrumentation and host
variance limit interpretation. Both arms override the same memory object with
PGO removed, using identical remaining libraries. The loop itself does not
execute guest CPU instructions, so it is not a new CPU timing benchmark.

The [complete production design](t594-s31-write-proof-design.patch) is +5/-3,
net +2 lines. It is selected for implementation, rather than left in a second
candidate queue. Repeated keyboard
snapshot caching and blanket device-deadline caching remain unselected: the
current source still permits state changes between those callbacks, as the
S16/S27 audit documented. PC sample counts do not establish a new scope proof.

## Implementation receiver and completion boundary

S32 should apply this one-function change and extend the existing registration
test for warm writes, query failure/decline, invalid input and range/decode
invalidation. Preserve the remaining memory/ROM/prefetch regressions. No Lib,
Emulator or App source change is needed. Follow component checks with current
cached full dual-width unit/integration qualification, separately retrain the
affected release PGO and publish all sixteen EXEs. Research does not claim that
production or release qualification has already occurred.

This S retained the prior rejections and selected only one bounded design.
It does not conclude that integer opcodes or device paths have no remaining
optimizations. Production, test corpus, manifest, stable build configuration,
original inputs and all sixteen release hashes remain unchanged. The native
observations are not physical RDP qualification. Documentation, repository LF
and whitespace gates pass; the archived design applies cleanly to the frozen
source. The first LF invocation omitted its required root argument; rerunning
with that argument passed without a repository change. CIM confirmed no owned
process remained. Formal preview/apply removed 159 owned files / 300,058,886
bytes; [the cleanup receipt](t594-s31-cleanup.json) retains their hashes. Stable
caches and unrelated retained task outputs were not touched. Coordinator
acceptance follows the reviewed research delivery.
