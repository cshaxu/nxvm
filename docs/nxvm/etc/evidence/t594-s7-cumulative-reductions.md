# T594 S7 cumulative execution reductions

The owner directed that verified simplifications enter an incremental batch
after the initial S7 delivery at 8f0dfd357. Combine the changes at their
existing owners and qualify the combination as a single release.

| Owner | Included reduction | Retained contract |
| --- | --- | --- |
| Core Machine memory | Clip address decode to the configured portion of a span | Raw-route precedence, partial claims, query failures, prefetch invalidation and the existing resolver |
| Core Machine clock | Remove the unused delivered-tick total and its stores | Clock conversion, phase, returned elapsed clocks and deadline semantics |
| Board Base | End a DMA advance when the transaction has no useful work and skip absent disk work | Grants, callback order, cascade maintenance after a service step, attached FDC/HDC deadlines |
| Keyboard and 8042 | Replace a wide repeat observation with the compact endpoint signals actually consumed | Repeat delay, BAT/response order, endpoint admission and profile selection |
| CPU and Core Machine | Use the existing diagnostics binding to request supplemental formula details only where consumed, and remove repeated Intel timing initialization | Guest ticks, timing origin and form, event ticks, default standalone observation, attached observers and verified physical retirement |

The clock structure changes from 24 to 16 bytes. The abandoned total was
only read by tests. The keyboard endpoint snapshot changes from 24 to 8
bytes. Integer repeat bounds are exercised in the existing tests.

The timing selector has one caller, CPU refresh, which clears the result
before instruction execution. Event entry accumulates its separate tick
field. The Intel selector still initializes the unattributed form sentinel,
then reads the event subtotal and lets each evaluator set its own result.
The NEC selection is unchanged. The diagnostic opt-out is set only by
Core Machine's existing fault-only binding. The full binding retains
supplementary data for attachment and physical qualification.

Actual source diff against 8f0dfd357 is +56/-76 across 14 files, net -20.
Nine existing test files change by +125/-68. Four manifests change by
+22/-22. There is no new test executable or second execution route.

The standalone initialization-removal screen retained an identical MyOB300
trace on both widths. For six alternating runs per arm its median CPU
changed from 1.992 to 2.016 s x64 and 2.641 to 2.648 s x86. This isolated
screen does not establish a material regression or a throughput gain.
Keep the reduction in the accumulated patch and judge release performance
against the coherent build.

The existing memory registration fixture now proves a four-byte operation
spanning both sides of an interior decode window. It checks ordered read
bytes, exact write destinations, and untouched backing bytes. The retirement
fixture executes the same REP-prefixed instruction with and without an
attached observer, checks equal guest ticks, and checks supplemental formula
details only where subscribed. Rational-clock tests retain phase and exact
return-value checks, including a split maximum horizon. MyPC110 construction
uses the same PIT bounds against the conversion return. The keyboard and
8042 fixtures retain the full-width repeat deadline, BAT and response
priority, and keep channel admission and cascade in the Board DMA receivers.

The stale GCC profile build failed with a coverage mismatch in the edited
address decode. Refresh the two existing Ninja trees' Core profile
counters with the repository trainer, then build with the same strict
profile checks.

## x64 qualification

The x64 unit suite passed 717 distinct tests. The 300-second aggregate
deadline stopped the first invocation after 464 passed. The narrow
resume ran the remaining 253, with no duplicate passes or individual
test failures. The integration suite passed all 48, with no skips.
The default NXVM x64 redeployment made by the integration target was
verified against that target's linked executable.

| Transcript | SHA-256 |
| --- | --- |
| Initial x64 unit aggregate | `29c8b8c1766e7dccb222989ed6c70e23d332b781c029120b06b67f6bba16aff4` |
| x64 unit remainder | `31514e9ebd21f5c123b4f11aab693b91aaabe67d9ad2fb2712500e0aa906a675` |
| x64 integration | `c167a6a2462dd935e66320ed26482bb076ea9d0aa95f44333a89f90877a08360` |

## x86 qualification

The x86 unit suite passed all 717 and the integration suite passed all 48.
The x86 unit and integration names match the corresponding x64 suites,
with no skips or duplicate passes.

- Unit transcript SHA-256: `fc705dc38cefb16630b39e67326c3ddc019bed48d1c4dfab2738c9380bb6bd5d`.
- Integration transcript SHA-256: `de3de96fa73245e28c208cffe79d22b292bc5ad9dc73a79e2b24159cb1d239e6`.

## Paired DOS receiving against P4

The fixed preflight matched the 2,000,000-instruction trace, 12,429,020
guest ticks and final PC on both architectures. In each host-width pair
the DIR phase retired exactly the same number of guest instructions.
Boot, input and pause meet their budgets. The absolute DIR budget remains
one second. Native Window and RDP latency were not measured by this probe.

| Host | Boot, P4 to combined | First DIR, P4 to combined | DIR worker CPU per instruction |
| --- | ---: | ---: | ---: |
| x64 | 36.625 to 37.680 s | 2.950 to 2.784 s | -9.58% |
| x86 | 47.042 to 45.771 s | 3.829 to 3.771 s | -6.99% |

The final release reconciles sixteen PE architectures, versions and
deployment hashes, with non-EXE assets unchanged. See the [complete
evidence](t594-s7-cumulative-results.json) for the paired runs, archived
profiles, exact suite counts and tracked source hashes.
