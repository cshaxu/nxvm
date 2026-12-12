# T594 S80 - Joint routing and periodic-edge reduction

Baseline d79aa0595. Integrate [read-only page masks](t594-s77-routing.md),
[raw route membership](t594-s78-raw.md) and [RTC arithmetic](t594-s79-periodic.md).
The initial three selected file digests match. Final Git diff for production
+43/-34, registration test +3/-0, three manifests +4/-4. Git counts
the last RTC hunk differently from the generator in S79. Same bytes.

## Review

Registration order and decoded tier order are different. The raw mask
stores original registration indices up to bit 63. Rebuild it alongside
the low address bound on registration, rollback or removal. Raw windows
cannot relocate. The existing atomicity test now checks empty membership
after failed install, both raw and non-raw success, and empty membership
after removal. Existing mixed tiers cover changing acceptance and the
remaining raw provider at UINT32_MAX after compaction.

A read-only hit reuses frozen page geometry without promotion. A miss
does not write. The early address rejection is limited to requests
which need no partial-claim report. Preserve live provider queries,
A20, priority, split and cacheability checks. The only added storage
is one private 64-bit mask. No public signature or CPU timing change.
RTC uses one periodic edge distance for PF, IRQ and square wave. Preserve
odd divisors, disabled rates, elapsed whole seconds and IRQ order.

## Initial comparison without compiler feedback

Reconfigure the same cached Release trees with the profile directory
cleared. Verify the PC110 commands lack profile flags. Build both
baselines before applying changes. Rebuild the private RAM consumers
through Ninja, including Machine, bus, scheduler and memory. Run memory
registration, RTC contract and calendar executables on all four builds.

ABBA on affinity mask 4, two runs per arm and width. Each process matches
nine reference FAT12 cases including 1,549,105 instructions each, tick
counts, wait stop and result 15552. Mean process CPU seconds increase
from 5.063 to 5.258 on x64 and 6.906 to 7.008 on x86. This workload uses
RAM, ROM and a declining partial replacement. It exercises no PC110
device set or RTC. It provides no evidence of a general throughput gain.
The variants differ in compiled memory routing and private layout.
The measurement does not isolate the cause of the small losses.

One hidden native boot per arm and width, baseline first on x64 and
joint first on x86. Wall seconds since launch, with process CPU seconds
in parentheses. Unmodified full-frame CRCs 67ceedb2 and 68a22286.
All runs passed pause, resume, exit and original input hash checks.

| Width | Version | Starting PC DOS | Pen prompt |
| --- | --- | ---: | ---: |
| x64 | Baseline | 23.465 (22.781) | 41.451 (40.250) |
| x64 | Joint | 22.561 (21.969) | 40.312 (39.328) |
| x86 | Baseline | 29.219 (28.750) | 52.636 (51.609) |
| x86 | Joint | 28.885 (28.406) | 51.752 (50.828) |

Select the joint change for bounded raw searches, reuse of existing
registration geometry and reduced periodic arithmetic. These single
checkpoint comparisons support continued qualification but cannot
establish repeatability or assign seconds to individual changes.

## Strict feedback compilation and final comparison

The first x64 feedback compile diagnosed maybe-uninitialized for the
device address in read_routed. Successful non-split device resolution
sets that address for raw and decoded routes, including a page hint.
Errors return before use and splits recurse. Backing uses its own offset.
Initialize the local device address from the physical request in both
read and write. The resolver still publishes the selected address and
failure handling is unchanged. No diagnostic suppression. The initial
publication stopped before deploying. Rebuild without feedback and
train fresh counters for the final memory source c166331a.

The new no-feedback PE code sections differed from the first joint
experiment despite identical sizes, so rerun both widths. The same
nine fixed cases matched. One final then baseline process per width
used 5.422 versus 4.969 CPU seconds on x64 and 7.156 versus 7.250
on x86. Fresh final PC110 runs reached the same complete CRCs and
passed lifecycle and input checks.

| Width | Starting PC DOS | Pen prompt |
| --- | ---: | ---: |
| x64 | 22.506 (22.203) | 39.878 (39.406) |
| x86 | 29.183 (28.813) | 52.950 (52.094) |

Compared with the original baseline, x64 reached DOS 0.959 seconds
earlier. The x86 difference at DOS was only 0.036 seconds and its pen
observation was 0.314 seconds later. No repeatable x86 win established.

## Follow-up and delivery

After qualification, repeat the same two x64 executable hashes on mask
4 in baseline, final, final, baseline order. All nine cases matched.
CPU seconds were 6.250, 6.453125, 6.28125 and 6.5625. Mean process
cycles were 12.721 and 12.565 billion respectively. The first pair
favored baseline and the second favored final. The earlier slowdown
was not stable. Buffered output prevented per-case attribution.
The final object has two calls to route_candidates where baseline
inlined the lookup. This observation alone cannot explain the swing.
Separate RAM, overlapping ROM and disjoint device costs in S81.
In particular, distinguish the geometric lookup from the live queries
needed to prove every byte of a cache line and its whole-line route.

[Receipts](t594-s80-joint.json) cover source 6bc26c159 and deployments
4c42a1293, 712838be9 and d80b555bd. Both cached release graphs passed
497 strict rows each. Unit totals were 718 x64 and 717 x86, with 48
integration cases on each. No skips or failures. Verified PE widths,
identity strings, versions and deployment hashes for all 16 executables.
Non-executable asset hashes stayed unchanged.

On private Windows desktops, default scheduling, the released PC110
reached DOS and pen in 22.824 and 42.787 seconds on x64, 31.130 and
60.863 seconds on x86. Both DOS phases and the full pen CRC matched.
Both passed pause, resume, exit and input integrity. Different affinity
and compiler feedback preclude a causal comparison with the pinned
source tests. No interactive RDP trial.
