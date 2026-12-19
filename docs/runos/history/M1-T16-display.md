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

## S2 acceptance

P1 316b6a4ab, RunOS P2 16ff9e99e. R7. Only mode 13 and VGA planar
frames with reliable Board generations are candidates. Confirm the
writer actually became the latest published slot under the exchange
lock. A lost slot or changed view forces conversion. Clear on both
reset paths and linear takeover. Source updates use normal routed
dirty tracking. No generation assumption for borrowed text, direct
linear RAM or host memory writes. No new rendering path or ABI.
Keep complete frames for reused slots and let Window derive damage.
T11 row repair lost at high density. S1 comparison costs did not
justify new tracking of the linear aperture.

Before editing, observed installed SP2 Overlay on a private desktop.
At 720x400 to 800x600 the first StretchBlt covered the whole client.
Pixel (740,90) was RGB 3a6ea5 in guest, latest, source and painted DC
(after COLORREF conversion). Later clipped paints exclude that point.
Shots 90 and 91 were identical before and after one delayed redraw.
Exact login passed. This did not reproduce or resolve the earlier
intermittent stale strip. Retain the TODO and strict native check.
Moved Welcome right 72 pixels then closed it, exposing the underlying
desktop correctly. S1 supplies the sustained scroll and idle evidence.

Windows delivery IDs under build/run- (full UUIDs below).

- Build d85ad4bc-a9a5-43fa-a188-d80a37d346d2, 40.187 s.
- Publish 8271acbd-fbe4-4f04-ac9a-1ee39b7361c8, 8.923 s.
- Test 0203b95d-fbeb-445d-909f-a78b9aa9597e, 47.184 s.
- 22 batches, 27 executions including 20 integrations. Checked slot
  publication, consumption and invalidation, guest graphics, controls,
  SP2, DOS and linear takeover. All passed. Verified eight pins and
  sole installed preview SHA256
  c9d6760afca7ec047a3f46b8b92f6236e8724bd3088824d3cf8b3553e74be8f2.

Separate GUI Overlay diagnostic on new code, 10 MHz QPC. 25 skips
took 515 counts total, 837 follow-up captures took 4371106 counts.
2.06 versus 522.23 microseconds per respective event, different
workloads. First capture excluded. All 16 sampled 640x480 frames
differed. Login verified after delayed redraw. No boot speed claim.
Removed 44 binary and raw files after exit. RunOS retains compact
probe sources, logs and PNGs in build/t16s2 through T16 audit.

## S3 acceptance

P1 6b2631b91. R8 negative, no new grant or mapping API.
Rehashed vga-research.zip against the [study](../etc/m1-vga-access.md)
(e91a5a2e prefix). Read access.txt, dirty.txt, mixed.csv, map.c and
local.c. Write-only 2/6/a/e returned 80070057. Read-only trapped
writes. Read/write lost read order even with dirty tracking. The
38-byte interior fixture reduced 168 memory exits to 16 with following
plane and no intervening read. With a read and mode 1, even matching
readback left four destination bytes wrong (176 exits routed versus
20 with the invalid strategy). Fewer exits do not establish correctness.

Generic video.c loads all four latches before selecting the read
plane. Chain-4 uses address bits 1:0 for plane and shifts the offset.
Plane-major backing and sequencer masks prevent treating that as
ordinary packed memory. Planar stores also depend on the selected
latches. See [historical counterexamples](../../nxvm/etc/evidence/t596-s3.md).
Neither can be granted even transiently under these permissions.

Recomputed last-seven medians from map.csv and local.csv at 128,
256 and 1024 MiB. Whole revision through halt took 908.1, 1848.4,
5571.4 us. Isolated two-page joins took 25.1, 25.4, 26.4 us and
splits 22.9, 22.3, 24.2 us excluding subsequent register setup and
VP work. These boundaries differ. Stable revisions already return
early in executor.c. Changed ones revoke store continuation and
walk regions including the private management window. Retain that
fallback. No demonstrated frequent legal remap consumer.

Any new local path must cover rollback before reentry, full fallback
on unknown change, alias removal, A20, management, watch and parity,
CPU and DMA writes, generation, register transitions and reset.
No such path shipped. Keep PCI linear RAM separate. Same S2 binary
and tests. Documentation gates only, no new runtime files.
