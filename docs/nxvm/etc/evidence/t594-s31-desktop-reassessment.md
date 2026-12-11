# T594 S31 - Current desktop receiving and execution reassessment

Status: active research; no production candidate or S31 acceptance claimed.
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

## Remaining S31 work

Inspect the resulting execution owners before selecting at most two concrete generic
reductions. Complete the matched source comparison, preserve all outcomes,
restore any temporarily changed stable build configuration, archive receipts
and clean only this task's scratch after its processes exit. No source, test
corpus, manifest, build configuration or release artifact has changed so far.
