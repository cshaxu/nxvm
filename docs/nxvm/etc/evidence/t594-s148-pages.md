# T594 S148 - Device read proofs across RAM alias changes

[Measurements and receipts](t594-s148-pages.json). Baseline a0de1cb4c,
Shared 6b51c670e. [S147](t594-s147-bus.md) identified the global
mapping-count veto and provides the initial trial.

## Execution and review

Only selected aliases precede ordinary device providers. On a frozen
read-page miss check their overlap with the entire page. A selected
one-byte alias anywhere on the page prevents a whole-page device proof.
Keep raw range precedence, identity decode, single candidate and full
coverage checks. Direct ROM reads still require the immutable callbacks.
A live route proves geometry alone. Query refusal, errors and backing
fallback retain the ordinary resolver and inactive alias semantics.

Plain RAM and CPU cache fill still exclude **all** intersecting aliases.
Writes consult live permissions. Cross-page operations keep the general
path. CPU-only overlays cannot become shared device proofs. DMA and
prefetch use the same physical keys, with their existing access rules.
Allocation, unregister, range changes, address mask and decode signals
now share a private page-key clear operation. Selection changes clear
the same sixteen keys. Permission-only changes need no new read proof.
The separate registration masks do not depend on alias selection.
Registration is pre-freeze. The runtime setter is the only other writer
of selection. No new guest state, cache, callback or public declaration.

Production +21/-13, tests +20/-1, two manifests +4/-4. No App dispatch.
The existing registration test exercises a warm ROM page, a selected
read-only subrange, its neighbour and deselection. A partial-claim device
also checks inactive alias backing on refusal and keeps its error and
acceptance cases. Two private x64 negative controls each failed the
registration test as intended, removing selection invalidation or
ignoring selected overlaps. The unmodified control passed.

## Fixed work before profile feedback

Same genuine DeskPro session and overlay inputs as S147. Release GCC -O3
without PGO or LTO in the measured CPU and memory objects. From first
refresh to 7C00h, all 639 sampled checkpoints match the S147 digest,
41,855,658 refreshes and 292,192,777 ticks. The instrumented candidate
reproduced 4,920,597 general reads, 5,385,907 plain RAM, 15,635,458 ROM
and 655,547 live route hits on each width. Relative to S147 baseline
this removes 16,291,005 general read resolutions (76.8%). A page miss
may scan aliases, a hit uses a direct indexed key. No extra storage.

| Width and order | A ms | B ms | A thread cycles | B thread cycles |
| --- | ---: | ---: | ---: | ---: |
| x64 AB | 52859 | 49766 | 97868446064 | 92725225301 |
| x86 BA | 67328 | 69297 | 128583287527 | 133793110331 |
| x86 isolated AB | 78672 | 67047 | 137068980689 | 125270661900 |

The first pair used separate affinity masks concurrently. Investigated
the x86 slowdown by reversing order and running the identical binaries
on the same logical CPU alone. The sign reversed for elapsed time and
cycles. Order and host load changed together and cannot be disentangled
here. The repeatable evidence is less resolver work. No stable x86
speedup or slowdown established.

## Published receivers

The old loop profile failed GCC coverage matching for memory.c. Both
cached Release trees were configured without feedback for the focused
work. Trained new counters with tools/shared/train_core_pgo.cmake and
re-enabled feedback for release. No relaxed warning policy. The release
comparison includes new training and link layout.

Hidden serial native Console, private display selection and copied
overlays. Confirm standard speed in every EXE before start. A is the
S146 release and B the S148 release. AB on x64, BA on x86. Time to
first stable Welcome to Setup with Enter instructions, confirmed
unchanged for at least a second. Then send Enter once and require
defaults, pause and normal exit. CPU seconds are from process times.

| Machine | Width | A s | B s | A CPU s | B CPU s | B Enter to defaults ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| my5160 | x64 | 35.297 | 35.281 | 29.84 | 29.58 | 437 |
| my5160 | x86 | 51.469 | 35.281 | 26.64 | 28.91 | 437 |
| my5170 | x64 | 28.484 | 27.094 | 21.31 | 21.25 | 688 |
| my5170 | x86 | 36.922 | 50.719 | 31.27 | 31.94 | 219 |
| mydeskpro386 | x64 | 70.562 | 64.313 | 62.53 | 58.36 | 219 |
| mydeskpro386 | x86 | 89.172 | 96.938 | 83.17 | 86.39 | 297 |
| my5160 | x86 AB repeat | 35.297 | 35.297 | 32.66 | 30.89 | 453 |
| my5170 | x86 AB repeat | 28.344 | 28.015 | 25.84 | 26.89 | 266 |
| mydeskpro386 | x86 AB repeat | 88.313 | 86.891 | 84.05 | 81.97 | 359 |

DeskPro x64 saved 6.249 s elapsed and 4.17 s process CPU in this
pair. On x86 the first My5170 wall delta of +13.797 s includes just
+0.67 s process CPU. My5160 showed a large elapsed reduction despite
higher CPU time. DeskPro x86 added 7.766 s elapsed and 3.22 s CPU.
Reversed the order on x86 only to investigate these divergences. None
of the three large wall differences persisted. DeskPro then saved
1.422 s and 2.08 s CPU. My5170 CPU time remains slightly higher in
both pairs. Track that separately from resolver counts. Do not claim
a consistent x86 latency gain or assume all effects are host noise.
The general work reduction, matched outcomes and limited invalidation
surface support retention. Continue with CPU timing attribution.

## Qualification

Six focused tests on each width. x64 718 unit and 48 integration,
x86 717 unit and 48 integration. No skipped or failed tests.
Both strict compilation matrices contain 497 entries. Verified four
Core and NXVM manifests, 16 PE widths, product and version identities,
deployment and committed digests. All 40 non-EXE asset files identical.
No new interactive desktop or RDP validation.
