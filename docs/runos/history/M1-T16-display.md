# M1 T16 display and interactive workloads

## S1 acceptance

P1 7b3b402d7. Private diagnostic linked current RunOS scanout with
QPC samples around the VP, scanout comparison, preparation and copy,
exchange publication, Window render and StretchBlt calls. Every wrapped
call reached the original implementation. The first build referenced
a private rectangle type. The observer now passes through an opaque
pointer. No frozen edits. Measurements include scheduler delays.
Different threads overlap. Never sum VP and UI times as wall time.

SP2 GUI Overlay signed in, closed Welcome and ran a System32 listing
to completion (1438 files and 23 directories). Seconds from probe
initialization. Timings in ms per second. Counts per second.
Publication counts exchange calls, paint counts StretchBlt submissions,
not physical refreshes. VP includes time blocked inside the host call.

| Phase | VP | Memory exits | Port exits | Scan | Compare | Copy | Publish calls | Publish | Render | Paint |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| VGA 9–19 | 391.09 | 13856.64 | 16743.45 | — | — | — | 53.09 | 0.058 | 18.42 | 4.68 |
| Login 25–35 | 30.13 | 0 | 286.36 | 49.82 | 6.67 | 0.24 | 1.91 | 0.003 | 1.16 | 0.22 |
| Desktop 55–63 | 11.49 | 0 | 256.11 | 49.89 | 6.18 | 0 | 0 | 0 | 0 | 0 |
| Scroll 90–134 | 967.80 | 0 | 103.04 | 43.84 | 2.03 | 7.59 | 43.84 | 0.069 | 30.60 | 7.79 |

A second execution sampled cancelled VP returns, current non-PAE PTE
flags and whether ESI/EDI pointed into the mapped linear BAR. Over
seconds 90–134, 3934 of 4127 observations shared one IP, both addresses
in pixels and both PTE masks 18h (PCD and PWT). No instruction bytes,
contents or image patching used. Cancel samples are time-biased and
do not establish retired counts or the effective memory type.

A separate paged WHP fixture used distinct ordinary 4 KiB pages and
4096 forward REP MOVSD copies of 1024 dwords per case, same 16 MiB
total and destination equality. QPC ms for source/destination PTE mask
00/00 0.6705, 00/18 538.8942, 18/00 773.3364 and 18/18 1300.2910.
This measures reuse of the same pages, not full-screen throughput.
Aperture mapping alone does not make repeated guest reads cheap.
Do not override guest cache policy or assume write combining solves reads.
Consider an explicitly negotiated guest-owned cached drawing surface
with coherent scanout or an accelerated rectangle-copy contract in the
M1 Windows performance task. Require driver and mapping lifetime proof,
mode transitions, CPU and DMA coherence and rollback before promotion.

R1/R4 and R11 reuse [T14](M1-T14-timing.md#s5-acceptance) timing and
[T13](M1-T13-vga.md) MMIO. R2/R3/R5/R6/R9/R10 retain the earlier
[T15 exclusions](M1-T15-device-access.md) and T13 guards. R7 clean
and scroll measured here, sparse/dense, movement, lost frames and
repaint to S2. R8 Chain-4 and planar eligibility to S3. R11 joint
review and final deployment to S4. T14 preview remains unchanged.
Removed 62 temporary files after exit. RunOS retains build/t16s1
sources, CSV and selected screenshots through M1 review.
