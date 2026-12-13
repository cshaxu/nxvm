# T594 S146 - Refresh service ownership

[Receipts](t594-s146-refresh.json). Baseline f5e7184e6, Shared 704e2a95f,
DeskPro fda30b1ba. See [S145](t594-s145-scheduler.md) for the private
slice counts. S146 measures actual source and published receivers.

## Execution review

Board holds the row until Core completes service. Core now selects
one tick for a pending, ungranted row through the existing read-only
request callback. A granted cycle instead uses remaining occupation
as an upper bound alongside FPU and WAIT. The live attachment
deadline still competes for the earliest event. Immediate, L1 and
blocked flags and the one-tick shortcut retain their previous order.
No transaction, grant, row consumption, IRQ or clock was relocated.
No new public contract, state, cache or product dispatch.

My5170 and default NXVM use eight-tick occupation. My5160 has a PIT
to DMA route. D4 has point service and already exposes the row to
Core, so delete its redundant next-tick callback. Keep its separate
speed-switch hold. PC110 and OB300 keep their profile deadlines and
no-refresh callbacks. A neutral attachment without its own deadline
now gets the same one-tick service if its request is asserted. The
additional read-only request query in the absence of occupation is
a cost to revisit. No assumption that it remains valid across service.

Production +11/-16, tests +27/-0, four manifests +4/-4. Net -5
production and +22 overall before evidence and release assets.
Existing tests now check a DMA-raised point request blocking just
one of three ticks, a one-tick partial grant leaving seven ticks,
and an earlier PIT0 edge at tick five during the eight-tick hold.
The competition trace checks DMA exclusion and refresh completion.
Existing reset, partial budget, D4 deadline and prefetch tests remain.
No claim of exhaustive LOCK, IRQ or external provider interleavings.

## Non-feedback fixed work

Private cached graph with CPU instructions and memory rebuilt without
profile feedback, baseline and new scheduler and Board deadline source.
My5170 standard speed, same overlay input, pin x64 to logical CPU 2
and x86 to 6. Widths ran concurrently in opposite orders. All four
runs reached 7C00h after 17,180,772 refreshes at tick 80,696,354.
All 263 sampled checkpoints matched across both arms and widths,
including the rolling PC/tick digest f057168b9400f80d.

| Width | Baseline s | Current s | Baseline thread cycles | Current thread cycles |
| --- | ---: | ---: | ---: | ---: |
| x64 | 12.922 | 12.906 | 24364963980 | 24289371301 |
| x86 | 19.266 | 17.812 | 37094812733 | 34620610211 |

The earlier S145 x64 speedup did not repeat at that magnitude.
Do not extrapolate the structural slice reduction to throughput.

## User release

Single serial comparison per machine and width, A then B on x64,
B then A on x86. Original EXEs from f5e7184e6 and published EXEs,
verified digests. Hidden native Console, private Console presentation
and copied media overlays. Read back standard speed before start.
Measure from sending start to the first unchanged Setup welcome
screen with Enter instructions, confirm for one second, then send
Enter once. Require the defaults screen, pause and clean exit.
The visible_cost tuple stores ms, process cycles and process CPU in
100 ns to that first stable observation.

| Machine | Width | A s | B s | A CPU s | B CPU s | B Enter to defaults ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| My5160 | x64 | 35.282 | 35.281 | 30.97 | 30.81 | 438 |
| My5160 | x86 | 35.312 | 35.328 | 30.13 | 30.39 | 500 |
| My5170 | x64 | 23.547 | 22.516 | 21.47 | 20.66 | 218 |
| My5170 | x86 | 34.188 | 31.453 | 28.94 | 28.11 | 266 |
| MyDeskPro386 | x64 | 72.125 | 64.047 | 63.63 | 59.25 | 203 |
| MyDeskPro386 | x86 | 92.468 | 86.640 | 83.56 | 78.22 | 297 |

My5160 is effectively unchanged. Both My5170 runs improved. DeskPro
still spends the most CPU time. Its different refresh path precludes
attributing its measured change to coalescing eight-tick intervals.
One pair cannot separate layout, host variation and callback costs.
No manual desktop or RDP timing claim.

## Qualification

Both widths passed eight focused checks each, all 718 x64 and 717
x86 unit tests plus 48 serial integration tests per width without
skips. Verified four manifest trees (52, 208, 161 and 306 entries),
497 retained-strict rows per width, cached release feedback, PE
widths, product and version identities and committed deployment
digests for sixteen EXEs. All 40 other asset files unchanged.
