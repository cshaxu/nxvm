# T594 S7 Route Coverage Review

The accepted baseline is S6 release 6050af371. S7 shifts the System Card's
coverage calculation to map-changing writes and reset. The System Card
registers remain authoritative. The Core registry holds its derived
coverage in disjoint ranges, merging adjacent pages so a word access
does not need an artificial split. The existing resolver, provider
precedence and ROM selection still own all actual memory accesses.

The metadata-only Core operation invalidates the route geometry and plain
read proofs without discarding queued instruction bytes. The notifying
move still invalidates CPU views. An executing SLC instruction sequence
with a real port write retained AX 1235h, six retirements, 25 guest ticks,
and PC 000ec108h on both x64 and x86. The prefetch contract was checked
against the current implementation and linked Core executors.

The existing Core memory registration test passes both widths, including
move into a warmed plain-RAM proof and instance-local geometry. The
MyOB300 board test likewise passes both widths. Its added test fills the
existing registry, forces installation failure at each partial Card
registration boundary, then frees precisely enough capacity to install
successfully. This proves failed attempts did not leak registered routes.

The final card code and current Core archives were also compared with the
saved S5 stock differential fixture. Each host width reproduced all 4,158
observations and digest b2b643d51c7dee4c. The fixture covers six card maps,
overlapping windows, common and attribute bytes, ROM fall-through,
unaligned and wide spans across card boundaries, and reset followed by
publication of the new map. This is independent of the CPU prefetch probe.

## Reset error propagation

The first candidate's board reset checked the card's map update status.
However, the existing Core cold-reset code calls the void attachment
reset hook and then clears the fault detail and assigns STOPPED. On a
second reset, an isolated x64 attachment probe showed that the hook
successfully reported a fault while the public reset returned success and
left the machine STOPPED. On first reset the report operation would also
reject an INITIALIZED machine. This is a defect of the candidate's error
path. Normal map updates did not fail in either product fixture.

The revised App resets bank registers in the original board phase and
publishes the derived index at its existing firmware reset stage, before
Core makes the guest runnable. This stage returns the exact failure through
Core's cold-reset return. No extra error field or shared reset ABI change
is needed. The intervening Board work resets the input, timer, interrupt,
storage and display devices without resolving card memory. Initial install
and runtime register writes still synchronously publish their route updates.
## Release verification

The cached Release build published sixteen local EXEs. Each matches its
publication SHA-256, expected PE architecture and product version. The
current source and both Core manifests passed their static gates.

For the fixed firmware checkpoint, each Release-linked S7 probe and its
hash-verified S6 counterpart used the same launch path on logical CPU 2,
with a fresh disposable CMOS and the same verified System Card. All four
retired 2,000,000 instructions at 12,429,020 guest ticks, PC 000e4fd5 and
digest 4b81a34b5fd72b2a. The source card hash was rechecked after the probe
and the copied card was removed. Host elapsed times from this run are
excluded from the performance comparison because the unit test build was
still active. The paired DOS runs will follow full verification.

The x64 unit target hit its 300-second outer limit with 713 recorded
passes and no individual failures. The four remaining tests then passed
by exact name with their ordinary CTest limits. The MyOB300 board smoke
passed in the first group, including the missing reset binding injection
and successful retry.

Each architecture passed 717 unit and 48 integration tests. All four
result sets match the registered CTest names without skips. Each integration
suite included five desktop cases and one native-audio case. Final verification
matched sixteen deployment identities and confirmed forty unchanged non-EXE assets.

## Paired DOS receiving

The S7 Release archives and the verified S6 control ran one sample per
width and variant after build and test activity ended. Both arms used the
same path, logical CPU 2 and verified read-only inputs. The order was
S7 then S6 for x64, S6 then S7 for x86. All four reached DOS, ran VER and
DIR, echoed ten keys and paused successfully.

| Width | S6 boot | S7 boot | S6 DIR | S7 DIR | S6 DIR worker CPU | S7 DIR worker CPU |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| x64 | 37.864 s | 36.891 s | 3.379 s | 2.901 s | 2.953 s | 2.578 s |
| x86 | 51.193 s | 47.570 s | 4.410 s | 3.893 s | 3.969 s | 3.578 s |

The paired DIR-to-prompt time decreased 14.1% on x64 and 11.7% on x86.
This sample describes the measured workload. The 1 s DIR budget remains
open. S7 boot, slowest key echo (34/33 ms) and pause (14/15 ms) meet their
budgets. Windows and RDP latency were outside this comparison. The copies
were removed after the runs, and the original hashes were rechecked.
The [receiving record](t594-s7-receiving-results.json) holds the complete
results, test and release identities.

The reviewed production diff is +145/-37 across eight files. The two
existing smoke tests add 76 lines and remove four. The two manifests account
for +3/-3. Provider callbacks, live access results and the existing CPU
instruction-fetch path remain in use.
