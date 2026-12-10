# T594 S10 integrated execution and latency review

S9 release 2353981d3 is the published baseline, accepted at 1d632045a.
It preserves the optimized instruction object text on both host widths
while consolidating the comparison-string implementation. Its
[release record](t594-s9-string-consolidation-release.json) covers
716 unit tests and 48 integration tests per width and sixteen EXEs.
The experiments below are pre-PGO and compare isolated variants on the
same inputs. They do not qualify any release artifacts.

## Remaining execution cost

The sampled MyOB300 firmware prefix retires 2,000,000 instructions with
12,429,020 guest ticks, final PC E4FD5 and timing digest
`4b81a34b5fd72b2a`. The CPU execution entry costs more than publishing
elapsed ticks in this interval. Fetch preparation is a substantial part
of CPU execution on both widths. Nested sample estimates cannot be added.

Count execution refills separately from instruction preview. Ordinary
execution refilled 1,379,352 times, of which 1,332,643 followed a redirect,
46,708 exhausted the retained range and one started invalid. An earlier
85% estimate used a refill numerator that included preview against an
execution-only denominator. The corrected execution rate is 68.97%.

Of 721,037 scalar fallbacks, one did not enter the shared route check.
The remaining 721,036 included 720,615 cached live routes in the
System Card legacy aperture. Known RAM, transaction unavailability and
trace or cache control did not explain this workload's scalar fallbacks.
Changing the branch-redirection or guest queue invalidation contract is
outside the selected design.

## Device-local and shared work

Resolving one contiguous card run once removes repeated window scans.
The short-copy implementation kept identical read and query outcomes
across 131,072 cases per width. Separately linked x64 trials varied.
An x64 same-EXE comparison with one preselected dispatch per arm gave
an aggregate 0.32% reduction in worker cycles, with both signs across
the four pairs. The short-copy x86 pairs improved by 1.58% to 7.82%.
This supports retaining the smaller amount of lookup work. It does not
establish a material x64 throughput gain for the local change alone.

The shared-path experiment uses the existing CPU/Machine span path to
replace 5,764,919 host lane reads with 720,615 host span reads. The
existing bus helper retains guest lane accounting. The measured final
PC, elapsed ticks and timing digest agree.
Using the same PE in each pair, worker cycles declined by 19.11% to
34.40% on x64 and 21.23% to 25.37% on x86. The isolated device check
matched 15,158 successful span results against ordinary lane reads
per width. Another 115,914 declined requests per width left the
destination intact.

The prototype checks the card reader's identity solely to measure the
effect. The proposed implementation uses an explicit construction-time
provider callback. A positive result guarantees the ordinary fetch
bytes and side effects for the whole span under the live mapping. A
decline must leave the destination and device untouched. Keep static ROM
handling first, then use the capability only on a proved single-device
page. Preserve the existing guards for observation, independent waits,
tracing, cache control, locks, bus ownership and address wrapping.
The existing cache-line probe serves the line-fill contract and cannot
imply an arbitrary-width prefetch contract. No second executor, mapping
cache, state machine, or thread is required.

The provider-neutral draft passed syntax checking with the existing
compiler options on both widths for Memory, its interface, CPU bus,
Machine, MyOB300 card and MyPC110 firmware. It remains an isolated draft.
Production contracts need tests for capability absence, refusal, partial
windows, changed banks, disabled routes, trace, parity and transaction
accounting, followed by the full release qualification.

## Actual DOS runs

Each pair used the same EXE and read-only fixture, with tests for DOS
prompt, VER, DIR completion, ten key echoes and pause. The reversed
x86 pair reused the exact executable from the first x86 pair.

| Pair and order | Prompt reference to candidate | First DIR reference to candidate | DIR worker cycles per retirement |
| --- | ---: | ---: | ---: |
| x64 reference first | 36.636 to 30.605 s | 2.607 to 2.235 s | -12.11% |
| x86 candidate first | 44.502 to 37.989 s | 2.824 to 4.104 s | +17.27% |
| x86 reference first | 36.881 to 33.704 s | 2.572 to 2.444 s | -3.13% |

The x86 startup improvement reproduced. The first-DIR increase did not.
Reference startup alone varied by 7.621 s across the two sessions.
Asynchronous prompt checkpoints result in slightly different guest work.
The present pairs do not separate host scheduling, worker CPU effects,
and code-path mix enough to assign a root cause to the one slow run.
Keep the DIR risk in the release gate. All measured first-DIR runs
remain above the inherited one-second target.

## Next implementation batches

1. Qualify the frozen, already screened Core and Board reductions as
   one batch. Keep the Board PIT deadline source, proved observation
   spans, CPU segment and linear-access cleanup, FPU BUSY countdown
   and Board predicate cleanup together. Preserve the mixed-page
   falsifier and the cross-profile check. The frozen draft is
   +129/-126 production and +92/-12 tests, excluding manifests.
2. Qualify the explicit live-provider span capability and its first
   consumer separately. Include the card-local span reduction.
   Check fixed work and DOS receiving before release, with particular
   attention to x86 first-DIR cost and accounting.
3. Keep the unconditional retirement flag deletion outside the frozen
   batch. Equal work showed a persistent x86 normalized cost increase
   in one-variant testing, without a demonstrated explanation.

Both implementation batches retain dual-width full unit and integration
qualification and sixteen coherent EXEs. S10 ships research and keeps
the inherited latency targets. No Windows or RDP runs were performed.

## Evidence identities

- Frozen patch SHA-256
  `9b9ad4f2b3d1689e541df1354b6c39cd143743ac2ba4c88a937cb39dffe25449`.
- Live-span no-PGO comparison SHA-256
  `f392ebd36b3aee457df3d5efeb42b52334a5185889a2e0178621050c3aca2fbe`.
- Initial DOS comparison SHA-256
  `e5c68d3c98b998d87b12cbf2010a8bbf20f5324e24461bb163477f753db12a4f`.
- Reversed x86 reference and candidate DOS log SHA-256 values
  `a63d235e64d885c5fd52c5adf44219b706ac037e807708aba04aee4e9a0abbbf`
  and `989a64635716039a5df197ea9ddbcc7caacd32948157a69230c3bdae3cc6eb11`.
