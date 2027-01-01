# M2 T44 Glass frame attribution

## S1 disposition

Admitted at 3761bda4a4 after b7d8037b18. S1 closes on this diagnostic
record. [T44](../proposals/m2-glass.md) remains open. No production
or protocol change. Reuse [T43](M2-T43-composition.md#s4-disposition)
for hardware composition identity only.

### Published preview

RunOS 0.1.0018 SHA-256
24eea6a8ba3a33863f51d96ffea021481bd4bd8065595354ad6252ed1121905f.
Installed x86 guests serially in Overlay, isolated network, LSI, one VP.
A temporary x86 program moved a 260 by 160 window across the 664 by
521 desktop. It targeted 60 calls/s for 76 guest seconds with a
one millisecond sleep between iterations. Both composition queries
returned enabled. Movement counts are calls, not displayed frames.
DWM timing returned zero displayed and missed deltas despite visible
updates. Do not interpret these counters as actual presentation.

Host QPC sampled 996 by 781 client pixels at 60 Hz for 60 s per phase.
All four runs had 3600 samples. Exclude the first sample. Count any
changed pixels, including gadgets and dialogs. These are observed
updates, not exact DWM FPS or physical monitor refreshes.

| Guest | Move calls in 76 s | Changes in 60 s | Changes/s | Interval p50/p95/p99/max ms | Motion CPU cores | Idle changes / CPU cores |
| --- | ---: | ---: | ---: | --- | ---: | --- |
| Vista SP2 | 843 | 137 | 2.28 | 435/518/684/716 | 0.993 | 35 / 0.175 |
| Win7 SP1 | 3555 | 238 | 3.97 | 250/284/483/499 | 0.999 | 1 / 0.106 |

Sampling interval p99 was 19.04/19.06 ms. Pixel acquisition p95
was 1.48/1.29 ms. A second sampler overlapped early Vista motion
after slow Start search, so treat the rate as diagnostic. Vista showed
a USB wizard, sidebar and an Aero performance warning. Retained Glass.
The initial UCRT probe could not start on Vista. Exclude that attempt
and the Start search, use native Win32 imports for both guests.

### Internal trace

Temporary diagnostic link from the current Ninja graph with timing
in machine/gpu.c and machine/scanout.c. Distinct from the published
run. Each row covers 15 s during verified motion. QPC seconds
[103820,103835) and [103720,103735) respectively. Count completed
jobs by submission start. No failures. Small boundary rounding applies.

| Guest | Jobs | Submit s | Outstanding s | Collect s | Between jobs s | Color readback MiB | Scans / changed | Scan time s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | ---: |
| Vista SP2 | 12372 | 6.350 | 2.536 | 0.696 | 5.417 | 4455.7 | 900 / 28 | 0.083 |
| Win7 SP1 | 11172 | 6.743 | 2.832 | 0.787 | 4.637 | 4640.1 | 900 / 60 | 0.092 |

Submission includes CPU preparation, uploads and dispatch. Outstanding
excludes all collection calls but can include VP work and scheduling.
Collection includes readiness tests, Map and row copies. Gaps include
guest work, completion and diagnostic logging. Scan time overlaps these
buckets. Payload is width times height times four per collected job,
excluding pitch padding, depth and uploads. Neither GPU utilization nor
recoverable time follows from these sums. Scanout already had too few
changed frames before KVM. Faster window painting alone cannot fix it.

### Repair order

1. addon/wddm/draw.h emits one RenderCb per one or two triangles.
   adapter.c and submit.h serialize the queue head until completion.
   gpu.c uploads and flushes individual jobs, then collects before
   proceeding. Consecutive runs of at least 100 matching read widths,
   heights and strip counts covered 11253 jobs in 64 runs over 12.681 s
   on Vista and 9480 in 60 runs over 12.033 s on Win7. Each long Win7
   run contained 158 jobs. This includes gaps inside each run.
   The cutoff describes the sample only. It is not a runtime rule.
2. S2 should correlate Draw, binding, shader, target, scissor, dirty
   bounds and fence identities first. Equal dimensions do not establish
   mergeability. Batch compatible strips within one Draw, keep target
   resident until a visibility boundary and limit transfers to proven
   coverage. If independent Draws dominate, target dependency-safe
   residency rather than a larger strip packet alone. Preserve blend
   order, depth, CPU locks, aliases, queries, reset and completion.
   Compare known pixels and actual job counts, bytes and frame tails.
   Count flips separately from blits. Reject stale pixels or worse tails.
3. Preserve the normal KVM path. S3 must measure settled resize to full
   repaint and input separately. S4 retains idle submission, GPU activity,
   host diversity, Vista RTM and recovery requirements. Neither WinSAT
   nor this SP2 sample qualifies them.

### Review

Eight checks applied to diagnostic scope. No added product guards,
dependency edges, duplicate paths or control flow. Trace fields and
timing boundaries documented. Performance and coverage separated.
No persistent test or interface change. No new types moved to lower
layers. RunOS production and test line deltas both zero. Documentation
gates only. Local t44-s1 archive retains probes, measurements and
screenshots through T44 review under RunOS ownership. Both published
and diagnostic processes exited zero. No VHD writes or new release.

## S2 transfer bounds

Continuation after S1, admitted in 7e32d21d2c. Source diagnosis on
installed x86 guests in Overlay, one VP, isolated network and LSI.
The Windows 7 motion trace included 120 consecutive draws matching
target and source offsets, prefix programs, first constants and state.
Vista had runs of 123. These samples did not compare every vertex,
tail or memory write. They cannot authorize skipping a fence.
In a 4999-job sample, 3360 Win7 jobs used the 15/3 instruction pair
and 3159 Vista jobs used 12/4. Both used the 317-record wide packet.
A second full vertex set cannot fit in its remaining DMA space.
Do not concatenate independent operations or assume a single Draw.

For triangles with direct homogeneous projection or unit expansion,
dot products and half-pixel translation, bound the upload and color
readback by projected vertices intersected with viewport and scissor.
No change to hardware shading, depth, guest ABI, physical residency,
fences or shared code. Keep the old box for unproven transforms.
Preserve the full target when a subsequent instruction replaces position.
Validated both paths and the override on the real D3D11 test device.
The initial strict compile rejected incomplete operand initializers.
Fully initialized every field and ran the explicit gpu test entry.

### S2 Windows verification

- Run run-e129bf46-7b80-4b23-97b1-9cdd2c6939f3 took 138.392 s.
  Missing or changed pending output proof widened the selection to all
  owners. Cached build 26.202 s, publication 0.587 s
  (run-dced32ad-a1af-4660-ac5e-81b1ffe65e36). Excluded 147 unrelated integrations.
  Linear and lease hit VP 7 at FFFFFFF0 before graphics. Qualify reset
  took 1225 ms. PCI missed the DOS date prompt after PCI CHECKED.
  Keep the reset risk. No proven common cause.
- Resume run-147e0dd8-8e7f-4590-a4f3-29d244ef5592 passed all four unchanged
  and completed pending tests in 131.376 s, 1490 covered including
  22 RunOS integrations. No repeated build or changed thresholds.
  Preview 955650 bytes (+2130), SHA-256
  f9faff558fbca7ff7b4978d72f2baccbc4f86f1a0f5859d0acb6fd6c6b15fdd6.
  Production +89, tests +59 lines. RunOS preview committed in P2. See P4 through P6 below.

### S2 motion checkpoint

P2 87bb38b9d7. Same S1 workload and published host in Overlay.
Both DWM enabled. No claims about physical frame rate or GPU busy time.

| Guest | Calls / 76 guest s | Changes / 60 host s | Updates/s | p50/p95/p99/max ms | CPU cores |
| --- | ---: | ---: | ---: | --- | ---: |
| Vista SP2 | 804 | 148 | 2.47 | 400/599/900/984 | 0.988 |
| Win7 SP1 | 3791 | 278 | 4.63 | 216/250/399/418 | 0.988 |

Win7 observed 16.8 percent more changes. Vista observed 8.0 percent
more but fewer move calls and worse tails. The performance warning
and sidebar remained visible. S1 also overlapped a second sampler.
No attribution of the tail to a specific component yet. S2 stays open.
Next trace per-Draw spans, bound the actual input channels used,
batch compatible geometry with a negotiated packet, preserve ordering
and verify pixel parity and Vista tails before accepting the change.

Both processes exited zero. Probes and screenshots retained locally
under t44-s2 for RunOS review through T44. Reviewed 1645 graph entries,
removed 1770 temporary files. The owner directed retention of the latest
verified publication across all receivers. No rollback took place.

### S2 publication reconciliation

P4 NXVM 43efedb6c6 (13), P5 MyNES 7dd9032960 (2) and P6 MyRaidenII
de2b2a5434 (2) deliver the remaining receivers from the same publication.
All 18 working files and committed blobs matched the publication digests
and the successful resume inventory. Removed 17 temporary rollback copies.
Keep the hash journal. This does not claim non-RunOS integration coverage.

### S2 batch delivery

P8 0e3d297d0e. Revision 26 negotiates ABI 31 in 7.14.1.6.
Group 2 to 32 ordered four-vertex strips in one Draw with at most
three attributes and one sampler. Keep individual packets for depth,
extended code, flow, volume and other layouts. One instanced draw per
batch shares binding, upload, readback and completion. Do not merge
separate Draw calls, cross a fence or cache writable guest memory.
Keep the viewport and scissor for the entire batch. Single-strip
position bounds cannot describe the other instances.

Same motion protocol as S1 on this AMD Radeon 890M host. Development
build from P8 sources, serial Overlay install and reboot. Compare
the preceding S2 checkpoint without replaying an old build.

| Guest | Calls / 76 guest s | Changes / 60 host s | Updates/s | p50/p95/p99/max ms | CPU cores |
| --- | ---: | ---: | ---: | --- | ---: |
| Vista SP2 | 2695 | 325 | 5.42 | 183/234/302/352 | 0.988 |
| Win7 SP1 | 4560 | 718 | 11.97 | 83/85/114/169 | 0.902 |

3600 samples each. Both reported DWM enabled. Changes increased
2.20x and 2.58x respectively. Vista still showed a Basic suggestion,
USB serial wizard and sidebar. No theme switch. This measures any
client pixel change, not physical refresh, isolated GPU time or
a count of batched Draw calls. Neither reaches 60 distinct updates/s.
No claim of cross-draw residency or multiple host coverage.

Large run-cc7a95f6-b678-4680-92f8-11c85fbe14a3 from reconciled P7
b864f18b2e, publication run-1ef7285d-d27d-46d6-97bf-fa519615e2d7.
RunOS only. 53.58 s total, 12.417 build, 0.033 publication, 29.077
tests. One check, nine units and 22 integrations passed. Both WDK
packages passed their separate interface checks. Initial Vista line
46 failure exposed a legacy command length change for control flow.
Preserved old lengths and excluded those programs from grouping.
Corrected the high-byte operand in the pixel test before acceptance.

Published SHA-256
90834cc42c6ab72ccd3ebb2c7cd4fe70fb60c2d864ee4fc71710df16eb010fe6.
Updated each installed driver in Direct after Overlay validation.
Each fresh Overlay process read 1.6 version suffixes from the installed
SYS and DLL with DWM enabled. Both Direct sessions and both cold
checks exited normally. No service or theme edits. Temporary test
media included the checker. Keep compressed traces and install, motion
and cold screenshots under t44-s2 for the T44 owner through task review.
Removed local scratch and 13 managed outputs after all processes exited.

S2 review. Production +91/-42 and tests +59/-1, preview +2048 bytes.
No new threads, resources retained across calls, library dependencies
or alternative submission protocol. UMD owns topology, KMD the negotiated
length, Board the wire check, host the D3D11 buffer. Separate tests
check one callback with ordered indices, invalid vs valid DMA and
overlapping instanced color and clip. Same shader path for both guests.
S2 closes on measured improvement only. Track geometry complexity
and the remaining severe stalls in T44. S3 is next. RTM and another
host GPU remain outstanding.

Manual decision count (one plus if, loop, case, conditional and
short circuit in P8). Render 14 to 16, geometry 35 to 50, extended
new 5, strip bytes 7 to 3, pack 31 to 32, board render 30 to 34,
batch count new 4, bind 35 to 37, box 9 to 10, stretch 24 to 26.
Test pairs 7 to 9, solid draw 25 to 29, batch new 9. Geometry now
checks eligibility and handles incomplete groups. Separate topology
from eligibility in the next change to this path.

## S3 motion investigation

P1 4f27f4e6a9. Keep S4 content residency, S5 readback boundaries,
S6 asynchronous fences and S7 qualification open. Do not infer host
frame rate from the guest DWM frame counter.

Win7 SP1 diagnostic Overlay, same S1 window and sampling method.
The first dense draw implementation wrote indices in groups of four
and read them at primitive width. A triangle could consume an unwritten
index. DWM fell back to Basic after eight successful draws at reboot.
Fixed the stride and checked the second triangle and the wire metadata
in the UMD test. On the next boot dense draws reached hardware and
composition stayed enabled. No guest fault address was captured.

| Development change | Changes in 60 s excluding first | Per second | Median / p95 / p99 ms | Process CPU s |
| --- | ---: | ---: | --- | ---: |
| Dense inputs and triangles | 1204 | 20.07 | 49.58 / 67.50 / 94.75 | 47.38 |
| Filter, spare target and retained views | 1250 | 20.83 | 49.82 / 66.87 / 83.59 | 47.97 |
| Wider same-draw groups and replacement order | 1338 | 22.30 | 49.29 / 51.88 / 99.01 | 37.48 |

The first filter trial was minimized with a zero client area and
produced no usable host sample. Recovered the visible window before
measurement. These are diagnostic builds with timing output and
distinct changes at the client DC. The p99 increase remains open.
The 15-job signature fell to nine with larger groups. In separate
600-cycle slices the median span from first submission through last
completion was 24.85 then 17.44 ms. The gap until the next cycle
was 24.74 then 27.77 ms. These are CPU timestamps, not GPU durations.
Colour readback and a fence still occur for each submitted draw.

Vista SP2 Overlay, larger groups and luminance view retention,
before the additional diffuse shader path. Composition enabled,
1410 changes in 60 s (23.50/s), median 45.41 ms, p95 62.99 ms,
p99 101.10 ms and 55.11 process CPU seconds. The motion program
reported 2424 DWM frames and 4560 moves over 76 guest seconds.
In one 8 s slice 3662 jobs included 848 single-packet transfers.
Host submission 2629 ms, in-flight interval 1788, collection 156
and intervening gaps 3433. About 615 MiB colour readback.
The 1199 by 774 texture alone accounted for 751 MiB uploads.
Retain these diagnostic traces under t44-s3 through T44 review.

## S3 release evidence

RunOS P2 712abe4a9e. Large run-17aa939a-28a8-4d69-9240-a0b8f060c3d6
from 36fc1e8aef, RunOS only. Preview 0.1.0018 publication
run-b119671d-edf9-4460-a487-f6a32018e4d0 SHA-256
af22340441e78625696a090a0f761af21c89df328bb5edce63d1b6da44b16746.
75.898 s including 5.942 build, 0.032 publication and 52.413 tests.
One check, nine units and 22 integrations. Both WDK 7.1 x86 builds
and interface checks passed separately. Production +362/-149,
tests +128/-26, shader compiler entry +1.

Run-7d090a40-aeae-4155-8c9a-e92f95afa950 failed at compact volume
reset and DOS reset 1403.57 ms. Restore compact clearing without
overwriting mesh inputs. At two slots the unchanged DOS reset passed.
No attribution to graphics. Run-83416dd5-3caf-48d1-913f-11bb21a397f8
then reached the old 14-completion assertion. Count the 15th successful
mesh alongside the invalid one that must not retire. Resume
run-b6561c9b-ed62-46dc-8c8b-71736827539a required rebuild on test
source change. No timeout changes or old EXE restoration.

Serial Direct installed 7.14.1.7 after each Overlay test. Cold Overlay
reads the two installed PE versions and checks composition. Same S1
motion. Input from host key post to colour response. Resize from host
maximize or restore request to four app marks at the new corners.
Markers sample repaint extent without guaranteeing every desktop pixel.
20 per measure, nearest-rank p95. No guest policy changes.

| 60 s motion | Changes/s | Interval p50/p95/p99 ms | CPU s | Key p95 ms | Resize p95 ms |
| --- | ---: | --- | ---: | ---: | ---: |
| Win7 SP1 | 25.00 | 34.084/66.606/83.832 | 37.516 | 31.067 | 689.824 |
| Vista SP2 | 23.98 | 34.176/66.275/84.451 | 55.453 | 78.557 | 1451.656 |

At 60 Hz, 1500 and 1439 changed captures excluding initial image.
S2 measured 11.97 and 5.42/s. Guest motion runs extend beyond the
sample. DWM enabled, displayed counter zero on both. Changes may
include unrelated desktop activity, including Vista sidebar. No exact
present rate inferred. 60 FPS, input and resize budgets remain open.


Review of P2 against the eight quality rules. Protocol metadata lives in
the existing transfer interface. Hardware decisions stay in the renderer,
topology in the UMD and immutable length validation in the miniport.
No new waits, policy, backend or dependency. Extracted primitive selection
and group eligibility from geometry. Exact instruction matching keeps
unsupported modifiers on the existing interpreter. Capacity is 128
groups and 1728 vectors within eight DMA pages. Four packets modulo a
six-packet stride separate mesh payloads from previous layouts. A spare
target and eight spare views retain allocations. Pixels still pass
through a full comparison and readback, so S4 and S5 remain necessary.
The group length and compatibility branches add complexity. Test once
at each boundary (runtime order, wire rejection, host pixels and BAR
reset with GPU work pending). Retain the latency misses and cross-host
requirements. Driver loading, Overlay cold activation, repeated mode
changes and exit provide lifecycle coverage here. Physical host device
removal and recovery on another GPU remain separate S7 obligations.

RunOS removed S3 scratch after S5 shutdown and retained only receipts,
measurements, selected captures and reusable probes in archive for T44.
After fixture cleanup, total retained 3528485604 bytes.

## S4 residency checkpoint

P1 fbd68a8323. P2 implements draw revision 28, UMD ABI 33 and
development build 7.14.1.8. Keep 32 and earlier immediate. A KMD-only
candidate offered extra descriptors on head retirement. Zero extra
descriptors in 24385 logged Win7 jobs including startup and motion.
Motion 24.13 changes/s. Removed that candidate. This does not exclude
a second arrival while the first buffer is in flight.

At RenderCb the UMD now groups up to six simple draws sharing one
destination. The list header fits one 36-byte packet, with one length
per draw after the three common words. Use the existing DMA size.
Kernel translation validates each draw against destination and optional
source, adjusts patches and never imports user physical addresses.
Flush at locks, release, presentation, query issue, other operations,
capacity and explicit runtime boundaries. The Machine issues compatible
draws in order with no VP reentry or DMA service between them. Slot zero
can reuse an unchanged binding without touching pixels during this span.
No cached content authority across grants. Require matching destination
layout and contained clip, no depth and no possible pending target read.
Recheck after collection otherwise. A rejected suffix stays inside the
same DMA fence. Report completion only after the final collection.

| Overlay probe | Changes/s | Interval p50/p95/p99 ms | CPU seconds |
| --- | ---: | ---: | ---: |
| Win7 SP1 | 26.87 | 33.557/66.895/98.406 | 34.938 |
| Vista SP2 | 27.72 | 33.444/65.799/68.464 | 49.078 |

Same motion probe over 60 seconds, both DWM enabled. Diagnostic host,
not final qualification. Win7 p99 worse than S3. No old version rerun.
Win7 12 s subwindow had 1216 singles and 303 each double and triple
group collections. Avoided 326.7 MiB destination upload and equal
readback, no direct input reuse there. Vista 10 s subwindow had 3342
collections including 63 six-draw completions. Skipped 740.2 MiB of
input checks, 285.9 MiB of destination upload and corresponding
readback, still 536.7 MiB colour collected. Input checks avoided are
not necessarily uploads saved. Vista submit/in-flight/collection/gaps
2.784/1.995/0.145/5.075 s. Gaps include guest work. One WDDM fence
at a time. Neither multi-fence progress nor 60 FPS demonstrated here.

P2 59751b3d3d. Both WDK checks, host pixel and BAR tests passed.
Corrected C11 const array fixtures and fresh test callbacks and shader
state on second device after negative tests. Hold release, interaction,
recovery and cleanup for the S4-S6 joint candidate.

## S5 visibility checkpoint

P1 48f1889a06, P2 242c186a03. Vista S4 traces included a 26x27
clip followed by 336x208 and shifted identical rectangles. Extend
resident colour only when the exact union is rectangular. Seed up
to four missing bands. Never overwrite earlier draws or publish gaps.
Real GPU list test checks the two channel masks, expansion, gap sentinel
and an outside write while collection is pending. The neutral test
machine needs provider freeze and reset before writing DMA memory.
Targeted pixels passed. Keep separate depth and alias visibility.
Measure remaining readbacks with the S4-S6 joint candidate.

## S6 ordered completion checkpoint

P1 7e5d336285, P2 d5847ab5e6. The first Win7 Overlay encountered
0x119 during login. ACK can advance the next serial before a later
read. The BAR test exercises 19 to 20 across ACK. Sample the completed
serial first. The corrected candidate logged in and shut down. This
is a demonstrated race, not a crash dump attribution. The first motion
run gave 26.03 changes/s and zero overlap in 3423 checks. The previous
list index blocked follow-up work. Reset the index and check the first
draw even for a longer list. Disjoint targets alone did not cover the
common same-target sequence. Preserve previous staging and copy the
intersection in GPU order before the next draw. Tests cover independent
and masked overlapping results, preemption, ACK and both driver builds.

Win7 Overlay diagnostic motion, 60 s at 60 samples/s, 1572 changes,
26.20/s, p50/95/99 33.674/66.641/83.945 ms, process 45.125 CPU s.
A 50 s trace window at motion end recorded 12120 draws, 8114 submissions,
110 second submissions before first collection, 5822338448 texture upload
bytes, 2910655352 target seed bytes, 2951555352 colour readback bytes.
Submission to collection p50/95/99 0.398/1.471/1.980 ms includes host
scheduling. No texture identity skips in that window. Depth two is real,
but the 60 Hz motion goal remains open. Joint qualification pending.

## S4-S7 joint release

S7 P1 fa2a4ef873, P2 bdb9be859f, P3 598b0e05b7.
Large run-808d43d5-d7e4-489f-806b-7f547c0f2ce5 from d7f4c3990d.
RunOS only. One check, nine units, 22 integrations with no exclusion.
114.401 s including 32.861 build, 0.034 release and 58.361 tests.
Publication run-1c7f3df0-e557-45a4-869e-69df001f574c, executable
2ec3ce35f741cec49ef152dd63dca30085c3a5a9231bb978f0d3691ff9b6f305.
Both x86 WDK variants and interface tests passed separately.
Production +495/-142, tests +201/-46 since S3.

Vista SP2 Overlay diagnostic motion 27.98 changes/s, interval
33.392/51.093/68.399 ms and process 51.047 CPU s. A 50 s window
ending near motion end included 24911 draws, 17063 submissions,
3897 completions with a second GPU result already submitted.
Submission through collection p50/95/99 0.696/2.664/3.220 ms.
11807508584 texture upload bytes, 2827 resident skips accounting
for 3779733348 bytes, 2039855296 colour seed bytes, 2956335128
colour readback bytes. Byte counters use source stride and box
extent, not bus counters. Every submitted group still stages
its visible colour at the ownership boundary. A list can require
several groups. No claim of zero readback across DMA fences.

Both Direct updates followed successful Overlay trials. Cold Overlay
with the published binary reported RunWDM and RunUMD 7.14.1.9,
DWM enabled and no serial wizard. Host Ports included usbser COM3
and CP210x COM4. SetupAPI enumerated USB 5255:0007 zero present
and one including history on **each** system. S7 filters USB at
startup selection. Leave the board model and the optional INF
disconnected until real bidirectional communication has been proven.
No RunCOM installation, device policy or host port change.

| Published preview, 60 s | Changes/s | Interval p50/p95/p99 ms | CPU s | Key p95 ms | Resize p95 ms |
| --- | ---: | --- | ---: | ---: | ---: |
| Windows 7 SP1 | 25.72 | 33.814/66.952/99.469 | 44.813 | 30.574 | 754.811 |
| Vista SP2 | 27.95 | 33.405/51.088/67.787 | 51.766 | 47.967 | 1017.671 |

Same S3 method. 1543 and 1677 changed samples beyond the first.
Each guest completed 20 inputs and 20 maximize/restore transitions.
The four marks test repaint extent. As in S3, neither composition counts nor captures establish exact FPS.
Win7 motion CPU, p99 and resize p95 worsened relative to S3. Vista
interval tails, key and resize improved. No causal claim from one run.

Idle capture for 60 seconds after closing motion gave one visible
change and 40.016 process CPU seconds on Win7 and 87 changes and
6.219 CPU seconds on Vista with sidebar. The Vista motion end
also showed an update notification. These figures cannot identify
redundant submissions. Both machines exited normally through X.
After exit, removed joint scratch and finished both receipts with
reviewed graph digest. Empty current workspace, archive 3535691679
bytes. Keep compressed S4-S7 logs and selected screenshots under
RunOS ownership for T44 follow-up, review at closure.

Eight-point self-review. Keep one driver negotiation and command
stream, reject malformed lengths in the existing parser, keep host
D3D objects out of protocol definitions, leave product topology out
of OHCI, reuse the clip seeding routine and isolate overlap from
collection. A second result costs one additional query and staging
allocation. There is no worker, timer or polling loop added. Tests
separate KMD queue/preemption, BAR acknowledgement, GPU pixels,
product selection and guest lifecycle. Loss of decode cancels board
state. Windows device removal and physical adapter recovery remain open.
Historical S3 release and the failed S6 login are retained as evidence.
S7 withdrawal is complete. T44 stays open for 60 distinct updates/s,
input and resize budgets, attribution of idle CPU and missed tails,
broader residency and visibility evidence, actual device recovery,
Vista RTM and a second physical GPU. No RTM inference from SP2.

## S8 refresh attribution

P1 f9aed6add8. On AMD Radeon 890M, installed Win7 SP1 Overlay,
QPC [117548,117571) recorded 1380 scans and 616 produced frames.
607 flip intervals with six submitted GPU groups averaged 36.9 ms.
Flip request to first scan 8.5, scan to first primary submit 9.0,
submit to last collection 18.8 and collection to next flip 0.6 ms.
The first submit may itself be a 2D copy. This is an event partition,
not GPU utilization. Another 10 s of instrumented motion ending at
117731.742 recorded 1960 GPU submissions. Flush1 accounted for
1.308 s including driver overhead. A disposable immediate-context
Signal and SetEventOnCompletion candidate used 0.958 s across
1502 notifications in 10 s ending 117919.398. Retain no alternate
implementation. Compare per-call 667 vs 638 us, with only 250 flips
in the latter window. Both runs showed repeated 1:1 rectangle copies,
often one plus two groups of four per frame. Batch only adjacent
eligible copies with the same source and destination in one context.
Preserve the normal ordered board packets and legacy single command.
Only one display adapter is present. Keep qualification open.

### S8 rectangle scheduling evidence

P2 2cad7a8194 narrowed the change. Candidate 7.14.1.10 with private
ABI 34, unchanged board protocol. Both WDK builds and interface tests
passed, including two overlapping destination rectangles in order,
one render callback at flush and the older immediate path. Installed
only in Overlay. Both restored DWM composition, reported matching 1.10
files and zero present USB serial devices, then exited normally.
Instrumented development host, 60 s pixel comparison at 60 samples/s,
not a release measurement or a DWM frame counter.

| Guest | Changes/s | p50/95/99 ms | Process CPU s |
| --- | ---: | --- | ---: |
| Win7 SP1 | 26.03 | 33.579/67.307/100.351 | 30.828 |
| Vista SP2 | 27.97 | 33.353/65.576/67.530 | 48.297 |

Win7 eight seconds ending 118430.486 had 480 scans, 202 flips,
1804 copies and 396 four-packet submissions. Vista ending 118751.104
had 480 scans, 234 flips, 1138 copies, 226 primary four-packet
submissions and 936 linear scales. Keep the DMA submission reduction.
No material rate improvement proved. Vista p95 exceeded S7.

Win7 flip starts in (118428,118468) with six GPU groups and six
collections (964 intervals) averaged 37.60 ms. Flip to next scan
9.65 ms, scan to first primary submit 10.28 ms. Separately selecting
by fifth collection in that window, 467 intervals above 5 ms to the
sixth submission averaged 14.50 ms. First interrupt ACK at 0.27 ms,
next board request at 13.48 ms, 437 crossed retrace. Other 497
averaged 1.32 ms with request at 0.45 ms. Inspect guest execution
and waiting before submission. The host GPU was not processing the
sixth group during that gap. No claim that all waiting is removable.

### S8 processor attribution

P3 ce0c22c5f4. Win7 Overlay with the candidate and DWM on. In
[119075,119105) 716 six-group flip intervals with a primary submission
after scan averaged 38.422 ms including 31.738 ms in Machine run and
zero in the separate halted wait. A second diagnostic counted WHP
calls around the same boundaries in [119353,119383). Of 801 such
intervals, 335 with more than 5 ms from fifth collection to next board
submission averaged 46.681 ms versus 27.461 for the other 466.

| Nested time per interval (ms) | Longer | Shorter |
| --- | ---: | ---: |
| Outside Machine run | 7.690 | 7.544 |
| In Machine run | 38.992 | 19.917 |
| Of run, inside WHP VP calls | 30.245 | 13.904 |
| Of VP calls, ending in cancellation | 25.123 | 9.041 |

The long fifth-to-next gap averaged 13.167 ms with 44.958 VP returns
including 12.504 cancellations spanning 9.151 ms. The short gap
averaged 0.600 ms. This measures elapsed intervals including execution,
not cancellation overhead. Zero HLT exits in either group. No basis
to shorten display deadlines or suppress timer interrupts. Separate
VP runtime, scheduler delay and guest work before changing policy.
Both diagnostic guests exited normally. No persistent driver change.

### S8 virtual processor runtime

Third diagnostic, Win7 SP1 Overlay, same selection and candidate.
QPC [119702,119732), WHP runtime and intercept deltas at flip, scan,
collection and board submission. Of 762 intervals, 372 longer gaps
averaged 13.007 ms with 10.075 ms in VP calls, 2.780 ms total VP
runtime including 1.088 ms hypervisor time, 10.441 internal HLT
intercepts. The 390 shorter gaps averaged 0.484 ms, 0.277 ms in VP
calls, 0.217 ms runtime and no HLT. The dominant canceled instruction
position in this gap recurred 3865 times. The elapsed less runtime
includes scheduling and waiting. Internal halts are visible even when
the application receives none. Do not charge that difference to CPU
execution, or assume all halted time is recoverable.

Observed successive draw lists of 703, 739, 635 and 767 packets at
119720.002 to 119720.008. Each adjacent pair exceeds the current
910-packet DMA capacity. Test negotiated two-list capacity without
changing individual draw storage, list length, order or packet format.

### S8 larger lists and posted draws

Win7 SP1 Overlay. Negotiated 64 KiB DMA, retaining the 32 KiB
individual draw budget and existing packet layout. Both WDK checks
passed. At 120029.590 the previous eight seconds contained 221 each
of 151, 205, 1758 and 1084 packet lists. 1171 GPU submissions, 222
flips. Motion 60 s at 60 samples/s, 27.45 changes/s, p50/95/99
33.342/67.052/99.792 ms. Process CPU 32.609 s.

A posted DMA formerly issued only its head before the previous ACK.
Continue into contained draws on identical targets when the same
source exclusion proves both destinations safe. Keep the exact
accepted count across ACK. Reject expansions until ownership changes.
At 120494.254 the previous eight seconds recorded 253 flips, 1265
GPU submissions and 124 inherited four-draw groups entirely issued
before ACK. 253 three-draw groups still split after draw two.
Motion 28.88 changes/s over 60 s, p50/95/99 33.264/66.637/99.949 ms,
39.219 CPU s. Diagnostic runs differ in tracing and host load.
Both exited normally. No release, 60 FPS or CPU improvement claim.

The BAR test now covers two large meshes and ordered completion.
First run failed at the old total of 16 after adding a second list.
Updated the three downstream expected serials by one. BAR rerun passed.

### S8 source exclusion

P5 de401c6db2. [120805,120850) Win7: all 1295 splits after item
two of three had an L8 source. A 2048 by 32 atlas at byte 3100672
was beyond the primary but excluded solely by format. Use the validated
storage footprint including pitch and final row or packed subresources.
Retain separate multi-sampler and depth visibility. GPU pixel regression
passed, including two padded rows adjacent to or crossing the target.

The first instrumented launch exited with code zero before measurement
after about 35 seconds. Cause unconfirmed. Keep early-exit.log. The
next Win7 Overlay reached DWM and completed motion. Eight seconds to
121148.948 recorded 311 flips, 311 groups of three entirely accepted,
1244 GPU submissions and 311 changes. Across 60 s the host saw 30.60
changes/s, p50/95/99 33.083/66.318/68.092 ms, 39.563 process CPU s.
For 1512 four-group intervals starting in [121141,121189), mean
31.62 ms includes 9.84 ms to first scan, 9.32 ms from scan to first
primary submission and 4.66 ms from third collection to fourth GPU
submission. Keep attribution distinct from DWM timing counters.

Vista SP2 Overlay with RunWDM and RunUMD 1.10, DWM enabled.
60 s at 60 samples/s recorded 27.92 changes/s, p50/95/99
33.449/51.004/68.709 ms, 45.078 process CPU s. No demonstrated
rate gain over S7. Eight seconds ending at 121623.174 recorded
238 flips, 1908 submissions and 952 linear stretches. Four adjacent
filtered rectangles in motion share a destination pitch of 1716
and a source pitch of 2656. Idle transitions instead interleave
draws with stretches to the same destination. Preserve those barriers.

### S8 filtered transfer lists

P6 7032536ec1. Driver pair 1.11, ABI 35 under draw revision 29.
Use single-packet homogeneous lists with the existing list envelope.
Older hosts retain individual filters. Stack output in a private target,
commit only the named rows in order, and split before source aliasing.
Both WDK checks passed including the two-filter runtime callback.
Hardware scanout passed gap preservation and read-after-write splitting.
BAR passed. Vista SP2 Overlay reported DWM enabled, both modules 1.11,
zero present USB serial functions, one historical entry, normal exit.

Eight seconds ending at 122231.840 saw 239 flips, 239 four-filter
lists and 1201 GPU submissions, about five per flip instead of eight.
60 s host observation gave 27.62 changes/s, p50/95/99
33.434/66.497/83.512 ms and 49.875 process CPU s. Tail and CPU were
worse. This reduced synchronization count, not proven end-to-end cost.
472 flip intervals with a scan and primary submission from 122225
through 122241 averaged 33.84 ms. 10.55 to scan, 5.89 to primary
submission and 17.40 to next flip. These are wall intervals.

The last two GPU submissions shared a destination offset in 1318/1318
five-submit Vista frames from 122226 over 45 s and 1435/1435 four-submit
Win7 frames from 121141 over 45 s. Median/p95 separation 2.656/8.876
and 1.851/17.666 ms respectively. This does not prove independence.
Retain allocation and draw visibility checks. Test negotiated longer
lists without changing the packet size, clock or legacy behavior.

### S8 packed list validation

Correction to P6 and P7 evidence. The original SCANOK invocation
exercised default scanout only. It omitted the gpu argument. P8
ran the actual GPU branch including the L8 and two-filter cases.
The new twelve-item test first failed because its expected blue
channel was zero despite the shader writing white through a blue
mask. Corrected to FF. The GPU branch passed with red and blue
written, original green retained, all twelve accepted and a single
completion. Default scanout and BAR passed separately. WDK C4018
on the negotiated bound was corrected with a UINT comparison.
Both Vista and Win7 WDK builds and checks passed.

Offer 128 KiB DMA with 64 and 32 KiB fallback, maintaining the
individual draw bound. Revision 30 and ABI 36 use the high halves
of the six existing length words for draws seven through twelve.
Only draw lists expand. Limit filters to six and keep prior drivers'
packet layout, execution order and independent visibility barriers.

Win7 SP1 Overlay 1.12 both modules, DWM on, 664 by 521. Eight
seconds ending 840.735 recorded 420 flips, 420 changes, 1260 GPU
submissions including 420 seven-draw lists of 2841 packets. The
individual lists of 1758 and 1084 packets now share one header and
one completion. Host 60 s recorded 50.13 changes/s, p50/95/99
16.847/34.209/50.445 ms, process CPU 30.547 s. Guest reported
4099 frames across the longer 4560-move interval. Normal exit.
No 60 FPS claim. Different host uptime between traces precludes isolating
all rate changes from external load.

In Win7 trace [823,878) with a scan and a primary submission,
2530 flip intervals below 25 ms averaged 17.25 ms (4.57 to scan,
5.71 to first primary, 6.97 to flip). The other 335 averaged 33.87
(6.75, 19.35, 7.77). This retrospective grouping does not impose a
runtime threshold. Trace the pre-submit gap before changing rendering.

Vista SP2 Overlay 1.12 both modules, DWM on, 664 by 521. Eight
seconds ending 1140.694 recorded 425 flips, 423 changes, 1279 GPU
submissions, 385 eleven-draw and 40 ten-draw groups. Host 60 s
47.88 changes/s, p50/95/99 17.028/33.518/49.717 ms, 42.984 CPU s.
Guest reported 4706 frames across 4560 moves, not a host frame rate.
Normal exit. No installation media changed. Both samples are development
measurements on one GPU, not release acceptance.

### S9 refresh attribution

Win7 SP1 Overlay, both 1.12 modules, composition on, isolated network,
664 by 521. Aligned host counter timestamps at scan, damage, paint,
GPU submission and collection with 60 s BitBlt samples. Paint completion
does not prove physical scanout. In the first capture (2051.044681)
the moving probe also had a console. There were 3600 virtual retraces,
3087 flips, 3074 changed scans, 3074 damaged and painted frames, 10097
GPU submissions and 10097 collections. Guest slot accounting implied
only about 60 s of performance counter progress in 76 s of motion.

The GUI probe (2467.9635034) recorded 4560 moves, 76000 ms on both
timeGetTime and GetTickCount, 61269 ms on QueryPerformanceCounter
and 61265 ms on DWM qpcVBlank. No backwards step. The 4540 refresh
increments and 4032 DWM frame increments are not distinct images.
Of 3600 virtual retraces, 2746 flips produced 2732 scan changes and
2732 completed paints. Host samples excluding initial content showed
45.52 changes/s, p50/95/99 16.988/48.677/66.424 ms, 34.234 process CPU s.
Of 3599 full intervals, 2732 changed, 14 flipped unchanged, 419 had
no observed primary or posted work since the last flip and 434 had
GPU submission without another flip. The latter includes guest and
completion work, not just GPU time. VP runtime averaged 2.195 ms in
the 419 vs 3.305 ms in changed intervals. Scan to damage, damage to
paint and paint p95 were 0.741, 0.297 and 0.391 ms. Normal X exit.

Diagnostic holding partition time across running budgets only (2874.945399)
recorded 3442 changed scans in 60 s, intervals 16.675/17.483/33.614 ms.
Of 3598 full intervals, 3441 changed, 3 flipped unchanged, 145 had
no submission and 9 already had GPU work without a flip. First primary
to flip p95 fell from 16.230 to 7.690 ms. External samples excluding
initial content gave 51.62 changes/s, 16.773/33.626/49.075 ms and
39.594 CPU s. Do not equate external sampling with retrace or panel
output. QPC and DWM reported 80807 and 80811 ms for 76000 guest ms,
4625 refresh increments. Boot calibration differed (1859921 vs
1914365 Hz). This isolates a partition pause effect but does not
establish clock agreement or 60 FPS. Normal X exit. Test real pauses
independently and keep per-budget suspension for existing callers.

Shared 6654549dd2 and RunOS 42904495c5. WHP Machine smoke passed
isolated and continuous budgets, pause/resume at CLI/HLT and NMI.
The RunOS driver gained two lines. Development link with timing probes,
Win7 1.12 Overlay (3379.2948348), DWM on. Of 3600 retraces, 3421
changed scans and 3421 completed paints. Excluding the first sample,
60 Hz capture saw 57.00 changes/s, intervals 16.675/22.260/34.118 ms.
Paint intervals were 16.687/21.256/33.801 ms. Process CPU 39.141 s.
Of the other 179 retraces, 174 lacked a new submission, four had
outstanding work before flip and one flipped unchanged. First primary
to flip p95 8.224 ms. 10272 submissions and collections. QPC span
80805 ms vs 76002 multimedia ms, frequency 1857792 Hz. This residual
needs calibration analysis. After pause/resume the Start menu opened
and X completed normally. No installed media writes or release claim.

Vista SP2 1.12 Overlay (3722.5768425), same diagnostic, sidebar active,
DWM on. Of 3599 full intervals, 2748 changed, 237 lacked a submission,
579 had submitted without flip and 35 flipped unchanged. All 2748
changes painted. First primary to flip p95 23.367 ms, scan to damage
0.855 ms, damage to paint 0.430 ms and paint 0.462 ms. 8373 GPU
submissions and collections. Host sample 45.80 changes/s, intervals
17.052/34.307/66.286 ms, process CPU 49.734 s. Below S8, with extra
instrumentation. 280601 PM timer exits vs 23 on Win7. QPC 3579545 Hz,
77694 ms vs multimedia 76001 ms. No present USB serial on either guest.
Normal X exit. Retain these traces for S10. Neither result qualifies
60 FPS or resolves clock drift. Joint qualification remains pending.

### S10 Vista composition

S9 Vista trace, 2775 complete three-group intervals. The 2015 below
25 ms averaged 16.861 ms. The other 760 averaged 33.906 ms. Of these,
494 crossed a retrace between second collection and third draw. Mean
completion ACK 0.285 ms into a 12.211 ms gap, including 7.020 ms in
long VP calls ending in cancellation. This is not GPU busy time.

Vista SP2 1.12 Overlay with disjoint-checked GPU timestamps on every
17th group. At 4229.1579651 the common eleven-draw lists (157 sampled)
averaged 5492303 source bytes by pitch times rows and 270501 readback
bytes. The third draw averaged 3499308 source bytes. The input working
set exceeded eight historical views. Retain up to 24 within the same
16 megapixel historical budget. Trim on exchanges too. Retain actual
byte comparison on reuse, including after DMA and CPU stores.
Hardware pixel regression cycled eleven other widths and verified
a changed second row on the original view. RunOS source +10 net,
test +16. No shared ABI change in S10.

At 4720.2664091 the same 60 s motion protocol had 182 such samples,
1811060 source bytes on average, zero third-draw uploads and 269538
readback bytes. External changes/s 47.15 to 55.85, p50/95/99
16.999/34.417/65.545 to 16.717/32.659/49.171 ms. CPU 47.484 to
48.922 s. Outstanding draw intervals without flip 475 to 10, but 228
still lacked a new submission and 9 flipped unchanged. 3353 scans
changed and painted. First primary to flip p95 7.539 ms. Remaining
timing and CPU gaps open. Diagnostic samples only, not release results.

Sidebar enabled at 4810.666356. Over 60 s the 45 flips gave 45
changed scans and 45 completed paints after log flush. CPU 4.797 s,
VP runtime 2.002 s, 182 GPU groups. This is not static idle. Normal X exit.

### S11 native desktop transfers

Vista SP2, S10 candidate with timestamps, 5150.4133658. Guest
EnumDisplaySettings verified 1920 by 1080 by 32, DWM on. All 3599
scan observations at 1920 by 1080. Host client 996 by 781 shows only
part of the desktop. 3230 changes, 3238 flips. Host sample 53.77
changes/s, p50/95/99 16.738/33.330/48.826 ms. CPU 54.813 s.
9729 submissions and collections with five second issues before
collection. Estimated 10.455 MB input by pitch and 0.541 MB target
seed from 572 sampled groups per average changed frame. Colour staging
0.635 MB per change from issued rectangles. Among 193 ten-draw lists,
189 sampled one 7513284-byte source upload. Normal exit. These figures
are logical transfer sizes, not physical memory bandwidth.

S11 restricted uploads trim identical leading and trailing rows after
checking actual guest memory. Full transfer on first use or padded
layouts, preserve mip generation. GPU regression passed including
a second-row mutation. Win7 SP1 1.12 Overlay, DWM on, 5511.3807857.
All 3600 scans native 1920 by 1080 by 32. 3298 changed, 3297 paints,
paint p50/95/99 16.745/33.135/35.174 ms. External visible region
47.35 changes/s, intervals 17.004/34.111/50.181 ms. Of the screenshot
start intervals 579 contained two paints. CPU 48.672 s. 9912 groups,
depth one despite 5340 posted events, estimated 3.328 MB upload,
1.667 MB seed, 1.665 MB logical readback per scan change. No claim
of physical panel FPS. Reverted to 1024 by 768 in Overlay. At
5613.9188949 the stationary desktop had 12 GPU submissions, two changed
scans and damage signals but no observed client paints or visible changes
in 60 s. The visible region was smaller than the guest. CPU 4.297 s,
1.792 s VP runtime. Normal exit.

Vista SP2 row updates at 5898.952336, DWM on. All 3600 scans at
1920 by 1080, 3346 changed scans, 3345 paints, 10098 groups and
collections, max two outstanding. 594 sampled groups imply 4.542 MB
source and 0.537 MB seed per change, 0.635 MB staging. Ten-draw group
mean input fell from 7.670 to 1.838 MB. External 55.73 changes/s,
16.696/32.855/34.704 ms, CPU 48.547 s. Of 254 unchanged intervals,
221 lacked new work, 17 had a draw issued without flip, one had
submission before issue and 15 flipped unchanged. First primary to
flip p95 9.505 ms. Normal exit. Keep row restriction (+15 net RunOS
lines). Both guests used the existing 996 by 781 client, so host
captures do not certify every off-window pixel. No direct scanout
bypass: guest RAM remains visible. Do not widen queues on the basis
of posting alone. Timing samples do not isolate shader execution
from adjacent queued copies and submission gaps.

### S12 stationary desktop

Reused S11 Win7 at 5613.9188949 and S10 Vista at 4810.6663560.
Each QPC window spans 60 seconds. VP counter endpoints span 59.984 s.
No baseline rerun, code or binary change.

| Observation | Win7 SP1 1024 by 768 | Vista SP2 664 by 521 |
| --- | ---: | ---: |
| Process CPU seconds | 4.297 | 4.797 |
| Machine thread kernel plus user seconds | 0.531 + 3.188 | 0.984 + 3.422 |
| VP wall / runtime / hypervisor subset seconds | 57.032 / 1.792 / 0.854 | 57.071 / 2.002 / 1.172 |
| Cancelled calls / wall seconds ending in cancellation | 12511 / 56.063 | 12497 / 54.836 |
| HLT intercepts / PM reads | 7168 / 25 | 7322 / 67774 |
| GPU groups issued / collected / flips | 12 / 12 / 2 | 182 / 182 / 45 |
| Unchanged scans / aggregate wall seconds | 3596 / 0.721 | 3555 / 0.337 |
| Unchanged scan p50/95/99 ms | 0.191/0.256/0.373 | 0.087/0.134/0.258 |
| Changed scans / host paints | 2 / 0 | 45 / 45 |

VP call time includes waits. Cancellation counts mix device deadlines,
GPU wakes and other yields. They do not identify the wake source.
Process CPU outside the Machine thread was approximately 0.58 and
0.39 seconds. These counters overlap with VP and scan time. No active
GPU completion loop is needed between draws. Even eliminating all
unchanged scans would save at most 1.21 and 0.57 percent of one core
in scan wall time. Keeping those checks protects direct CPU and DMA
writes, including writes without any display command. A narrower
dirty-page proof must cover both producers. Do not extend hardware
deadlines or suppress Vista sidebar paints. The old 40.016 CPU seconds
did not recur here. Different startup activity and viewport prevent
attributing the full difference to a code change. Retain final idle
and wake-source checks for the published version.

### S13 monitor mode reuse

Win7 Overlay keys13w with 1.12. Viewport ACK usually arrived within
3 to 7 ms of the host window request. In 19 of 20 trials the first
observed DMA list arrived at 325 to 347 ms. Every change reported a
monitor disconnect and reconnect. The monitor callback already offers
the active and requested modes together. In 1.13 reuse that pair
after successful enumeration, invalidate on a miss or restart of the
adapter and use the normal notification worker. A new size retains the
full enumeration path. No host or NT5 interface change. Both WDK
builds and allocation, mode, runtime checks passed. Transfer compiled.

20 X keys and 20 alternating maximize/restore requests per Overlay.
Key marker and four corner colors observed via window DC. QPC start
before posting input or requesting the window action. First new scan
does not imply desktop readiness. Nearest rank, milliseconds.

| Probe | Key p50/95/max | New size scan p50/95 | Four marks p50/95/max | First maximize |
| --- | ---: | ---: | ---: | ---: |
| Win7 keys13w | 29.385/34.188/43.950 | 401/427 | 668.656/754.416/849.338 | 849.338 |
| Win7 pair13w | 29.009/30.957/38.460 | 52/82 | 250.589/373.575/880.754 | 880.754 |
| Vista pair13v | 29.183/30.485/31.287 | 63/451 | 436.037/974.514/1070.786 | 813.790 |

Both 1.13 modules and DWM on, USB serial absent, normal X exits.
Win7 p95 fell 50.5 percent. Initial enumeration remains slow.
Vista first four scans took 359 to 569 ms, subsequent scans 34 to
93 ms. First flip at or after new geometry p95 253 ms Win7 and
662 ms Vista. Retain both missed budgets. In the Vista capture the
logical 664 by 521 frame ended before nonblack pixels through column
671 in the 996 by 781 capture. Reconcile DPI and window DC bounds
with actual visible pixels before accepting clean borders. Keep traces
and screenshots in the T44 archive through S17. No release credit.

### S14 Host-aligned clocks

Diagnostic build. Sample the virtual TSC with WHP every 15 scans,
bracket the read with host QPC and record host TSC. Associate each
guest sample with the adjacent readings by interpolation within this
boot. Machine values here refer to heartbeat targets, not proof of
IRQ delivery. Six observations in the motion workload, no rate edits.

Win7 SP1 align14w, 1.13 DWM enabled. The host times from guest TSC
were 7607.980631, 7623.179900, 7638.376167, 7653.562963, 7668.776083,
7683.965551 seconds. From first to last, host 75.984919 s and heartbeat
75.984919 s. Guest multimedia 74.958, GetTickCount 74.969, QPC
76.030027 and DWM vblank 76.045710 s. The raw QPC readings match
TSC shifted right by ten at all six samples. Reported QPF 1948271 Hz
vs roughly 1949428 Hz from host time. The difference here is 45 ms,
while multimedia lost 1027 ms. Calibration varied across boots.
The old S9 QPF of 1857792 Hz would yield a much larger discrepancy
at this TSC rate, but S9 had no matched TSC measurement. During the
60 s host sample 3451 changes, p50/95/99 16.694/18.477/33.954 ms,
43.141 process CPU seconds. No correction inferred from FPS.

Vista SP2 align14v, both 1.13 modules, DWM on. Host interpolation
7957.941413, 7973.285453, 7988.670043, 8004.002515, 8019.342561,
8034.692267 s. Host 76.750854 s, heartbeat target 76.750848 s,
3,579,545 Hz QPC 76.750617 s, DWM 76.767202 s, multimedia 74.963 s,
GetTickCount 74.953 s. The multimedia shortfall was 1.788 seconds
despite close agreement of PM-based QPC and host. Capture observed
3359 changed samples after initial content, intervals 16.704/32.758/
34.553 ms and CPU 39.031 s. Both VMs exited normally through X.
Clock samples, timing logs and screenshots retained for attribution.

Vista host capture check. The target was DPI unaware with a reported
96 DPI. A DC reader in that same context measured 664 by 521, while
the system-aware reader requested 996 by 781 from the same window.
Out-of-bounds capture data cannot establish stale visible pixels.
Use matched DC coordinates and separately qualify physical visibility.
The host reports only one connected display adapter, Radeon 890M.

Vista irq14v, separate diagnostic recording interrupt requests and
timer callbacks. BIOS PIT command 34h with divisor 65536, no observed
motion-period PIT programming. Vector D1 requests follow the RTC
cadence, 3835 in 60 s idle versus 3840 nominal at 64 Hz. In motion
8475.950044 to 8553.476856 host seconds, QPC 77.526505 s, multimedia
74.986 s. D1 requests per successive guest sample interval were
15361, 15371, 15384, 15389 and 15385. At 1024 Hz their sum of
76890 accounts for 75.088 s. Request deficit 2.439 s, remaining
0.102 s between requests and observed tick progress. This is a
rate-based attribution, not an interrupt acknowledgement trace.
D1 gaps p50/95/99 0.996/2.163/2.783 ms. All 1761 subsampled PM exits
in this span had the same instruction pointer, not necessarily the
same caller. 32017 Machine timer wakes, 12881 render wakes and
586 WHP deadline callbacks. Idle CPU 4.125 s, 47 flips, 10087 timer,
181 render and 2672 WHP deadline callbacks. These sources overlap.

Two isolated Vista candidates discarded, same 1.13 Overlay. limit14v
restricted the VP contribution to remaining slice time and relied on
later owner settlement. Multimedia 74.964 vs host 76.050 s. Only 3167
changed samples after initial content, p95/99 33.433/50.655 ms, CPU
38.188 s. Worse tails and no proof of preserving every deadline.
age14v instead subtracted service age before arming the next wait.
Of the intervals exceeding 100 us in the 60 s motion window, 9984
were already due. Immediate short waits correlated with 34436 Machine
timer wakes, 49 CPU s and 3264 changed samples, p95/99 33.100/34.754 ms.
Multimedia 74.955 vs host 78.130 s. Neither experiment entered the
production tree. Both exited normally. Probe overhead and host load
prevent interpreting the differences as isolated optimization gains.

Vista rtc14v, 1.13 Overlay, host 9641.929289 to 9701.929289 s.
Counting RTC divider edges and the periodic latch before each advance
gave 61440 edges at 1024 Hz and 60315 D1 requests. All 1125 excess
edges met an already set periodic flag, equivalent to 1.099 s at this
rate. Of these, 827 occurred on Machine deadline settlement and 298 on
VP service publication. 187 of the latter had no intervening D1 request.
The chip has one flag until register C is read. Replaying those edges
as queued interrupts would change device semantics. The window was
minimized near the end, excluding this trace from visible rate evidence.

Of 827 owner overlaps, 625 followed a D1 request by less than 100 us
and 201 more by less than 500 us. A scratch-only scheduling candidate
pf14v omitted the next periodic deadline while PF remained set, keeping
the divider active. This failed badly. In 60 s from 10186.203138 s,
61440 edges yielded only 21867 D1 requests. 37728 edges fell in VP
publication calls that began with PF already set, 1845 in settlement
with PF set. D1 spacing p95/99 reached 10.183/10.699 ms. The longer VP
wait after removing the deadline hurt acknowledgement and guest time
progress. External changes fell to 20.95/s with p95/99 67.251/81.897 ms,
CPU 16.484 s. Discarded. Retain the real periodic deadline.
Across 74.950 multimedia seconds the host advanced 213.687517 s and
PM QPC 213.687449 s. The heartbeat target advanced 213.687518 s.
Normal X exit. This separates guest tick loss from QPC oscillator error.

Vista ack14v restored the original scheduler and sampled VP returns
between D1 requests and register C reads. At 64 Hz from 10500 to 10520
host seconds all 1280 edges were acknowledged. Median/p99 request to
read 92.7/250.5 us. At 1024 Hz from 10675.491286 s, 61440 edges,
59068 requests, 59068 reads with PF, latency 78.9/324.2 us. Of 2372
overlaps, 1736 occurred during owner settlement, 636 on VP publication.
1695 of 1736 owner overlaps followed port 70h access without a C read
yet. At 10676.0287185 D1 was requested, VP returned at 70h at
10676.0287811, settlement advanced the next period at 10676.0288074,
C returned C0h at 10676.0288603. A single native return need not
finish the acknowledgement. The 60 s sample produced 54 changes/s,
p95/99 33.356/35.152 ms and 45.328 process CPU seconds. Guest sample
span 74.985 multimedia seconds versus host 77.906579 and QPC 77.906920.
These instrumented samples establish ordering, not release performance.

grace14v limited an already overdue successor to one extra VP turn
before forced settlement, leaving the periodic deadline active. From
11017.469084 s it saw 61440 edges, 60184 requests, 1256 overlaps.
Request to C median/p99 74.4/252.9 us. Host 76.605930, QPC 76.605560
and multimedia 74.942 s. This still lost more than a second and
delivered 3166 changed scans in 60 s (p95/99 33.424/49.932 ms),
2570 sampled changes and CPU 45.109 s. Rejected the extra turn.
The I/O APIC pin trace on the next original-scheduler Overlay boot
confirmed pin 14 to vector 61h and pin 8 to D1h. 8286 of 9969 vector
61h requests in grace14v were in the first ten seconds, but the slowest
two five-second scan intervals were at seconds 15 to 25. IDE activity
is a confounder. No evidence it explains those intervals. Both exited
normally via X.

Vista budget14v diagnostic. Keep the original wait timer, give the
running VP the remaining virtual device budget when the device sets
that timer. Host 75.864967 s, heartbeat target 75.864965 s, multimedia
74.969 s. In 60 s from 11492.512094 the trace had 60778 requests,
60778 C reads and 662 coalesced periods. This includes an already set
flag at the window boundary. The owner overlap class after port 70h
without intervening wake fell from 1344 to 20. Another 361 followed
GPU wake after that port. CPU 48.188 s. 3164 changed scans with
p95/99 33.419/50.086 ms, 3108 changes sampled at the host. Successive
ten-second IDE counts 9213/1256/138/139/137/337 and changed scans
522/511/450/554/574/553. The improvement in tick delivery does not
establish a frame or CPU improvement. Normal X exit.

Machine candidate reuses the existing observation, rounds to us and
keeps the existing 4 ms cap. DMA write, earlier frame wake, timerless
and no-device budgets covered. Local Windows incremental compile,
scanout, GPU and control tests passed. Candidate under review for
both guests in S15/S16. No release claim. Keep the timer wake cost,
remaining overlaps, calibration and pause evidence open.

### S15 Frame deadlines

Win7 SP1 frame15w, 1.13 pair, 664 by 521, DWM enabled, S14 P4
development candidate. Capture guest TSC around SetWindowPos and after
DwmGetCompositionTimingInfo. Record counters in guest RAM. Only after
motion, export the trace as redundant byte and nibble pixels. In the
same DPI context the captured surface was 664 by 521. The cursor
overlapped the export. Exclude the rectangle x 288 through 383 and y
202 through 234 relative to the export. All remaining pixel channels
agreed. 33 gaps affect 165 scan intervals, including eight unchanged.
Host events are independent of that export.

Host start 12146.993776 s, 3600 scan intervals. 3411 flips and 3411
changed scans, 3410 external changes, scan p50/95/99 16.687/32.833/
33.610 ms, process CPU 34.859 s. 10239 GPU submissions and collections.
591 overlapping RTC periods. All 4560 motion requests took 76.004 s
multimedia and 76.740 s host. QPF 1889501. DWM refresh count increased
3598 between first and last readable move in the host window. Frame
counter advanced equally, displayed field stayed zero. Move cost
p50/95/99 0.633/3.949/7.780 ms, timing query and sampling overhead
28/109/334 us. No timing API failure.

Of 189 unchanged intervals 174 had no new submit, 15 had submit and
no flip. Across fully observed intervals 159 had no completed move
and 120 had two or more. Matching each unchanged scan to the current
interval gave 16 without a move. Matching to the preceding interval
gave 85 without, 98 with one, one with multiple and five unknown.
Two, three and four intervals earlier gave 39, 26 and 32 without a
move. This measures phase association, not definitive DWM causality.
Normal X shutdown. The installed disk remains unmodified.

Vista SP2 frame15v, same pair, budget, motion and capture size. Move
the cursor outside the export after measurement. All 4560 records
validated, no DWM timing errors. Host 76.751911 s and multimedia
76.000 s. During 60 s from 12600.499148, 3573 moves, 3600 scans,
3374 flips, 3371 changed scans and 3370 external changes. Scan gaps
p50/95/99 16.680/33.052/33.779 ms. CPU 41.406 s. 10143 GPU submissions
and collections, 468 periodic overlaps. Of 229 unchanged intervals,
219 had no new submission or flip, seven had submission without flip
and three had a flip. 231 intervals had no completed move, 158 had
multiple. Of the 229, 42 had no move in that interval, 143 had none
one interval earlier, 68 two earlier. Move p50/95/99 0.759/3.346/11.329
ms. Sampling cost 85/497/5540 us includes scheduling and is material.

Longest scan gap 216.908 ms from 12636.353631. Previous query ended
12636.329674, next move began 12636.539230. Twelve unchanged scans
with no new GPU work. In the first 183.198 ms between runtime samples,
zero HLT, 11657 native PM reads among 12099 I/O instructions, 77.206
ms VP runtime including 47.550 ms hypervisor, 45.454 ms I/O intercept
time. Counters overlap. No evidence of a blocked GPU queue. The common
sampled read site 8162cda0 does not identify the caller. Do not infer
the RTM boot caller from this SP2 motion trace.

Follow-on idle interval 12707.751423 to 12767.751423, sidebar and
update notification visible. 44 changed scans, 44 flips, 174 GPU
submissions and collections, 3840 RTC requests and acknowledgements,
5.188 CPU seconds. Inside 59.983 s of counter coverage, 2.030 s VP
runtime, 12365 cancellations, 68275 PM reads. No confirmed pause
transition from the keyboard probe. Normal X exit. Keep S14 clock
and S15 full visibility and long-tail gates open.

### S16 Idle wake cost

Win7 SP1 idle16w, 1.13 Overlay, S14 budget plus stale budget invalidation
after host input. In the 60 s beginning 13293.975783 s, 3600 scans,
one flip, one changed scan, six GPU groups, 3840 RTC cycles acknowledged
without overlap. Process CPU 4.234 s, about 7.06% of one core. Machine
thread kernel/user 1.516/2.313 s over 59.983 s. VP wall 57.149 s,
runtime 1.454 s including 0.826 s hypervisor. 12674 cancellations,
7262 HLT intercepts and 24 PM reads. No inference of GPU utilization
from wall time. Normal X exit.

12171 VP slices. Classify the interval starting after a group of
observed callbacks until the next group. In 11595 complete intervals,
3561 had an earlier display or other shortened wait, 4989 an ordinary
device wait, 896 an overdue successor and 2149 the 10 ms bound with a
later device deadline. Of these respectively 203, 1264, 780 and 2010
had no observed interrupt request, scan or GPU collection. Internal
device transitions are still possible. Machine timer and WHP deadline
can coincide, and an early return can precede the requested delay.
No one-to-one attribution of CPU cost per callback.

Rejected slot16w diagnostic, starting 13588.843637 s. Extending
the scanout wake to the next known event past 10 ms gave 11358
cancellations but 5.438 CPU seconds. Same 3600 scans, one change,
six GPU groups and 3840 RTC acknowledgements. IDE IRQ counts differed
(404 and 1753). Restricting each trace to seconds without IDE IRQs
(43 and 38 seconds) gives 209.28 and 186.92 cancellations/s, 19.95
and 19.72 ms VP runtime/s, 54.14 and 67.02 ms Machine CPU/s and
59.23 and 72.37 ms process CPU/s. No demonstrated CPU gain. Normal
X exit. Keep the original wake bound.

Vista SP2 idle15v Machine kernel/user 1.453/3.141 s. Of 2.030 s VP
runtime, 1.143 s was hypervisor time. 7280 HLT, 79056 I/O intercepts
taking 443 ms combined, including PM reads. Machine timer callbacks
10118, GPU 174, WHP deadlines 2613 with overlap. Gross process CPU per
cancellation 334 us Win7 and 420 us Vista includes unrelated work.
PM caller and isolated cost remain open. No evidence that removing
scan visibility checks or delaying deadlines is safe.

Invalidate the settled device execution budget on input because the
board may schedule an earlier deadline. Functional Machine control
and isolated busy/halted pause and resume qualification passed.
No claimed CPU reduction from this correctness fix.

### S17 Joint release qualification

P1 a47b6066be. Windows build run-70054930-c4e5-416f-b40d-d9c141628ef0
477.925 s including 464.340 s build. Tool selected all owners from
9cc2794484 due to missing or changed pending output proof. 146 C
object and 432 executable link actions in the log. Publication
run-91a90dd8-2dd6-4f5f-a368-9f317a80127c took 9.798 s. Full test
run-669fc860-b3de-4d44-a255-7461c52d56c1 took 217.491 s including
203.969 s tests. 1430 unit, 38 checks and 22 RunOS integrations.
Other integrations excluded by packet. No verifier history reused.
705.214 s across the three staged entries. P2 f3b167ddbb NXVM 13,
P3 ea753a5f23 MyNES two, P4 dc41bb2801 MyRaidenII two, P5 c20d2571d6
RunOS preview. All 18 files matched the receipt. RunOS SHA256
9aa3a7a53ae344f975abc8f75d50213832ef96f7d454374ec6a867eab6f46f07.

Serial installed disk Overlay, isolated network, 664 by 521 guest,
996 by 781 physical window DC. Same released host throughout.
Both modules checked in guest, DWM on, USB serial absent. Normal
X exit. Pixel changes exclude the initial observation. Each interval
is 60 host seconds. The Vista sidebar and notification pixels count.
The first two rows use 1.13. The third is affected-path follow-up
after the independent driver change. No claims of exact DWM FPS.

| Guest | Samples | Changes/s | Gap p50/p95/p99/max ms | Motion CPU s | Idle changes / CPU s |
| --- | ---: | ---: | --- | ---: | --- |
| Win7 SP1 release17w | 3600 | 57.20 | 16.700/19.083/34.047/67.784 | 32.219 | 2 / 3.891 |
| Vista SP2 release17v | 3599 | 56.07 | 16.711/32.529/34.426/232.879 | 39.984 | 43 / 6.750 |
| Vista SP2 fix17v | 3599 | 56.73 | 16.695/31.674/34.161/74.798 | 33.484 | 13 / 6.484 |

4560 move records each, no DWM query failures. Discarded one early
Vista export capture before the data page appeared. All three final
exports had zero channel disagreements. Across the first and last
requests the observed refresh counts advanced 4607/4601/4592. QPC
79.501/76.577/76.411 s against estimated TSC elapsed 76.668/76.577/
76.411 s using the S15 rate. Win7 QPF 1879960. Vista release17v
move 2342 followed a 221.033 ms gap before SetWindowPos, then 2.998
ms inside it. No matching release host timestamp for exact attribution.

Reanalysis of S15 aligned captures. Six successive ten-second windows
on frame15w give 1949426 to 1949429 QPC counts per host second vs
reported 1889501. First to last valid move within the host window
59.973 s host, 61.875 s QPC and 3598 DWM refresh increments. Vista
59.993 s host, 59.992 s QPC and 3605 refresh increments. The final
75 seconds of frame15w, align14w, idle16w and slot16w each show both
host and guest TSC divided by 1024 within 1 Hz of 1949428. Evidence
of a boot-dependent frequency mismatch, not a proven calibration
mechanism or a lost-frame count.

P6 e647dfdef9. Win7 input and full redraw p95 30.615 and 273.570 ms,
20 each. First maximize 669.490 ms. Vista input 30.427 ms, then
restore 12 of 20 timed out after four seconds with one of four
markers. Windows still reported 1280 by 649 and accepted input.
Repeating the pair failed. With the listener stopped the driver
stored 02090298 hex, the correct 664 by 521. Restarting RunGuest
alone did not recover. Changing to an uncached 700 by 521 restored
adaptation including the return to 664 by 521. The failed API result
was not captured. Only Win7 can force enumeration via SetDisplayConfig.
Keep the cached pair on Win7 and refresh the monitor on Vista.

Both WDK 1.14 builds passed allocation, mode and runtime tests.
Transfer compiled. These are separate add-on builds after the host
qualification. Vista 20 of 20 redraws passed, p95 699.110 ms, worst
756.300 ms, restore 12 took 662.417 ms. Input before that series
p95 79.388 ms, after motion and idle 31.918 ms. Preserve both results.
No causal assignment to enumeration. No direct disk writes. Win7
1.14 guest deployment and paired release qualification still pending.

Review against S7 through P6. RunOS production +284/-78 and tests
+185/-14. Shared Core Base and WHP +32/-6 including manifests.
No timer compensation or speculative wake suppression. Ownership
stays with the session clock, board and driver respectively. Reuse
the existing notification and ordered completion paths. Keep mode
selection local to the driver build. No additional worker or runtime
policy. Review the invalidation and failure paths alongside measured
CPU and latency. Mode and pixel tests cover distinct contracts.
Windows integration and actual workloads remain separate.

Open. Neither guest holds 60 distinct updates/s. Input, resize and
idle budgets missed. Keep calibration, Vista PM callers and long
gaps, idle CPU variance, complete native 1080p visibility, second
hardware GPU, RTM distinction, recovery and final installation open.
Keep compressed S17 samples and failure image in the T44 archive
under RunOS ownership until the corresponding investigations close.

## S18 VP scheduling and clock calibration

P1 7a04479235, Shared P2 9c906ae77a, RunOS P3 e7b6cf9782.
Host service formerly caught up wall time only at a whole device
deadline. PM reads saw a staircase during boot, including 3.4272 ms
in 31.5 us host time. The observed early 125.073 ms PM interval took
125.613 ms. Using that ratio predicted QPF 1957835 vs 1958251 reported.
This identifies a calibration input error, without assuming exact HAL
endpoints. Settle partial elapsed time up to the existing deadline.
No change to oscillator rates, pause or Soft execution. The last
Win7 SP1 boot measured 125.072 ms PM in 124.974 ms host, predicted
1947901 vs QPF 1948388. Relative to 1949428 observed ticks/s, error
fell from S15 3.17% to 0.053% here. Repeatability remains open.

Development Overlay, WDDM 1.14, 664x521, 60 s window DC samples.
No DWM errors over 4560 moves. Each row lists changed samples/s,
p50/p95/p99/max ms, counts over 33.3/50 ms and process CPU seconds.

- Win7 55.92, 16.524/31.258/34.426/62.378, 88/6, 32.609.
- Vista SP2 56.48, 16.683/32.365/34.157/216.782, 101/5, 44.406.

Guest QPC/TSC estimate/multimedia durations in seconds were
76.700/76.659/76.002 and 76.495/76.495/76.005. Instrumented rates
below S17 57.20/56.73 do not establish a pacing benefit.
Vista move 2142 had a 210.364 ms gap including 210.304 in Sleep
calls, then 4.081 in SetWindowPos. Within 204.545 ms, VP residence
153.537, runtime 89.136 including hypervisor 50.971, zero halts,
13178 I/O. Other work continued. Port capture filled before motion.
Move 2951 instead overlapped 54.343 ms VP residence with just 1.055
runtime. Six long gaps before moves, 23 long calls. Keep both open.

CONTROL_OK and Soft scheduler passed. Across 21 busy/halt pairs
pause p95 16.103/16.562, resume 16.063/16.116 and stop 15.890/16.210
ms. One bounded helper preserves the prior deadline path. No policy
in Soft, extra thread or busy loop. Partial and duplicate target
tests plus rejection outside host service. RunOS production and test
combined +10/-4 lines. Keep Z scratch under RunOS until S22 for
correlation, then archive compact evidence and clean. Joint gate open.

## S19 Physical display and pacing

P1 2190b71a4b, P2 db647039f5. Windows reported 1280x720 to an
unaware client at 144 DPI. Select per-monitor v2 before the first
window (+2 Product lines). Keep user settings, 1:1 clipping and
fullscreen policy. Synthetic posted keys did not set the Windows
modifier state. Closed that preparation Overlay normally and used
the stock initial fullscreen option in the test directory only.

Development WDDM 1.14 Overlay with composition, both displays 1920x1080
throughout all 3600 scan samples per guest. Instrumented submissions,
flip, scan result, damage and application paint completion. Times in ms,
60 seconds, no hardware panel timestamp. Tails below are p95/p99/max.

| Guest | Submits | Flips | Changed scans and paints | Paint interval | Window DC changes/s | CPU s |
| --- | ---: | ---: | ---: | --- | ---: | ---: |
| Win7 SP1 | 19881 | 3341 | 3335 | 33.098/34.178/66.950 | 55.47 | 52.344 |
| Vista SP2 | 16464 | 3324 | 3319 | 33.054/34.331/266.671 | 50.43 | 52.328 |

Between consecutive scans including the preceding boundary, unchanged
cycles split into no new submit or flip, submit without flip and flip
without change. Win7 238/21/6, Vista 244/32/5. Vista motion rectangle
3023 changes vs 3026 whole client in 3595 samples. Scan result to
paint completion p95 3.521/3.362. Drawing alone cannot explain the
long gaps. First observed submission to flip p95 10.533/10.252,
flip to changed scan p95 8.782/9.199. Motion and CPU include probes.
They do not establish the release rate or physical presentation.

All 4560 guest movements recorded on each disk with no DWM query
errors. Win7 QPF 1947187 implies about 0.115% vs the previously
observed 1949428. Keep the 0.1% gate open. Of 8 Win7 and 38 Vista
move completion gaps above 33.333 ms, 7/8 and 8/38 were dominated
by cumulative Sleep calls. Vista had 27 dominated by SetWindowPos
(p95 9.667, max 79.239). Before move 1825, only 14.783 of 253.738
ms was in Sleep. During the matching 15 unchanged cycles each VSync
was acknowledged within 0.30 ms. No new flip. DWM reported the same
refresh for seven moves then jumped 16. This rules out total VP
starvation for that interval. Message dispatch and thread scheduling
remain unresolved. Both guests shut down normally. Retain the
native19 samples with S18 traces for joint review.

## S20 Visible input and full redraw

P1 5965a69e39, P2 1b4515e661. Physical 1080p development Overlays.
120 posted key pairs per guest with phase-varying delays. Detect
the expected alternating pixel in the client DC. No claim about
physical keyboard or panel delay. Medians from injection in ms.

| Guest | Machine | First submit | Flip | Paint | Pixel p50/p95/p99/max |
| --- | ---: | ---: | ---: | ---: | --- |
| Vista before P2 | 0.28 | 44.02 | 45.91 | 62.79 | 64.04/73.10/101.32/113.80 |
| Win7 P2 | 0.32 | 45.29 | 46.46 | 63.55 | 65.07/73.93/82.45/103.27 |

All changes observed. Vista had 753 extra scans between vertical
edges, 389 ms combined with no changes. Keep the input wake but
defer scanning to the already scheduled retrace for VSync clients.
Still check direct writes each cycle. Other clients retain early
samples. Win7 recorded zero intermediate scans, 120 40x40 reads
(0.73 MiB). RunOS +9/-3 production and +9/-2 test, scanout passed.
No latency claim across guests. Investigate before first submission.

The new phase probe linked as a console application, unintentionally
adding a second Glass window behind the moving one. Keep as overlap
evidence only. Win7/Vista paint counts 1693/1744 per 60 s, submission
to flip p50 19.234/15.775 ms, p95 28.063/21.700. Neither guest held
60. First 400 slow detail slots exhausted before the end. Win7 11247
color regions, zero matching tight source and destination pitches.
A bulk contiguous copy would not help these regions. With the original
GUI probe in that same boot, Win7 delivered 3162 paints, 8.759/16.744
ms submission to flip. The frequent 480x490 region occurred twice
per flip with overlap and about once without. Do not infer identical
composition workloads. Keep resize, phase attribution and idle open.

## S21 Idle tracking and remaining work

Continue the S18 scratch lease through S27 for driver, probe and
trace reuse. No extra release. Shared 442120f69b and RunOS 03b8443c51
track opted-in writable display overlays only. WHP consumes the dirty
bitmap. Its final partial word could retain an unwritten high DWORD
(executor smoke line 470). Initialize and mask before testing bits.
Seven targeted checks passed after correction. Keep a full comparison
on the first sample, changed mapping, aliases, query failure, host
writes, nonidentity gamma and banks. The single owner finishes GPU and
DMA writes before notification. No additional worker or timer.
This relies on one private VRAM allocation without host synonyms.
RunOS +61/-5 and Shared +206/-49 including tests. Core mapping update
complexity rose by one predicate to 31. Keep lifecycle and bitmap
consumption separate. No KVM changes.

Development Overlay, hardware Glass 1.14, full native 1920x1080.
Each row covers 60 s. CPU seconds for process and owner overlap.
VP residence includes wait. Hypervisor time is part of VP runtime.
VP counters use the nearest samples inside the observation.

| Sample | Process / owner CPU s | VP residence / runtime / hypervisor s | HLT / IO / PM reads / cancellations | Unchanged / skipped | Unchanged wall s |
| --- | --- | --- | --- | --- | --- |
| idle21w Win7 | 5.906 / 5.203 | 55.671 / 2.370 / 1.016 | 7001 / 26657 / 21 / 11852 | 3599 / 0 | 2.084 |
| idle21v Vista SP2 | 17.297 / 16.750 | 51.089 / 7.798 / 3.442 | 6890 / 488872 / 199847 / 10677 | 3594 / 0 | 1.965 |
| tracked21v Vista SP2 | 15.063 / 14.391 | 52.470 / 7.340 / 3.491 | 6733 / 484010 / 191986 / 10541 | 3593 / 3583 | 0.539 |
| tracked21w Win7 | 4.797 / 4.047 | 57.116 / 2.255 / 0.963 | 7161 / 25193 / 21 / 11953 | 3599 / 3598 | 0.588 |

Win7 3600 vertical ACKs, one paint, 7.99 percent of one core.
Vista six paints, 25.10 percent. Both miss 2 percent. Unchanged
wall fell 71.8 and 72.6 percent respectively. Guest activity varies.
Vista had 388k intercepts in the middle 20 seconds of idle21v.
Do not attribute total process differences to the scan change.
Vista k21v, 120 visible responses, p50/95/99/max 60.48/73.22/73.77/
74.22 ms. First submission median 40.94 ms. Input remains open.

GUI probe without the unintended console, 4560 movements per guest,
composition enabled throughout. Central 60 s Win7 3334 paints and
3332 visible changes, Vista 3318 and 3246. Visible p95/99/max ms
33.138/34.397/51.053 and 33.148/34.626/115.775. Win7 QPF 1947519,
QPC/TSC elapsed 76.7314/76.6563 s. Vista 76.93174/76.93130.
Keep 137 and 291 move gaps above 25 ms including a Win7 DWM query
interval of 52.644 ms and Vista SetWindowPos of 76.04 ms with
about 0.4 ms of thread cycles. No causal scheduling claim.

## S22 Ownership and overlap

Win7 SP1 1.14 development Overlay pair22w, native 1920x1080 at
host 144 DPI, two explicit overlapping windows. Composition enabled,
4560 moves in 76 s, no DWM query failure. Central 60 s, 3600 scans,
1793 NEXT_SCANOUT requests, 1749 paints (29.15/s), 45.781 process
CPU seconds. Paint gap p50/95/99/max 33.350/50.602/66.629/84.844 ms.
Submit to flip request 20.271/25.582/29.318/36.677 ms. Verbose trace
overhead included. 18914 board submissions, 11908 color regions,
59664 input bindings (ARGB and L8), 8781 uploads. Source updates
8410423680 bytes, destination seeds 5958555456, logical color
readback 6487601456. Counts describe commands, not bus traffic.
1055 complete groups with five reads, 737 with nine. Five-read
example alternates a primary subrectangle with the same 480x490
target twice. Each following primary pass samples that target.
The other source is a distinct 1920x490 view. The address recurs
8324 times within flip groups. Recurrence cannot prove allocation
identity, content lifetime or whether a blur is required.

UMD draw.h groups by operation and allocation. Adapter relocation
leaves board/control.c byte ranges without allocation lifetime.
A locked, paged, aliased or newly allocated resource may reuse an
address. Treat guest RAM as authoritative at DMA entry unless a
pending GPU predecessor owns the exact range. Within an ordered
submission the GPU owns uncollected output until writeback. A
shadow proves input equality only after comparing current bytes.
Retain publication before completion and invalidate on destruction.
No production delta. S23 onward must not skip unrelated CPU writes.
Frozen KVM presentation stays open by owner decision.

## S23 GPU content reuse

0b3ae85d34 RunOS production +71/-18, tests +58. Transfer only a
bounding rectangle of changed texels for tight single-level ARGB,
XRGB and L8. The posted sampler can consume the full preceding ARGB
target through an ordered GPU copy. Discard the old input shadow,
preserve both completions and decline partial, depth and ambiguous
views. Pixel checks cover changed channels, separated margins, L8,
forwarding and fallback. An initial test reused the next L8 fixture
address and broke its overlap assertion. Separate command storage
restored the unmodified check. Targeted GPU test passed.

Win7 pair23w, hardware composition, native 1080p, 4560 moves, 60 s
capture. 1790 flip requests and 1753 paints. 1022 GPU copies of
961497600 bytes total. 7744 uploads of 2598608472 bytes, 6247886256
seed bytes, 12892 regions of 6851748256 readback bytes. Compared
with pair22w, source bytes per flip fell 69 percent but readback
rose from 3.62 to 3.83 MB/flip. Distribution changed. Early issue
takes just the first draw of a different target and can split the
remaining list. Investigate in S24. Paint p50/95/99/max ms
33.341/50.876/66.893/84.799. Submit to flip request p50/95
19.229/28.044 ms. No material smoothness gain or final acceptance.

## S24 Posted visibility

1933103e66 production +15/-7 tests +12/-3. Continue independent
posted lists only while the current target is safe and the other
pending target is disjoint or its exact sampler remains resident.
GPU test passed with paired draws, a changed shorter view requiring
publication, a clipped predecessor and ordered ACK checks.

Win7 pair24w native development Overlay, DWM enabled, 4560 moves,
60 s. 1793 flip requests, 1755 paints. 1712 prepared groups of
2 to 11 draws, 888 GPU forwards (835430400 bytes). No second
color copy before preceding completion ACK in these groups. This
measures outstanding submissions, not simultaneous shader execution.
7888 uploads (2512485772 bytes), 6165062304 seed bytes, 11871 color
readbacks (6474773456 bytes). Prior 12892 groups in pair23w fell
7.9 percent. Five/nine groups in 1065/727 complete flip intervals.
19189 BLIT rectangles (593629816 logical bytes). Example between
primary and small target draws copies 1632 bytes x 44 rows from
676080 to 38375424. A draw-only list cannot cross that transfer.
Submit to flip p50/95/99/max 18.486/23.725/26.099/71.837 ms,
paint gaps 33.395/50.775/66.630/86.110 ms. 29.25 paints/s.
Keep 60 Hz and visibility work open. No guest protocol change.

## S25 Ordered issue and Vista transfer cost

Match color regions in FIFO order from staging request to first row
collection. Count one Map per packed filter group. Intervals include
queue and dispatch time, and can overlap. Win7 pair24w depth reached
two 1712 times, median overlap 0.426 ms. Request to collection
p50/p95 0.889/2.949 ms, first row to completion ACK 0.255/0.595 ms.
1231 pending samples with no intervening submission after ACK had
median ACK to collection 0.028 ms. Depth two does not establish
simultaneous shader execution. No benefit inferred from more slots.

Vista SP2 pair25v full native Overlay, composition on, 4560 moves.
60 s, 1755 flips, 1672 paints, p50/95/99/max 33.446/65.932/84.411/
250.316 ms. 8791 staging groups with 15187 row-copy starts.
Only five posted overlaps, zero ARGB forwards. Median staging to
collection 1.278 ms. 1365861336 seed and 1623750616 readback bytes.
Correct full uploads for pitch padding. 29603597248 logical bytes,
not 36200541664 strided bytes. Two XRGB 1920x1080 inputs at offsets
22511616 and 39215104 each uploaded 1756 times. The old view search
matched geometry and format, so alternating inputs evicted each
other's content. Win7 pair22w through pair24w counts unaffected.

Offset-only offset25v missed the intervening pitched input and
released the prior full view. Upload 16214253972 bytes, 1681 paints,
55.641 process CPU s. b83b57db58 keeps tight offset candidates
separate and shares a layout slot for transient padded views. Offset
never proves correctness. All retained content still compares pixels.
Same memory budget. Production +12/-6 tests +22. GPU test passed
including inactive writes and padded round trips.

Vista pitch25v, 1764 flips, 1686 paints, 51.828 process CPU s
(previous pair25v 55.375). 827881100 logical upload bytes versus
29603597248, down 97.2 percent. Input shapes vary across boots
including a 1920x1063 source. Keep the full-source and pitched
tests as the functional proof. 1374822936 seed and 1634297044
readback bytes, 8834 groups, 15270 copies. Only one overlap,
0.346 ms. Submission to flip p50/95 11.882/20.510 ms. Paint gaps
33.370/66.058/67.857/216.811 ms. No work observed before 1548
unchanged scans. Across the full 76 s, 4560 movements sampled
DWM cFrame advancing 2367 with 2304 repeats and cRefresh advancing
4598. 381 gaps before moves above 25 ms, max 228.67 ms. Win7
pair24w cFrame advanced 2386 with 2220 repeats, 722 gaps above
25 ms. Independent 60 s DC observations 1687 Vista and 1755 Win7.
Do not equate cRefresh with content. Keep scheduling, long gaps,
remaining uploads, dependencies, fault and release gates open.

911c43c25f adds +9/-1 test lines. GPU check passed including
discard of a forwarded list at the reset state between first
publication and ACK. No guest interrupt or pixel reaches a later
submission. This is a control-state unit test, not a guest TDR.

The longest pitch25v flip interval was 218.314 ms, next board
submission at +205.374 ms. Interior VP samples cover 201.940 ms
including 85.478 ms VP runtime (50.236 hypervisor), 12609 I/O
intercepts, 12038 PM reads. Pair25v and offset25v maxima 241 and
219 ms also contain 11874 and 10960 PM reads. None of eight Win7
pair24w gaps over 50 ms show PM reads in the interior samples.
Vista's longest movement gap 228.67 ms includes 226.77 ms in
SetWindowPos. The cycle detail buffer had filled before that move.
Win7's longest 69.26 ms gap includes 68.93 ms in Sleep(1).
No exact cross-clock join or PM caller inference from these counts.

### S26 frozen boundary review

Owner deferred changes to the frozen presenter. RunOS scanout keeps
a previous image and copies all visible pixels to a rotating writer
on change. KVM Window renders incoming pixels to lib_window_pixels
before damage and Win32 paint. There is no shared GPU texture,
ownership handoff or release callback. Direct presentation remains
open. No bypass or local replacement. S27 is still pending.

### Refresh and issue timing

In pitch25v 1437 flip-to-next-submit intervals contained two VSYNC
ACKs and 290 contained one. Median first scan duration 1.201/1.181
ms respectively. First scan end to ACK 0.689/0.650 ms. First ACK
to submit 16.248/0.467 ms. The second ACK therefore distinguishes
a guest-side wait after the first interrupt was serviced. The
first scan duration alone does not explain the extra cycle.
Win7 pair24w has 689/1097 such intervals and 16.772/0.532 ms from
first ACK to submit. DWM cadence selection, application scheduling
and graphics kernel dependencies still need separation. Public
source address handling requests only the next retrace. Do not
synthesize extra refreshes or claim support for deeper flip queues.

### Two-window composition cadence

The 76 s guest records show cFrame advancing by one with cRefresh
advancing by one 3814/3465 times in gui21w/gui21v and by two only
23/206 times. Median qpcVBlank step for a single cFrame was
16.680/16.657 ms. In pair24w/pitch25v those counts were 1/52 and
2303/2122 with 33.312/33.299 ms steps. The slowdown is visible
inside DWM before host sampling. These increments cannot identify
the policy that selected the cadence.

Win7 lean25w, same two windows, native 1080p development 1.14 with
memory event capture, had 2311 double-refresh steps and zero single.
In the central 60 s, 1790 Flip requests and 1746 paints, 29.10/s,
paint p50/p95/p99/max 33.392/50.374/67.000/85.323 ms. First issue
to flip p50/p95 19.147/22.466 ms. 41.547 process CPU seconds.
11868 staged groups. Source checks spanned 5.903 s, uploads 0.342 s
(2710104308 logical bytes), end to flush return 5.172 s. Intervals
include scheduling and are not pure GPU time. Of 45600 wide records
35537 repeated state, programs, constants and extended fields from
the preceding wide observation. This alone does not establish matching
source allocation or permission to combine draws.

### Constant blend and dense geometry

Win7 mesh25w 1.15 candidate, same 60 s full desktop pair, 1756
paint events (29.27/s), 1794 flips, 46125 wide strips and 11926
readbacks (6496520656 logical bytes). 42.641 process CPU seconds.
Joining only matching adjacent wide records did not remove the split.
The temporary tag25w driver recorded the reason in a reserved word
only in the Overlay. In the motion trace the frequent 16/32 instruction
pair used six vertex constants and both RGB factors 14. The two
programs fit, but constant blending alone forced the extended record
and a group limit of one. Neither program cost nor a queue capacity
increase justified skipping the original blend value.

Revision 31 and UMD ABI 37 carry packed ARGB in the unused third
inline mesh word. Legacy hosts retain extended constant blending.
Depth, program tails, volume, flow, additional samplers, dissimilar
state, source allocation, target or layout prevent the corresponding
merge. No batch crosses the unsubmitted command buffer, changes
source order or completes a fence early. Both WDK targets exercised
changed factor separation, input register 15 and ordered packing.
Host GPU test verified all 16 green pixels including multiplied alpha.

c2f521f083 changed ten files (+129/-19), including both tests.
Win7 SP1 factor25w, development 1.16 Overlay native 1080p. Of
3600 scans, 1752 paints, 1795 Flip requests. 29.20 paints/s,
p50/p95/p99/max 33.420/51.008/67.127/85.048 ms. Process CPU
38.844 s. 7906 wide observations, 23789 draw/transfer calls,
8978 staged groups (5390144256 logical bytes), 2139735304 upload
bytes, 423 second preparations. First issue to flip fell from
19.147/22.466 to 12.003/21.151 ms p50/p95 versus lean25w.
The 76 s guest window still yielded 2276 single-frame double-refresh
steps. No frame-rate win. Of 574 complete issue-to-flip spans
at least 16.667 ms, 570 waited over 5 ms between the preceding
completion ACK and final issue. Median 8.895 ms versus 0.343 for
the 1220 shorter spans, source checks 3.366/3.391 and flush
2.122/2.152 ms. These are elapsed intervals. The final issue
followed the most recent VSYNC ACK by 2.156 ms in the slow group.
This does not identify the waiting thread or causal policy.

Vista SP2 factor25v same conditions. 2272 flips and 2233 paints,
37.22/s against pitch25v 28.10/s. Paint p50/p95/p99/max
17.009/50.503/82.804/217.025 ms. CPU 58.047 process seconds
versus 51.83. 11371 staged groups, 2059735452 logical bytes,
1042136376 upload bytes excluding row padding, 5 second preparations.
First issue to flip 12.080/21.552 ms. Of 549 spans at least 16.667
ms, 525 had over 5 ms from preceding completion ACK to final issue.
Median gap 7.957 ms versus 0.821 on shorter spans. Last VSYNC ACK
to issue in slow group 0.324 ms. Of 4560 moves across 76 seconds,
1129 single-frame single-refresh and 1394 single-frame double-refresh
steps. This improves cadence but leaves both guests below target.
Development evidence only. No direct presentation, new release,
second GPU, Vista RTM or end-to-end input qualification claimed.

### Last group scheduling

Win7 SP1 edge25w, development Overlay after f8ffe10ace. Read
WHP runtime and intercept counters immediately before board issue,
interrupt ACK and flip. All 40176 central-window snapshots recorded
within 0.4 ms of their host mark. Additional instrumentation precludes
attributing the change to smaller shadow writes. 1901 paints/60 s,
p50/p95/p99/max 33.254/50.111/66.890/99.963 ms. 1946 flips.

Of 1084 gaps at least 5 ms from preceding completion ACK to final
issue, 1083 spanned VSYNC ACK and 1029 included intercepted HLT.
Median gap 7.917 ms, VP calls 6.109 ms wall with 1.390 ms runtime
including 0.572 hypervisor, 7 HLT and 8 cancellations. 973 gaps
had over 3 ms between VP wall and runtime. No outer halted wait.
The other 862 gaps had 0.589 ms median, 0.297 VP wall, 0.278
runtime, 37 with HLT and 39 crossing VSYNC ACK. Counter categories
overlap. The 5 ms split describes the observations only. A VSync
boundary and idle VP do not prove which guest thread was waiting.

Vista SP2 edge25v, 29472 snapshots including four over 0.4 ms
to their host mark. 1677 paints/60 s, p50/p95/p99/max
33.417/66.078/83.560/232.709 ms. This slower sample prevents a
stable uplift claim for factor25v. Discard the first unmatched
flush end at the window boundary. Of 623 long gaps, 622 crossed
VSYNC ACK, median issue after ACK 0.247 ms. Of 1133 short gaps
only 17 crossed. In 297 long gaps with HLT, median gap 8.228 ms,
VP wall 6.463, runtime 1.511, hypervisor 0.714, 52 PM reads.
The other 326 had no HLT, median gap 7.812 ms, VP wall 4.387,
runtime 3.509, hypervisor 1.486 and 108 PM reads. This is mixed
waiting and execution. Do not charge the full interval to PM reads.
Neither run establishes sustained 60 Hz. The host mesh coverage
change follows both measurements. GPU test checks both instances,
unchanged middle rows and fallback on an unproven last vertex.

### Last mesh submission boundary

S25 P12. Development probes on e33f0d758f in temporary installed
disk Overlays. Both x86 WDK packages built with addon checks. For
list meshes only, carry guest TSC in unused inline input words at
UMD list flush before RenderCb and in the copied KMD packet after
validation. Actual vertex data remains in the mesh tail. Join the
first mesh in the final issue to WHP TSC samples at board issue and
the preceding completion ACK. Use elapsed guest TSC per host ms in
the same central 60 seconds. The interval to the KMD mark includes
runtime dispatch. The interval after it includes scheduling through
board acceptance. Neither measures isolated function CPU time.
A negative interval relative to ACK is legal for overlapping work.

Win7 SP1 stamp25w, native 1920x1080 overlapping windows, 4560
application steps in 76 seconds. Central 3600 scans, 1790 flips,
1744 paints (29.07/s), paint intervals p50/p95/p99/max
33.417/50.531/67.466/100.356 ms. First issue to flip median
19.659 ms. Matched 1789 final issues at 1996214 TSC ticks/ms.
All 1290 gaps of at least 5 ms contained a VSync ACK before UMD
flush. Median completion ACK to issue 8.073 ms by host clock,
8.071 by TSC. Median ACK to UMD 7.965 ms, UMD to KMD 0.023,
KMD to issue 0.073. For 499 shorter gaps the corresponding
three medians were 0.337/0.021/0.079 ms and 26 flushes preceded
completion ACK. This rules out late dispatch after the final
RenderCb as the dominant long gap. It does not distinguish late
draw generation from pending draws waiting for a flush.

Reject stamp25v as Glass evidence. Vista SP2 had hardware activity
before driver replacement, last flip 80.12 s before the central
window. Composition was off at probe start and all 4560 timing
queries failed. There were 3592 paints but no flip or mesh during
the measurement. No cause established from this run. Retain this
exception with the S25 traces. No production or test source delta
in this diagnostic step. No change to the frozen presentation path.

### Queued draws before refresh

S25 P13 extends the same temporary probes with TSC at the
first and last arrival in the UMD packing path per list. The
last mark includes appends to an existing mesh. These are not
application API entry times. The 5 ms split is descriptive.

Vista SP2 detail25v in a fresh Overlay after applying the inbox
Aero theme. RunWDM and RunUMD 1.16, DWM active, USB serial zero
present and one historical entry. Solitaire had a black client
area before measurement. Retain title25.png with the diagnostic
evidence. Cause unresolved. Closed the game before collecting.
4560 moves in 76 s, zero DWM timing errors. Central 60 s at
1920x1080 had 3600 scans, 1751 flips, 1683 paints (28.05/s).
Paint p50/p95/p99/max 33.385/51.787/83.197/266.629 ms. First
issue to flip p50/p95 13.437/21.631 ms. Of 461 long gaps,
460 had over 5 ms between the last packed draw and UMD flush.
Median first draw 1.866 ms before preceding completion ACK,
first to last 0.958 ms, last to flush 9.845 ms and board
issue to flip 4.243 ms. Of 1290 short gaps only 16 had such
a hold, median last to flush 0.035 ms. WHP snapshots through
59.9988 s, all 1751 final issues matched. The driver already
has work before refresh in many late frames. This does not
prove early dispatch would advance the guest Present call.

Win7 SP1 detail25w, DWM active, zero timing errors. In the same
workload 3598 scans, 1785 flips and 1746 paints (29.10/s).
Paint p50/p95/p99/max 33.360/51.285/66.996/100.117 ms.
First issue to flip p50/p95 12.977/20.999 ms. Of 392 long
gaps, 391 had over 5 ms from last draw to flush. Median first
draw 4.217 ms before prior completion ACK, first to last
0.535 ms, last to flush 10.067 ms, issue to flip 3.464 ms.
Only 10 of 1393 short gaps had this hold. All final issues
matched. No target change between the last draw and flush.
Neither the Present handler nor pressure from a subsequent send
triggered these final submissions. Other callers including the
runtime Flush callback remain possible. Exclude the initial
unpaired shadow comparison end from elapsed totals.

Do not add a target-change heuristic. Neither detail trace
repeated a compared input of identical address, format, dimensions
and pitch inside one readback group. No contiguous whole-copy
candidate in stamp25w or detail25v. No new resident-content
assumption, clock change or throughput claim. Production and
unit test line counts unchanged in P12 and P13. No joint run.

### Linear target allocation

S25 P14. In detail25v, 3508 target creation attempts include
1752 stacks of four linear filters, 1141 pairs and 612 individual
linear passes. The remaining three were full-size allocations.
The interval from creation start to the next trace mark totals
1.073 s including setup and scheduling. This is not recoverable
time measured in isolation. No such creation in detail25w.
Its 23101 complete shadow checks took 5.804 s.

Reuse an existing color and staging pair when an entire linear
pass fits. Use the logical viewport even for a single filter.
No new retained allocation, lifetime, content assumption or
synchronization. Board validation restricts clipping to regular
stretch. Draw and depth still require exact dimensions. Keep the
existing source checks, map pitch, ordered publication and error
paths. The GPU test verifies retained allocation, 4x4 to 4x1
minification, stacked and dependent filters, output and untouched
neighbors. Windows scanout-check gpu passed. Production +6/-3
lines and tests +5. Separate guest measurement pending while the
owner uses the desktop. No claim of smoother presentation yet.

### First issue versus last flush

S25 P15, offline joins only, detail25v and detail25w. For
consecutive flips, use the first scan after the preceding flip
as its latch opportunity and the second scan as the next deadline.
This describes board traffic and cannot measure monitor photons
or establish a DWM deadline. Vista missed 1360 of 1750 such
opportunities, Win7 1404 of 1784. First issue itself was past
the second scan in 1100 and 1107. Subtracting the lesser of
last draw to flush and preceding completion ACK to last issue
would still leave 1235 and 1274 misses if every other timestamp
were fixed. This arithmetic does not model scheduling feedback
or predict a new frame rate. Early flush alone cannot explain
most intervals. No size or draw-count trigger added.

Separately count VSync ACKs between each flip and the next
first issue. This uses interrupts rather than scan times.
Reconstruct application SetWindowPos return TSC from the recorded
initial TSC and the shifted delta. Use the WHP TSC at each ACK
and issue, converting with the central host-aligned interval
only (1996214 ticks/ms on both guests). Do not span the reboot.

| Native overlap | Vista SP2 | Win7 SP1 |
| --- | ---: | ---: |
| Exactly two ACKs before first issue | 1075 | 1100 |
| Window move returned between ACKs | 1057 | 1076 |
| Last such return more than 2 ms before second ACK | 959 | 991 |
| Median last such return to second ACK, ms | 7.611 | 8.908 |
| Median second ACK to issue, ms | 0.633 | 0.661 |
| Changed scan start to ACK median, ms | 1.964 | 1.775 |
| Unchanged scan start to ACK median, ms | 0.890 | 0.846 |

The final two rows use all scans. A completed move is evidence
of application activity, not of DWM readiness. Distinguish
first draw capture, scene completion and runtime Flush before
changing queue policy. No additional guest test, code change
or released performance result in this step.

S25 P16, pretransformed vertices. The Win7 Solitaire trace from the
independent probe found D3DERR_INVALIDCALL without a VS and then
a missing POSITION0 with a VS. Per [Microsoft's declaration rules](https://learn.microsoft.com/en-us/windows/win32/direct3d9/mapping-fvf-codes-to-a-directx-9-declaration),
POSITIONT0 bypasses the bound program. Compile the screen layout
once into the existing instruction format. Use stream zero in byte
order, independent semantic indices, optional diffuse (white if
absent), specular and up to eight texture coordinates within the
existing input limits. Invert the viewport with reciprocal W, keep
screen Z and leave the one half-pixel correction in the host VS.
No replacement of bound shader state, new DMA format, game check,
frozen change or new per-draw allocation.

Both WDK runtime suites passed after correcting the test's packet
size on return to the ordinary VS (first failure line 74). Check
indexed and plain draws, declaration switching, offsets, depth,
RHW, colour and UV order, rejection before submission for zero RHW
and malformed declarations. Win7 SP1 Overlay, diagnostic host,
RunWDM and RunUMD 1.16, DWM enabled, 1920 by 1080. Candidate
DLL SHA-256 20d30768d23b132d8c41c77797126171e830a35f7d59bfb8305ebcc329a1496a.
Original Solitaire drew seven columns and animated F2. First key
sequence showed no turn. A new deal with extended Home and Enter
showed three face-up stock cards. Normal shutdown, no disk writes
retained. Visual and test callback evidence only, no claim about
every in-game HRESULT, Vista game coverage or frame rate. Keep
pacing, latency, CPU and direct presentation gates open.

### First copy before composition

S25 P17. Development scene25v and scene25w, installed disk
Overlays with instrumented 1.16. Time the first copy at UMD send,
flush and RenderCb return. Carry timestamps in unused mesh input
storage in the diagnostic build only. Join the first record after
each flip to the intervening retrace ACKs and board issues using
the same VP TSC. These are driver observations, not DWM entry
times. Both reported composition enabled, zero timing query errors
and 4560 movements over 76 seconds. Central 60 seconds, two
overlapping windows, all 3600 scan dimensions 1920 by 1080.
Vista needed a foreground fullscreen transition before sampling.

| Measure | Vista SP2 | Win7 SP1 |
| --- | ---: | ---: |
| DWM frame / refresh delta, aligned guest interval | 1800 / 3600 | 1798 / 3596 |
| QPC rate error, percent | -0.00213 | -0.06088 |
| Board flips / changed scans / paints | 1790 / 1719 / 1719 | 1791 / 1748 / 1748 |
| Paint p50 / p95 / p99 / max ms | 33.367 / 50.813 / 67.352 / 133.584 | 33.351 / 50.462 / 66.970 / 100.144 |
| Paint intervals over 33.3 / 50 ms | 925 / 180 | 925 / 187 |
| Issue to flip p50 / p95 ms | 13.217 / 21.401 | 12.652 / 20.677 |
| First copy records / two ACKs | 1789 / 1376 | 1791 / 1395 |
| Two ACKs, first ACK to send median ms | 16.044 | 16.378 |
| Last ACK to send / send to flush median ms | 0.444 / 0.015 | 0.284 / 0.016 |
| Flush to runtime return median ms | 0.414 | 0.331 |
| Color target creations | 1 | 0 |
| Readback groups / physical upload calls | 8961 / 15369 | 8962 / 8207 |
| Flush wall time, seconds | 4.807 | 4.627 |

Neither two-ACK population had a first send before the second ACK.
In the single-ACK subset 14 Vista sends preceded that ACK. Do not
generalize across subsets. Of the final issues at least 5 ms after
completion ACK, Vista had 150 and Win7 245. Last draw to flush
medians were 10.107 and 9.424 ms. Vista ended through Present
and Win7 through the runtime Flush callback. No intervening target
switch observed. This is separate from missing initial work.

The linear target change removed the repeated allocation pattern
(3508 earlier Vista attempts). The remaining target was 1920 by
1080. No material cadence gain. The 28.65 and 29.13 host paints/s
do not measure monitor output. Both guests compose at half rate
in these intervals even with low QPC error. A late first send
excludes the copy callback itself as the preceding wait. It does
not establish why DWM schedules that way. Trace the preceding
frame cost and scheduling feedback. No production changes or
joint release in P17.

S25 P18. Review found two scalar [vertex usages](https://learn.microsoft.com/en-us/windows/win32/direct3d9/d3ddeclusage)
missing from P16. Route explicit FOG0 and PSIZE0 through existing
scalar outputs. Keep the advertised one-pixel point limit. Reject
nonfinite clip output and zero W. Both WDK tests passed with all
13 fields including eight texture coordinates, nonzero fog index
rejection and invalid reciprocal W values. Static fixture storage
removed a test-only memset link error without adding a CRT.
P16 screenshots predate this extension. No updated game result
or production release claimed.

In scene25v and scene25w all uploads were for sampler zero.
Do not add cross-sampler cache handling for this workload.
The two unchanged large surfaces per guest accumulated 1.832
and 1.754 seconds of comparisons respectively, including
scheduling. Consuming dirty bits for one independent observer
can erase evidence needed by another. Keep pixel checks until
all writers and overlapping observers are accounted for.

S25 P19. Win7 SP1 1.16 development Overlay, full 1920 by 1080
overlapping movement, 4560 moves over 76 s. The 16-instruction
filter and 9-instruction copy project with c2 through c5 before
their varying writes. Recognize the contiguous XYW sequence
under the existing unit W, axis, vertex and margin checks. Keep
the complete clip on ambiguity. Hardware scanout GPU tests passed
including both instances, untouched pixels and invalid final W.

Central 60 s uv19w to proj19w. Logical staging and seed each
fell from 2.864 to 1.105 MiB per flip. The former contained
3217 MiB of full 480 by 490 readbacks. Workload varied, including
a 1920 by 803 source replacing 1920 by 567. Flips 1792 to 1791,
paint calls 1754 to 1744. Candidate paint spacing p50, p95, p99
and maximum 33.349, 50.969, 66.942 and 133.520 ms. The 3597
scan samples include 882 quiet, 924 with work but no flip and
47 unchanged after flip. First submission to flip p50 and p95
14.326 and 21.360 ms. Compare and shadow wall 6.499 s, uploads
0.344 s and flush 5.076 s. No claim of improved cadence or
physical display timings. Continue with source and GPU cost.
Owner extends the remaining plan through S29. S26 remains open.

S25 P20. For dense projected quads with unit W and direct UV
moves, check the union of the clamped single-level image or
eight filter taps including sampling margins. First upload stays
complete. Partial validation cannot qualify another draw for
whole-view reuse. Retain the full comparison for other paths.

Win7 SP1 uv20w, same 1.16 development driver and native overlapping
movement. Central 60 seconds, 3600 scans, 1799 flips, 9004 staging
groups and 1756 changed scans and paints. Paint spacing median,
p95, p99 and maximum 33.338, 50.881, 67.036 and 84.962 ms.
Submission to flip median 13.765 and p95 21.442 ms miss both
targets. Among 807 one-ACK and 986 two-ACK intervals the median
last ACK to first submission was 0.50 and 0.54 ms. The first
ACK in the latter preceded submission by 16.61 ms. Respectively
425 and 376 intervals crossed a scan during submission to flip.
Aligned guest samples give 1804 compositions per 3597 refreshes
and QPC +0.093 percent. One boot cannot qualify clock stability.

Compare and shadow wall 5.312 s with 480 by 490 down to 83 ms
from 693 ms. Source height also changed from 803 to 567 on
another pass. Upload calls 0.365 s, 1711428952 logical bytes,
flush calls 5.004 s. Staging 1.106 MiB per flip. No material
cadence recovery. Post-capture review moved mesh access to the
full command buffer. Extended GPU tests cover nonzero source
origin, later visibility, wrapping and the last packed filter tap.
Corrected test helper definition order after a compile failure.
Hardware GPU test passed. No guest driver or frozen changes.

S25 P21. Ordered completion and delayed timestamps. Development
1.16, native overlapping windows, installed disk Overlays, no
timing query failures. Sample every 17 eligible submissions.
Read timestamp and disjoint queries on later submissions with
DONOTFLUSH. Reject disjoint periods. The first boundary precedes
stretch, the next precedes Draw, then staging begins and ends.
These intervals can include GPU starvation and driver scheduling.
They are not utilization or pure shader costs. No extra flush.
No production code, unit, media or release change in this record.

| Central 60 s | Win7 SP1 tim21w | Vista SP2 tim21v |
| --- | ---: | ---: |
| DWM frame / refresh delta, aligned TSC | 1799 / 3598 | 1801 / 3602 |
| QPC rate error percent | +0.0323 | +0.0133 |
| Scans / flips / paints | 3598 / 1792 / 1748 | 3600 / 1777 / 1702 |
| Paint p50 / p95 / p99 / max ms | 33.365 / 51.490 / 67.398 / 116.718 | 33.366 / 51.444 / 83.293 / 267.853 |
| Over 33.3 / 50 ms | 927 / 240 | 920 / 227 |
| Board issue to flip p50 / p95 ms | 13.283 / 21.442 | 11.943 / 21.398 |
| GPU groups / sampled | 8964 / 527 | 8897 / 524 |
| Sample group GPU p50 / p95 ms | 0.206 / 0.742 | 0.069 / 0.874 |
| Fifth group GPU p50 / p95 ms | 0.687 / 0.801 | 0.374 / 1.025 |
| Fifth host pre-flush / flush call p50 ms | 1.574 / 0.653 | 2.293 / 0.510 |
| Compare and shadow / flush wall seconds | 5.178 / 4.674 | 4.919 / 4.101 |
| Machine CPU / VP runtime seconds | 33.578 / 11.292 | 35.938 / 12.172 |

For intervals with five staging copies, split at a scan between
first board submission and flip. This is a measured boundary,
not a claim of a DWM miss. Count the first CPU copy after the
fourth staging operation, not one per subrectangle. Win7 had
1037 before and 754 crossing. Vista had 1283 and 488. Median
fourth completion ACK to next board submission rose from 0.376
to 7.487 ms and from 0.456 to 9.246 respectively. Within that
gap the median VP wall / runtime / HLT count for crossing frames
was 5.731 / 1.268 ms / 6 and 7.468 / 1.597 ms / 7. Both groups
without crossing had zero median HLT. Do not sum medians.

Separate earlier scene25w and scene25v UMD records with matching
five-group boundaries. Of 388 and 400 crossing frames, 247 and
163 had over 5 ms between last packed draw and flush. Only 1 of
1380 and 5 of 1383 non-crossing frames did. Crossing median
flush to board receipt was 0.103 and 0.129 ms. This implicates
pre-flush waiting in a subset. No inference of a universal cause.

The longest Vista gap overlaps a 262.48 ms SetWindowPos.
The surrounding 270.17 ms VP counter interval contains 13043
PM exits and 265.625 ms Machine CPU. Scans and ACKs continued.
Only one of 26 paint gaps above 80 ms exceeded 30 PM exits per
ms in the corresponding sampled interval. Keep this outlier
separate from recurring half rate. No evidence of a uniform
timer explanation. Hardware activity outside the measured GPU
intervals and exact guest wait owners remain open.

S25 P22. Rejected an isolated threadpool Flush1 prototype.
The context was exclusive until worker return. Query, publication
and completion remained ordered. Win7 SP1 job22w full 1080p
overlap, 4560 moves, DWM on. Central 60 s, 1795 flips, 1756
paints. DWM 1799 per 3598 refreshes, QPC -0.098 percent.
Paint p50/p95/p99/max 33.372/50.592/66.614/84.721 ms.
Issue to flip 15.245/22.299 ms median/p95. Dispatch p50
0.030 ms. Machine spent 2.544 s in 18273 work joins. Process
47.234 CPU seconds versus 38.969 recorded in tim21w. No
cadence benefit or production adoption. No Vista rollout.

In tim21w 3461 posted descriptors preceded first collection
of the current group. 1546 and 1398 followed groups one
and three. Typical packets copy from the just-drawn surface
into blur input. Group two and four counts were 492 and 23.
A partial target is not a complete sampled resource. Do not
forward its undefined margins. In tim21v linear filter lists
reuse parts of the preceding surface with strided input.
Neither queue capacity nor posted counts prove that those
commands can safely run concurrently. No frozen changes.

S25 P23. Extend the exact image shader match to replacing
alpha from the constant register. Bound direct UV sampling
for a single projected primitive and three-vertex batches.
Retain clamp, mip, varying, W and rounding checks. Hardware
scanout test checks the sampled result and unsampled shadow
after alpha replacement and triangle coverage.

Win7 SP1 candidate 1.16, hardware Glass, two overlapping
windows on the full native 1920x1080 desktop. In wide23w the
single-primitive change bounded 1980 of 1981 desktop inputs.
The 1920x490 and 1920x567 inputs still compared whole images
in 3961 and 1981 calls. Paints 1932 in 60 s, issue to flip
18.907/21.984 ms median/p95. QPC +0.356 percent. Keep this
failed sample. In wide24w the two inputs used triangles.
All 6569 and 3285 comparisons were bounded to 6.39 and 8.49
percent of aggregate area. Their combined wall time fell
from 4191 to 440 ms despite more work. The unchanged
1357x780 input still cost 1834 ms without an upload.

In wide24w, 4560 moves and no DWM query failures. Central
60 s, 3285 flips, 16424 staging groups, 3270 changed scans
and paints, 3269 external motion-region changes. Paint
interval p50/p95/p99/max 16.738/33.277/34.552/67.382 ms,
156 over 33.3 and 23 over 50. Issue to flip 10.159/12.291
ms median/p95. QPC +0.030 percent. Aligned DWM frame and
refresh deltas both 3599. Counter increments can exceed one
between moves. They do not count distinct visible images.
Of 330 unchanged scans, 254 saw no new issue since the
previous scan, 61 had work without a flip, 15 had a flip.
Total compare and Flush call wall times 2.799 and 8.212 s,
process CPU 54.828 s. No sustained half rate observed here.
Still short of the effective cadence and tail targets.

Vista SP2 wide24v used the same candidate and scene. Another
host analysis ran during the latter portion. DWM delta 2350
per 3603, QPC -0.0025 percent. Under a 24-move rolling
ratio below 0.55 and recovery above 0.91 with at least
20 refreshes, first low ratio at move 512, well before that
overlap. Recoveries at 810, 1777 and 2364. Last low run
from 2873. At moves 1200 through 1499, 151 frames per 302
refreshes without a late counter increment. A past missed
deadline and continued half cadence are distinct questions.
No claim about DWM internal scheduling policy.

Central 60 s, 2115 flips, 10591 staging groups, 2049
changed scans, paints and motion-region samples. Issue to
flip 12.444/21.383 ms. Paint p50/p95/p99/max
32.673/50.632/82.684/283.477 ms. 731 over 33.3, 211 over
50. Process CPU 57.125 s. None of 8470 desktop texture
uses qualified for this fast path. Their comparisons cost
3.557 s. Total compare and Flush call walls 5.515 and
5.016 s, not GPU busy. Keep Vista open. Both runs were
temporary instrumented Overlays, no installation or release
change. Hardware GPU unit, documentation and diff checked.

S25 P24. Match the complete direct diffuse coordinate
writes after projection. Sample link zero from input one or
two, including the optional modulation layout. Accept a
mesh only if its stride contains every sampled tap. Hardware
unit exercises opposite corners and verifies both the drawn
pixel and an untouched shadow pixel. No guest or frozen edits.

Vista SP2 slot25v, same 1.16 development Overlay, Glass and
full 1920x1080 overlap. 4560 moves, no DWM API error. Central
60 s, 7352 of 11089 desktop texture checks restricted, 35.18
percent of total area checked. Desktop check wall time
3.557 to 1.698 s from wide24v. Total comparisons 4.128 s,
Flush 6.307 s, process CPU 55.094 s. 2771 flips, 13864
staging groups, 2740 changed scans, paints and external
motion changes. 45.67/s. Paint p50/p95/p99/max
16.784/50.015/66.789/251.228 ms, 394 over 33.3 and 140 over
50. Issue to flip 9.955/20.061 ms. QPC +0.0013 percent.
DWM 3081 per 3601. Prior host-load caveat still applies
to wide24v. This run had no concurrent trace analysis.

At move 2770 SetWindowPos lasted 235.8 ms. The surrounding
249.89 ms sample had 11997 PM exits, 203.13 ms Machine CPU
and 15 scans. Last flip before the gap followed 8.82 ms of
work, first after followed 10.17. Subsequent frames alternate
roughly 20 and 10 ms. First sustained half cadence by move
2807, no recovery before probe end. Moves 3000 through 3299
show 150 frames per 300 refreshes and no new late reports.
The PM burst overlaps the stall but other onset samples
do not require it. Do not infer a clock or driver cause.

Win7 wide24w had 3034 one-ACK and 244 two-ACK flip intervals
before issue. Issue to flip medians 10.17 and 10.05 ms
respectively. First ACK to issue 0.40 and 17.54 ms.
Investigate missing work before issue separately from GPU
latency. Both systems remain open. No formal acceptance.

S25 P25. Separate unit projection for source interpolation
from the axis and translation tests for target coverage.
Scaled positions can still have exact constant W. Retain
the homogeneous expansion proof for packed inputs and all
destination checks. Hardware unit checks full target coverage
with a bounded source, then full validation with varying W.

Vista SP2 diagnostic only. Large PM bursts in tim21v, wide24v
and slot25v at different motion phases clustered near guest
uptime 102 to 104 seconds. In times25v, 11346 exits in the
220.65 ms interval overlapping the 233.54 ms paint gap.
Process times were readable for only nine processes. In
perf25v, guest PDH reported 34 processes. From guest tick
102062 to 102359, System accumulated 234.375 ms kernel time,
DWM 15.625. Move 2559 spent about 221 ms in SetWindowPos.
A 216.56 ms paint gap overlapped 10172 PM exits, 13 scans
and one flip. PDH initialization at tick 89000 cost 1062 ms
and coincided with a separate 1084 ms gap. Do not use this
probe as a speed result. Process counters cannot name the
kernel worker or apportion stall time to virtualization.
No guest settings or installed media changed.

Vista SP2 scale25v instrumented 1.16 Overlay, hardware Glass,
full native 1920x1080 overlap, 4560 moves. Central 60 s DWM
3600 per 3600 refreshes, QPC +0.0006 percent. Issue to flip
9.992/11.486/12.844 ms p50/p95/p99. Desktop and intermediate
1920-wide texture checks together 443 ms over 13057 visits,
versus 1698 ms over 11089 earlier. Intermediate height was
1063 rather than 1080, so do not attribute all change to
projection. Total compare and Flush wall 3.444 and 7.850 s.
16324 staging groups, 3264 flips, 3256 changed scans and
paints, 3218 external motion-region changes. Process CPU
61.375 s. Paint intervals 16.722/33.288/51.028/233.012 ms,
162 over 33.3, 42 over 50. Longest gap still overlapped
11678 PM exits without sustained half rate. That burst alone
does not force persistent half rate. No claim of stable 60.

314 unchanged scans without new work, 22 busy and eight
after a flip. Separately, of 326 VSync ACK intervals without
a board issue, 249 followed an interval with no completed
move. This uses sampled TSC alignment and is not a thread
scheduling trace. A single slow interval can also cover
multiple refreshes. Check application wake and movement
before further submission changes. Win7 P23 data predates
these changes. Hardware GPU, documentation and diff checks
only. T44 remains open.

S25 P26. Win7 SP1 scale25w using P25 in the same 1.16
instrumented Overlay and native full 1080p hardware Glass
scene. All 4560 moves retained. The rolling DWM ratio first
fell below 0.55 at move 195 and rose above 0.91 at 481.
This overlaps the start of the central 60 seconds. No
late increment across moves 600 through 899, while their frame and refresh deltas were both 301.
Recovery does not establish that every motion was presented.

Central DWM delta 3527 per 3599 refreshes. QPC +0.217
percent, outside tolerance. 3342 flips, 16710 staging
groups, 3332 changed scans, paints and motion samples.
Process CPU 48.281 s. Compare wall 2.527 s, Flush 6.962 s.
The unchanged 1357x780 atlas still accounted for 1.626 s.
Issue to flip 8.691/10.180/19.771 ms p50/p95/p99.
Paint p50/p95/p99/max 16.704/33.228/34.394/85.840 ms.
150 intervals over 33.3 ms and eight over 50. 178 unchanged
scans with no new work, 81 busy, nine following a flip.
External ROI 55.53 changes/s, intervals 16.726/33.084/34.626/
66.243 ms. Vista scale25v ROI 53.63/s, intervals
16.778/33.472/51.555/234.126 ms. Samples near 60 Hz
can alias. Do not infer physical presentation deadlines.

On Vista 42 window moves exceeded 30 ms in the central
interval. Median call 54.37 ms, four refresh ACKs, two
flips. Nearby VP counter samples span 65.37 ms median
with zero median HLT increments. Samples overlap other work.
The equivalent Win7 interval had no call above 30 ms.
Keep application scheduling and late input open. No new
qualification, release or frozen component changes.

S25 P27. Hardware test now distinguishes actual bounded
eight-tap sampling from full fallback. Blend four neighbors
on the last zw coordinate and require a stale untouched
corner in the shadow. Scanout GPU test passed.

Win7 scale25w first sustained half interval at moves 175
through 459. All 285 observations showed zero outstanding
frames. 144 flip intervals each crossed two scans, with
a refresh ACK between penultimate completion ACK and final
issue. That gap was 10.90 ms median. Recovery near move 460
included a refresh increment without a frame increment and
outstanding returning to two. From +3 to +60 seconds 165 of
175 multi-scan intervals still had no first issue at the
second scan. 112 of those 165 had a completed movement in
the preceding refresh interval. No single queue explanation.

Vista scale25v, the 42 slow calls took 2240 ms. Last flip
to call return accounted for 1535 ms without new board
issues. Diagnostic guest ETW sampled only in temporary
Overlays with the same movement pattern. No system changes.
Use the public [CSwitch](https://learn.microsoft.com/en-us/windows/win32/etw/cswitch)
and [thread events](https://learn.microsoft.com/en-us/windows/win32/etw/thread-v2-typegroup1)
layouts. Guest scheduling intervals include virtualization
and interrupt time. No standalone ReadyThread observations.
In et26v all 56 slow calls had a longest switch-out with
state Ready. In own26v 57 of 61 longest absences started
by switching to the same DWM thread, yet it held only 45 ms
within slow calls. The largest 1994 ms interval total belonged
to a thread absent from the before/after snapshots. An absent
owner cannot be identified with PID zero.

In life26v all 52 slow moves in the intact subset spent
their longest absence Ready, 49 switching first to one
DWM thread. They occupied 2902 ms by calibrated TSC,
including 2889 ms scheduled away Ready by guest QPC.
Exclude indices 4416 through 4559 from own26v and life26v
switch details because the final totals overlap that tail.
The separate aggregate was written last. Across the full
life26v trace, of 3489 ms attributed inside calls over
30 ms by guest QPC, 1680 ms belonged to TID 2708 in
svchost.exe PID 992, 511 ms to another DWM thread and
only 30 ms to the frequent first replacement. No service
identity or causal claim from the process name alone.
These are diagnostic traces, not acceptance measurements.

S25 P28. In the Vista svc26v Overlay diagnostic, separate
non-overlapping records for all 4560 movements, switch
aggregates and service names. No reported event loss.
All 66 calls over 30 ms by calibrated TSC had Ready as
their longest absence state. Across calls over 30 ms by
guest QPC the largest guest scheduling share was 2261 of
3516 ms in TID 2816 of PID 996. This service host included
SysMain and UxSms among ten services. No individual service
attribution. DWM TID 1624 held 523 ms.

Central 60 s, 3270 flips and 3261 paints. Board issue to
flip median 9.139 ms, p95 10.493 ms. Longest paint gap
216.789 ms. Count VP I/O returns only in complete counter
intervals within slow moves (2312 ms) or outside (56483 ms).
Leave 1205 ms of crossing intervals unassigned. Inside vs
outside rates per second for C062 were 5095 vs 1338, 1F7
3869 vs 1014, PM 8938 vs 7951. Zero HLT increments inside.
The 811 ms VP runtime includes 408 ms hypervisor time there.
This associates IDE load with scheduling pressure without
identifying a requesting service or removable duration.

Win7 SP1 Overlay fwd28w exposed the cost of filling every
margin before forwarding a clipped pending ARGB surface.
779 forwards at 940800 bytes per full copy, 655 flip
intervals with forwarding. Mean upload plus seed in those
intervals 3.256 MiB. Issue to flip 9.551/10.826 ms p50/p95.
3414 flips and 3406 paints in 60 s. VP counters filled at
41.45 s, not used as full-window evidence.

Use the existing inherited-target rectangle operation on
the sampler instead. Carry the exact pending source only
through this synchronous submission. Recheck each draw's
footprint. Preserve non-overlapping CPU pixels, invalidate
the shadow and keep both staging copies and ACKs ordered.
Different bindings end the proof. The GPU regression
checks an unchanged coloured pixel outside the clip,
the new GPU output, shorter view, delayed ACK and reset.

Win7 bound29w, same 1080p overlap workload, 4560 moves,
composition enabled, no DWM query errors. 800 posted
overlaps across 673 flip intervals. 79584288 requested
bytes, 29762788 guest margin bytes, 49821500 GPU copy
bytes. Mean footprint 99480 bytes, 89.4 percent below
a full copy. Mean upload plus seed on those intervals
2.362 MiB. Different frames and workloads per interval,
not a controlled speedup. Still 16974 staging groups and
3775250076 logical readback bytes. 3395 flips, 3388
paints, 3297 changed motion ROI samples in 60 s, process
51.297 CPU seconds. Issue to flip p50/p95/p99 9.435/
10.996/11.837 ms, max 21.259. ROI sample completion gaps
16.745/33.300/34.708 ms, max 67.705. 164 above 33.3 ms,
11 above 50. VP counter coverage allowed 58.883 s paired,
QPC -0.049 percent, DWM 3522 frames for 3533 refreshes.
No claim of sustained 60 Hz or universal clock stability.
Keep cadence, CPU, full qualification and Vista open.

S25 P29. Align the movement and stage traces without
counting frame identifiers as displayed images. See
[DWM timing](https://learn.microsoft.com/en-us/windows/win32/api/dwmapi/ns-dwmapi-dwm_timing_info).
Win7 bound29w paired 58.883 s. Of 3496 consecutive move
observations, cFrame advanced once 3139 times, twice 184,
three times five and did not advance 168 times. Its delta
3522 is not a count of unique displayed updates. There
were 3533 scan events, 3333 flip requests, 3326 paint
returns and 3236 changed ROI samples. 93 sample intervals
contained one paint return but no ROI change. Neither
a paint return nor a sample proves physical scan time.

Group completed moves between consecutive scan starts
using paired guest TSC and host counters. In bound29w
132 intervals had no move, 89 at least two. Of 200 no-flip
intervals with a predecessor, 94 followed no move. None
followed two or more. When the preceding interval ended
14 to 16 ms after its last move, 45 of 95 successors
lacked a flip. At 2 to 6 ms it was 37 of 2592. This can
reflect content already submitted, not only late work.

Vista scale25v 248 of 336 and svc26v 244 of 330 no-flip
intervals followed one with no completed move. Same-cycle
counts were only 93 of 337 and 96 of 331 including the
first interval. This lag is association, not causation.
Full motion multimedia vs TSC spans in ms were 76000
vs 76858 Win7 bound29w, 76009 vs 77382 Vista scale25v
and 76009 vs 76649 svc26v. Aligned QPC accuracy does not
prove timely periodic IRQ service or application wake.
Retain original motion test and all latency requirements.

S25 P30. Vista SP2 bound29v full 1080p dual windows with
P28 in Overlay. No exact ARGB forward. 3266 flips and paint
returns, 2526 changed ROI samples and 2527 whole captures.
843 aligned intervals contained one return and no ROI change.
Paint return does not establish scanout. Gaps p50/p95/p99/
max 16.718/33.324/50.648/200.016 ms at return, 17.335/
48.640/66.430/216.939 ms at ROI capture completion. 402 ROI
intervals over 33.3 ms, 83 over 50. Issue to flip 9.098/
10.829/11.933 ms p50/p95/p99. QPC -0.00092 percent.
61.578 process CPU seconds, 241 of 334 no-flip intervals
followed no completed move.

Rejected sub30v candidate. Filter lists used strided source
rectangles inside the previous target, with independent
completion metadata and ordered ACK. Hardware scanout passed
two offset samples mixing unchanged and newly drawn pixels.
Under Vista, 4378 early DMA issues with 14360 forwarded
samples, 392916912 bytes including 5650480 guest margin
bytes. Upload plus seed 4.950 GB vs 15.934 GB in bound29v.
Still 15631 readback groups over 3126 flips, 2766376576
logical bytes. Issue to flip 8.970/10.272/11.462 ms.
3125 paints, 3122 ROI changes. 61.281 process CPU seconds.
QPC +0.001 percent. Multimedia 76.004 s took 80.262 s
by calibrated TSC vs 76.747 s for bound29v. Of 473 no-flip
intervals with a predecessor, 342 followed no move.
Posted arrival to first row copy median 0.466 vs 0.199 ms.
This includes host scheduling and GPU waits. No proof the
candidate caused all tick loss. Do not retain an extra
speculative pass on the critical thread without meeting
the earlier completion and device deadlines. Preserved the
experimental patch in temporary evidence. No release change.

S25 P31. Rejected moving GPU service immediately before timer
settlement. Vista SP2 1080p overlapping windows after31v had
3268 flips, 3263 paint returns and 3261 changed ROI samples
in 60 s. Issue to flip 9.166/10.662 ms median/p95. Paint
return intervals p95/p99/max 33.295/66.156/166.808 ms.
65 movement calls over 30 ms vs 55 in bound29v. No change
to production order. Four Vista traces after31v, bound29v,
scale25v and svc26v had their largest paint return gap
near estimated uptime 103 s, with 8998 to 11678 PM reads
between surrounding VP snapshots.

Independent gap31v diagnostic with the retained order,
driver 1.16 and kernel scheduler events in a disposable
Vista Overlay. Trace started, stopped and processed with
zero reported losses. 4560 movements. At index 3166,
186.248 ms between calls including 186.111 ms in Sleep
intervals. Context switches attributed about 164 ms to
System thread 68 and 8 ms to DWM. Scheduled spans include
interrupts. In the same gap 39 ISR and 45 deferred events
had summed spans of 6.08 and 4.70 ms, possibly overlapping.
11368 PM reads in the surrounding VP samples at one HAL
site. This does not identify the caller or prove busy wait.
Separate from the 62 long calls inside SetWindowPos.

In 60 s, 3221 flips, 3203 paint returns and 3202 changed
ROI samples. Issue to flip 9.660/11.085 ms median/p95.
Paint intervals 33.352/66.594/200.032 ms p95/p99/max.
ROI intervals 33.159/66.181/200.513 ms. QPC +0.00038
percent over aligned movement endpoints. No 60 Hz pass.
No release or installed disk changes.

S25 P32. Vista SP2 prof32v, same Overlay workload and
driver. Used public ETW [sampled profile](https://learn.microsoft.com/en-us/windows/win32/etw/sampledprofile)
and [image ranges](https://learn.microsoft.com/en-us/windows/win32/etw/image-load)
in addition to context switches. 72497 samples, 117 kernel
image ranges, no reported event loss. Longest pause between
moves 250.165 ms at index 3280, Sleep intervals 243.141 ms.
226 ms scheduled under System thread 72. Of 200 samples in
the gap, 199 attributed to System had 173 in hal.dll, 23 in
ntkrnlpa.exe and 3 in fltmgr.sys. Sample counts do not give
a caller or exclusive CPU time.

Overlapping paint gap 284.093 ms. VP sample window 271 ms,
11978 native PM reads from one HAL site. In prof32v, gap31v
and svc26v the longest consecutive native PM sequences in
these windows (99, 100, 97) were between port 70h writes.
Continued execution can cover intervening RTC operations.
Across 60 s, runs of at least 40 native PM reads account for
56416/722408, 49833/667670 and 42105/488834 respectively.
This descriptive split is not a scheduling threshold.
Neither a disk wait nor an RTC spin is established.

3171 flips, 3165 paint returns and 3165 ROI changes.
Issue to flip 9.761/11.275 ms median/p95. Paint intervals
33.413/66.674 ms p95/p99. ROI 33.282/66.371/284.073 ms
p95/p99/max, 65 over 50 ms. QPC +0.00055 percent.
Profiling changes workload. No production or disk change.

S25 P33. Reused P28 movement endpoints against consecutive
host paint returns. Intersect each return gap with each
individual call and with time between calls. In bound29v
32 of 40 intervals over 50 ms contained more than 22 ms
of a single SetWindowPos, four contained more than 22 ms
between calls and one satisfied both. In bound29w zero
of nine met the call condition and three the between-call
condition. Median largest single call overlap 28.3 vs
1.0 ms. In Vista svc26v, gap31v and prof32v the call
condition held for 45/60, 44/61 and 54/64 respectively.
Thus the recurring large between-call stall does not
represent most Vista long gaps.

Using only VP counter intervals wholly inside each gap,
median native PM reads per ms in bound29v were 5.40 for
paint gaps up to 22 ms and 10.93 above 50 ms, median
coverage 95 and 78 percent. Only one of the 40 long gaps
averaged at least 30 reads/ms. Corresponding Win7 medians
zero. Diagnostic grouping only, no rate or deadline change.

Vista SP2 slow33v, diagnostic 1.16 Overlay. Sample only
the time within movement calls exceeding 30 ms by guest
QPC. Zero reported event losses. Of 72066 profile events,
5224 inside such calls, all matched image ranges, 3622
in hal.dll, 982 in ntkrnlpa.exe, 44 in runumd.dll and
10 in runwdm.sys. PID 992 hosted ten services. It had
104 samples in sysmain.dll. TID 2792 of that PID held
3110 of about 5464 scheduled ms, DWM TID 1600 held 885.
The kernel samples do not identify an originating service.
Do not equate the entire host process to SysMain.

Central 60 s, 3190 flips, 3177 paint returns and 3176 ROI
changes. Issue to flip median/p95 9.836/11.318 ms. ROI
intervals p95/p99/max 33.082/65.981/216.946 ms, 65 over
50 ms. QPC -0.000024 percent. Instrumented evidence only.
No service change or new release.

S25 P34. Vista SP2 disk34v Overlay, same 1.16. Added
[DiskIo initiation](https://learn.microsoft.com/en-us/windows/win32/etw/diskio-typegroup2)
to the P33 trace. Vista lacks the later IssuingThreadId
payload. Matched event header thread against current thread
from scheduler events on this single VP. Across the trace
429 of 23195 read and write initiations disagreed. None of
the 20645 reads under TID 2832 disagreed. The thread is
the execution context, not necessarily the original client.

TID 2832 in service host 992 accounted for 4400 of 4736
ReadInit events during slow moves over 30 ms by guest QPC,
3025 of about 4747 scheduled ms and 2927 of 4602 matched
profile samples. Of its samples 2551 in HAL and 22 in
sysmain.dll. TID 432 in the same host had 85 samples in
sysmain.dll and 72 reads during slow moves. DWM thread 1528
had 655 scheduled ms, no read initiations. This directly
connects the dominant scheduled thread to both disk reads
and SysMain execution without assigning all kernel work to
one service. No reported trace loss.

Central 60 s, 3014 flips, 2998 paints and 2997 changed ROI
samples. Issue to flip 9.585/12.146 ms median/p95. ROI
intervals 34.547/66.643/198.724 ms p95/p99/max, 87 over
50 ms. QPC -0.00097 percent. Trace writes and scheduling
overhead included. No acceptance or service changes.

S25 P35. Vista SP2 ide35v, no guest kernel logger. Traced
primary bus master start, service entry, DMA callback bytes
and service return in the development host. Service return
is not the time the guest receives IRQ14. Matched 22209
requests including writes in the 62 s trace. No unmatched
completion. Classified reads by service return inside
SetWindowPos calls over 30 ms by calibrated TSC.

Central 60 s, 45 complete slow calls took 2209 ms. 2110
reads (87.28 MiB) completed in 40 of them. From start to
service 8.43 ms total, service 115.56 ms total. Medians
2.7 and 48 microseconds respectively, service return to
next request median 449 microseconds including guest work.
26 calls with at least 30 read returns took 1519 ms,
including 1959 reads. The sum of spans from first start
to last return was 1422 ms there. Time between requests
is not disk service time. Five calls without any read
returns accounted for 179 ms.

3284 flips, 3279 paint returns, 3279 ROI changes. Issue
to flip 9.017/10.444 ms median/p95. ROI p95/p99/max
33.220/50.412/99.270 ms, 36 over 50 ms. QPC +0.00050
percent. No driver, installed disk or release change.

S25 P36. Rejected an isolated prototype reusing the primary
write VP slice for reads. Vista SP2 slice36v in Overlay,
same 1.16. Central 60 s had 13 complete moves over 30 ms
totaling 463 ms, 82 read returns during seven such moves.
P35 had 45 calls totaling 2209 ms. However, total observed
read traffic fell from 19432 requests and 647.83 MiB to
11849 and 376.11 MiB. Outside slow moves the median read
start to service went from 3.2 to 176.6 microseconds.
These are background workloads, not fixed transfer tests.
Cannot claim equivalent throughput or a net improvement.

3368 flips, 3363 paint returns but only 2745 ROI changes.
Issue to flip 9.139/10.899 ms median/p95. Paint p95/p99
32.898/35.192 ms. ROI p95/p99/max 34.078/50.260/84.834 ms.
34 ROI gaps over 50 ms. Process CPU 59.531 s. QPC vs
calibrated TSC -0.538 percent over the aligned endpoints.
Relative to first move, QPC lag peaked at 374.36 ms at
index 3951, exceeded 10 ms at 58 samples and recovered
by the end. Host-aligned WHP TSC stayed close to host time.
Earlier bound29v also peaked at 185.27 ms at index 3871
with 53 samples above 10 ms despite good endpoint rate.
Sample pairs can straddle preemption. Track sustained
phase error as well as endpoint rate. Need to separate
deadline settlement backlog from VP execution delays.
No production, frozen tree, installed disk or release
changes. Keep immediate read service.

S25 P37. Vista SP2 hb37v, Overlay 1.16 with immediate reads.
Record target minus published Machine time after settlement
and whether the preceding VP crossed the recorded deadline.
128441 samples from 7 s before to 9.5 s after central capture.
Central 60 s median/p95/p99/maximum lag 0.056/1.426/1.768/
5.388 ms. At host capture +63.623 s lag peaked at 178.419 ms
during continuing motion. In the 100 ms beginning at +63.2 s
all 254 VP turns crossed their previous deadline and lag grew
from 28 to 67 ms. At +63.7 s only 3 of 166 crossed, lag fell
from 141 to 84 ms. Guest QPC lag against calibrated TSC
peaked at 174.68 ms at move 4162. This is real device time
backlog despite a central QPC endpoint error of -0.0025
percent. The crossed branch leaves the successor to another
VP turn to preserve interrupt acknowledgement opportunity.

3257 flips, 3253 paint returns and 3253 ROI changes.
Issue to flip 9.486/11.020 ms median/p95. ROI intervals
33.011/50.741/82.587 ms p95/p99/max, 41 over 50 ms.
Diagnostic only, no installed disk changes.

S25 P38. Rejected limiting overdue device budgets to
the already armed wake delay. Vista SP2 dr38v development
Overlay. Of 14532 overdue turns in the expanded trace,
12300 had a larger device budget than the execution slice.
12190 of those returned without crossing the next deadline.
But at +64.0 to +64.1 s all 234 settlements still crossed
the deadline. Device budgets frequently 1 to 14 us, aligned
to a 16 us grid with ports 3F4h and 3F5h active. A 100 us
limit does not address those events. Peak settlement lag
122.703 ms, paired guest QPC lag 114.01 ms. A shorter
stall on one boot does not establish removal.

Central 60 s had 3285 flips, 3282 paint returns and 3279
ROI changes. Issue to flip median/p95 8.722/10.339 ms.
ROI p95/p99/max 33.354/50.925/69.227 ms with 41 over
50 ms. Process CPU 60.719 s. QPC endpoint -0.00026
percent. No production or disk change.

S25 P39. Vista hb39v, immediate reads and normal budgets.
Temporary board diagnostic compared the minimum DMA and
FDC deadline to all other board deadlines. Retained the
minimum, ties classified as other. Pair each prior board
selection with the next Machine settlement. Count signed
phase change, not execution time spent inside a device.
When prior lag was at least 10 ms, 1010 crossed FDC
intervals accumulated 154.21 ms net lag, 1009 starting
with at most 16 us device budget. 133 crossed DMA intervals
added 25.60 ms, other crossed intervals 11.63 ms. 593
non-crossing other intervals recovered 192.40 ms. These
conditional sums can exceed the peak.

Lag peaked at 184.087 ms at +62.094 s while movement was
still running. Guest QPC lag peaked at 180.24 ms at move
4085. The controller's MFM byte period is 16 us. Requiring
a VP turn after every crossed internal transfer prevents
the uncharged host intervals from being settled promptly.
The probe disk was mounted. Do not extrapolate this cost
to a guest without floppy traffic or treat it as explaining
the central 60 s. Keep IRQ and terminal transfer boundaries.

Central 60 s, peak lag 3.130 ms, QPC +0.00015 percent.
3268 flips, 3261 paint returns and 3261 ROI changes.
Issue to flip 9.009/10.467 ms median/p95. ROI p95/p99/max
33.065/51.045/83.053 ms, 38 over 50 ms. No production,
shared component, disk or release changes.

S25 P40. Development-only Vista SP2 hb40v. When a board
deadline strictly precedes other devices, settle individual
due steps while FDC DMA has another byte gated at that time
or the DMA controller has active DRQ. Stop on pending
interrupt, reset, terminal state, earlier device or host
target. No new timer threshold. The trial used copied chip
observations and a single-instance diagnostic marker.
Neither is a production ownership interface.

1153 settlement batches, 6742 extra steps, at most six per
batch. Lag still peaked at 158.851 ms, guest QPC lag at
146.50 ms. Above 10 ms prior lag, only two crossed FDC
intervals added 0.10 ms. Now 1121 crossed DMA intervals
added 155.95 ms. Controller active state can outlive DRQ.
The trial stopped before that work completed.

Central 60 s 3308 flips, 3301 paint returns and 3286 ROI
changes. Issue to flip 8.989/10.800 ms median/p95. ROI
p95/p99/max 33.231/49.715/85.285 ms, 29 over 50 ms.
Process CPU 62.125 s. QPC -0.00078 percent. No release.

S25 P41. Vista SP2 development hb41v. Continued the
deadline walk across DMA controller activity while the
FDC was waiting for its next DMA byte, including after
DRQ dropped. Same stop conditions and original controller
and byte timing as P40. No guessed microsecond threshold.
Observed 96796 extra steps in 1649 batches, maximum 543.
From capture +61.684 to +61.995 s, 1716 settlements and
peak backlog 1.754 ms (rounded up). Peak in expanded
trace 5.370 ms vs P39 184.087 ms. One paired guest QPC
sample deviated by -10.55 ms, no sustained excursion.
The P39 and P41 floppy transfers both occurred after the
central 60 s. No steady frame rate claim from that fix.

Central 60 s 3291 flips, 3283 paints and 3283 ROI changes.
Issue to flip 9.244/10.738 ms median/p95. ROI intervals
32.750/50.532/83.620 ms p95/p99/max, 39 over 50 ms.
Process CPU 62.328 s. QPC +0.00046 percent. Development
prototype only. Require per-machine source qualification,
actual DMA channel ownership, tied deadline exclusion and
terminal, reset, interrupt and no-progress tests before
production. Preserve normal VP turns for unrelated devices.
No provisional global or diagnostic capture as control API.

S25 P42 through P44. Scope e0d4382e13, Shared bf3a4ff072.
RunOS opts into extra bounded settlement only for an overdue
floppy transfer with positive progress, no competing DMA
channel and no other device deadline through that tick.
Reobserve after every step. No change to clock rates or VP
turns for unrelated deadlines. No frozen component changes.

Focused x64 development build in temporary storage. First
standalone test mistakenly omitted the test graph's -UNDEBUG.
The fixture was already failing before the new checks with
NDMA selected and DRQ absent. Restoring the registered test
flag passed all eleven markers including DMA and NDMA cadence,
reset and service. Strict compile and diagnostic link passed.
Integrated deadline tie and progress tests, guest verification
of this implementation and joint qualification remain open.
No new FPS claim.

S25 P45 51af406c1e passed the stationary, isolated and tied byte
checks in the standalone fixture with assertions enabled.

S25 P46. Owner removed the O free-space threshold. Retain temp.ini
limits and the existing media policy. Development Vista SP2 Overlay,
production P43/P44 paths with timing markers, UMD 1.16. First launch
without a live console stopped in firmware. Both subsequent interactive
runs installed, rebooted, completed 4560 movements with composition on
and zero timing-query failures, and powered off normally. No disk edits.

| Central 60 s, 1920x1080 | dual48v | prod48v with console behind |
| --- | ---: | ---: |
| DWM frames / refreshes between in-window move endpoints | 3599 / 3599 | 2416 / 3599 |
| Host scans / Flip requests / paint returns | 3600 / 3298 / 3291 | 3600 / 2246 / 2194 |
| Changed ROI / s | 54.83 | 36.57 |
| Issue to Flip median / p95 ms | 8.176 / 9.870 | 11.229 / 19.992 |
| ROI p95 / p99 / max ms | 32.947 / 49.723 / 68.060 | 50.780 / 67.792 / 100.102 |
| ROI over 33.3 / 50 ms | 129 / 26 | 642 / 170 |
| Machine process CPU seconds | 59.578 | 54.594 |
| QPC vs calibrated TSC percent | +0.00159 | -0.00062 |
| Staging groups / Flush wall seconds | 16510 / 6.927 | 13408 / 5.718 |
| Compare wall / scan wall seconds | 3.269 / 3.513 | 2.945 / 3.083 |

The console remained under both windows in prod48v. Separate workload,
not a paired driver comparison. DWM counters include unchanged frames.
60 Hz host ROI samples can miss or combine paints. Call times include
scheduling. Peak lag during the later floppy burst was 2.512 ms
in prod48v and 2.103 ms in dual48v. First long Flush before central capture
took 206.71 and 243.39 ms respectively. Keep these cold stalls separate
from steady lag peaks of 51.90 and 17.66 ms.

Of 302 dual48v scan intervals without Flip, 13 had outstanding
submissions and 78 had a movement finish between the two preceding
VSync ACKs. Of the remainder, at last ACK 122 were inside 71 distinct
moves, 89 between moves. The 71 calls took 2703 ms total, with only
213 ms in 2994 completed primary IDE read service intervals. In hb41v,
136 such intervals corresponded to 72 distinct calls, median 48.72 ms
per call vs 53.93 weighted by missed intervals. Their 2931 ms included
207 ms in 3533 read services. This does not establish exclusive CPU
cost or prove that moving disk work off-thread would recover those gaps.
The extra console changes the deadline distribution. Of 1354 intervals
without Flip, 734 had outstanding work. Both cadence gates remain open.
No frozen or guest source change. No release or qualification claim.

S25 P47. Same P43/P44 instrumented binary, Win7 SP1 dual48w
Overlay. Installed 1.16, restarted, full native 1920x1080 with
overlapping windows, no console behind. 4560 moves with composition
and zero timing query errors. Normal guest shutdown and process exit.
3600 DWM frames and 3600 refreshes across the aligned move endpoints.
Central 60 s 3400 Flips, 17000 staging groups, 3392 paint returns
and 3392 changed ROI samples (56.53/s). Process CPU 48.047 s.
Issue to Flip median/p95/p99/max 8.647/10.300/11.963/33.008 ms.
ROI intervals 16.731/32.345/34.035/83.817 ms. 97 over 33.3 and
eight over 50 ms. Cold Flush 301.81 ms before central capture.
Guest QPC 59917.75 vs calibrated TSC 59986.95 ms (-0.11536 percent).
QPF 1951679. Outside 0.1 percent. No claim of clock closure.

200 scan intervals without Flip. Eight had work outstanding,
one was in a move, 112 between moves, 79 had a completed move in
the preceding ACK interval. Of those with a DWM frame delta over
one between successive move samples, 160 of 201 spent at least one
refresh interval inside Sleep calls. Zero had a move that long.
For Vista dual48v the corresponding counts are 120 and 67 of 281.
Sleep spans include ready time and preemption. Counter increments
alone do not prove a changed surface or a lost draw. Preserve the
existing workloads. Both meet the internal median and p95 issue
targets here but fail visible pacing. No release or installed change.

S25 P48. Win7 SP1 rtc49w, disposable Overlay diagnostic at native
1920x1080, overlapping pair, WDDM 1.16. No installed change. 4560
moves and no DWM timing errors. QPF 1948486, inferred +0.0483%
against the earlier 1949428 rate, not a guarantee across boots.
3598 frames per 3598 refreshes over aligned guest endpoints. Host
central 60 s, 3406 Flips, 17035 staging groups, 3394 paint returns
and changed ROI samples (56.57/s). Issue to Flip median/p95
8.830/10.144 ms. ROI interval p95/p99/max 32.160/34.360/67.417 ms,
97 above 33.3 and ten above 50. Process CPU 51.891 s.

61440 RTC periodic deadlines, 60906 PF acknowledgements. 534
coalesced. 409 in host settlement after both a GPU wake marker and
a native 70h exit since the unlatched edge. 293 had settlement,
Flush begin/end, GPU wake, 70h exit and another periodic edge in
that order among selected marks. The native index exit alone does
not identify the selected register. GPU notification is concurrent.
From fresh PF to C read median/p95/p99/max 0.0749/1.4051/1.6816/
5.5594 ms. Of 210 intervals spanning multiple composition frames,
66 overlapped a merge. 168 spent at least a refresh interval in
Sleep calls, only 56 of those had a merge. 457 merges in 3173
single-frame intervals. Treat missed multimedia ticks separately
from the remainder of wake latency. No rate change or IRQ replay.

S25 P49. Rejected an extra VP turn between native RTC C
selection with PF set and the following read while a GPU job
was outstanding. Diagnostic only, no change to shared RTC or
production scheduling. Win7 SP1 rtc50w, Overlay 1.16 native
1080p overlapping pair. All 83024 native index samples selected
C. 607 extra opportunities to read, median 38.4 us to read,
p95 79.7 us. 61440 deadlines, 61319 PF acknowledgements, 121
merges vs 534 in P48. Only 13 of 235 intervals spanning multiple
DWM frames overlapped a merge. The reduction did not fix pacing.

4560 moves, composition on, no DWM timing errors. QPF 1942783,
guest QPC +0.342% vs calibrated TSC. 3599 frames per 3599
refreshes over aligned move endpoints. Central 60 s, 3403 Flips,
17019 staging groups, 3396 paints and 3387 changed ROI samples
(56.45/s). Issue to Flip median/p95 9.315/10.661 ms. ROI
interval median/p95/p99/max 16.728/32.589/34.203/52.346 ms,
115 above 33.3 and five above 50. Process CPU 50.844 s. Normal
shutdown. In 197 VSync ACK intervals without Flip, 117 lacked
a new completed move between the preceding and opening ACK.
Median next move start relative to opening ACK was +0.15 ms
across those 197 (signed, includes moves already in progress).
An ACK is not a DWM sampling timestamp. No production adoption.

Also rejected copying compared rows immediately to the leased
writer after the first change instead of the full final copy.
Original scheduling with the P48 markers. Win7 row51w same
Overlay conditions, normal shutdown. DWM on, 4560 moves,
zero timing errors. QPF 1947138, QPC +0.118% against TSC.
3599/3599 DWM frames/refreshes. Central 60 s 3320 Flips,
16605 staging groups, 3309 paints, 3301 changed ROI samples
(55.02/s). Issue to Flip 8.923/11.624 ms median/p95.
ROI p95/p99/max 32.915/34.556/67.142 ms. 129 gaps above
33.3 and twelve above 50. Process CPU 53.313 s. 3600 scan
intervals total 3.848 s vs P48 3.488 s, median 1.030 vs
0.975 ms. Scan end to ACK median 0.614 vs 0.596 ms. No
evidence of benefit. Both scratch candidates excluded.
Production and test line delta zero. Joint qualification pending.

S25 P50. From P48, before the first observed 70h, RTC C,
control access or ACK mark after scan end, median 0.427 ms for
3394 produced scans and 0.063 for 206 unproduced. To VSync ACK
0.603 and 0.197 ms total. Includes frame validation, notification
on publication, VP entry and guest execution, not validation cost
alone. No frozen change.

Win7 SP1 async52w, native 1080p overlapping pair, Overlay 1.16.
Discarded scratch source with outdated filter_count location after
compile failure. Used current layout. Unlike P22, on worker-owned
Flush the Machine returned to other work without joining the worker.
Retained serial immediate context access, query, readback and ordered
completion. 10112 background dispatches, median dispatch latency
0.025 ms, 11340 service calls returned with worker still active.
16776 Flush returns, 8.141 s summed call spans on both threads.
4560 moves, composition on, no timing errors. Normal shutdown.
QPF 1948593, QPC +0.043% vs calibrated TSC, DWM 3600/3600.
Central 60 s, 3354 Flips, 16775 staging groups, 3343 paints and
3343 changed ROI samples (55.72/s). Process CPU 49.156 s. Issue
to Flip median/p95 8.288/9.907 ms. ROI p95/p99/max 32.959/34.376/
66.812 ms, 121 above 33.3 and eight above 50. 925 RTC periods
coalesced. Shorter issue path than P48 did not improve visible
pacing. No adoption, release, installed change or code delta.

S25 P51. Win7 SP1 edge53w, 1.16 diagnostic Overlay. Native
1080p overlapping pair. An earlier device deadline serviced
before a due display edge deferred capture until the next turn
1414 times. Remaining delay request median 208 us. Rejected,
including the risk of added display latency under backlog.
Normal shutdown, 4560 moves, no DWM timing errors. QPF 1946904,
QPC +0.130% vs calibrated TSC. 3599/3599 frames/refreshes.
Central 60 s 3382 Flips, 16908 staging groups, 3371 paints,
3369 changed ROI samples (56.15/s), 51.141 CPU seconds.
Issue to Flip median/p95 9.135/10.765 ms. ROI p95/p99/max
32.574/34.193/68.435 ms, 102 over 33.3 and five above 50.

Independent completion audit found that promoting a prepared
colour surface from the spare slot can change dimensions without
allocating. A subsequent same-format depth draw could reuse an
old-size depth, upload and staging set. Drop that set at successful
promotion if either dimension changes. Keep same-size reuse,
the normal allocation path, ordered colour and depth publication,
and separate completion acknowledgements. No extra state, API,
thread or allocation. Existing source_clear rejects full strips
before additional source forwarding, no duplicate check needed.
Windows hardware scanout-check gpu passed with 4x4 D16, cached
4x5 colour, two submitted draws, ordered ACKs, pixel check and
depth invalidation. Production +4 lines, tests +16. No performance
claim from the independent fix. Joint release still pending.

S25 P52. Packed desktop atlas. Match both affine coordinate
outputs and unit W before bounding each independent instance.
Check actual VRAM including DMA writes. Keep a single union upload
on any change and full fallback for unproven programs. No cross-draw
ownership extension. Hardware scanout-check gpu passed both layouts,
swapped axes, translation, final tile edits, unused gap, changed
shader and changed projection. Production +99/-12, tests +90 lines.
No protocol, lifetime, queue or dependency change.

Development 1.16 Overlay, native 1080p overlapping pair. Win7
atlas54w identified two batches of 110/120 instances per typical
Flip. A single narrow strided union (atlas55w) increased 1357x780
verification from 1.766 to 3.219 s. Disjoint checks in atlas56w
took 0.523 s over 6873 calls. Vista atlas56v still took 1.608 s
over 6562 checks. Its separate diffuse output layout identified
in atlas57v gave 0.526 s over 6621 calls in atlas58v. These wall
intervals exclude bound calculation. Win7 predates the added W
guard and diffuse matcher. Both paths require final qualification.

Central 60 s atlas56w/atlas58v. 4560 moves each overall, no DWM
query errors, normal shutdown. Aligned DWM frames/refreshes
3598/3599 and 3599/3599, QPC vs TSC +0.103% and -0.0004%.
17184/16568 staging groups, 3435/3311 Flips, 3429/3303 paints,
3429/3302 changed ROI samples (57.15/55.03 per second).
Process CPU 48.563/57.125 s. Issue to Flip median/p95
8.192/9.302 and 7.864/8.898 ms. ROI gaps p95/p99/max
19.027/33.909/51.451 and 33.000/49.769/101.211 ms.
82/130 above 33.3 ms and 5/27 above 50 ms.

164/289 scan intervals without Flip. Only four each already had
work outstanding at the next scan. At VSync ACK 80/88 intervals
had no completed move since prior ACK and were between calls,
0/118 inside a move (Vista median 50.301 ms, weighted by missed
intervals), 80/79 had observed a completed move. This distinguishes
missing submissions from GPU latency, not the reason for a late
application. Full pacing, input and idle goals remain open.

S25 P53. Native Win7 SP1 sync59w diagnostic Overlay with all
P52 guards. Same overlapping pair. For diagnosis only, use
D3DKMTWaitForVerticalBlankEvent instead of multimedia pacing.
4560 moves, no wait or DWM timing errors, composition active,
normal shutdown. Not a replacement workload. Central 60 s,
3585 application calls completed, 3599/3599 DWM increments
between endpoints, 3139 Flips, 15699 staging groups, 3118
paints, 3116 changed samples (51.93/s), process CPU 45.750 s.
Issue to Flip median/p95 8.732/10.478 ms. ROI p95/p99/max
33.725/35.135/67.131 ms. 240 over 33.3, 12 over 50.
QPC +0.226% vs calibrated TSC. Atlas checks 0.527 s over
6279 calls. No further code delta.

Of 3597 VSync ACKs before 59.96 s, 459 lacked a following
Flip within 16.667 ms. For 456 of these the next movement
returned before any subsequent board submission. Median move
start/end and submission relative to ACK in the 459 were
0.12/0.80/17.41 ms. In the other 3138 median first submission
was 0.36 ms, next move start 8.38 ms. ACK does not mark the
instant DWM sampled updates. Changing the application wake
source alone did not solve missed updates. Keep original
workload, distinguish actual scan deadlines in S28.

S25 development checkpoint. Ordered two-slot issue, recovery,
pixel checks, DMA timing and POSITIONT evidence above feed the
joint gate. Coverage is conditional, not general GPU residency.
S26 remains open by owner decision on frozen presentation.
Proceed to S27 without releasing or signing off the open gates.

## S27 GPU execution and scheduling

P1 980075963c. Development 1.16 Overlay, native 1920x1080
overlapping windows, Glass on. Original timed motion, 4560 calls
each, zero timing query errors and normal shutdown. P2 uses
existing asynchronous timestamp/disjoint sampling and host PDH
GPU Engine utilization. Include only complete consecutive counter
intervals inside central 60 host seconds. Weight by actual elapsed
time and separate RunOS PID from other clients of the same engine.
No extra Flush or blocking timestamp collection. No release claim.

| Metric | Win7 SP1 eng27w | Vista SP2 eng27v |
| --- | ---: | ---: |
| Counter intervals / seconds | 59 / 59.445 | 58 / 58.482 |
| Process 3D engine mean / peak interval % | 3.763 / 4.154 | 4.468 / 4.887 |
| Other clients same engine mean % | 2.623 | 3.322 |
| Median GPU spans by group, us | 199/61/134/52/193 | 114/22/273/27/351 |
| Valid sampled groups by position | 198/202/198/200/201 | 194/191/194/192/192 |
| Flips with five groups / all | 3396/3397 | 3276/3284 |
| Staging groups / Flush wall s | 16989/7.502 | 16428/7.383 |
| Shadow checks / upload calls wall s | 1.423/0.699 | 2.210/0.900 |
| Scan / paint calls wall s | 3.562/0.901 | 3.490/4.314 |
| Machine / process CPU s | 36.781/48.297 | 48.109/59.094 |
| VP wall / runtime / hypervisor s | 31.417/12.949/4.661 | 28.560/17.094/6.851 |
| Native PM reads / I/O | 24/149393 | 377780/754591 |
| QPC vs calibrated TSC % | +0.0559 | -0.0022 |
| DWM frame / refresh delta between move endpoints | 3598/3598 | 3600/3600 |
| Issue to Flip median / p95 ms | 8.100/9.027 | 8.559/9.888 |
| Paint returns / changed ROI | 3392/3392 | 3271/2822 |
| ROI changes per second | 56.53 | 47.03 |
| ROI p95 / p99 / max ms | 32.339/34.139/51.201 | 33.984/64.517/200.895 |
| Gaps above 33.3 / 50 ms | 94/4 | 263/53 |

GPU spans include commands around Draw and staging, not entire
frame utilization. Positions are independently sampled. No sign
of sustained 3D engine saturation. One-second intervals cannot
exclude short scheduling stalls. CPU, VP and call intervals overlap.
S8 fence notification and S25 worker alternatives did not justify
new synchronization. Retain P52 and ordered completion.

255 Vista intervals between ROI capture starts contain two paint
returns, only 20 between capture ends. No such start intervals
on Win7. External sampling and window painting interact, so do
not claim that every missing sample was a lost guest frame.
Vista nevertheless has a real 198.178 ms Flip gap beginning
at +46.077 s. Twelve scans, first board submission +189.21 ms,
first move start in the gap +182.50 ms. Surrounding 207.002 ms
counter window includes 12649 PM reads at one HAL IP, 13278 I/O,
149.415 ms VP residence, 86.966 ms runtime including 48.161 ms
hypervisor and two HLT. Not exclusive timer cost. Separately 43
Vista moves exceeded 30 ms vs none Win7. Continue S28 attribution.
No production, test or installed asset delta for this measurement.


## S28 Composition cadence and long gaps

P1 f9e029b7c6. P2 revisited existing DWM counters. Identify
runs of consecutive distinct cFrame observations advancing two
refreshes per frame. Use the middle of long runs, excluding
250 ms at each end, and intersect with central 60 s of host
events. Scan crossings mean an S mark between first board
submission and Flip. They do not establish the guest deadline.

* atlas54w from movement 3191 to 3499, approximately 5.17 s.
  Two seconds before, median issue to Flip 9.990 ms, 9/104
  crossing. During, 19.777 ms, 99/140 crossing. Next two
  seconds 9.610 ms, 0/111 crossing. Around entry, issue to Flip
  grew from 10.1 to 20.4 ms with five groups unchanged, summed
  Flush calls 2.67 to 2.37 ms. The fourth ACK was followed by
  a 10.29 ms gap until scan before the fifth submission.
* prod48v including Console, from movement 1591 to the last
  observed frame. Prior median 10.605 ms and 9/103 crossing.
  During, 18.168 ms and 703/1143 crossing. Another 229 had
  multiple ACKs with work starting after the last. disk34v
  recovered after about 5.5 s, from 88/144 crossing and median
  18.341 ms to 0/95 and 9.450 ms in the next two seconds.

These transitions support the prior UMD and HLT measurements.
Increased elapsed time includes waiting across refresh while
the last group has not been submitted. It is not a uniform
increase in rendering work. Recovery did not require reset.
No assumption of a private DWM threshold or fixed timeout.

Track a pending row span for each reusable writer identity.
Only the current lease is accessed. First use, unknown identity,
empty frame sequence or a new raster copies the full frame.
Reset, VGA and mode changes discard the previous raster.
Unmodified rows are already valid in that slot. The comparison
still covers CPU and DMA changes, palette, gamma and 16-bit
conversion. No second image, retained lease, added worker, timer
or change to the frozen publisher. A miss beyond cache capacity
also copies all rows. Sparse-row coverage cycles 12 publications
with pitch padding and alpha-only writes. Windows draw, scanout
and gpu executables passed including held frame and invalidation.

Diagnostic Win7 span28w with a single-instance scratch ledger,
60 Hz full frame sampling. 644634 rows across 3363 images, 17.75%
of a full copy. Scan wall 2.813 s vs 3.562 s eng27w. 3366 Flips,
3363 paints, only 2759 changed samples. 692 intervals between
capture starts contained two paint returns. Issue to Flip median/
p95 8.672/10.273 ms. ROI p95/p99/max 34.182/50.486/83.913 ms.
No interpretation as increased frame rate.

Integrated per-Machine implementation. For the diagnostics below
read only the same 540x160 motion region at 120 Hz. Keep the
entire 1920x1080 desktop visible and the guest timer workload
unchanged. Capture methods differ, not paired speedups.
Vista SP2 fin28v, 3591 scans, 3285 Flips, 3239 paints and 3236
changed samples in 60 s. Scan wall 2.769 s vs eng27v 3.490 s.
Issue to Flip 8.463/10.936 ms. ROI p95/p99/max 33.220/50.577/
516.073 ms. 154 over 33.3 and 42 over 50. Process 59.938 CPU s.
DWM 3600/3600, QPC +0.00085%. 57 moves above 30 ms.

At +41.399 s a 177.250 ms Vista Flip gap included 161.316 ms
inside Flush1 while external capture also stalled. Another
518.126 ms paint gap at +42.274 s included 31 Flips, 31 new
frames, no intermediate window invalidation call. Do not blame
GPU execution or infer a frozen component defect from these data.

Win7 SP1 wrap28w, a link probe also records incoming frame
sequences. 3600 scans, 3091 Flips, 3079 consecutive sequences
and 3079 invalidations, 3078 paint returns in the central
window. 3079 distinct ROI samples (51.32/s), intervals p95/
p99/max 34.155/50.547/83.750 ms, 263 over 33.3, 47 over 50.
Scan wall 2.755 s vs 3.562 s eng27w. Process 47.703 CPU s.
15458 staging groups, 7.710 s Flush and 1.494 s comparison.
Issue to Flip median/p95/p99/max 9.474/15.017/20.765/29.626 ms.
DWM 3311/3600, QPC -0.06234%. No central move above 30 ms.

Two refreshes per composition persisted from move 3368 until
the end of motion. Five groups at 9.8, 16.2, 17.1 and 14.3 ms
before entry. Across 279 central half-rate intervals median
previous Flip to first issue 19.871 ms, issue to Flip 12.662 ms,
128 crossed scan and 94 started after multiple ACKs. Faster
scan alone does not restore cadence. Both guests remain below
target. Development evidence only, no change to S29 scope.

S28 P2 7dbee2bda4. P3 rejected charging all elapsed host
service since settlement to a future relative timer at arm.
Keep the existing overdue edge opportunity and IDE write
slice. Scratch Win7 SP1 due28w, same full 1080p Overlay pair,
120 Hz ROI. Normal shutdown. No installed or production delta.

DWM 3600 frames per 3600 refreshes. Issue to Flip 8.157/9.919
ms median/p95. 3233 Flips, 3226 paint returns and 3226 changes
(53.77/s), gaps p95/p99/max 33.390/34.634/67.097 ms. 176 over
33.3 ms and eight over 50. Process 48.672 CPU s. QPC +0.267%.
Only 3396 central moves, none above 30 ms. Of 61440 RTC edges
3475 merged vs 825 in wrap28w. 2416 merges followed timer
wake in host settlement vs 13, of which 1711 vs 11 already
observed an RTC index. Earlier cancellation can split index
and acknowledgement. No assertion of timer causality on every
edge. The diagnostic charge tag overlapped GPU query numbering,
so no summed savings from that tag. The independent RTC,
refresh, timer wake and window counters are unaffected.
Keep the S14 acknowledgement protection. No 60 Hz claim.

S28 P3 19cc42defe. P4 joins recorded first issue, Flip request
and retrace. Classify each central scan once. Flip means at least
one request since the preceding scan. Pending means no Flip but
a board submission more recent than the last Flip. Otherwise,
classify by whether SetWindowPos returned between the last two
VSync ACKs. ACK is not the exact DWM sampling instant. Positions
use guest TSC against the host VP timeline. No new guest runs.

| Diagnostic | Scans | Flip | Pending | No return | Return |
| --- | ---: | ---: | ---: | ---: | ---: |
| Win7 wrap28w before move 3368 | 3025 | 2804 | 52 | 95 | 74 |
| Win7 wrap28w from move 3368 | 575 | 287 | 132 | 14 | 142 |
| Win7 atlas56w | 3600 | 3436 | 4 | 80 | 80 |
| Vista fin28v | 3591 | 3285 | 23 | 204 | 79 |
| Vista atlas58v | 3600 | 3311 | 4 | 206 | 79 |

During half cadence, 128 of the 142 returns were after the
last Flip. Neither outstanding GPU work nor missing moves
alone explains this. Before half cadence, for the 95 intervals
without a return the next call began a median 0.17 ms after
ACK, returned 1.15 ms after ACK, with the next board issue
16.48 ms after ACK. In atlas56w these medians were 0.16,
1.16 and 16.55 ms. Work near the edge can miss a composition
cycle even with low board latency. No claim all moves must
produce independent content.

In Vista fin28v, 128 of the 204 no-return intervals straddled
a move at ACK. In separate scheduler traces et26v, life26v
and own26v, 130, 123 and 145 such intervals included 111,
100 and 114 in calls over 30 ms with over 30 ms switched out
Ready. Limit analysis to intact records before index 4402.
One call can cover multiple ACKs. Scheduled time includes
interrupts and host effects. The samples distinguish being
ready from blocking on a graphics completion.

Align primary read DMA command to service return spans in
ide35v to the scan interval containing service return. 3285
intervals with Flip contain 15077 reads. 213 no-return,
96 return and six pending intervals contain 3586, 729 and
39 respectively. Of these 315 intervals without Flip only
19 reach 2 ms summed read spans, maximum 3.149 ms. These
spans include host work before service and exclude interrupt
delivery and subsequent guest execution. Keep immediate DMA
read service. The P34 service thread and P35 short transfers
support scheduling pressure, not a 30 ms host read.

No product or test changes in P4. P2 RunOS production +51/-12
and tests +22/-20. Only the incoming writer is modified.
Existing colour comparison and conversion still own format
semantics. Bounded private state, no new allocation or output
ownership. Tests include sparse rows and pinned frames. Single
owner and existing layer boundaries retained. No change to the
guest driver, installed disks, shared components or release.

S28 P4 0ea02daedf. P5 measures the supply of distinct
positions in the existing central 60 s. Model a consumer
with fixed phase, one slot each 1000/60 ms, no backlog.
Allow each move to supply one position anywhere between
entry and return. Include partial slots at both edges.
For each phase, assign each ordered call the first free
overlapping slot. A later assignment cannot help a subsequent
call because calls are serial. Evaluate between every pair
of consecutive endpoint phases modulo the period including
the wrap boundary. Maximize over phase separately per file.

| Overlay | Max occupied slots | Per second |
| --- | ---: | ---: |
| Win7 atlas56w | 3552 | 59.20 |
| Win7 eng27w | 3536 | 58.93 |
| Win7 wrap28w | 3488 | 58.13 |
| Vista atlas58v | 3447 | 57.45 |
| Vista eng27v | 3420 | 57.00 |
| Vista fin28v | 3402 | 56.70 |

Even optimistic fixed-phase sampling of these call intervals
misses 3570. This is not an upper bound on asynchronous DWM
or on a different execution. The call interval need not
contain compositor consumption. In particular do not subtract
these estimates from a frame count to obtain lost frames.
A stable remedy has to address guest scheduling as well as
submission. Do not retime the workload, smooth by replay,
adjust refresh or count duplicate positions. No new run,
build, driver, disk, source or test change. S28 remains open.

### S28 resumed after the DLL migration

The private Windows probe now stages nxvm64 with runoswhp and selects
Overlay explicitly. Machine events come from the DLL and KVM paint from
the executable. The Win7 overlapping 1080p motion window nx28w recorded
3444 Flips and 3434 distinct observed updates in 60 seconds. Visible
interval p95/p99/max were 25.829/40.949/58.844 ms. Board submission
to Flip p50/p95 was 8.270/9.191 ms. VP samples cover the central window
but truncate later. This is diagnostic evidence only.

The scheduled VP sometimes entered with the current budget yield already
pending under the timer lock. In 910 GPU wake sequences with no active VP
and a pending request on entry, wake to settlement p95 was 1.239 ms.
Review the Shared entry boundary separately. Retain active cancellation,
direct executor use, device clocks and the next budget. A shorter wake
path alone cannot establish the cause of sustained half cadence.

### S28 scheduled entry and deadline order

Private x64 diagnostics, 60 s central motion windows, native 1920 by
1080, overlapping windows and composition enabled. The 120 Hz host
region sampler measures changes, not physical presentation timestamps.
Intervals are in ms. No old build was run.

| Candidate | Guest | Flip | Visible/s | p95 | p99 | Max | Over 50 | Issue to Flip p50/p95 | CPU s |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | ---: |
| yield28w | Win7 SP1 | 3406 | 56.62 | 26.404 | 40.922 | 84.446 | 6 | 7.983/8.978 | 50.547 |
| yield28v | Vista SP2 | 3333 | 55.47 | 32.329 | 49.492 | 85.135 | 25 | 7.786/9.238 | 56.953 |
| settle28w | Win7 SP1 | 3428 | 57.03 | 26.146 | 34.181 | 67.190 | 4 | 7.723/8.570 | 50.203 |
| settle28v | Vista SP2 | 3344 | 55.52 | 32.311 | 50.441 | 100.543 | 38 | 8.227/9.878 | 58.938 |

The private WHP budget check avoided 940/1927 native entries. For
845/1478 GPU wakes followed by an observed inactive VP and a skipped
entry, settlement p95 was 0.047/0.092 ms. Machine and polling smoke
passed, including yield before entry and resumption. No new interrupt
or timer, public API, clock scaling or synthetic VP event. Keep this
race fix. DWM frame/refresh deltas were 3599/3599 and 3596/3596.
QPC rate errors were +0.1761% and +0.00025%. Of 3599 complete scan
intervals, 193/262 had neither a new first issue nor a Flip. Port
70h alone cannot identify which RTC register the guest selected.

Moving GPU service before settlement reduced pending periodic overlaps
from 315 to 246 on Win7 but raised them from 267 to 324 on Vista.
The Vista tail and CPU also worsened. Reject that order. Of the 324
overlaps, 110 included a skipped entry between host settlements without
a logged port 70h access. This does not prove zero guest progress.
Both samples retained a 1:1 DWM counter ratio, which does not count
distinct frames. Neither proves sustained recovery or meets the gate.
S28 stays open. S29 joint qualification and publication have not run.

### S28 host and application timing

After Shared d43cdc7432, review the retained yield28w/v streams.
The two 60 s windows contain no consecutive distinct DWM observations
with two refreshes per frame. No first board issue for at most three
and four successive scan intervals respectively. A full-rate DWM counter
does not show content availability. The earlier sustained 2:1 case
remains a separate failure mode.

For each actual scan interval, shift all boundaries by the same offset
from -16.6 to +16.6 ms in 0.1 ms steps. Greedily assign each serial
SetWindowPos interval at most once to the earliest overlapping free
interval. Optimistic maxima among the sampled offsets are 3529 and
3436 positions in 3599 intervals. Exact unshifted return occupancy
is 3448 and 3272. This model cannot determine where DWM samples a
position or constrain a different run.

Vista recorded 55 moves of at least 30 ms totaling 2707 ms. In 52
of them, 3060 serviced primary DMA intervals overlapped the move.
Their full service spans sum to 384 ms including boundary overhang.
Do not attribute the balance to storage. Win7 had no such slow calls.
No change to the application, guest service priorities or disk policy.
Do not repeat S25 P36 read deferral or P49 RTC selection deferral.

Manual staging now describes the actual host/DLL pair, configuration,
memory units, Overlay selection and optional kit path. Checked against
the product parser, the integration staging helper and the two real
Overlay launches. No installed media writes or new acceptance claim.

### S28 posted filter experiment

Retained yield28w has 2949 and 2119 posted BLITs after groups one
and three before collection. These consume guest-visible data. Vista
yield28v has 1745 and 3132 posted filter lists there, plus 1118
single linear filters after group one. Source views can begin part
way into the previous target at its pitch. Equal-base forwarding
does not cover those views.

In an isolated build, translate aligned contained source views at
equal pitch into the pending target, seed missing bands and keep
ordered ACK and guest publication. The GPU unit probe passed offset
and clipped views, two filters, single filter and pitch fallback.
Vista SP2 filter28v Overlay, 1080p overlapping windows, Glass enabled,
central 60 s, normal shutdown. 1429 prepared groups, 4142 source
regions totaling 120228624 logical bytes including unfilled bands.
No target creation during capture. 2983 Flips, 2975 paints, 2976
visible changes (49.60/s), gap p95/p99/max 33.912/50.293/117.339 ms,
286 above 33.3 ms and 32 above 50 ms. Issue to Flip median/p95
11.720/13.216 ms. Process CPU 62.531 s. DWM 3601/3601, QPC
+0.0019 percent. 3723 periodic overlaps in 61440 edges.

Within that sample 1751/1033/198 complete intervals with zero/one/two
prepared groups show issue to Flip medians 11.847/11.628/11.088 ms
and summed Flush medians 3.244/3.285/3.222 ms. Total Flush calls
occupied 9.749 s vs 6.442 s in retained yield28v. These are wall
spans, not GPU time. The strata have different work and scheduling.
Cannot assign the regression to forwarding or assume a speedup.
Do not merge the prototype. No workload or installation changes.

### S28 Machine thread at submission

Vista SP2 meter28v uses the retained driver path with thread cycle
and logical processor samples bracketing Flush. Private Overlay,
native 1080p pair, Glass on, 4560 moves, DWM errors zero, S5 exit.
Central 60 s DWM 3599/3599, QPC +0.00024 percent vs calibrated
TSC. 3339 Flips, 3331 paints, 3332 changes (55.53/s), visible
gap p95/p99/max 32.811/50.088/85.105 ms, 128 above 33.3 ms and
35 above 50 ms. CPU 56.156 s. Issue to Flip median/p95 7.611/8.880
ms. Of 261 intervals without Flip, 260 also lack a first issue.

16708 Flush spans, median/p95/max 0.367/0.506/1.170 ms, median
399998 thread cycles. 5151 changed logical processor between
samples (median 0.383 ms vs 0.354 to 0.365 by stable processor).
This includes driver work and possible waits. Neither equate
cycles to GPU time nor infer that pinning would remove stalls.

Independently classify 3598 interior scan intervals by first board
issue. At their start, measure age of last SetWindowPos return.
Check prior scan for IDE transfer or RTC pending overlap. Count
slow moves intersecting either scan at 30 ms and above.

| Capture | Issue | Intervals | Age median ms | In call at start | Prior IDE | Prior RTC | Slow move |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| meter28v | yes | 3337 | 6.227 | 198 | 1904 | 183 | 121 |
| meter28v | no | 261 | 18.094 | 124 | 176 | 27 | 106 |
| yield28w | yes | 3405 | 5.562 | 75 | 190 | 273 | 0 |
| yield28w | no | 193 | 15.928 | 0 | 22 | 28 | 0 |

Columns overlap. Without any of the last three observations,
68 Vista and 147 Win7 silent intervals remain. Next move begins
a median 3.354 and 1.987 ms after the silent interval starts.
Do not classify all gaps as late GPU work. No CPU affinity,
priority, clock or service changes. Production and test LOC delta
zero for this evidence. S28 remains open.

### S28 composition transitions and Vista preemption

Read 44 completed guest motion buffers with the six DWM counters
after word 36500, monotonic late counts and submitted within 30 of
frame. Exclude incompatible scheduler layouts. Collapse repeated
frame observations. Count consecutive advances where refresh delta
equals twice frame delta, at least 12 frames, including startup
and tail outside the central window. This is a descriptive screen.

18 runs across 14 files. Win7 observed returns after 145, 145,
151, 151, 153, 153, 156 and 158 frames. wrap28w still at half
cadence after 608 frames at end of record. Vista wide24v resumed
after 149, 417 and 194 frames. Six other Vista episodes run to
the last observation, including filter28v after move 4229.
Late frames in the preceding 60 moves range from zero to 25.
wrap28w added 11 before entry and just one over the 608 frames.
Zero new late counts during 150 or more half-rate frames did
not guarantee recovery. No fixed time or late-count rule inferred.

Four earlier Vista scheduler captures, central complete moves longer
than 30 ms by TSC. Longest interval off CPU in Ready state for
47/47 et26v, 38/38 life26v, 51/51 own26v and 56/56 svc26v.
191 WrPreempted and one WrDispatchInt. Do not infer service
ownership from the first switch alone.

Vista SP2 sched28c, diagnostic Overlay, hardware composition on,
4560 moves, zero timing errors, normal S5. Initial elevation missed
and a later malformed launch concatenated two commands. Discard
sched28v/b. The second screen reader overlapped the first 34.49 s
of sched28c. Use only for diagnosis. 3429 Flips, 3418 ROI changes,
gap p95/p99/max 25.552/40.977/149.726 ms, CPU 51.813 s.
The VP buffer ends 66.39 s after central start. ETW start, stop and
lost counts zero. In the central 60 s, ten slow moves. In nine the
longest Ready interval started with a switch from priority 8 to
DWM at 15. The thread switching back to the mover belonged to
WMIADAP twice and a shared service process seven times. The other
switch was 8 to 10, sidebar then Explorer at return. Thread IDs
use snapshot mapping. No proof of continuous execution by any
one service. Keep guest policy and single VP intact.

FRAME_REMAINING reads use Q16 values 0 through 65536. The shared
diagnostic tag also carries GPU durations with a nonzero high
byte. All 4658 records across the session have a nonzero high
byte, hence no such raster read. Do not change the raster clock
on this evidence. No production or test source changes in P10.

### S28 completed GPU wake before VP entry

An auto-reset signal can already be present when Machine registers
the next threadpool wait. A callback then cancels the new VP slice,
sometimes before entry. During that turn another RTC edge can meet a
pending periodic flag. Consume an already signalled wake once on the
Machine thread before selecting halted wait or execution. A later
signal still reaches the listener. Query, Map, guest publication,
interrupt, reset and ordered promotion retain their existing owner.
A stale wake alone cannot complete a query. No added timer, polling
loop, shared changes, worker, persisted state or guest policy.

Native 1080p, overlapping motion, Glass, Overlay, WDDM 1.16.
Win7 SP1 drain28w exercised the inline candidate before extraction
to the Machine GPU helper. 659 immediate consumes. Central 60 s,
3483 Flips, 3481 paints and 3481 ROI changes (58.02/s), interval
p50/p95/p99/max 16.687/18.625/33.599/66.967 ms, 46 over 33.3
and three over 50. Process CPU 48.359 s. Issue to Flip 7.992/8.746
median/p95. All 117 intervals without Flip also lack first issue.
DWM 3599/3599. QPC -0.156 percent, not within tolerance. VP
counters end at 59.749 s. No FRAME_REMAINING read. S5 exit.

In yield28w, 315 coalesced RTC edges at 1024 Hz represent 307.62
ms. Central movement endpoints trailed their nominal schedule by
307.40 ms. In drain28w the values were 134, 130.86 and 131.05 ms.
QPC led by 105.62 ms then lagged by 93.34 ms relative to TSC.
Motion uses multimedia time. Clock calibration and delivery jitter
are distinct. The earlier sample is retained evidence, not a paired
estimate of savings. No rerun of an old image.

Vista SP2 resume28v used the extracted helper. 466 immediate
consumes, 112 RTC overlaps (109.375 ms), motion excess 108.083 ms.
3385 Flips, 3374 paints, 3375 changes (56.25/s), visible gaps
16.721/18.594/49.663/199.345 ms, 91 above 33.3 and 28 above 50.
CPU 55.547 s. Issue to Flip p50/p95 7.665/8.999 ms. DWM
3599/3599. QPC -0.00139 percent. 209 intervals without first
issue, five with issue but no Flip. No raster register reads.
Both guests completed 4560 moves without DWM timing errors.
Neither establishes stable 60 Hz. Normal shutdown.

During a 200.36 ms Flip gap, twelve scans and one first issue.
Move 3922 spent 192.34 ms in Sleep calls before entry, 3.07 ms
inside. The surrounding 200.26 ms VP counter span recorded
151.39 ms residence, 86.21 ms runtime including 48.17 ms
hypervisor, 12639 PM reads and 13304 IO intercepts. Compare
12649 in the S27 gap. No exclusive PM attribution. Win7 move
1684 spent 51.19 ms in Sleep calls, zero PM reads in the
surrounding 65.10 ms. Keep the worst samples.

Production +14 lines and GPU test +7. One Machine helper, one
existing event and no guest ABI, new allocation or parallel policy.
The bounded real-device test consumes the initial signal, checks
that an absent wake preserves halt and pending work, then restores
the wake and checks resume plus the existing completion contract.
Targeted GPU checks, RunOS structure and diff passed. No installed
media writes. S28 remains open before joint qualification.

### S28 P12 Vista timer callers and absent board work

For 3598 interior refresh ACK intervals in drain28w and resume28v,
117 and 216 lacked a first board issue. In 77 and 196 the preceding
interval also lacked a move entry. Only 15 and 12 overlapped a
preceding RTC merge. ACK and scan boundaries differ. Do not sum.

Vista SP2 caller28v used the same candidate on Overlay, sampling
one in 128 native PM reads. Bounded stack top and ascending x86
frame links with WHP read translation and ordinary RAM only.
118 module bases from the guest PSAPI. Names by preceding base,
not symbolized functions or proof of every return. Native 1080p,
Glass enabled, 4560 moves and no timing errors, normal S5.
During 60 s, DWM 3599/3599, QPC +0.00009 percent, 161 RTC merges.
3325 Flips, 3317 paints and 3317 changes (55.28/s), CPU 56.984 s.
Visible p50/p95/p99/max 16.745/32.394/50.235/199.382 ms.
136 above 33.3 and 36 above 50. Issue to Flip 7.932/9.090/10.273/
12.627 ms. Scan max 18.046 ms. 271 scan intervals without a first
issue, three with issue but no Flip.

Of 2932 samples the frame after the HAL pair mapped to ntkrnlpa
1787, partmgr 759, dxgkrnl 346, tcpip 34, e100b325 five and fdc
one. During the 200.129 ms Flip gap at 59.498 s, 98 samples.
97 returned through ntkrnlpa+44e91. 41 and 40 included fileinfo
at +5f51 and +5fb1 then +66d2 and +6f2b. Only one included
ecache. Move 3935 took 200.721 ms inside SetWindowPos, unlike
resume28v before the call. This suggests competing kernel work,
not an exclusive time charge or proof the move called fileinfo.
No service changes. Diagnostic only, production and test LOC
unchanged. S28 open.

### S28 P13 independent-coordinate filter

Vista SP2 uses eight separate UVs and scalar weights. Match all 21
pixel instructions, including the final alpha and colour blend.
Reuse psFilter. Only narrow verification for the exact 13-instruction
affine vertex transform with unit output W, clamped sampling and
the existing texture and vertex guards. Compare current guest bytes
in the union of all taps. Preserve later visibility outside the box.
No protocol, scheduling, ownership, upload order or Fence change.

Private native 1080p overlapping Glass Overlay, 1.16. Both captures
completed 4560 moves with composition on, zero timing errors, S5
exit. Central 60 s. No old binary rerun. unpack28v selected the
pixel program, but compared integer register bits to floating point
one and never narrowed the texture. Corrected by reading the float
layout. bound28v omitted auxiliary port, texture metadata and wake
tags. Other inputs varied, including a 1920-wide texture height.
Wall intervals include host scheduling. Do not infer paired gains.

| Metric | unpack28v | bound28v |
| --- | ---: | ---: |
| 960x273 compares, bounded | 6751, 0 | 13582, 13582 |
| Same content hits | 0 | 4924 |
| Compare and shadow wall ms | 1081.81 | 128.20 |
| Issue to Flip median / p95 ms | 7.534 / 8.474 | 7.079 / 8.031 |
| DWM frames / refreshes | 3599 / 3599 | 3599 / 3599 |
| Flips / paints / ROI changes | 3377 / 3370 / 3369 | 3395 / 3392 / 3393 |
| Changes per s | 56.15 | 56.55 |
| ROI p95 / p99 / max ms | 32.060 / 49.866 / 68.160 | 18.688 / 48.775 / 82.788 |
| Above 33.3 / 50 ms | 105 / 29 | 90 / 22 |
| Process CPU s | 56.891 | 56.141 |
| RTC merges | 242 | 159 |

Bounded verification repeats at another draw because it does not
authorize reuse of the whole image. All 205 complete scan intervals
without a Flip lacked first issue. In 184 of 3598 interior intervals
the preceding scan interval also lacked a move entry. No observed
2:1 episode. QPC -0.00016 percent. Stable 60 remains open.

Production +51 lines, tests +66. Existing shader compiler, GPU unit
and Overlay link passed. Check last tap only, blend, changed last
texel, untouched out-of-range shadow and changed weight swizzle
returning to the interpreter. No frozen or stored disk changes.

### S28 P14 tap order and long movement intervals

Independent filter review. Moved packed-program comment back to
its recognizer. Added 13 test lines, eight different texel centres
and scalar weights with exact RGB 42/84/72. Real GPU unit passed.

Retained drain28w and bound28v, central 60 s. For 3598 scan intervals
sweep a single common phase over the earlier grid and assign a serial
move at most once while it overlaps a free interval. Optimistic maxima
3565 and 3485, below 3570. No change to the application or clock.

Win7 six gaps above 30 ms from end of guest observation to next
move entry total 249.84 ms. Five overlap 405 primary IDE transfers
whose service intervals total 11.02 ms. Vista 40 calls over 30 ms
total 1890.08 ms. 38 overlap 2893 transfers totaling 148.28 ms.
Count entire service spans touching each call. Includes writes.
Neither CPU attribution nor exclusive stall duration. No repeat
of the rejected P36 read deferral. Keep guest services and real
single VP scheduling. S28 remains open.

### S28 P15 Machine boundary costs

Same candidate as P14. Temporary 1-in-64 pseudorandom service
sample. QPC around initial interval selection, direct scalar transfer
and register preparation, register write, then poll accounting and
elapsed publication. Zero scalar spans on other paths. Group by
native port when present. Extrapolated wall ms including sampling
overhead and possible descheduling. No WHP residency in these four
columns. Separate VP counters overlap, not additive.

| Central 60 s | Samples | Interval | Transfer | Set | Publication |
| --- | ---: | ---: | ---: | ---: | ---: |
| Win7 cost28w | 9047 | 141.15 | 73.32 | 42.85 | 669.02 |
| Of which IDE | 379 | 4.35 | 6.23 | 5.08 | 12.24 |
| Vista cost28v | 21372 | 253.98 | 204.10 | 201.45 | 964.76 |
| Of which IDE | 4523 | 52.25 | 74.98 | 60.79 | 153.45 |
| Of which PM | 6404 | 86.57 | 74.56 | 104.52 | 286.56 |

Vista 199.065 ms Flip gap at 56.315 s. 222 samples, 194 PM.
Estimated four spans 2.12/1.36/2.37/6.60 ms. A 190.916 ms gap
before move 3744 overlaps it. Surrounding 199.186 ms counter
window has 12817 PM reads and 150.627 ms in RunVP, 86.937 ms VP
runtime including hypervisor 49.262 ms. Twelve scans over the move
gap. Do not attribute all of this to PM, storage or a single thread.
Win7 five observation-to-entry gaps above 30 ms total 218.69 ms,
all with IDE activity. 412 service records total 11.21 ms. No
basis to cache live deadlines across arbitrary device changes.

Both guests native 1080p paired motion, Glass on, 4560 moves,
zero DWM timing errors, Overlay and normal S5. Same short 120 Hz
ROI sampling limit. No old build. Development only.

| Measure | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| DWM frames / refreshes | 3599 / 3599 | 3598 / 3598 |
| Flips / paints / changes | 3447 / 3447 / 3447 | 3355 / 3344 / 3345 |
| ROI changes/s | 57.45 | 55.75 |
| Interval p95/p99/max ms | 25.369/40.463/56.640 | 32.648/49.686/200.499 |
| Above 33.3 / 50 ms | 73 / 2 | 130 / 29 |
| Issue to Flip p50/p95 ms | 7.902/8.749 | 7.131/8.080 |
| Scans lacking first issue / late | 152 / 0 | 243 / 1 |
| Process CPU seconds | 45.828 | 55.844 |
| QPC rate error percent | -0.04564 | +0.00034 |

No sustained 2:1 episode. Optimistic common phase move coverage
3555/3468 across 3598 intervals. Longest no-issue runs two and
eleven scans. Neither guest meets the steady gate. No persistent
code changes or service changes. S28 open.

### S28 P16 Motion supply and scan phase

Reused P15, same 60 s capture. Calibrate move entry TSC against
host samples. Group each interior scan interval by move entries
in the preceding interval. Count no B/P start before the next scan.
This grouping includes a late previous submission spanning the
boundary. It is distinct from the P15 no-work count. Ages at scan
are descriptive bins only.

| Moves before scan | Win7 missing / total | Vista missing / total |
| --- | ---: | ---: |
| None | 91/100 | 210/217 |
| One below 2 ms old | 1/242 | 15/353 |
| One 2 to below 12 ms old | 0/2990 | 1/2767 |
| One at least 12 ms old | 60/175 | 17/92 |
| Multiple | 0/90 | 1/168 |

Deduplicate missed intervals by first subsequent move, counting
the first miss only. For the empty preceding interval class, 88
Win7 and 163 Vista distinct inter-entry gaps. Medians below in ms,
not additive. Sleep sums all Sleep(1) calls across a gap and
includes descheduling. Timing queries include thread accounting.

| Guest | Gap | SetWindowPos | Timing queries | Sleep | Other |
| --- | ---: | ---: | ---: | ---: | ---: |
| Win7 | 19.313 | 0.360 | 0.022 | 18.878 | 0.005 |
| Vista | 19.813 | 8.568 | 0.083 | 9.924 | 0.003 |

3593/3589 moves returned in the host interval. First to last
entry exceeded nominal spacing by 110.747/166.073 ms. No outer
Machine halted wait in either trace. The wait gaps cannot be
removed by shortening that wait. No change to application pacing,
clock, hardware, product or tests. S28 open.

### S28 P17 Low disturbance capture

Temporary DLL probe. Removed forced VP counter reads on each
ACK, Flip and B/P (68774 such events in cost28w). Poll counters
at most once per 25 ms, retaining per-command timestamps. Keep
RTC merge events. Cap stage at 600000 records. Captured 4523648
and 4341680 bytes, below the 9600000 byte ceiling. No motion,
driver or refresh change. Both Overlay guests at native 1920 by
1080 with the overlapping windows, composition on, 4560 moves,
zero DWM timing errors, S5 and exit 0. Same central 60 s and
120 Hz region sampling, not physical panel measurements.

| Measure | Win7 SP1 lite28w | Vista SP2 lite28v |
| --- | ---: | ---: |
| VP samples | 2365 | 2378 |
| DWM frames / refreshes | 3599 / 3599 | 3599 / 3599 |
| Move returns / scans | 3593 / 3600 | 3590 / 3600 |
| RTC merges / movement excess ms | 121 / 117.271 | 170 / 164.778 |
| QPC rate error percent | +0.11025 | +0.00025 |
| Staging / Flip / paint | 17294 / 3458 / 3445 | 16769 / 3351 / 3342 |
| Issue to Flip p50/p95/max ms | 7.749/8.474/18.519 | 6.933/7.806/12.733 |
| Distinct region changes per s | 57.43 | 55.72 |
| Gaps p50/p95/p99/max ms | 16.682/18.815/34.164/66.397 | 16.736/26.287/49.719/208.058 |
| Over 33.3 / 50 ms | 80 / 10 | 117 / 27 |
| Motion CPU s | 43.078 | 56.031 |

No scan contained two Flips. 13/9 scans following a Flip produced
no pixel change. Win7 all 13 occurred with the next move index
modulo 20 equal to 2 or 3, just after direction reversal. The three
longest Win7 gaps each included four scans, four move entries, two
Flips and one paint return. The symmetric trajectory can revisit
the same position if DWM coalesces the turning point. Retain the
unchanged image as a miss.

Vista at 58.435 s had a 208.058 ms ROI gap. Before move 3873,
193.89 ms in Sleep calls. Gap between Flips 198.911 ms. No HLT
increment over seven complete VP sample intervals inside the
movement gap. PM reads by interval 1288, 1549, 2029, 1932, 1925,
1858, 1856. Hardware kept scanning. This includes scheduled
guest work. P12 caller sampling is separate, no per-read caller
claim here. The reduced probe still sees both long tails.

No sustained half-rate episode. Both guests miss pacing. Win7
also misses QPC. No release claim, no new product or test LOC.

P17 deadline review. From each prior Flip request to first B/P,
count VSync ACK writes. Compare that issue's Flip request to
the first subsequent S marker. S is after the retrace call on
the same executor, not a physical VBlank timestamp. Exclude
the initial partial and any interval without a following scan.

| Guest | ACK count | Intervals | Miss | Last ACK to issue p50/p95 ms | Issue to Flip p50/p95 ms | Median scan margin ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Win7 | 1 | 3319 | 1 | 0.250/1.737 | 7.757/8.477 | 7.117 |
| Win7 | 2 | 133 | 0 | 1.691/3.398 | 7.539/8.100 | 7.038 |
| Vista | 1 | 3156 | 0 | 0.383/1.526 | 6.937/7.789 | 7.794 |
| Vista | 2 | 154 | 0 | 0.311/2.443 | 6.805/8.491 | 8.823 |

The remaining 4/40 intervals with more ACKs had no miss after
issue. This does not count periods skipped before issue as hits.

From observation end to next movement above 30 ms, Win7 had six
gaps, four containing complete VP counter intervals. No HLT, PM
read or RTC merge in those four interior samples. Vista had two
gaps and neither included a merge or HLT in the measured interiors.
Before move 3873 the 175.3 ms interior held 138.3 ms VP calls,
79.6 ms VP runtime including 46.6 ms hypervisor and 12933 I/O
intercepts. Counter scopes overlap. No per-thread readiness or
pending IRQ timestamps can be inferred from these counters.

### S28 P19 Guest scheduler and host service overlap

Vista sched28c. Exclude the earlier overlapping sampler through
34.49 s. Align ETW move state totals with calibrated TSC move
intervals, not cumulative process time. Nine moves above 30 ms
total 539.55 ms, with 533.99 ms recorded off CPU outside the
waiting state. Across those calls, intersect host service spans
with the move intervals. IDE service 5.27 ms, GPU flush 19.10,
scan 14.68, texture check 6.55 and upload 2.73. Extending each
interval by one refresh on either side, the maxima were 3.326,
0.616, 0.892, 0.284 and 0.106 ms respectively. Full VP sample
intervals inside the calls cover 383.58 ms, 271.85 in RunVP,
229.39 runtime including 46.20 hypervisor. Zero HLT, 6912 PM
reads within 7589 I/O intercepts. Different clocks and overlapping
scopes. No single measured host service spans the missing frames.

Win7 SP1 gap19w. Temporary kernel scheduler trace in Overlay.
Intersect thread switch and ready events with the gap from after
the previous observation to entry of the next move. Keep separate
from the earlier probe of time inside the move. Start, stop,
processing and event loss all zero. 35272 mover switch-outs and
25764 ready events. Counts do not imply every wake had a distinct
ready record. Charge Waiting until ready or reschedule, and other
off-CPU time including preemption separately. Process identity by
thread and process snapshots and events. The command window stayed
visible and only 4559 moves fit the 76 s loop. Diagnostic only,
excluded from the paired gate. Normal S5 and host exit.

| Central gaps | Count | Total ms | Running | Waiting | Other off CPU |
| --- | ---: | ---: | ---: | ---: | ---: |
| All | 3570 | 56352.0 | 118.1 | 29820.7 | 26373.4 |
| Above 30 ms | 6 | 253.8 | 0.1 | 38.1 | 215.3 |
| No prior move and no first issue, distinct gaps | 128 | 2466.6 | 7.5 | 1314.1 | 1143.3 |

Guest QPC totals differ slightly from TSC. Six long gaps, no RTC
merge. Four with full VP intervals, no HLT or PM read inside them.
Each longest off-CPU segment had TID 852 as the switch-in thread
when the mover left. Five exits were Waiting and one Ready. That
thread was in PID 808 hosting eight services including UxSms and
SysMain. This does not identify a specific service or establish
continuous ownership. TID 40 in System accounted for more time
within all long gaps than 852. Do not disable services.

Native 1080p Glass, DWM 3599/3599, zero timing errors. 3414 Flips,
3411 paints, 56.87 observed changes/s, p95/p99/max gaps
32.056/34.041/50.845 ms, motion CPU 51.344 s. Submission to Flip
p50/p95 8.292/11.886 ms. QPC error -0.06916 percent. No product
or test LOC change. S28 remains open.

### S28 P20 Rejected pre-latch row search

Keep the single VP. In P17 lite28w, 95 intervals had neither a
move entry in the preceding scan nor a new issue in the current
scan. The median next move began 0.095 ms after VSync ACK. ACK
does not establish when DWM consumed a position. Test reducing
host work between latch and ACK without changing the clock.

Private candidate only. Between VP entries after a posted Flip,
search unchanged top and bottom rows of the 32-bit image. Leave
history and publication untouched. Discard old primary sampling
proof, recheck host invalidation, unique mapping, WHP dirty state
and actual raster identity on latch. Fall back to whole scan.
Temporary scanout unit passed six pixel checks including controlled
clean result, changed backing content, host invalidation, cancelled
and out-of-range posts. The first host display was 484 by 918 at
32 Hz. Exclude that boot. No host setting changes.

Win7 SP1 early20w, 1920 by 1080 at 60 Hz after display recovery,
Overlay, composition on, 4560 moves, zero DWM timing errors, S5
and exit zero. All 3410 prechecks reused, median 191 rows.
Central 60 s, DWM 3599/3599, 3410 Flips, 3401 paints, 56.70
ROI changes/s, gaps p50/p95/p99/max 16.735/32.040/33.699/65.725
ms. 68 above 33.3 and three above 50 ms. Issue to Flip p50/p95
7.554/9.099 ms. QPC +0.17935 percent, process CPU 45.375 s.

Historical lite28w versus early20w, no control rerun. Median
scan 0.775 to 0.451 ms, scan start to ACK 1.371 to 1.132 ms.
Scan wall total 2.840 to 1.686 s plus 3.096 s new preparation.
RTC merges 121 to 159. No pacing gain demonstrated even with
full reuse. Do not adopt or expand to Vista. Zero production or
test line delta. No frozen edits. S28 remains open.

### S28 P21 Notification pairing and movement supply

Single VP retained by owner. Reuse P17 only. For each Flush
return through first colour copy start, count render wake and
immediate resume signals. Discard the earlier open interval
when a second Flush returns first (520 Win7, zero Vista).
336 Win7 and 479 Vista adjacent retained pairs have zero then
two signals with immediate resume first in the second interval.
The event carries no job identifier. Do not reset it speculatively.

Group complete first board issue to Flip spans containing that
second interval vs others. Win7 328 at 7.671/8.558 ms p50/p95
vs 3129 at 7.759/8.468. Vista 461 at 6.855/7.935 vs 2889 at
6.949/7.789. No evidence of a tail large enough to justify
changing completion ownership. A signal alone never retires DMA.

Use the calibrated guest TSC of P17. Partition host time into
3600 consecutive 1/60 s bins, advancing the start phase through
one period including events just beyond the central window.
At every event residue move that event to its preceding bin.
Count nonempty bins separately for SetWindowPos entry and return.

| Guest | Entry min/max | Return min/max | Return gap p95/p99/max ms |
| --- | --- | --- | --- |
| Win7 | 3244/3553 | 3209/3525 | 18.871/24.280/53.372 |
| Vista | 3076/3439 | 3017/3356 | 21.220/58.370/196.489 |

Even the best fixed phase gives 58.75/55.93 occupied return
bins per second. This is a supply model of these recorded calls,
not DWM sampling times or a hardware limit. A move can become
visible before return. No phase adjustment, workload change,
product or test line delta. S28 stays open.

### S28 P22 Vista subsequent boot

Test the hypothesis that long calls require the first post-install
boot. P10 sched28c ETW switched-thread spans intersecting slow
moves across that diagnostic session included 151 ms WMIADAP,
101 ms DWM and 83 ms WmiPrvSE. Snapshot identities, including
the earlier sampler overlap. Not an attribution to setup.

Vista SP2 next21v. One extra ordinary restart within the same
disposable Overlay after installing 1.16 and restarting. Single
VP, full native 1080p overlapping windows, Glass enabled, no
changes to policy or service priority. 4560 moves in 76000 ms,
timing errors zero, S5 and host exit zero. Central 60 s, DWM
3599/3599, QPC -0.00004 percent. 16626 staging groups, 3322
Flips, 3303 paint returns and 3303 ROI changes (55.05/s).
Gaps p50/p95/p99/max 16.779/32.615/49.943/74.307 ms, 128 over
33.3 and 33 over 50. First issue to Flip 7.094/10.147 ms
p50/p95. Eight late in 3320 interior spans. Process CPU 57.094 s.
305 RTC merges. P21 maximum occupied return bins 3310/3600.

| Central seconds | Move entries | Calls above 30 ms | ROI changes |
| --- | ---: | ---: | ---: |
| 0 to 10 | 597 | 5 | 563 |
| 10 to 20 | 591 | 8 | 526 |
| 20 to 30 | 601 | 10 | 561 |
| 30 to 40 | 599 | 14 | 539 |
| 40 to 50 | 598 | 9 | 546 |
| 50 to 60 | 595 | 0 | 568 |

By entry, including calls finishing outside their bin. Long
calls persist without first-boot setup. Last ten seconds still
lack 32 changes without one such call. No grounds to delay
measurement or suppress background services. No production or
test line change. S28 open.

### S28 P24 Native overlap after the App migration

Development probes on 3d2a8a8d73 plus the rectangle update. Expand the
current Ninja link response and use transitive dependencies, including
product/main.c. The initial redirected launch exited in firmware. The
second ran without a visible window and was stopped through its console.
Neither supplied motion evidence. Keep native console handles for KVM.
Both successful runs used a PID and executable checked window, DPI-aware
1920x1080 capture, one VP, isolated networking, 2 GiB RAM, 256 MiB VRAM
and the 1.16 package in disposable Overlays. Composition enabled, 4560
moves, zero timing errors and normal close with host exit zero in each.
No installed image writes or old build runs.

| Central 60 seconds | Win7 SP1 rect28w | Vista SP2 rect28v |
| --- | ---: | ---: |
| DWM frame / refresh delta | 3598 / 3598 | 3598 / 3598 |
| Scans / Flip requests / paint returns | 3600 / 3501 / 3499 | 3599 / 3355 / 3350 |
| Staging groups | 17509 | 16786 |
| First issue to Flip p50 / p95 ms | 7.630 / 9.755 | 7.230 / 9.346 |
| Issue missed next scan / complete spans | 13 / 3499 | 14 / 3353 |
| 120 Hz motion region changes per second | 58.33 | 55.68 |
| Gap p50 / p95 / p99 / maximum ms | 16.683 / 18.622 / 33.836 / 51.704 | 16.279 / 31.375 / 48.264 / 109.684 |
| Gaps over 33.3 / 50 ms | 55 / 2 | 85 / 19 |
| Process CPU seconds | 46.734 | 57.313 |
| Guest QPC rate error against calibrated TSC | +0.3264% | -0.00004% |
| RTC merged periods / movement drift ms | 197 / 186.528 | 293 / 284.939 |

The 540x160 region includes an initial comparison against black.
Physical display timing is unmeasured. Scan wall time fell from P17
2.840 / 2.766 to 2.083 / 2.040 seconds. The probe now records more
events. No causal claim for whole-process CPU or frame rate.
For RGB scanout trim equal 64-pixel edges, retain the union per
leased writer and rebuild on resize or invalidation. Direct writes
are still examined. No change to GPU ordering or shared components.
Focused scanout and GPU tests passed. Exercise strided odd widths,
different columns across leases, alpha, padding and invalidation.
Production +45/-21 lines and tests +33.

Among interior scan intervals without a Flip, 54 of 99 and 194 of
245 lacked both a first issue and a movement entry in the previous
interval (issue counted in the current interval). Longest runs were
two and five intervals. Only 24 and 36 gaps overlapped an RTC merge
in the current or preceding nominal period. No sustained half-rate
in these captures. The supply, clock, tail and response gates remain
open. No S29 qualification or release.

### S28 P27 Qualification handoff and interrupted budgets

Shared P25 255f1ed05f and RunOS P26 3b951182cc. Resolve the Machine
provider on final links. Test the WHP executable and module, default
Soft executable and incompatible provider. Retire the Soft launch
fixture while preserving the product host-service check. Application,
impact and provider tests passed, including mixed Soft and RunOS
publication. Private test code -4 lines, no production C change.
Include shared builds and affected checks in S29. No joint run yet.

Single VP, native overlapping 1080p Glass, 60 s central samples.
Verify both guest files at 1.16 after reboot. No global executable
name exclusion. Target only the spawned process and exact module.
The initial Vista capture did not launch motion and is excluded.

| Measure | Win7 SP1 verified28w | Vista SP2 edge28v |
| --- | ---: | ---: |
| DWM frame / refresh deltas | 3599 / 3599 | 3603 / 3603 |
| Flip requests / staging groups | 3381 / 16909 | 3332 / 16669 |
| Issue to Flip median / p95 ms | 8.510 / 11.832 | 8.239 / 10.936 |
| Motion region changes/s | 56.27 | 55.35 |
| Gap p95 / p99 / max ms | 32.237 / 34.192 / 83.544 | 32.646 / 41.720 / 283.109 |
| Gaps above 33.3 / 50 ms | 103 / 3 | 111 / 15 |
| QPC error percent | +0.12961 | +0.00020 |
| Process CPU seconds | 48.547 | 48.484 |
| RTC merges | 489 | 381 |

Diagnostic only. After an edge and a zero-tick render budget
return, preserve one VP opportunity before servicing another
edge. All 60 / 117 overdue cases next observed a periodic
acknowledgement before another merge. No reliable end-to-end
benefit against port28w/v (56.37 / 55.05, 480 / 315 merges).
Reject the change. An initial probe link required an extra thread
runtime and failed to load. Removed the probe dependency.
Keep edge28w as an unexplained outlier without installed-version
proof, 21.32 changes/s, 37149 groups for 1290 Flips.

In the Win7 83.544 ms region gap four Flip requests occurred.
The first changed scan finished 26.6 ms before KVM present entry.
Paint returned a further 23 ms later. Only one region gap above
33.3 ms per system contained multiple paint returns. Sampling at
120 Hz cannot establish physical display timing.

In the Vista 282.409 ms Flip gap, 264.070 ms preceded move 786,
5.931 ms elapsed in SetWindowPos, 1.909 ms to first submission
and 10.499 ms to Flip. Seventeen scans and acknowledgements,
zero RTC merges. The waiting loop accumulated 291.223 ms across
sleep calls including rescheduling. Ten complete sample intervals
inside the gap contain 12196 PM reads in 12729 I/O exits and
zero HLT. No attribution of all waiting to PM. No priority,
frequency, workload, frozen presentation or production changes.
Both verified sessions exited normally. Pacing remains open.

### S28 P28 Interrupt snapshot

RunWDM 1.17 and the optional protocol 1 [snapshot](../design/WDDM.md).
Keep the legacy path after a negative probe. No read acknowledges an
interrupt. Use the live mask even in D3. Preserve VSync address reads,
fault precedence, exact serial checks, posting and reset. Zero and
out-of-range serials use the original full read. No change to the UMD
command format, CPU clocks, frame source, services or shared components.
Production C and headers +38/-8, INF +1/-1, tests +42/-1.

Win7 SP1 irq28w and Vista SP2 irq28v, single VP, separate Overlays,
native overlapping 1080p, 60 Hz, hardware Glass. Both driver versions
checked after reboot. 4560 moves, no timing errors, normal shutdown.
Central 60 seconds. Counts from BAR3 reads and acknowledgements.

| Metric | Win7 | Vista |
| --- | ---: | ---: |
| Snapshots / matching ACK | 34568 / 34568 | 26869 / 26869 |
| Completions / simultaneous VSync | 30982 / 14 | 23272 / 3 |
| Scanout register / full serial reads | 3600 / 0 | 3600 / 0 |
| Reads avoided for same interrupt sequence | 65550 | 50141 |
| Snapshot to ACK median / p95 ms | 0.021 / 0.076 | 0.020 / 0.092 |
| DWM frame / refresh | 3599 / 3599 | 3600 / 3600 |
| Staging groups / Flip | 17312 / 3461 | 16749 / 3348 |
| First board issue to Flip median / p95 ms | 8.091 / 10.473 | 6.562 / 8.186 |
| Motion region changes/s | 57.60 | 55.73 |
| Gap median / p95 / p99 / max ms | 16.698 / 18.813 / 34.073 / 67.201 | 16.737 / 32.043 / 48.785 / 232.751 |
| Over 33.3 / 50 ms | 71 / 5 | 89 / 19 |
| Process CPU seconds | 50.672 | 54.750 |
| QPC error vs calibrated TSC percent | +0.45156 | +0.00085 |

No serial discontinuity observed. Old ISR would read pending and mask
per snapshot and FENCE per completion. These are register transactions,
not a measured reduction in native exits. No paired speed claim.

Of 139 / 251 interior scan intervals without Flip, 86 / 217 had no
first issue or prior movement entry. For 9 / 46 adjacent movement
entry gaps above 30 ms, total 379.3 / 2351.0 ms, the previous move
call took 7.1 / 1846.3 ms, observation 0.4 / 41.5, Sleep calls
including rescheduling 371.8 / 410.3, remainder 0.1 / 52.9.
Same DWM refresh at adjacent moves 142 / 281 times. The longest
Vista gap preceded a burst of moves. Keep investigating scheduling,
calibration and pacing. The region probe cannot measure panel output.

WDK x86 verification builds passed on both targets, including old
register layout, masked completion, zero and large serial tests.
Focused WHP BAR integration passed, including a posted transfer
with an outstanding ACK. Review covered dependency direction,
private wire fields, complexity, one queue owner, reuse, correctness,
measured cost and matching tests. No S29 release or installation.

### S28 P29 PM sampling at the port

The board timestamp supplied to a PM read precedes settlement of
the running VP interval. Sample the active heartbeat at the read,
without advancing other devices. Keep board ownership of bit 23
and SCI by limiting observations to the last tick before an
unpublished transition. Pauses retain the settled value. No clock
rate, HAL policy, interrupt or guest workload change.

Development Overlay, Win7 SP1 / Vista SP2, one VP, 1.17 hardware
Glass, overlapping windows, native 1920x1080 at 60 Hz. First 60000
PM reads per run, including boot, paired device tick to active
time lag p50 611.2 / 548.9 us, p95 1560 / 1531 us. First dense
read spans 161.645 / 160.211 ms agreed with host to displayed
precision before rollover limiting. These are not identified HAL
endpoints. Win7 QPF 1950244, measured QPC rate error -0.0419%
versus +0.452% in P28. Vista -0.00002%. Single boots do not
establish repeatability.

Central 60 seconds, 4560 moves in the full workload. DWM frame
and refresh deltas 3598/3598 and 3599/3599. Submit to Flip p50/p95
7.757/10.534 and 7.135/10.354 ms. Scan p99 17.370 / 17.385 ms.
Changed host region samples/s 56.02 / 54.75, gaps p95 31.462 /
33.081, p99 35.315 / 49.087, max 75.481 / 233.481 ms. Above
33.3 ms 92 / 132 and above 50 ms 6 / 25. Process CPU 47.078 /
60.500 s. Both visible rates below P28. No pacing gain claimed.

Of 219 / 307 scans without Flip after warmup, 133 / 226 also
lacked a movement start in the preceding cycle. Longest start
gaps 60.49 / 236.30 ms included 59.18 / 235.33 ms in Sleep and
rescheduling. Vista move 3093 intersects roughly 25 ms counter
windows totalling 13091 PM exits, zero HLT, 103 ms VP runtime
including 56 ms hypervisor and 234 ms Machine CPU. Windows extend
beyond the gap. No causal assignment of that time to PM. Separate
Vista move calls exceeded 50 ms 22 times, Win7 zero.

Focused service check initially expected only the low byte from
the raw PM provider. Corrected to assert the entire one-second
count. Service including edge, SCI, wake and busy, BAR and WDK
verification passed. Review covered private dependency direction,
clock reuse, isolated conversion and error path, ownership across
reset, unchanged device rates, measured cost and matching tests.
Production +35/-4 lines, tests +16. Both exited normally, no
installed disk change. Pacing, response and joint gates remain open.

### S28 P30 Movement gaps and rejected tile upload change

Development Overlay 1.17, one VP, hardware Glass, overlapping
windows at native 1920x1080 and 60 Hz. Normal exits. Both drivers
verified in each session. Central 60 s from 4560 moves each.
No guest configuration, clock, policy or workload changes.

| Measurement | Win7 SP1 tile30w | Vista SP2 tile30v |
| --- | ---: | ---: |
| DWM frame / refresh delta | 3599 / 3599 | 3599 / 3599 |
| Flip / staging groups | 3413 / 17069 | 3377 / 16900 |
| Submit to Flip median / p95 ms | 7.498 / 9.094 | 7.881 / 9.345 |
| Changed region samples/s | 56.82 | 56.12 |
| Gap p95 / p99 / max ms | 31.660 / 33.989 / 49.854 | 26.616 / 49.309 / 207.908 |
| Above 33.3 / 50 ms | 90 / 0 | 109 / 25 |
| Process CPU seconds | 43.328 | 56.406 |
| QPC error percent | -0.03137 | -0.000004 |
| Flush call wall seconds | 7.186 | 7.446 |

Tried bounding a single upload by changes in independently sampled
atlas tiles. Hardware scanout and rendering checks passed, including
an edit outside one changed tile, two changed extremes, shadow
consistency and fallback. Both WDK builds passed. Neither guest
issued a changed tile upload during motion. The branch cannot explain
the visible rate or CPU differences. Rejected the additional work
for overlapping tiles. No retained production or test LOC delta,
dependency, ownership, protocol, complexity or lifetime change.

Measure consecutive complete scan intervals after the first one.
Count intervals without Flip preceded by a cycle without a movement
start. Deduplicate gaps by the next movement index. Assign each gap
to its longest part, including off-CPU time within each call.

| Measurement | Win7 | Vista |
| --- | ---: | ---: |
| No Flip / also no prior start | 186 / 106 | 223 / 183 |
| Distinct gaps / at most 20 ms | 106 / 91 | 129 / 56 |
| Move / timing observations / Sleep / remainder dominant | 22 / 1 / 83 / 0 | 56 / 5 / 66 / 2 |
| Median / p95 / max gap ms | 19.123 / 20.826 / 27.685 | 20.308 / 57.078 / 207.071 |

P29 reanalysis found 115 of 133 analogous Win7 gaps at most 20 ms.
Short phase crossings matter even without a long CPU stall. In Vista
both runs had 40 distinct such gaps above 33.3 ms, including 27
above 50 ms. Arrival timestamps cannot establish when DWM consumed
a move. Keep the host region sampler distinct from panel timing.

For each Flush return, flag the first RTC merge within 0.35 ms,
a diagnostic correlation window only. Of the following cycles
without Flip, 18 / 186 and 25 / 223 followed flagged cycles.
In P29 the corresponding ratios were 19 / 219 and 48 / 307.
The common proximity of merges to Flush does not account for most
empty cycles. Investigate guest scheduling and movement phase
separately from device wakeups. S28 remains open.

### S28 P31 Blanking and the first active line

P30 tile30w/v had 3600 VSync acknowledgements each, all after
pixel sampling. In 115 / 185 intervals between acknowledgements
without a new issue or a movement start in the prior interval,
the next movement began a median 0.143 / 4.921 ms after ACK.
In 77 / 31 of them a periodic register C read occurred between
scan start and ACK, with no further such read before movement.
That order alone does not show when the thread became runnable.

Diagnostic only. Keep the posted address latch and interrupt at
vertical blank and allow the VP to run before sampling pixels.
Use the signal's first active line, 45 of 1125 rows into the
16666667 ns period at 1080p. Do not delay for an acknowledgement.
Record the retrace separately from sample start. Compare P30 sample
entry immediately after latch with P31 retrace entry just before
latch. This small instrumentation difference is included. Early
means ACK before pixel sampling. Central 60 s, single VP, native
1920x1080 overlapping Glass, Overlay, verified WDDM 1.17. No old
build, change to movement, guest policy or oscillator frequency.

| Measure | Win7 SP1 blank31w | Vista SP2 blank31v |
| --- | ---: | ---: |
| Retraces / samples | 3600 / 3600 | 3600 / 3600 |
| Early ACK / early first issue | 2684 / 769 | 3312 / 1795 |
| Retrace to ACK median ms, P30 to P31 | 1.300 to 0.235 | 1.066 to 0.142 |
| Retrace to first issue median ms, P30 to P31 | 1.806 to 1.792 | 1.487 to 0.592 |
| Retrace to Flip median ms, P30 to P31 | 9.548 to 9.385 | 9.505 to 9.607 |
| First issue to Flip p50 / p95 ms | 7.444 / 9.260 | 8.613 / 10.032 |
| Flip / staging groups | 3386 / 16934 | 3360 / 16816 |
| DWM frame / refresh increments | 3599 / 3599 | 3599 / 3599 |
| Visible region changes per second | 56.18 | 55.83 |
| Gap p95 / p99 / max ms | 32.245 / 33.913 / 67.169 | 25.849 / 49.557 / 209.190 |
| Above 33.3 / 50 ms | 75 / 10 | 106 / 29 |
| QPC rate error percent | -0.0379 | -0.000003 |
| RTC merges / process CPU seconds | 226 / 47.844 | 592 / 51.250 |

Last Vista retrace at 59998.730 ms, ACK at 60000.676 ms outside
the window. Intervals are paired within each retrace for retrace
metrics. Issue to Flip follows actual command order. Of the full
intervals with issue before sampling, median issue to Flip was
8.713 / 9.076 ms. When ACK preceded sampling and issue followed
sampling it was 7.245 / 7.923 ms. These are different cohorts.
Earlier IRQ service moved work into the composition interval.
Neither visible rate beat P30. No sustained half-rate, yet 130 /
199 ACK intervals lacked issue and preceding movement start.
Retain the original latch and sampling order.

Both WDK builds passed. 4560 moves per guest, no DWM timing
errors, normal exits. Review rejected duplicated timing knowledge,
new scheduling state, reset and ownership costs without a visible
gain. No retained implementation, ABI, dependency, production or
test line change. No release. Leave S28 open. Next distinguish
guest timer wakeup from scheduling after readiness, including
short gaps spanning a refresh, before changing more display work.

### S28 P32 Last timed wait and runnable delay

Used the updated gate inputs and P29 production sources at f1b29ad6a4.
Both WDK builds passed. Serial single VP Overlay, native 1920x1080
60 Hz, WDDM 1.17, two overlapping windows. Temporary guest kernel
scheduler trace with the original Sleep(1), priority and movement
loop. Both 4560 movements, composition enabled, no timing errors,
no reported event loss, normal exits. Diagnostic only. The trace
adds work and the 120 Hz region sampler can miss changes.

| Central 60 seconds | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| DWM frames / refreshes | 3599 / 3599 | 3599 / 3599 |
| Flip | 3439 | 3320 |
| Region changes/s | 57.25 | 55.10 |
| Interval p95 / p99 / max ms | 19.545 / 34.007 / 51.219 | 32.875 / 49.664 / 249.370 |
| Over 33.3 / over 50 ms | 76 / 3 | 126 / 32 |
| First submission to Flip p50 / p95 ms | 7.703 / 9.351 | 7.315 / 8.871 |
| QPC rate error | -0.02783% | +0.00003% |
| Process CPU seconds | 45.30 | 57.19 |

For complete VSync ACK intervals with no first submission and
no movement start in the preceding interval, align the next
movement start by guest TSC. Estimate scheduler times relative
to that movement using raw event QPC and the post-call QPC
sample, subtracting call duration. Small offsets include clock
alignment and sampling error.

Win7 had 94 such intervals. Next start lag p50/p95 was
0.102/1.357 ms. 63 starts within 0.3 ms of ACK, all before
the next periodic register C read. Of 94 estimated ready times,
64 were within 0.05 ms of ACK, 27 later and three earlier.
Do not assign ordering inside that band. Across all 3583
central starts the final ready to switch-in median was 1.825 ms.
Of 1748 delays over 2 ms, the longest intervening switch span
belonged to dwm.exe in 1469. This association does not prove
that delaying composition would help.

Vista had 228 such intervals. 79 ACKs fell inside the previous
move and four in its trailing observations. The next start lag
p50/p95 was 0.974/56.955 ms. No mover ReadyThread event, so
do not infer runnable delay from context switches. The longest
inter-move gap after observations was 226.029 ms near 45.09 s.
Nine overlapping host bins from 44864.5 to 45090.4 ms saw
13050 PM reads, no HLT, 92 ms VP runtime including 54 ms
hypervisor. System thread 72 accumulated 215 ms across long
waits. Ranked spans total 371 ms versus 323 ms for the three
TSC gaps over 30 ms. Reject per-gap attribution from that
aggregate. Next correlate individual context switches to timer
reads and guest execution before considering an execution change.

Reviewed ownership, timing semantics, trace overhead, reuse,
complexity, readability, evidence and coverage. No retained
probe, product or test source changes, no new dependency,
release or acceptance claim. S28 stays open.

### S28 P33 Reconcile the scheduler totals and separate Vista tails

Reused the P29 through P32 captures. The P32 switch accounting
starts at index zero before the first move. The inter-move TSC
sum started at one. Including the first 48.477 ms gives Vista
371.282 ms for four gaps above 30 ms versus 371.250 ms charged
across the full probe. Win7 eight gaps give 292.545 versus
292.462 ms. This resolves the discrepancy. The first gap lies
outside the central sample. No individual thread gets the entire
226 ms gap on this evidence.

For each Vista central 60 s sample, classify each adjacent VP
counter interval once by intersection with any SetWindowPos
call above 30 ms. Port counts use primary ATA 1f0-1f7, 3f6 and
bus master c060-c067. Rows show the median native exit count
per roughly 25 ms interval inside that class and elsewhere.
The final column counts intervals above 1000 native PM reads
intersecting the longest visible gap versus all such intervals.

| Capture | Slow calls | Intersecting intervals / total | IDE in / out | PM in / out | PM burst |
| --- | ---: | ---: | ---: | ---: | ---: |
| pm29v | 40 | 119/2377 | 288/22 | 204/154 | 8/8 |
| tile30v | 36 | 105/2377 | 351/31 | 252/156 | 7/7 |
| blank31v | 35 | 103/2375 | 351/0 | 239/152 | 7/7 |
| wake32v | 37 | 110/2379 | 343/28 | 253/216 | 8/8 |

Of 25/25/29/32 visible gaps above 50 ms, 19/21/20/25 overlap
a slow call. None of the four longest gaps overlaps one.
Their intersecting counter intervals contain 12995/12274/11989/
13593 PM reads. The PM burst occurs even without the P32 guest
trace. These descriptive bins include work outside the calls.
Do not translate counts into removable time. Separate guest
thread occupancy during IDE activity from the PM burst before
changing scheduling. Preserve real reads and interrupts.

Evidence only. Reviewed timing domains, ownership, overlap and
trace bias. No source, test, ABI, workload or release change.
S28 remains open.

### S28 P34 Per-interval scheduled threads

Vista SP2 owner34v. Same single VP native 1080p double window,
Glass enabled, Overlay 1.17. Separate each observation-to-entry
gap from the following SetWindowPos. Intersect each span above
30 ms with guest context switches and rank by thread within
that span. Include only complete central spans. The outgoing
thread owns the preceding interval, including any interruptions
and VP descheduling. This measures scheduled wall time, not
thread CPU. Process snapshot names cannot identify service work
or rule out thread ID reuse. No event loss reported, 62041
mover switch-outs over the probe. No change to pacing or priority.

Of 38 slow calls, 28 had TID 2728 of PID 992 as largest occupant,
1234 ms of 1477 ms in those calls. Three preceding observation
gaps also had that thread first, 140 of 149 ms. PID 992 hosted
ten services including SysMain and UxSms. Earlier S25 P34 tied a
read issuer to SysMain samples on that boot only. Of 26 visible
gaps above 50 ms, 20 overlapped slow calls, 18 overlapped calls
led by TID 2728.

The longest visible gap spanned 36901.128 to 37102.254 ms.
Before move 2671, System TID 68 occupied 172.60 of 186.14 ms.
Seven complete host bins inside that wait cover 175.145 ms,
12145 PM reads, 33 IDE port exits, zero HLT, 77 ms VP runtime
including 45 ms hypervisor. The overlap identifies a different
scheduling context. It does not identify the owner of every PM
read or imply that the mover was runnable.

Both WDK builds passed. 4560 moves, zero DWM timing errors, S5
and host exit zero. Central 60 s, DWM 3599/3599, 3330 Flips,
3319 visible ROI changes (55.32/s), intervals p50/p95/p99/max
16.729/32.920/49.380/201.126 ms. 139 above 33.3 ms. First issue
to Flip 6.816/7.707/8.505/12.729 ms. QPC +0.000002 percent.
181 RTC merges and 55.953 process CPU seconds. Instrumented
timing only. Reviewed boundaries, observer cost and existing
coverage. No retained source or test LOC, product, ABI, service,
disk or release change. Keep S28 open.

### S28 P35 Rejected local sampler footprint extension

Vista SP2 rect35v. Diagnostic host only. During a single VP-stopped
draw group, remember a verified contiguous sampler-zero rectangle.
Allow a contained footprint for the same descriptor to reuse that
proof. Do not infer coverage of gaps in an atlas, reuse a forwarded
target as an ordinary source or extend the proof across submissions.
The test skipped 3203 comparisons covering 3146453 pixels. Of these,
3026 covered just 975 pixels each. The remaining 27106 eligible
rectangles covered 1091212407 pixels. Under 0.3 percent avoided by
area. Reject the extra binding state and branch. No production,
test, dependency, protocol or ABI delta. No Win7 adoption claim.

Both WDK builds passed. Native 1080p, two overlapping windows,
one VP, Overlay, Glass and 1.17 confirmed, no guest kernel trace.
4560 moves, zero timing errors, normal shutdown. Central 60 s,
3599/3599 DWM frames and refreshes, 3370 Flips, 3357 ROI changes
(55.95/s). Intervals p50/p95/p99/max 16.710/32.293/49.532/
201.833 ms. 111 above 33.3 ms and 27 above 50 ms. First issue
to Flip 6.793/7.878/8.961/11.423 ms. 55.047 process CPU seconds,
243 RTC merges. Across 66232 sampler checks including shadow
updates, 1.275 s wall time, including 0.553 s for 6735 unchanged
1199x774 views. Flush calls 6.733 s. No GPU busy inference.

Longest visible interval 45209.747 to 45411.580 ms. One Flip,
12 scan intervals, 26 sampler checks and eight Flush intervals.
Wall sums 1.787, 0.585 and 3.854 ms respectively. From previous
observation to movement 3171, 207.179 ms including 207.175 ms
inside Sleep calls. Eight complete counter bins there included
12728 PM reads, 265 IDE port exits, two HLT and 87 ms VP runtime
including 49 ms hypervisor. The long gap persists without the
scheduler trace. Do not transfer P34 thread identities to this
boot. Keep S28 open. No release or joint qualification.

### S28 P36 Vista PM burst accounting and rejected clock trial

Recomputed rect35v from the previous observation through entry of
move 3171. Eight complete counter bins cover 200.269 of 207.179 ms.
13418 RunVP intervals total 151.390 ms including the diagnostic
exit classification. Remaining wall time 48.879 ms includes other
Machine work, timing and scheduling. 12728 PM reads, 13227 I/O
intercepts, 106 cancellations and two HLT. VP runtime 86.649 ms
includes 48.997 ms hypervisor. Do not add these counters to the
wall times, assign their difference to descheduling or count all
151.390 ms as exit overhead. Even removing all outside work in
these bins alone cannot restore a refresh interval.

Reviewed the Microsoft [Vista QPC policy](https://learn.microsoft.com/en-us/windows/win32/sysinfo/acquiring-high-resolution-time-stamps),
[partition timers](https://learn.microsoft.com/en-us/virtualization/hyper-v-on-windows/tlfs/timers)
and [hypercall interface](https://learn.microsoft.com/en-us/virtualization/hyper-v-on-windows/tlfs/hypercall-interface).
Used public declarations from Windows SDK 10.0.22621 and the local
MinGW headers. No imported code. WHP reported synthetic processor
bank 6fff448fff. In a disposable single VP partition, setting
HypervisorPresent, Hv1, AccessPartitionReferenceCounter and
AccessPartitionReferenceTsc returned bank 20b. WHP CPUID output
for 40000001 and 40000003 gave EAX 31237648 and 202 respectively.
This exposes clock access but omits the hypercall register pair.
Neither the capabilities nor this omission prove Vista HAL behavior.

Diagnostic only. Both WDK targets built. Preserved the ACPI clock
and oscillator rates. With that synthetic bank Vista SP2 Overlay
reached Windows Error Recovery. Two CF9 activity bins near 3.36
and 31.57 s from the first sample. Stopped at the menu and exited
from pause, host exit zero. No desktop, no guest QPF and no motion
result. Stop this candidate on guest error. Reject the additional
hardware identity. No retry, installed disk change, service change,
product or test LOC, new dependency, shared delivery or release.
Keep the existing clock and S28 open.

### S28 P37 Refresh timestamp alignment and media polling

Reused wake32w and wake32v. For each central move, project the
low-word signed difference of DWM qpcVBlank and the post-call
QPC sample from the calibrated return timestamp using guest QPF.
Distance to nearest recorded vertical ACK, absolute p50/p95/p99
in ms, was 0.025/0.034/0.279 for Win7 and 0.046/0.133/0.682
for Vista. Nearest alignment cannot establish causal order or
distinguish omitted refreshes. No BAR3 FRAME_REMAINING reads
during either central minute. Both made 3600 SCANOUT reads.
Do not change scanline reporting to address these samples.

Between interior consecutive scan starts, 161/280 intervals
lacked a Flip. Of them 159/279 also lacked first board issue
and 93/228 lacked a preceding interval movement entry. The
sets intersect. Scan starts differ from ACK and DWM sampling.

Diagnostic media discovery markers bracket the Machine OHCI
letter scan, including any reconciliation. During io37v only,
a second generator read displaced the IDE service marker. Record
that measurement as unavailable. Retained the independent native
port counters. Reject duplicate source reads in the temporary
generator and bracket actual primary ATA DMA servicing in ide.c
for subsequent runs. Verified both instrumented sites in the
generated translation units. No changes to image content,
clock, command ordering or current qualification inputs.

Vista SP2 io37v. 120 scans total 2.213 ms, maximum 0.054 ms.
Three intersected intervals above 50 ms and took at most
0.018 ms each. The longest visible gap was at 59.093 s.
Seven complete counter intervals in that gap contained 10720
PM reads and 388 IDE exits. These were the only seven intervals
over 1000 PM reads. The port counts do not give DMA duration.

Win7 SP1 io37w. 120 scans total 2.142 ms, maximum 0.059 ms.
One intersected a gap over 50 ms, lasting 0.017 ms. 1659
primary DMA service spans total 58.685 ms, maximum 0.456 ms.
129 spans intersected gaps above 50 ms, maximum 0.132 ms.
No SetWindowPos call exceeded 30 ms. No evidence here for
asynchronous optical enumeration or a new worker lifetime.
The seven long intervals total 381.858 ms with 2.319 ms
of intersecting DMA spans, counting each span in full.

Both WDK targets built. Single VP, native 1920x1080 Glass,
1.17 installed in serial Overlays, two overlapping windows,
4560 moves, 120 Hz sampled region. Central 60 s only.

| Metric | Win7 io37w | Vista io37v | Vista io37bv |
| --- | ---: | ---: | ---: |
| DWM frame / refresh | 3599/3599 | 3599/3599 | 3600/3600 |
| Flip | 3449 | 3354 | 3320 |
| Region changes/s | 57.30 | 55.65 | 55.17 |
| Interval p95/p99/max ms | 25.015/34.283/59.518 | 32.596/49.593/199.534 | 33.045/49.775/200.545 |
| Above 33.3 / 50 ms | 69/7 | 118/24 | 141/30 |
| Issue to Flip p50/p95 ms | 7.349/8.302 | 6.559/7.487 | 6.753/7.598 |
| Process CPU seconds | 48.063 | 56.375 | 50.828 |

Vista SP2 io37bv. 24903 primary DMA spans total 1278.706 ms,
p50/p95/max 0.041/0.132/3.307 ms. The 40 moves above 30 ms
total 1944.670 ms. 3107 DMA spans intersect them, 161.813 ms
in full. Across 1878.346 ms of visible intervals above 50 ms,
2193 spans total 101.921 ms. No individual interval includes
more than 7.378 ms of these spans. The longest gap at 52.776 s
again contains all seven complete bins above 1000 PM reads,
12402 reads in those bins. Time in guest filesystem work,
interrupt service and other runnable threads is outside the
synchronous DMA service measurement. The spans bound directly
removable service time only, not downstream scheduling effects.

Normal exits. Reviewed sample boundaries, generated code and
probe ownership. No production or test LOC, dependency, ABI,
guest disk or release change. Keep single VP and S28 open.

### S28 P38 Movement opportunity bound

Reused P37 io37w and io37bv. Relax P21 to allow publication
anywhere inside each movement call. Pair calls in time order
with distinct 60 Hz intervals they intersect. Drop expired
calls and pair the oldest available one first. Calls do not
overlap, so this maximizes pairs by exchange. Sweep the open
phases between consecutive call endpoint residues modulo one
period, including the wrap. Use half-open intervals and
positive overlap. No timed experiment or proposed phase shift.

| 3600 intervals | Win7 | Vista SP2 |
| --- | ---: | ---: |
| Maximum matched | 3558 | 3463 |
| Minimum matched | 3413 | 3356 |
| Best with both ends expanded by 100 us | 3566 | 3467 |
| Longest return to subsequent entry ms | 49.312 | 196.142 |

The expansion is a sensitivity check, not an accuracy claim.
Both maxima fall short of 3570. This bounds fresh call supply
in the observed schedules only. It does not model DWM retaining
work, other pixel sources, variable capture times or the result
of changing execution cost. Do not insert substitute frames.

For 3597 consecutive interior scan starts, group missing Flip
by primary DMA starts in the preceding scan interval. Counts
below are misses / intervals. Ten is a descriptive bin edge.

| Preceding DMA starts | Win7 | Vista SP2 |
| --- | ---: | ---: |
| 0 | 138/3429 | 117/1820 |
| 1 to 9 | 3/91 | 36/567 |
| 10 or more | 10/77 | 127/1210 |

In the last bin 2 Win7 and 47 Vista misses directly follow
another miss. These associations cannot identify service CPU
time. Review scope, timing assumptions and evidence reuse only.
No source, test LOC, ownership, ABI or release change. Keep
S28 open and the original motion workload intact.

### S28 P39 RGB scan and interrupt opportunities

Rejected a temporary GCC unroll directive in the RGB block
comparison. The inner loop back edge disappeared, but text grew
from 4968 to 6592 bytes. For scans producing a frame, median
scan time versus P37 changed from 0.551 to 0.551 ms on Win7
and 0.605 to 0.602 on Vista. Totals 1937 and 2033 ms versus
1944 and 2019. No retained change. WDK builds, 1.17 files and
composition verified, single VP 1080p double window Overlay.
Both 4560 moves and normal exits. Central 60 s, region at 120 Hz.

| Metric | Win7 rgb39w | Vista SP2 rgb39v |
| --- | ---: | ---: |
| DWM frames / refreshes | 3598/3598 | 3600/3600 |
| Flips / region changes per second | 3424 / 57.07 | 3369 / 55.95 |
| Interval p95/p99/max ms | 26.838/34.259/43.403 | 32.324/49.213/200.405 |
| Above 33.3 / 50 ms | 92/0 | 112/22 |
| Issue to Flip p50/p95 ms | 7.381/8.137 | 6.847/7.771 |
| QPC error percent | -0.03235 | +0.000016 |
| CPU seconds | 45.109 | 53.656 |
| P38 maximum matched | 3558 | 3483 |

From first to last central entry minus nominal integer movement
offsets, drift 135.236/218.936 ms. The 139/225 merged periodic
flags correspond to 135.742/219.727 ms at 1024 Hz. Inspect up to
50 prior records since the last observed periodic C read. For
81/137 merges both a render wake and a nonzero last rendering
budget return occur there, versus 18/34 with zero ticks.
Median nonzero ticks correspond to 64.3/62.5 us. Temporal
proximity cannot prove cancellation or guest acknowledgement.
Test whether the existing overdue device opportunity can proceed
without a competing render wake. Preserve queries, timers, time
source and delivery order. No production or test line delta,
guest policy, release or ABI change. S28 open.

### S28 P40 Render wake during a protected device budget

Temporary single VP diagnostics. Reuse the armed Machine timer.
Do not register the competing render wake for one running VP
slice when the device deadline is already due at the heartbeat
sample. Halted waits, normal query and collection, DMA, priority,
timers and guest clock unchanged.

Win7 due40w. 327 such turns, all with the existing 100 us arm.
Run wall p50/p95 0.233/0.630 ms. Two next saw a periodic merge
before a periodic register C acknowledgement. Across the full
minute there were 162 merges, 117 near a render wake with a
nonzero most recent rendering budget return and 23 with zero
ticks by the P39 rule. The overdue predicate misses those cases.
Reject it. No Vista adoption or evidence claimed for due40w.

P40 8974a1b1b3 instead protects the existing extension when
the VP budget exceeds the armed host delay. This also covers
the interval before the host deadline is crossed. Leave the
auto-reset event untouched for the normal service boundary.
No IRQ acknowledgement, query, readback or fence is inferred
from a wake. No change to halted waits, ordinary equal or
shorter budgets, timer arming, DMA write slices or stop.

Both WDK targets built. One VP, native 1920x1080 Glass,
overlapping motion, 1.17 verified in disposable Overlays.
Central 60 s of 4560 moves, 120 Hz region sampling. Normal
exits. Diagnostic builds before extracting the private event
selector. The early overdue trial is retained as failed evidence.

| Metric | due40w | Win7 budget40w | Vista SP2 budget40v |
| --- | ---: | ---: | ---: |
| Frames / refreshes | 3599/3599 | 3598/3598 | 3599/3599 |
| Flips | 3405 | 3485 | 3386 |
| Region changes/s | 56.65 | 58.00 | 56.25 |
| Interval p95/p99/max ms | 32.350/34.018/66.954 | 18.399/33.831/51.158 | 31.279/49.313/199.747 |
| Above 33.3 / 50 ms | 99/5 | 60/5 | 92/21 |
| Issue to Flip p50/p95 ms | 7.372/8.221 | 7.842/9.065 | 7.414/8.859 |
| Process CPU s | 48.281 | 47.406 | 54.391 |
| QPC error percent | -0.02583 | -0.03087 | -0.000002 |
| Merged periodic events | 162 | 50 | 63 |

Of 8223/6114 protected turns none returned zero ticks. In
0/5 the next observed merge preceded the next periodic C
read. Wall p50/p95 0.401/1.271 and 0.557/1.339 ms. Against
P37, merges fell from 152/217 and visible changes rose from
57.30/55.17 per second. Issue p95 rose from 8.302/7.598.
These separate boots cannot isolate all scheduling variation.
In interior scan intervals without Flip, 75/184 lacked both
a first issue and preceding movement start. Only 0/1 had
a first issue during the interval. Tail gates remain open.

The initial temporary compiler script referenced a missing log
helper. Corrected the script and compiled seven current Machine
and test units with the Ninja release flags. Scanout and GPU
checks passed, including the real event branch where available,
extended, equal and shorter budgets and signal preservation.
Reviewed deadline ownership and lifetime, one private selector,
no duplicate scheduler, new state, thread, API or clock rule.
Production +13/-3, tests +5 lines. No disk changes or release.
Retain the timing improvement. S28 and S29 remain open.

### S28 P42 Retain the earlier host wake

Vista SP2 arm42v. Isolated diagnostic on f5fbd3f73d. After
P40, test the separate outer timer. Where the running VP got
more budget than the host delay, arm to that device budget
subject to the existing display, key, viewport and pointer
deadlines. Preserve the normal WHP cap, DMA writes, halted
waits and render protection. The generator rejected an ambiguous
call site before compilation. Restricted it to running slices
and verified both sites. Both WDK builds and host build passed.

One VP, Overlay, native 1080p 60 Hz hardware Glass, overlapping
motion, both 1.17 components confirmed. 4560 moves, no timing
errors, normal shutdown. Central 60 s at 120 Hz sampling.
3599 frames and refreshes, 3381 Flips, 3375 changed samples,
56.25/s. Gap p50/p95/p99/max 16.695/31.695/48.698/215.204 ms,
111 above 33.3 and 20 above 50 ms. Issue to Flip 7.371/9.105
ms p50/p95, CPU 52.016 seconds, QPC error -0.000003 percent.

60312 later arms, median extension 385 us across 60311 paired
turns. Versus budget40v, timer callbacks fell 28209 to 17924
but periodic flag merges grew 63 to 355. Periodic C reads
61379 to 61083. Maximum gap between those reads 3.640 to
5.118 ms. Capture boundaries need not coincide with RTC edges.
Scan interval p99 17.387 ms. Eight complete counter intervals
inside the longest visible gap included 11677 PM reads and
386 IDE exits. No change in region updates/s and worse clock
delivery. The service budget and host wake serve distinct
purposes. Reject the change without a second guest run.

Reviewed separate wake ownership, existing guard conditions,
timing and sample bounds. No retained production or test lines,
ABI, dependency, release or installed disk change. Keep P40.
S28 open.

### S28 P43 Vista file activity during lost motion

io43v on 632fcb86eb with P40 production timing. Temporary
x86 motion probe added guest kernel ETW FileIo and DiskIo
initiation to P34 context switches. Count by operation and
current thread inside each interval over 30 ms. No paths
exported. Vista SP2 Overlay, both 1.17 components, hardware
Glass, single VP, 1920x1080 60 Hz, two overlapping windows.
4560 moves. Trace start, stop, processing and lost counts zero.
Normal shutdown. The diagnostic itself writes ETL and changes
load. Do not substitute its rates for production acceptance.

Central 60 s, 120 Hz region sampling. 3599 frames and refreshes,
3295 Flips, 3285 changes (54.75/s), p50/p95/p99/max gaps
16.718/32.881/65.735/249.992 ms, 139 above 33.3 ms and 50 above
50 ms. Issue to Flip 7.408/8.789 ms p50/p95. Process CPU 57.625 s.
34 periodic merges. QPC rate error -0.0000052 percent.

* The 249.992 ms gap ending at 44.360 s overlaps the interval
  before move 3027 at 44.082 to 44.331 s. System thread 72 held
  229.74 ms of 249.10 ms by switch accounting. During the gap
  1558 [file information queries](https://learn.microsoft.com/en-us/windows/win32/etw/fileio)
  (opcode 74), 17 file writes and 1574 operation ends occurred
  with System scheduled. Only one disk read and 17 disk writes
  initiated. Nine complete host bins contain 15113 PM reads,
  158 IDE exits, zero HLT and 100 ms VP runtime including 58 ms
  hypervisor. Counts overlap. Neither disk bandwidth nor GPU
  completion alone explains this loss of application progress.
* Of 69 long intervals ending within the sample, 58 (57 inside
  SetWindowPos) had the largest scheduled share in svchost PID
  992. Those intervals total 3100 ms, leading threads account
  for 2611 ms. 2835 file reads and 3333 disk read initiations
  across all threads in them. Ten services include SysMain and
  UxSms. No per-service attribution from a PID, no proof of the
  caller of each PM read and no disabling guest functionality.

Reviewed trace boundaries, event types, thread ownership and
measurement overhead. Diagnostic only. No production, permanent
test, interface, driver, installed disk or release delta. S28 open.

### S28 P44 One write per aligned DMA submission

RunWDM 1.18. Negotiate the optional BAR3 words in the
[display contract](../design/WDDM.md). P40 captures show that
most descriptor addresses are page aligned. Combine packet count
and address only where lossless. The KMD owns encoding and Board
owns decoding. Reuse both position checks, queue, DMA validation,
service, fault, serial and ACK logic. No fence shortcut, new
state machine, timing adjustment or shared component change.

The enlarged register fixture first failed to link due to
compiler-generated runtime dependencies. Static simulated register
storage keeps the freestanding test self-contained. Both WDK
builds and add-on checks passed. Verified aligned head and next,
legacy and offset fallback, BAR negotiation, two real submissions
and serials 22 and 23 in the focused Machine BAR check.

Win7 SP1 pack44w and Vista SP2 pack44v. Single VP, separate
Overlays, native 1080p 60 Hz hardware Glass. Both 1.18 components
verified after restart. Same overlapping motion, 4560 moves,
central 60 seconds, region sampled at 120 Hz. Normal shutdown.

| Metric | Win7 | Vista |
| --- | ---: | ---: |
| Head / posted writes | 21447/9556 | 16106/7824 |
| Payload with nonzero low two bits | 20783 | 20656 |
| Snapshot reads / ACK difference | 34604/0 | 27527/0 |
| Frames / refreshes | 3599/3599 | 3599/3599 |
| Groups / Flips | 17324/3464 | 17220/3441 |
| Issue to Flip p50/p95 ms | 7.621/9.066 | 7.496/8.804 |
| Process CPU seconds | 41.203 | 47.203 |
| Region changes/s | 57.62 | 57.22 |
| Gap p50/p95 ms | 16.707/18.538 | 16.697/18.929 |
| Gap p99/max ms | 33.846/67.863 | 34.025/200.202 |
| Above 33.3/50 ms | 61/4 | 68/14 |
| QPC rate error percent | -0.02486 | -0.000024 |

P45 evidence correction. The temporary mark filter omitted
the separate count marker. Its absence cannot prove zero.
The B/P payload was recorded before decoding. Words with nonzero low two bits are consistent with packed
counts for four-byte aligned lists. The trace does not prove
every original offset. Do not infer an exact total.

All four Win7 gaps above 50 ms straddle motion reversals.
At each, moves at the turn and one step back saw the same
frame number. Vista's longest gap has no fresh move until
176 ms into the gap. The P38 optimistic timing model matches
at most 3580 and 3548 calls respectively. Neither proof of
true display rate nor a reason to change the workload.

Keep the demonstrated transaction reduction. Do not claim
a sustained frame gain versus P41 or count guest frame numbers
as changes. Reviewed scope, existing ownership and validation,
legacy negotiation, no extra lifecycle or dependencies, queue
ordering, measured work and distinct driver and board tests.
C and headers +34/-5, INF +1/-1, tests +30/-1. No installed
disk or release change. S28 remains open.

### S28 P45 Motion outside the sampler

P44 archives. Count 3598 interior scan intervals per guest.
136 Win7 and 159 Vista intervals lack Flip. Only 1 and 2
respectively have a first issue without Flip. For the rest
the preceding interval intersects no move in 74 and 44 cases.
Next entry after a VSync ACK with no prior movement overlap
has median offset 0.099/0.303 ms. Changed scans occupy median
0.619/0.599 ms, scan to ACK 1.265/1.190 ms. The latter includes
publication and guest service. These are adjacent observations,
not proof of a specific scheduling dependency.

The host region recorder requests a 1 ms timer period during
its central 60 seconds. It also wakes periodically and reads
pixels. Compare the five seconds from -6 to -1 and +61 to
+66 relative to recorder start, within the same 76 s motion.
Every outside interval has 300 VSync acknowledgements.

| Guest | Before / during / after periodic merges | Before / after Flips |
| --- | --- | --- |
| Win7 pack44w | 96/51/159 | 176/278 |
| Vista pack44v | 328/58/228 | 258/273 |
| Win7 clock45w | 10/50/10 | 186/295 |

Temporary Win7 Machine wake lifetime request. The probe filter
did not preserve its API status. Across the first and last
six seconds outside sampling, 82 Win7 gaps over 2.9 ms between
stage markers in P44 became zero. This is an observation bin,
not a runtime threshold. Fewer merges did not resolve the
initial slow Flips. Keep examining them separately.

Central clock45w. 1.18 Overlay Win7 SP1 single VP native
1080p overlapping motion, both WDK builds passed, DWM on,
4560 moves, zero timing errors, normal shutdown. 3599 frames
and refreshes. 57.78 region changes/s, gaps p95/p99/max
18.373/34.051/67.571 ms, 72 above 33.3 and ten above 50.
Issue to Flip p50/p95 7.578/9.038 ms. QPC error -0.02585
percent. Process CPU 39.328 s. Probe only. No permanent
code or release changes in this step. Verify the running
lifetime, both marker filters and both guests next.

### S28 P46 Run-scoped timer resolution

Request a [one millisecond host timer period](https://learn.microsoft.com/en-us/windows/win32/api/timeapi/nf-timeapi-timebeginperiod)
in RunOS on entry to active execution. Pair successful requests
with timeEndPeriod on pause, stop or error through the same
heartbeat callback. A failed request retains existing waits.
The private flag belongs to the engine, surviving in-run CF9
epoch replacement. No change to QPC, RTC, guest rate, priority,
VP count, clock source or the high resolution waitable timer.
Higher resolution can increase host power use and is not
guaranteed for hidden windows.

First focused control link failed the power button assertion at
control.c line 280. The manual object selection reused board
power from before the P29 layout change. Rebuilt all RunOS
units in that test with the current headers. Both halt and
active controls passed including released timer ownership
on paused and stopped observations. The performance DLL rebuild
already included power.c through its header dependency check.
The arm marker generator also rejected two possible call sites.
Selected only the running VP arm. No assertion removed.

Single VP, separate installed disk Overlays, WDDM 1.18,
native 1080p 60 Hz, Glass, same overlapping motion. Central
60 s with the host recorder, outer five-second windows as P45.
Each 4560 moves, DWM on, zero timing errors, normal shutdown.
Both traces have one acquired and one released period marker.
The release marker reports cleared ownership, not an OS query.

| Metric | Win7 beat46w | Vista beat46v |
| --- | ---: | ---: |
| Merges before / central / after | 14/51/25 | 6/95/2 |
| Flips before / central / after | 189/3439/277 | 279/3437/300 |
| Central DWM frames / refreshes | 3599/3599 | 3600/3600 |
| Region changes/s | 57.10 | 57.20 |
| Gap p50/p95/p99/max ms | 16.720/25.390/40.272/75.677 | 16.694/19.031/33.997/200.607 |
| Over 33.3/50 ms | 83/5 | 88/7 |
| Issue to Flip median/p95 ms | 7.724/9.026 | 7.662/9.248 |
| Process CPU seconds | 46.078 | 44.688 |
| QPC error percent | -0.01881 | -0.000003 |
| Timer lateness p50/p95/p99 ms | 0.368/0.672/0.870 | 0.360/0.694/0.872 |
| Head/posted writes | 21488/9293 | 14971/8928 |
| Separate count writes | 0 | 0 |

Lateness includes timer setup and scheduling from just before
arming to callback entry minus requested delay. The corrected
filter accepts separate packet count markers. Port 70h uses
the same tag with instruction addresses. No payload in the
legal 0 through 3640 count range. This supports the packed
path on these runs only.

Win7 shows an initial half-rate state even with regular RTC.
In seconds -6 to -3 there are 179 movement calls. In all three
seconds the first to last observation shows exactly two refreshes
per frame. Restrict to five readback initiations per Flip interval
with a completion ACK between the fourth initiation and the last
issue preceding the fifth. In 88 of 89 such early intervals VSync
ACK intervenes between that last completion ACK and that issue.
Median gap 10.487 ms. In 1089 such intervals in the central
minute, zero intervening VSync ACK and median 0.256 ms. Vista
early 0/134 and 0.199 ms. This is a subset, not a mapping from
every DMA operation to a single draw. The initial Win7 transition
precedes recorder start. Trace the guest side of the fifth group.

Retain the improvement outside sampling. No sustained central
gain claimed. Win7 CPU and p95 increased and Vista has a long
stall. Probe adds arm and port events. Review covered host timer
ownership and fallback, release on lifecycle transitions,
single-owner WinMM linkage in the product and relevant tests,
no guest policy or new wait loop and matching control checks.
Production C and headers +10 lines, tests +1, three CMake lines
updated. No frozen or installed disk change. S28 open.

### S28 P47 Cold hardware submission

Reused 37 archived stage captures with motion logs and enough
paired z/Z markers. Inspect the gap from the previous Flush
return to the next call start across the entire trace, including
outside central sampling. No new guest run. Descriptive split at
one second, no timeout or production policy. With rounded wall
duration at least 300 ms, zero of 972567 shorter-gap pairs and
115 of 402 longer-gap pairs. None of those 115 calls started
inside the measured 60 s region. Archives include diagnostics
and shared samples. Counts do not estimate occurrence rates
across machines.

Win7 pack44w and beat46w had 340 and 327 ms calls after 8.29
and 15.40 seconds without a prior return respectively. Both
readback boxes 430 by 305, before the observed early half rate.
In beat46w 329.406 ms between scan starts spans the call.
However clock45w had 89 Flips from -6 to -3 s with a longest
28 ms call between -30 and -8 s. Conversely lite28w had a 343 ms
call and 165 Flips in that three-second window. No deterministic
half-rate trigger follows from the stall. Earlier S25 traces also
show that most of the final issue delay can precede UMD Flush.

Isolated x64 host diagnostic on the connected Radeon 890M.
Hardware D3D11, BGRA 430 by 305, alternating clear colour,
copy to staging, End event query, submit, confirm query then
map and verify red. One sequence per API. No guest, DWM draw
workload, texture comparison or shader compilation by the test.
Use the notification event with
[Flush1](https://learn.microsoft.com/en-us/windows/win32/api/d3d11_3/nf-d3d11_3-id3d11devicecontext3-flush1)
and query polling after ordinary
[Flush](https://learn.microsoft.com/en-us/windows/win32/api/d3d11/nf-d3d11-id3d11devicecontext-flush).
Both completed with all pixel checks and exit zero.

| Idle requested ms | Flush1 call ms | Further event wait ms | Flush call ms |
| --- | ---: | ---: | ---: |
| 2500 | 334.842 | 2.957 | 331.445 |
| 4300 | 331.525 | 3.292 | 333.420 |
| 7400 | 325.483 | 2.896 | 326.141 |
| 12500 | 330.325 | 2.935 | not sampled |
| 17 after last gap | 0.685 | 0.191 | 1.069 |

The issuing thread used at most 15.625 ms CPU during any of
the long calls at coarse accounting precision. The API can
return before or after GPU execution. Neither time inside the
call nor the wait after return measures GPU busy time. Host
submission alone suffices to reproduce the stall. No attribution
to a specific power transition or a driver implementation.

Preserve real completion notification. Do not send artificial
work to keep the GPU awake. S25 P22 already showed the cost
of dispatching every Flush on a worker. Consider isolating the
first real submission after inactivity from VP and timer service,
without changing steady submission or exposing unfinished pixels.
The central motion deficit still needs independent work.

Reviewed time boundaries, native API ownership, shutdown,
sampling limits and distinction from product testing. No permanent
production, test, dependency, driver or release change. S28 open.

### S28 P48 Cold context handoff

P47 found no long Flush under one second of inactivity. Use
that observed split only to decide where to run the same call.
At an idle queue head lend the immediate context to one temporary
thread until the call returns. Fall back inline on creation failure.
No new VP or recurring task. Never lend on the second overlapping
job. Join before reuse or release, including BAR cancellation.
The event remains a wake hint. The ordered query, pixel readback
and guest ACK still determine completion. No speculative work.

Development cold48w/v, 1.18 Overlay on Win7 SP1 and Vista SP2,
one VP, 2 GiB, 256 MiB, isolated network, 1920 by 1080 at
60 Hz, DWM and two overlapping windows. Both exited normally.
During all four Win7 Flush stalls of 335 to 347 ms and all
eight Vista stalls of 328 to 347 ms, the executor still started
19 to 21 scans per stall and the guest acknowledged 19 to 21
vertical interrupts. On this adapter the host call still stalls.
Its duration is no longer a synchronous Machine stop. None
occurred during central motion. No steady gain claimed.

| Central 60 s | Win7 | Vista |
| --- | ---: | ---: |
| Changed ROI/s at 120 Hz sampling | 56.65 | 58.15 |
| Interval p95 / p99 / max ms | 32.558 / 34.266 / 50.793 | 18.276 / 33.644 / 199.520 |
| Intervals above 33.3 / 50 ms | 114 / 3 | 46 / 5 |
| DWM frames / refreshes | 3600 / 3600 | 3599 / 3599 |
| Flip count | 3405 | 3491 |
| First submission to Flip median / p95 ms | 7.710 / 9.097 | 6.934 / 8.579 |
| CPU seconds | 42.50 | 44.25 |
| QPC error percent | -0.03384 | +0.000004 |
| Max scan interval ms | 21.388 | 17.938 |
| Max movement entry gap ms | 42.360 | 201.875 |
| P38 optimistic matched intervals | 3568 | 3549 |

Vista's longest visible gap at 30593 to 30793 ms overlaps
the movement gap at 30563 to 30765 ms. Seven whole counter
windows within the visible gap had 12004 PM reads, 249 IDE
accesses, no HLT, 77 ms VP including 44 ms hypervisor and
172 ms Machine CPU. Overlapping counters cannot identify the
caller or assign all delay to PM. Win7 maxima were separate.

Quality review covers private ownership, one flush body, bounded
branching, no public or frozen change, direct cleanup, measured
cost and matching tests. Production +31/-5 lines, test +13.
The scanout default and explicit gpu selectors both passed,
including cancellation, delayed ownership return despite a
signalled GPU and normal completion. No installed changes or
old build. Motion, tail, interaction, recovery, external host
coverage and joint qualification stay open.

### S28 P49 Motion and damage across refresh boundaries

Offline cold48w/v only. Partition by guest display VSync ACK
in the central minute. For each complete interval after the
first, count movement entries in its predecessor. Early means
one entry within the first 2 ms, a reporting bin only. Compare
intervals without a Flip. Count first submissions separately.

| Predecessor | Win7 missing / total | Vista missing / total |
| --- | ---: | ---: |
| No entry | 119 / 132 | 62 / 70 |
| One early | 69 / 300 | 36 / 97 |
| One later | 6 / 3041 | 11 / 3383 |
| Multiple | 1 / 125 | 0 / 48 |

Only three Win7 and one Vista missing intervals had a first
submission. In all 69 and 36 early misses the preceding interval
had both submission and Flip. The next had neither. In 46 and
16 cases the early call even returned before the first issue
within 16 ms of the earlier ACK. Do not assume this identifies
the call whose pixels were composed.

The symmetric movement step is 14 pixels. In each guest, take
the modal last staging width per Flip (364 and 322). For each
miss, inspect the nearest previous and next Flip. A width exactly
one step above that mode occurred on either side of 90/119 and
27/62 no-entry misses, 55/69 and 33/36 early misses. Across all
adjacent Flips one ACK apart, that wider trailing pass occurred
65/3210 and 27/3404 times. Two ACKs apart it occurred 92/193 and
40/74 times. Repeated gaps can share neighbours. Width includes
decoration, clipping and other damage. This supports coalescing
but cannot establish pixel identity or causality.

The corresponding scan partitions contain only five and four
periodic merges in intervals without Flip out of 90 and 48
merges overall. Across the middle 60 seconds, first to last
movement entry drift from the nominal schedule was about 93
and 42 ms. Neither timing alone proves why a given call missed
composition. No motion, frequency, phase or policy adjustment.
Reviewed alignment, sample ownership and inference limits.
Zero code, test or release delta. S28 remains open.

### S28 P50 Follow the moving pixels

Diagnostic only. P48 code, 1.18, one VP, isolated network,
2 GiB, 256 MiB, native 1080p 60 Hz, Glass confirmed on both
serial Overlays. Both completed all 4560 moves and exited normally.
In the central 60 seconds extract the longest same-RGB run in
540 pixels from (12,200) at scan completion, KVM entry and
120 Hz window sampling. Retain position and length only.
This row crosses the moving client. The run was always 244
pixels long. After removing consecutive duplicates and the
host's one extra starting position, all three ordered sequences
agree exactly on each guest. A repeated position at reversal
cannot identify a particular call. No claim about physical scan
timing, other rows or input from this test.

| Metric | Win7 SP1 pos50w | Vista SP2 pos50v |
| --- | ---: | ---: |
| DWM frames / refreshes | 3600/3600 | 3599/3599 |
| Flips / scan changes | 3484/3477 | 3422/3413 |
| Scan position gap p95/p99/max ms | 17.209/33.599/66.941 | 17.461/33.617/216.371 |
| KVM position gap p95/p99/max ms | 17.240/33.605/66.949 | 17.515/33.627/216.373 |
| Scan to KVM entry p50/p95 ms | 0.472/0.583 | 0.474/0.566 |
| KVM entry to sampled position p50/p95 ms | 3.022/11.234 | 3.123/11.127 |
| Sample changes/s including initial | 57.97 | 56.90 |
| Sample gap p95/p99/max ms | 25.612/41.021/67.690 | 25.798/34.961/218.482 |
| Above 33.3 / 50 ms | 60/7 | 93/14 |
| Issue to Flip p50/p95 ms | 7.837/9.148 | 7.355/8.719 |
| CPU s / QPC error % | 43.531/-0.02687 | 51.531/+0.0000001 |

Win7 had 102 double steps and one triple. Vista had 131
double, nine triple, one quadruple and two quintuple steps.
30/103 and 57/143 were within 22 ms of the prior scan change.
40/113 and 70/156 intervals above 22 ms advanced only one step.
Both spatial and temporal gaps are already present by scan.
Sampling adds quantization without losing additional positions.

Both front buffers alternate at offsets 0 and 8294400. On
invalidated captures query the combined 16588800 bytes between
VP runs, still compare all pixels. WHP clean 3373/3486 and
3268/3422. This excludes tracked guest writes only. Investigate
a bounded comparison covering host writes and previous damage
with full fallback on lost identity, reset or uncertainty.

Separately after shutdown, tested the high resolution waitable
timer with timeBeginPeriod(1), direct blocking waits and no
thread pool. For 1000 requests each at 100/300/500/700/900 us
the medians were 518/516/1015/1016/1007 us. A dedicated
thread alone cannot remove this quantization. No clock changes.
Reviewed identity, observer effect, layer scope and evidence
retention. No product or test delta. S28 remains open.

### S28 P51 Bound packed primary comparisons

Between VP runs consume one WHP dirty bitmap spanning both
packed 32-bit primary slots starting at zero. Keep the old
single range fallback for other offsets or padded strides.
Only an active unbanked linear image without a gamma ramp can
opt in. Loss of page proof, identity change or invalidation
requires comparison of both slots before reuse. Raw BAR writes,
decode loss, reset and mode changes invalidate tracking.
A first capture or resize always compares or fills all rows.

Board owns the two byte intervals. Accumulate writes for each
slot from fills, rectangular transfers, uploads including partial
failures, and collected colour and depth, including filter copies.
Only the captured slot can become clean. Every actual RGB change
also dirties those rows in its peer relative to the new snapshot.
Retain the existing alpha mask, row comparison, writer leases,
KVM validation, IRQ and ordering. No parallel snapshot or public
ABI. The 24-byte state is private to the control device.

rows51w/v development, P50 conditions and position checks,
all 4560 motions, serial disposable Overlays and normal exits.
P51 S to G includes the new WHP query. P50's additional diagnostic
pair query was outside its S to G span. Width of the conservative
write interval divided by pitch rounded up gives 250 / 208
typical rows. Actual row rounding may add one. Position sequences
still match in order after the initial host sample. 106 and
120 steps exceeded 14 pixels at scan, including 33 and 47
within 22 ms. Neither cadence nor peak gap is solved.

| Central 60 s | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| P50 to P51 median scan ms | 0.570 to 0.368 | 0.598 to 0.353 |
| Cumulative scan seconds | 2.082 to 1.382 | 2.139 to 1.332 |
| DWM frames / refreshes | 3599/3599 | 3598/3598 |
| Flip / scan position changes | 3476/3459 | 3453/3445 |
| Issue p50 / p95 to Flip ms | 7.746/9.318 | 7.418/9.021 |
| Scan position p95/p99/max ms | 17.313/33.642/67.029 | 17.397/33.619/216.829 |
| ROI/s including first sample | 57.67 | 57.43 |
| ROI gap p95/p99/max ms | 18.440/34.046/67.001 | 18.851/34.175/216.724 |
| Above 33.3 / 50 ms | 66/9 | 69/8 |
| Process CPU seconds | 40.078 | 47.313 |
| QPC error percent | -0.02384 | +0.000004 |

Vista's 29.860 to 30.076 s gap overlaps 210.962 ms
between movement return and entry 2280. Eight complete host
bins contain 11528 PM reads and 407 IDE accesses. Win7's
longest interval contains two full bins with zero of either.
Keep scan savings only. No claim of consistent FPS improvement.

Reviewed ownership, single observer and common byte helper,
bounded state, fallbacks, execution cost and matching tests.
Default scanout and explicit GPU tests passed with alternating
surfaces, a crossing write, peer invalidation, no proof, colour
ramp and resizes. Product +79/-19 lines, tests +44/-11. No
frozen, driver or installed asset change. Joint gates pending.

### S28 P52 Earlier device edge and overdue scan

For P51 pair each changed scan with the last Flip and its first
submission. Infer the latest matching movement entry before that
submission using the triangular position trace. An equal position
on return is ambiguous. Matched 3459/3459 and 3444/3445, including
3458 and 3436 at the latest entry. For 122/127 intervals over
22 ms, the first movement after the preceding inferred index was
later than the first refresh ACK after that issue in 118/114 cases.
75/45 were within 0.3 ms after ACK, 71/39 of those already had
a periodic RTC register C read between scan start and ACK.
Small differences include trace and alignment uncertainty.

Temporary edge52w/v allowed one bounded VP opportunity before
an already due retrace when the board serviced an earlier device
edge and its next deadline was beyond that retrace. P51 workload,
4560 moves each, normal exits. No change to device rates.

| Central 60 s | Win7 | Vista SP2 |
| --- | ---: | ---: |
| Opportunities / movement starts inside | 1269/54 | 1245/26 |
| Requested median us | 179 | 176 |
| Actual to scan p50/p95/max us | 582/987/1366 | 579/1126/1790 |
| DWM frames / refreshes | 3598/3598 | 3599/3599 |
| Flip / scan positions | 3507/3499 | 3477/3472 |
| Issue to Flip p50/p95 ms | 7.679/8.958 | 7.616/9.046 |
| ROI/s including first | 58.33 | 57.87 |
| ROI p95/p99/max ms | 18.412/33.618/69.239 | 18.613/33.554/200.382 |
| Above 33.3/50 ms | 51/6 | 42/8 |
| Process CPU seconds | 41.266 | 50.016 |
| QPC error percent | -0.03789 | +0.000001 |

All positions reached KVM in order. After the opening sample the
ROI matched through the last Win7 and penultimate Vista position.
Vista last scan at 59994.865 ms. Jumps fell to 82/95. P38 relaxed
best supply was 3576/3545. In Vista's largest gap seven complete
bins recorded 11793 PM reads and 141 IDE port accesses.

Reject the speculative hold. A device deadline does not guarantee
an injectable interrupt. Only 54/26 opportunities contained a
movement entry, all with an RTC read. Delaying an overdue scan
can admit a later Flip, with no guarantee of prompt VP return.
No production change, no cadence credit. Keep P51, full gates open.

### S28 P53 Periodic flag service and movement drift

Reused rows51w/v. For each movement entry subtract its nominal
integer millisecond target. First to last central entry drift
+64.990/+78.541 ms. The 67/78 merged RTC flags at 1024 Hz
represent 65.430/76.172 ms. Subtracting cumulative merged
periods offline reduces the median absolute deviation of that
offset from 14.863/16.335 to 0.951/0.745 ms. This explains a
phase trend, not how many frames would survive or the long
Vista stalls. Do not adjust the clock or replay interrupts.

pending53w/v used P51 code, with temporary markers for every
periodic tick, host settlement scope and running budget return.
Same single VP 1080p hardware Glass motion, 4560 moves each,
normal Overlay shutdown. No P52 hold. Sample central 60 seconds.

| Diagnostic | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| Frame / refresh | 3599/3599 | 3600/3600 |
| Flip / scan positions | 3460/3449 | 3467/3460 |
| Issue to Flip median / p95 ms | 7.867/9.102 | 7.446/8.975 |
| ROI/s including first | 57.50 | 57.68 |
| ROI gap p95/p99/max ms | 25.452/40.468/66.609 | 18.694/34.088/198.949 |
| Above 33.3/50 ms | 78/7 | 69/11 |
| Process CPU s | 44.109 | 41.875 |
| QPC error percent | -0.02886 | +0.000003 |
| Movement drift / merged period sum ms | 47.518/48.828 | 59.336/59.570 |
| Periodic edges / already pending | 61440/50 | 61440/61 |
| Merged inside host settlement | 14 | 18 |
| Outside with intervening arm | 9 | 15 |
| Outside without intervening arm | 27 | 28 |

In the last row the two periodic updates were adjacent among
the selected markers excluding USB scan boundaries. No running
budget return between them. Median separation 4/3 us. The next
return reported over 1 ms every time, median 2.049/1.984 ms.
For 25 pairs on each guest the host timer callback appeared
after arming and less than 0.5 ms before the merge. Across the
last row median requested delay 0.688/0.530 ms, arm marker to
callback 1.926/1.823 ms (27 matches per guest). No proof of
exact timer expiry, individual VP residence or interruptibility.
A change solely after budget return cannot separate these pairs.

Scan and KVM positions agree. One interior Win7 position absent
from host sampling. Vista's longest visible gap contains seven
full bins, 11706 PM reads, 242 IDE accesses and three HLT.
Preserve as separate from the phase drift. Reviewed provenance,
phase units, marker limits, CPU and missing work. No product,
test, installed asset or release delta. Pacing remains open.

### S28 P54 Reject a midpoint wake

P53 host arm to callback exceeded 1.5 ms for 148 of 38917 Win7
and 133 of 37298 Vista callbacks for requests up to one millisecond. Of these 121 and 110 requested more than 600 us.
Markers include arming and scheduling overhead.

wake54w tested a midpoint wake within the upper half of the
requested one millisecond timer period. Only the running VP
with a future device deadline matching the wait delay, outside
IDE write slices. Retain full execution budget, actual event
deadlines and P53 markers. No change to priority or clock.

Win7 SP1 single VP Overlay, 1080p Glass, 4560 moves and normal
shutdown. Central 60 s DWM 3599/3599, 3514 Flips, 3511 scan
positions matching KVM and sampled changes after opening.
Issue to Flip p50/p95 7.498/8.519 ms. Visible 58.53/s including
opening, p95/p99/max 18.894/33.419/50.212 ms, 42 above 33.3 ms,
one above 50. QPC -0.01881 percent, CPU 44.219 s.

Compared with existing pending53w, merges before another arm
fell from 27 to 19 but other execution merges grew from 9 to
16. Settlement merges 14 to 13. First to last movement drift
47.518 to 48.280 ms. Running arms 85605 to 93246, callbacks
38917 to 45597. More wake work without a material drift
improvement. Do not attribute the better visible sample to
the wake policy. No adoption, Vista trial or product/test
delta. Keep S28 open and preserve the original timer policy.

### S28 P55 Phase prediction and available calls

Offline only. Reuse P53 traces with the P38 matching rule.
Sweep the open intervals between residues of call endpoints
at 60 Hz. The most favourable fixed phase matches 3571/3532
of 3600 intervals on Win7/Vista. To isolate slow drift, translate
each complete call interval earlier by one 1024 Hz period for
each flag merged by entry in the central minute. Intervals
remain ordered and disjoint. Best matches 3599/3551, worst
3101/3265. Sensitivity only. The model neither changes a
running clock nor predicts how DWM would respond to a repair.

For each capture fit only on the first ten seconds of movement
entries in the central sample. Compute the median entry time
minus its nominal integer ms target and preceding merged periods.
For each subsequent interior VSync ACK add merged periods up
to that ACK to the fitted offset. Classify by distance of ACK
to the nearest predicted 60 Hz lattice point. Use one twelfth
period either side as an analysis band, without retuning per
capture. Count intervals lacking a first board issue.

| Sample | Inside band missing / total | Outside band missing / total |
| --- | ---: | ---: |
| rows51w | 92/429 | 19/2570 |
| pending53w | 54/332 | 15/2667 |
| wake54w | 59/253 | 4/2746 |
| rows51v | 85/654 | 48/2345 |
| pending53v | 37/273 | 62/2726 |

This association survives a separate time window. It does not
justify shifting retrace or recognizing the workload. In P53
Vista the 199.993 ms scan position interval spans 12 ACKs,
with 195.994 ms between movement return and the following
entry and zero intervening merges between the inferred move
entries. P52 position ambiguity applies. Keep long guest stalls
separate. P50 direct wait data also include 9/1000 waits above
1.5 ms for 900 us requests. A dedicated thread alone has no
demonstrated benefit. Reviewed phase assumptions, interval
ordering, evidence reuse and scope. Zero product or test delta.

### S28 P56 Periodic service across cancelled entries

Win7 SP1, same single VP, hardware Glass 1080p overlapping
motion, 4560 moves each, Overlay and normal S5. Temporary
diagnostics only. For a live VP cancelled with an external
yield and a qualifying earlier deadline, publish through that
deadline first. Let RunOS continue settlement against its
absolute unpaused host epoch. Mark the unclipped end and the
first later observation reaching it. No synthetic interrupt.
Session activity alone does not promise external settlement.

due56w saw 17830 splits, 3146 before the previous end was
observed reached. Median excess 100 us, max 1.464 ms. Longest
first split to observed catch-up 5.221 ms. This cannot prove
full accounting on pause, reset, stop or a different owner.
No adjacent periodic merges without an intervening arm.
Of 31 merges 30 were at host settlement. In 25 the guest
accessed port 70h between edges. 27 had a wait request
below 100 us. The index alone does not clear periodic state.

edge57w additionally used the existing overdue opportunity
for a serviced edge when time to deadline was positive but
below that opportunity and the device budget covered it.
2204 such cases, one with a merge. 18085 splits with 3115
overlaps, observed catch-up up to 5.366 ms. Ten merges, all
in settlement and nine with intervening index accesses.

| Central minute | due56w | edge57w |
| --- | ---: | ---: |
| DWM frame / refresh | 3598/3598 | 3599/3599 |
| Flip / scan positions | 3502/3497 | 3375/3358 |
| Issue to Flip median / p95 ms | 7.552/8.803 | 7.791/9.048 |
| ROI/s including opening | 58.30 | 55.97 |
| ROI p95/p99/max ms | 18.151/33.734/67.267 | 32.802/34.136/67.905 |
| Above 33.3 / 50 ms | 54/3 | 106/9 |
| Process CPU s | 47.063 | 39.078 |
| QPC error percent | -0.03184 | -0.02287 |
| Movement drift ms | 25.741 | 12.442 |

edge57w first 20 s had 1200 movements and ACKs, 978 issues
and Flips, 961 scan positions. Of 225 missing issue intervals,
222 started in these seconds. At 10 to 15 s, no merge, yet
52 predecessor intervals had zero movement entries and 52
had multiple. P55 phase estimated with the entire minute
has median -1.54 ms there. The last 30 seconds had 1799
movement entries, 1800 ACKs, issues, Flips, scan positions
and region changes. Scan gaps p95/p99/max 17.161/17.397/17.693
ms, region 17.953/22.941/24.554. Do not remove the opening
losses or count the last segment as a full pass.

Both scan sequences reached KVM in order. Reject both trials.
Reduced movement drift does not ensure stable pacing across
phases. No owner contract change, magic wait floor, guest
policy, production or test LOC delta, installed disk update
or release. Did not take either trial to Vista. Keep the
original WHP and heartbeat code and S28 open.

### S28 P57 Bound packed primary columns

Only track columns for the P51 pair. Use the destination
byte span for one row or a matching pitch with no wrap.
Round outwards to whole pixels. Mismatched multirow pitch
or row wrap uses the full width. Rebuild both records on
pitch changes even at equal surface byte count. Propagate
actual changed bounds to the peer. Other formats, untracked
writers, gamma and direct access retain existing checks.

Scanout and GPU selectors passed including unaligned writes,
page crossings, pitch mismatch, alternating output buffers,
nonzero origins with 64/65/129 pixels and alpha-only edits.
Review covered validated transfer bounds, GPU colour and
depth destinations, upload failure, peer invalidation and
buffer reuse. No driver ABI, frozen, timer, installed disk
or workload change. Production +36/-22, tests +53/-3.

Single VP 1080p overlapping Glass, 1.18 Overlay, central
minute. S to G is elapsed time including scheduling. Compare
archived P53 1.342/1.278 s, not a new control. Width estimates
round the byte span up. Scan positions exclude repeated X.
ROI includes opening sample and host sampling jitter.

| cols57 | Win7 | Vista SP2 |
| --- | ---: | ---: |
| Width median/p95 px | 378/406 | 357/389 |
| Scan total s | 0.965 | 0.899 |
| Scan median/p95 ms | 0.254/0.365 | 0.239/0.334 |
| DWM frame / refresh | 3599/3599 | 3599/3599 |
| Flip / scan positions | 3462/3451 | 3387/3383 |
| Issue to Flip median/p95 ms | 7.837/9.289 | 7.467/8.914 |
| Scan p95/p99/max ms | 17.242/33.645/66.599 | 33.038/33.635/200.295 |
| ROI/s | 57.53 | 56.40 |
| ROI p95/p99/max ms | 25.498/40.879/67.261 | 32.410/35.467/199.841 |
| ROI above 33.3/50 ms | 80/9 | 109/11 |
| Process CPU s | 46.641 | 43.141 |
| QPC error percent | -0.02286 | +0.000009 |

All distinct scan positions reached KVM in order. Interior
ROI sequences matched after trimming boundary samples.
Keep the narrower scan for lower scan cost. No evidence of
an overall CPU or rate gain. Of 138/213 full ACK intervals
without issue, the last position inferred by matching the
latest possible movement before the prior issue was already
the latest returned move at ACK in 126/166 cases. Next entry
median 0.123/0.199 ms later, within 1 ms for 102/135.
In Vista 47 more had an active call. Win7 had four more
equal positions at different indices and eight other cases.
Repeated positions and clock alignment limit attribution.
Vista had 17 movement entry gaps over 30 ms, 985 ms total
including 721 in the preceding call. No single issue to
Flip exceeded 14.366 ms there. Continue investigating
supply and scheduling. S28 remains open.

### S28 P58 Separate RTC collisions and the long application gap

Offline on P57. Group by the second periodic assertion with
PF still pending. Win7/Vista 39/29 were outside host settlement
without a new Machine timer arm, 11/16 outside with another
arm and 13/21 in settlement. First group median separation only
5/4 us. Last arm to timer callback minus requested delay had
median 1.291/1.105 ms for the 38/29 pairs with a callback
before the first assertion. Includes scheduling, not isolated
timer cost. No callback inferred for the unmatched case.

For complete ACK intervals use the first assertion of each
pending pair. Attribute in order to inside, preceding 1/60 s,
following 1/60 s, or elsewhere. Missing first board issues
over intervals, not a count of all distinct missed frames.

| Pair near interval | Win7 | Vista SP2 |
| --- | ---: | ---: |
| Inside | 4/54 | 1/61 |
| Before | 8/54 | 4/60 |
| After | 5/50 | 5/51 |
| Elsewhere | 121/3441 | 203/3427 |

Local coincidence is insufficient. This does not exclude
the accumulated movement phase effect from P55.

Vista entries 2349 to 2350 at 30981.294 to 31187.916 ms:
206.622 ms, previous call 0.95 ms, cumulative sleep calls
205.59 ms including descheduling. Twelve scan starts, twelve
VSync ACKs, 213 periodic marks, 212 PF reads, only two Flips.
Seven complete host samples cover 175.178 ms. 11956 VP calls,
11370 PM exits, 11814 I/O intercepts, zero HLT, 253 native
IDE port exits. VP call wall 130.498 ms, 44.680 ms outside.
Runtime 76.624 ms includes hypervisor 43.520 ms. Coarse
thread CPU 171.875 ms. Overlapping scopes. Even removing
all time outside VP calls in those bins cannot by itself
recover this interval in a fixed schedule. No PM caller
or thread identity inferred from port counts alone.

Win7 longest movement entry interval 35.383 ms, sleep calls
34.959 ms, two VSync ACKs and 35 PF reads. No complete
counter sample inside it. Inspect individual VP calls and
service times around dense PM activity before more timer
changes. No production, test, release or guest change.

### S28 P59 Time the Vista PM path during the long stall

timer59v, single VP Vista SP2 1.18 Overlay, native 1080p
overlapping Glass, normal shutdown. Temporary host counters
only. Same 4560 moves, no DWM timing errors. Accumulate QPC
around RunVP, scalar transfer and register set. Bin at VP
return every approximately 25 ms. Charge return-to-entry
gaps to the next call. Scalar totals can include an operation
straddling either boundary. Timing overhead included. All
2376 complete central bins agree with existing PM counts.
405807 native PM exits, all at 819edda0 in this boot. Common
instruction address does not identify the upstream caller.

ROI gap 33984.007 to 34202.193 ms overlaps move 2467 to 2468
at 33952.152 to 34164.539 ms. Of 212.388 ms between entries,
0.509 ms was in the prior call, 211.786 ms in Sleep calls
including descheduling. 217 PF reads, 13 VSync ACKs, one
Flip. Seven full counter bins inside that gap follow.

| Scope | Count | Wall ms |
| --- | ---: | ---: |
| Full bins | 7 | 175.028 |
| All RunVP | 12041 | 131.785 |
| RunVP ending in PM | 11439 | 121.832 |
| Adjacent PM same RIP, second RunVP | 11228 | 117.351 |
| Between those adjacent calls | 11228 | 14.419 |
| PM exit to next entry, any reason | | 30.009 |
| Scalar transfer including preparation of result | | 1.870 |
| Register set | | 1.916 |

Nested values. The scalar scopes overlap return-to-entry
time. The last two rows together are about 2.2 percent
of these bins. VP runtime 75.893 ms includes hypervisor
44.967 ms, zero HLT. No attribution of all VP time to I/O
or of remaining time to host scheduling. Keep the real PM
and register paths. More promising is identifying which
guest work drives the burst and why it runs at that point.

Central 60 s, DWM frame/refresh 3599/3599, 3449 Flips,
issue to Flip median/p95/max 7.297/8.929/13.813 ms.
ROI 57.37/s, p95/p99/max 18.925/34.236/218.186 ms,
72 above 33.3 and 16 above 50. Process CPU 49.938 s.
QPC +0.000006 percent. Diagnostic only. No production,
test LOC, installed disk, release or clock change. S28 open.

### S28 P60 Vista metadata and motion opportunity

info60v used P57 production code with one temporary alteration
to the P43 diagnostic. Count x86 [query classes and keys](https://learn.microsoft.com/en-us/windows/win32/etw/fileio-info)
and match [operation ends](https://learn.microsoft.com/en-us/windows/win32/etw/fileio-opend)
to the most recent outstanding query by IRP. Count nonzero
keys and objects separately within each interval. No filenames
or raw keys exported. Process the trace after motion. The ETL
itself adds load. Single VP Vista SP2 1.18 Overlay, hardware
1080p overlapping Glass. Normal shutdown. 4560 moves, 66419
mover switch-outs. No trace start, stop, processing, lost event
or DWM timing errors. No key overflow or unmatched layout in
the slow central intervals.

* Before movement 2094 the traced interval lasted 249.11 ms,
  with System thread 56 scheduled for 224.46 ms. All 1557
  queries occurred with System scheduled. All were class 9
  [FileNameInformation](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/ne-wdm-_file_information_class)
  across 345 distinct object values and 345 distinct file
  keys. All 1557 matched status zero. One disk read and 17
  disk writes initiated. Repeated name queries, not proof
  of 345 unique paths or of the initiating kernel component.
  Nine complete host bins inside the 249.882 ms entry gap
  had 15566 PM exits in 16308 calls and no HLT. Fifteen
  VSync ACKs and one Flip over the gap.
* Eleven slow calls led by svchost thread 3320 each had
  one nonzero read key, together 2992 file reads and zero
  disk reads initiated. In five led by thread 3468 there
  were 15 to 25 distinct read keys per call, 257 reads and
  257 disk reads initiated. Different service groups, PID
  920 and 992 respectively. Counts include other threads.
  No service-level claim or policy change.

Central minute 3599 DWM frames and refreshes, 3358 Flips.
Issue to Flip median/p95/max 7.360/8.713/12.846 ms.
ROI 55.88/s, p95/p99/max 32.779/34.511/249.396 ms,
116 above 33.3 and 13 above 50. Process CPU 51.781 s.
QPC -0.000013 percent. Not formal performance evidence.

Offline P57. Use the 3598 interior VSync ACKs with both
neighbours in the minute. Of the 138/213 Win7/Vista ACKs
with no issue before their successor, 83/78 have no movement
call overlapping the preceding ACK interval. Expand both
ends by 1 ms for sensitivity only and 5/12 remain. Greedily
matching distinct calls in order to these 3598 predecessor
intervals as in P38 gives 3496/3469 matches, expanding by
1 ms gives 3566/3527. Neither sensitivity nor coincidence
establishes that delaying an interrupt would help. Keep
the real deadlines. No production, permanent test, installed
disk or release change. S28 open.

### S28 P61 Boot-relative stalls

Reused 26 archived Vista motion traces through P60. For
the longest entry gap in each complete 4560-move sequence,
estimate uptime by adding entry TSC delta times the ratio
of final multimedia elapsed time to total TSC delta to
initial GetTickCount. Nominal uptime only, subject to timer
drift and quantization. Probe starts ranged from 28.890 to
89.984 s after boot. All 26 longest gaps began at about
100.94 to 104.02 s, lengths 186 to 290 ms. Win7 has shorter
clusters near 59 and 120 s, not evidence of identical work.

info61v used P57 code and the P60 probe with additional
in-guest classification of [file keys](https://learn.microsoft.com/en-us/windows/win32/etw/fileio-name)
over the trace. Conflicting categories for reused keys count
as ambiguous. No paths exported. No event loss, key table
or action overflow. At 72.296 + 28.979 s guest uptime the
interval before move 1739 lasted 239.44 ms, 221.26 ms with
System thread 68 scheduled. 1555 class 9 queries, all status
zero. 344 objects and 344 keys. Of these queries 1513
matched DLLs, 36 EXEs, one SYS and five other Windows paths.
All were in the first 100 ms. The following 150 ms included
six ReadyBoot writes and eleven WDI writes with System
scheduled. The probe log had one write in the next 50 ms.
A category does not identify the initiating trace session.

Vista SP2 single VP Overlay, hardware 1.18 Glass overlapping
1080p, normal shutdown. DWM frame/refresh 3598/3598. 3353
Flips, issue to Flip median/p95/max 7.411/8.753/14.694 ms.
ROI 55.60/s, p95/p99/max 32.428/48.777/266.846 ms, 123 over
33.3 and 23 over 50. Process CPU 43.672 s. QPC -0.000005
percent. Diagnostic only, no production or permanent test
change. Keep all early samples.

boot62v added read-only [image rundown](https://learn.microsoft.com/en-us/windows/win32/etw/image-load)
counts from the guest boot ETL after motion. UAC remained
open during the first host samples. First result collection
was premature. Fetched completed 4560-move data, no trace
loss. Exclude this host sample from rate comparisons.
GetTickCount at movement start was 106453 ms, past the
burst. BootCKCL had 64797 events. Last DCEnd image at
-4832.616 ms and last event -4707.208 ms relative to the
initial guest system time, approximately 101.62 and 101.75 s
uptime. ReadyBoot had no image DCEnd events. Clock domains
and opening timestamp resolution limit this comparison.
Normal Overlay shutdown, no guest settings changed.

align63v matched the same Vista boot to its own BootCKCL.
Initial GetTickCount 74937 ms. Move 1579 started at 26359 ms
relative guest QPC, approximately 101.30 s uptime. Its
SetWindowPos took 251.832 ms. System thread 56 held 232.66
ms by context switches. Not an application sleep this time.

| Relative to that entry | Observed |
| --- | --- |
| 6 to 96 ms | 1558 successful name queries across 344 keys, 1516 DLLs |
| 6 to 99 ms | BootCKCL DCEnd, 1675 images, 501 threads and 36 processes |
| 100 to 250 ms | 8 WDI writes and 5 ReadyBoot writes with System scheduled |
| About 253 ms | Last BootCKCL event |

One ms bins. System-time converted boot events relative to
initial GetSystemTimeAsFileTime vs QPC motion events. Clock
readouts diverged by about 20 ms over 76 seconds, so do not
claim exact individual pairing. Both traces reported zero
lost events. No ReadyBoot image DCEnd. This identifies WDI
boot trace rundown concurrent with the name burst and shows
why the movement gap follows boot age. Writes continue after
enumeration. Cannot assign every subsequent cycle to flushing
or storage. Do not disable diagnostics or discard early gaps.

Same Vista profile and 4560 moves. 3599 frames and refreshes,
3395 Flips, 3394 complete measured issue intervals with
median/p95/max 7.240/8.984/14.975 ms. ROI 56.33/s,
p95/p99/max 19.475/35.600/266.483 ms. 99 above 33.3 ms,
23 above 50. QPC -0.000010 percent, 50.797 process CPU s.
All probes ran on the normal desktop in separate Overlays,
read boot files only after motion when applicable and shut
down normally. No policy, installed image, release, ABI,
production or permanent test LOC changes. S28 remains open.

### S28 publication time and device deadlines

Replayed the two 1.18 P57 traces, central 60 s. In Win7/Vista
the 3451/3383 changed scans had median S to G 0.255/0.240 ms,
G to j 0.372/0.370 and j to VSync ACK 0.199/0.228. End to end
S to ACK p50 0.840/0.854, p95 1.096/1.085, over 1 ms 396/331.
Unchanged S to ACK p50 0.312/0.333, G to j 0.001 each.
G marks scan return, j the next timer arm. The interval includes
the position probe, publication with full RGB validation, and the
next turn up to arming. It does not isolate validation cost.
No change to frozen KVM or the pixel contract.

For 2448/2430 changed scans S to j already exceeded the requested
relative timer delay, a lower bound on time since settlement.
Of these, 106/150 lacked a Flip by the next scan vs 28/41 of
the other 1003/953 (last incomplete intervals excluded from Flip
classification). The timer can represent an intentional short
execution opportunity. Crossing the relative delay alone neither
proves a missed interrupt nor implies a frame can be saved.

Win7 edge62w, temporary single-instance host probe, unmodified
1.18 driver in Overlay, same native full-screen 1080p60 Glass
two-window motion. Test only a second time settlement on entry
when no device edge was serviced in the preceding settlement,
VSync is pending and the device deadline has passed. The extra
marker was filtered by the logger. Existing RTC marks independently
show 668 periodic events between G and the following j, vs zero
in both archived runs. This is not a count of all settlements.
Normal exit. Central 60 s, 3599/3599 DWM frames/refreshes, QPC
-0.0314%, 3458 Flips, 3451 changed scans, 3450 external changes
(57.52/s), external interval p50/95/99/max 16.700/18.926/33.975/
66.847 ms, 70 over 33.3, eight over 50, CPU 47.063 s. First
issue to Flip p50/95 7.694/9.137 ms, S to ACK on changed scans
0.847/1.111. 186 merged RTC periods vs 63 in cols57w. No useful
change in effective rate. Do not infer isolated causality from
one sample. Reject before Vista rollout. A pending interrupt can
outlive one turn and does not prove a guest execution opportunity.
Keep one settlement and the existing ordering. No production,
guest disk or release changes. S28 remains open.

### S28 P63 Match empty issue intervals to actual coordinates

Offline on P57 and P62. Use 3598 adjacent VSync ACK intervals
with one preceding interval in each central minute. For each
interval without a first board submission, compare the last
scan position before its opening ACK with the requested position
of the latest SetWindowPos entered by that ACK. Carry the last
observed position across unchanged scans. Use P50's row and
the P52 time alignment. Equality does not identify a unique
call at reversal, prove a full-frame match or time an input.

| Observation | cols57w | cols57v | edge62w |
| --- | ---: | ---: | ---: |
| No first issue | 138 | 213 | 142 |
| Last scan matches latest requested position | 129 | 193 | 137 |
| Of those, scan predates preceding ACK | 5 | 22 | 6 |
| Of matches, next call within 1 ms after opening ACK | 105 | 135 | 115 |
| Of near calls, last PF read between scan start and ACK | 72 | 87 | 98 |
| Of near calls, last PF read after ACK | 32 | 43 | 17 |

In cols57w/v, 38/39 empty issue intervals had one movement
starting within the preceding interval before its first issue
and returning by the opening ACK. 37/39 already showed the
requested coordinate on a changed scan in that preceding
interval. One Win7 interval had no such scan. Counting a move
in the preceding interval as still available can overstate
the amount of work waiting for the GPU. With the latest-entry
cutoff shifted by 50 us either way the P57 match counts hold.
At 150 us later they fall to 57/163. Ordering at that scale
needs an independent check.

Cross-check with cRefresh sampled by the guest after each move.
Use the modal offset of cRefresh minus the zero-based most recent
ACK index. Exclude samples ending within 2 ms of either ACK from
the offset fit only. Modes 3719/4358/3556, supported by 3160/3185,
3020/3062 and 3112/3138 samples. Count a gap if no post-move
sample reports the preceding refresh number. A gap can include
scheduling through the timing query, not just the movement.

| Trace | Gap with no issue | Gap with issue | Matching coordinate with issue |
| --- | ---: | ---: | ---: |
| cols57w | 112/138 | 31/3460 | 28/3460 |
| cols57v | 136/213 | 96/3385 | 19/3385 |
| edge62w | 122/142 | 30/3456 | 26/3456 |

The association survives the extra settlements in P62. Most empty
intervals start with the latest requested coordinate already in
the scan. Further shortening submitted GPU work alone cannot supply
a new application position. Investigate timing from the last RTC
read through dispatch, including movement delays on the other
side of ACK. Neither PF nor ACK proves the thread was ready.
The archive decoder positions.cjs alongside edge62w reproduced
the tables' primary counts. Diagnostic only, no production
or test LOC delta, no new boot, no release. Keep S28 open.

### S28 P64 Separate the last sleep from host wake latency

P32 scheduler evidence, same movement calls. For each central
entry, count periodic register C reads with PF after its last
recorded pre-Sleep TSC and through the entry timestamp. All
3583/3580 Win7/Vista rows had at least two. The interval also
includes the message pump and time query. When the preceding
multimedia reading was one ms short and exactly two PF reads
followed, Win7 entered one ms late in 883/883 cases. No assumption
that every Sleep(1) lasts two ticks on other hardware.

Among empty first-issue intervals with the next movement entering
within one ms of ACK, 79/121 Win7 and 66/136 Vista samples met
both conditions. Of those, 79/61 were one multimedia ms late.
The first PF read preceded ACK in 79/64 and the second in 52/50.
Median last sleep marker to entry 2.978/2.915 ms. On Win7 only,
the 79 had estimated ready-to-switch median 0.071 ms, p95 0.120.
Do not extrapolate the full trace's long ready delays to this
subset. No corresponding Vista ReadyThread evidence.

P57, new classification independent of whether coordinates match.
For each central minute estimate the RTC epoch from the minimum
of assertion time minus edge index times 1/1024 s, including
merged periods. Do the same for scans at 60 Hz. Ten-second
minima varied by less than 0.01 ms on each trace. These are
lower envelopes of observations, not exact hardware deadlines.
Associate the last PF read before movement with the last preceding
assertion. In 34/106 and 43/135 near empty intervals its estimated
due time preceded the estimated retrace by more than 0.1 ms.
34/42 of those show a Machine timer callback between the last
arm and the assertion. Arm to callback minus requested delay
median 0.468/0.458 ms, compared with 0.346/0.263 ms median from
requested expiration to estimated retrace. Includes host scheduling.

Running VP only, if a future device deadline is driving the wait
and precedes a requested retrace, cap the host wake request at
the separation of the deadlines, rounded up to a microsecond.
No change to the underlying device or video deadlines, VP budget,
render wake selection, clock, interrupt delivery, halted path,
write slices or workload. No new thread, state or retry loop.
Serial Win7 SP1 and Vista SP2 1.18 diagnostic Overlays, 1080p60
Glass, standard overlapping pair, 4560 moves each, normal exit.
Tested inline before extraction. Bound production use to waits
within the requested host timer period. No adjusted request
exceeded that period on either motion trace.

| Central 60 s | gap64w | gap64v |
| --- | ---: | ---: |
| DWM frame / refresh increments | 3599/3599 | 3598/3598 |
| Flips / changed scans | 3496/3494 | 3432/3420 |
| Issue to Flip p50/p95 ms | 7.786/9.059 | 7.272/8.977 |
| ROI/s including opening | 58.23 | 57.02 |
| ROI gaps p95/p99/max ms | 24.815/33.710/50.632 | 18.974/34.480/216.528 |
| Over 33.3/50 ms | 52/1 | 80/15 |
| Scan change gaps p95/p99 ms | 17.158/33.509 | 17.386/33.855 |
| CPU seconds / merged periods | 42.641/60 | 45.922/75 |
| QPC rate error percent | -0.02333 | +0.000011 |
| Adjustments / affected cycles | 2232/1987 | 2505/2078 |
| Original / adjusted median us | 596/237 | 611/301 |
| Callbacks on adjusted arms / before original expiry | 2198/913 | 1908/739 |

Every changed scan position reached KVM in order. Host observer
had an opening sample on Win7. Vista SetWindowPos reached
209.721 ms. Retain the stall and 12 consecutive no-Flip cycles.

For each scan after the first take the last nominal RTC edge
before nominal retrace. Count a timely read if the first PF read
following the observed assertion preceded nominal retrace. Of
3599 scans per guest, P57 1699/1789 became 2098/1902. Median
nominal RTC edge to read 0.740/0.658 became 0.558/0.619 ms.
Keep the targeted wake for this improvement. Relative phase,
host scheduling and guest load differ. No isolated FPS claim.
Vista CPU rose 2.781 s and gaps above 50 ms rose from 11 to 15.
Review extra arms and idle cost before release. No stable 60 Hz
claim, S28 open.

Reviewed unsigned deadline order, rounding, timer ownership,
no changes to DMA or GPU completion and no shared ABI changes.
Rebuilt scanout and GPU selectors passed after extraction,
including short, equal, overdue, longer and masked wait cases.
Production +21/-5, tests +22. No disk or release changes.

### S28 P65 - narrow idle primary observation

P64 against P57 on Vista had +2.781 process CPU seconds. Machine
CPU rose 2.110 s, 1.812 in the first 20 s with IDE exits 43214 to
81733 (last 40 s 8894 to 9004). Whole-minute ATA service wall rose
0.241 to 0.461 s, timer callbacks fell 36844 to 36127. Storage is
a confounder, not proof of the entire difference.

Reuse the existing cold flush criterion at an empty queue. Query
only the visible primary then, discard both damage histories and
require fresh evidence on expansion. The WHP clean proof includes
address, backing and length. Never read the worker's flush timestamp
while it owns the context. Partial last page and return to paired
capture tested. Focused scanout and GPU checks passed.

cold65w/v, single VP 1.18 Overlay Glass 1080p overlapping windows.
All 3600 motion scans per guest retained both pages. Win7 / Vista
SP2 visible ROI changes 57.53 / 57.00 per s, gap p95 19.060 / 19.144,
p99 34.038 / 34.329, max 68.288 / 216.858 ms, 76 / 85 above 33.3
and 4 / 11 above 50. Submission to Flip p50 7.644 / 7.350 and
p95 8.939 / 8.734 ms. QPC errors -0.032 / +0.000013 percent.
3454 / 3425 Flips, 146 / 175 no-Flip intervals, one / zero
with a new submission. No motion gain claimed.

idle65w/v, following 60 s after dismissing the probe. 3478 / 2887
single-page observations (median query 157 / 118 us), 3476 / 2880
skipped scanout. Warm paired idle medians 285 / 213 us in different
activity conditions. 3 / 137 Flips including Vista sidebar activity.
Total query wall 681 / 485 ms. Retain for narrower work, no whole
process savings inferred. Process CPU 29.234 / 6.188 s, Machine
26.031 / 4.969 s, RunVP wall 57.453 / 57.033 s, VP runtime 1.161 /
2.013 s. These overlap. Both guests shut down normally. Idle CPU
and cadence remain open. No release or joint acceptance.

### S28 P66 - separate the last clock delivery from the movement deadline

Reused P57, P64 and P65 only. For each consecutive pair of VSync
ACKs internal to the P65 central minute with no new first submission,
find the first movement entry strictly after the first ACK. Exclude
boundary ACKs. Apply rows in order. Near means within 2 ms for
analysis only. A PF read is a register C read with the periodic flag.

| Condition | Win7 | Vista SP2 |
| --- | ---: | ---: |
| Previous movement still in SetWindowPos | 0 | 40 |
| Next entry not near | 13 | 17 |
| Near, last PF read by ACK | 52 | 60 |
| Near, another periodic edge and PF read after ACK | 81 | 58 |

In the last row the last periodic edge before that read was due
after nominal retrace in 80/81 and 58/58 cases. Median due offset
+0.876/+1.000 ms. In the preceding row 27/52 and 40/60 were due
before nominal retrace but only 6/12 already asserted by then.
Use the P64 lower-envelope estimates, not exact deadlines. No
claim that a PF read alone woke the application.

Repeat the P38 ordered matching at the observed refresh phase.
Start 3600 half-open bins at the estimated first central scan
deadline, period 16666667 ns. Keep each actual call return. Relax
its entry successively to the last PF read before entry, associated
periodic assertion and its nominal deadline (never later than
entry). Count distinct bins with a matching movement opportunity.

| Capture | Actual | Read | Assertion | Due |
| --- | ---: | ---: | ---: | ---: |
| cols57w | 3519 | 3522 | 3528 | 3548 |
| cols57v | 3473 | 3478 | 3481 | 3516 |
| gap64w | 3556 | 3557 | 3558 | 3570 |
| gap64v | 3492 | 3496 | 3501 | 3513 |
| cold65w | 3546 | 3547 | 3550 | 3560 |
| cold65v | 3501 | 3506 | 3508 | 3515 |

Only one due column reaches 3570. This is sensitivity to the final
delivery with fixed later events, not predicted FPS. It cannot
model subsequent scheduling, DWM retention or coalescing. Do not
retime VSync or spin on the last edge. No code or acceptance change.

### S28 P67 - sampled Machine thread cycles and clock outlier

Win7 P65 had 26.031 s Machine CPU in 59.952 s, with 57.453 s in
RunVP and 1.161 s VP runtime. Vista had 4.969 s in 59.991 s with
57.033 s in RunVP and 2.013 s VP runtime. The elapsed time outside
RunVP is too short to explain the Win7 charge alone. Do not treat
that charge as a measure of software emulation. 15.625 ms accounting
steps, individual bins can report more CPU than wall.

P67 adds 64-bit thread kernel and user times and QueryThreadCycleTime
to the existing roughly 25 ms samples. Also bracket only the first
following RunVP call, including QPC and immediate exit bookkeeping.
This is a biased sample of the call stream. Report raw cycles, not
elapsed time. Use complete same-thread intervals in the central
minute. The following idle minute starts after closing the result
window. Keep Vista sidebar activity. Serial single VP 1.18 Overlay
Glass, 1920x1080 overlapping windows, no production change.

| Central measure | vp67w | vp67v |
| --- | ---: | ---: |
| ROI changes/s | 58.12 | 56.98 |
| p95 / p99 / max ms | 18.634 / 33.819 / 66.250 | 19.082 / 34.501 / 215.533 |
| Above 33.3 / 50 ms | 60 / 3 | 78 / 17 |
| Flip count | 3493 | 3428 |
| First submission to Flip p50 / p95 ms | 7.798 / 9.338 | 7.556 / 9.203 |
| Motion process CPU s | 39.844 | 49.891 |
| Idle process CPU s | 7.922 | 3.734 |
| Idle thread kernel / user s | 3.531 / 2.938 | 2.250 / 0.844 |
| Idle Machine million cycles | 7938 | 10477 |
| Idle RunVP wall / VP runtime s | 57.731 / 1.697 | 57.127 / 1.954 |

For idle bins with under 1 ms VP runtime and sampled call over
2 ms, 761 / 703 such calls total 3339 / 3118 ms and 70.58 / 70.69
million cycles. Thread CPU ordering reverses relative to cycles.
Cycles do not establish frequency or actual on-core duration.
No evidence for sustained spinning across these waits. P65 high
charge not reproduced or cleared. Both above idle target.

Vista move 2449 occupied 32691.524 to 32906.021 ms, overlapping
the ROI gap 32726.883 to 32942.416. Eight complete bins in that
call span 200.05 ms with 13209 RunVP calls, 12524 PM reads, 248
IDE port exits, no HLT. VP runtime 85.22 ms includes hypervisor
48.65 ms. Machine 385.81 million cycles. Consistent with the P61
burst, no new service attribution. A second ROI gap 49893.308 to
50059.567 spans parts of moves 3479 to 3484, two Flips, six full
bins with 2631 IDE exits and 2633 PM reads in 5593 calls. Keep
both tails. Do not charge whole gaps to either port.

Vista QPC error +0.000007%. Win7 QPF 1952382, measured effective
rate about 1949428 Hz. Six successive 588-move spans spaced 590
indices apart around -0.15133% (absolute
range 0.151324 to 0.151329%). Outside the gate. In 23 archived
Win7 P29-P65 samples with binary movement, host log and VP
counters all absolute errors were under 0.042%. New sample
indicates a boot-specific frequency mismatch, not progressively
changing rate. No clock compensation. Both Overlay exits zero.
Keep cadence, clock and CPU open. No joint acceptance.

### S28 P68 - avoid unchanged boot surface sweeps

Use the last Win7 startup run of 25 ms bins with over 500 PM
reads and equal VP returns. Estimate the recent guest TSC zero
from the second such bin using 1996213 counts/ms. P67 vp67w had
an unchanged 1024x768 scan at +125.039 through +125.171 ms,
bracketing the vicinity of the P18 125.073 ms observation.
Reported QPF relative to 1949427.4 over 125 ms corresponds to
+189 us. No scan crossing +125.073 in the other 23 P29-P65
traces with counters. Possible interference, not proof of HAL
endpoints. QPC and animation supply remain separate questions.

Use existing WHP dirty observation for unbanked linear RGB32
without a gamma ramp even before BAR3 activation. Pair history
still requires an active enhanced primary. Changing the bank
revokes the observation even if the window is gone by the next
sample. Mode, decode, pending origin, direct CPU, DMA and failed
observations retain existing invalidation and comparison rules.
No dependency on guest time, boot phase or OS. +14/-3 including
test. No Shared or guest changes.

First temporary script targeted the wrong source for a format
marker. First added BAR fixture test failed 0xc0000005 calling
the VGA window setter without a wired VGA board. Corrected the
marker and moved bank exclusion to the capture fixture. No
production null fallback. Scanout, GPU and original BAR passed.
Full bank routing remains in the linear guest integration gate.

Single VP 1.18 Overlay Glass 1920x1080 overlapping pair. Win7
boot68w and Vista SP2 boot68v both exited normally. Of 979 / 184
non-enhanced linear samples all were 32-bit. Skipped 808 / 154
unchanged sweeps. Median query 60 / 57 us. Changed images still
compared, 129 / 24. On Win7, eight checks within the first 125 ms
after estimated TSC zero skipped comparison in 29-47 us. P67
unchanged 1024x768 scan median 140 us. No overlap at 125.073 this
time. First 60000 PM reads exhausted at 1.154 s on initial boot.
No direct calibration endpoints. QPF 1949970, error -0.02785%.
Vista QPF 3579545, +0.000003%. Repeatability remains open.

| Central 60 s | Win7 | Vista |
| --- | ---: | ---: |
| DWM frame / refresh | 3599/3599 | 3598/3598 |
| Flip / changed scan / paint | 3481/3474/3474 | 3481/3473/3473 |
| No Flip / with first submission in interior intervals | 119/9 | 118/4 |
| Issue to Flip p50 / p95 ms | 7.803/9.762 | 7.492/9.157 |
| Paint p95 / p99 ms | 17.601/33.771 | 17.514/33.538 |
| ROI/s including opening | 57.90 | 57.90 |
| ROI p95 / p99 / max ms | 18.814/33.708/51.016 | 18.605/34.073/234.475 |
| ROI above 33.3 / 50 ms | 59/5 | 57/10 |
| Process CPU s | 47.344 | 44.734 |

Vista move 2063 at 27162.947 to 27355.477 ms overlaps the
27192.4 to 27426.8 ms ROI gap. Maximum Flip interval 232.946 ms.
Win7 maximum Flip interval 38.750 ms. ROI is a 120 Hz window
region sample, not panel timing. No sustained motion improvement
claimed. Keep cadence, input, idle and clock gates open.

### S28 P69 - reversal loss before host presentation

Reconcile P68 boot68w and boot68v unchanged central intervals.
For each ROI gap above 33.3 ms, locate the last paint E at or
before each endpoint and the last scan S at or before each E.
Count F between those scans, excluding the first scan. All 59
and 57 gaps span exactly one new E and at least two scan
periods. 53 and 48 span one Flip. The remaining 6 and 9 span
two Flips, with nonempty Y damage but no produced image V after
the first Flip. These include 5/5 and 7/10 gaps above 50 ms.
All 15 start with sampled position 1 or 19 of 0..20 and lack
the extreme position before returning inward. No intervening
host paint to blame on 120 Hz sampling in these intervals.

Check all 179 complete reversals per guest, from SetWindowPos
entry at each extreme through the start of the opposite turn.
Look for that extreme in X from produced scans. Count the first
B/P after a Flip inside the narrower interval from return at the
extreme through entry of the next move.

| Turn observations | Win7 | Vista SP2 |
| --- | ---: | ---: |
| First submission in interval, extreme visible | 168 | 166 |
| First submission in interval, extreme absent | 0 | 0 |
| No such submission, extreme visible | 4 | 4 |
| No such submission, extreme absent | 7 | 9 |
| Of absent, no VSync ACK in interval | 4 | 7 |

All 15 double-Flip tails coincide with absent extremes. A skipped
turn can bring the window back to the identical previous position,
lengthening the visible gap even when two Flips complete. ACK
does not timestamp DWM taking a snapshot and B/P can occur later
than that snapshot. Do not infer causality from marker order
alone. Prioritize the phase of application wake and DWM sampling
ahead of first submission. Keep the workload, all tails and
thresholds. No new guest run or performance gain claimed.

### S28 P70 - reject partial relative timer debit

Win7 cost70w only. Temporary Z diagnostic, no guest or source
change retained. For active VSync with a future device deadline
outside the IDE write slice, sample live ticks before arming the
running VP timer. Subtract whole microseconds elapsed since the
last settlement if less than the wake interval. Leave expired
opportunities and the actual core budget unchanged. Scanout
fixture passed. Same 1.18 Overlay Glass 1080p overlapping motion,
normal exit. No reason to deploy this candidate to Vista.

Central minute: 2895/3601 DWM frames/refreshes, 2588 Flips,
2572 paints, 42.88 visible changes/s. ROI p95/p99/max
45.699/81.165/146.729 ms, 449 above 33.3 and 105 above 50 ms.
Issue to Flip median/p95 8.332/21.473 ms. Process CPU 37.641 s,
2617 RTC merges. Phase report QPC -0.03285%. Fixed six-span
follow-up failed because only 3436 moves finished in the window.
Keep the full interval. First 20 s had 27 merges and 1114 Flips.
The next 40 s had 2590 merges and 1474 Flips. External sample
intervals also lengthened, e.g. p99 20.711 ms in seconds 30-35.

Of 160 adjacent stage records separated by over 8 ms, 69 run
from core return b to timer callback entry T. In total 116 end
at T. Only 14 of 160 overlap an external sampling interval above
16.667 ms. Marker ordering across threads is not proof of a wait.
No attribution of the entire decline to either the candidate or
host load. Separate callback dispatch, listener drain and thread
execution before further timer changes. No baseline rerun.

### S28 P71 - listener drain and single VP handoff

Win7 SP1 drain71w, production scheduling with temporary QPC and
QueryThreadCycleTime marks before unregister, between unregister
and callback drain, and after drain. Includes measuring overhead.
Classify by last callback entry observed between markers, not by
inferred listener ownership. Win7 1.18 Overlay single VP native
1080p60 overlapping Glass. Normal exit. The first offline decoder
had a local name collision, corrected against the same data.

Central 60 s, 98098 complete intervals total 358.033 ms,
179.320 unregister and 178.713 drain. Twelve above 1 ms total
26.802 ms and 368463 thread cycles. Eleven include a timer entry
during drain. The longest spent 0.005 ms unregistering, 7.550 ms
draining and 36726 cycles overall. Low cycle counts are consistent
with waiting. They cannot separate runnable time without a CPU from
blocking, identify which worker was delayed or prove the cause of
P70. No overlap of those twelve waits with the 107 ROI intervals
above 33.3 ms, two overlaps among 79 Flip intervals above 33.3 ms.
This does not exclude downstream effects in later frames. Keep
the callback lifetime barrier. P70 remains rejected.

DWM 3599/3599, 3401 Flips, first issue to Flip p50/p95
7.780/9.431 ms. 56.55 ROI changes/s, p95/p99/max
32.301/34.376/67.756 ms, four above 50 ms. 91 RTC merges,
QPC -0.02635%, process CPU 38.031 s. No cadence pass.
P68 b to adjacent T marker gaps totaled 32/44 ms on Win7/Vista
against 2664 ms in P70. These are not direct drain measurements.
No VM, driver or product change retained in P71.

Owner ends S28 general scheduling investigation here. T45 owns
remaining single VP, clock and wake analysis including callback
latency under contention. T44 S29 retains graphics correctness,
attribution and joint delivery. No release or waiver of actual
measurement thresholds in this diagnostic.

### S29 P2 - reuse an already forwarded sampler region

Inside a single posted submission the VP is stopped, source binding
and first target are fixed, and earlier GPU writes are ordered before
the sampler copy. Remember only the last fully populated rectangle.
A contained request needs neither another GPU copy nor a guest margin
seed. Never infer coverage between rectangles. A new binding or DMA
ends this proof. The retained shadow is still invalidated on forward.
No change to staging, CPU visibility, completion or reset.

Extended the two-draw list to sample another coordinate in the
untouched guest margin after a clipped draw. Scanout and GPU selectors
passed, including shorter views, ordered publication and reset.
A temporary counter on that GPU test observed five actual forwards
and four contained requests among nine. This is fixture coverage,
not a desktop speedup. Production +16/-5, tests +11/-4 lines.

Reused P68 central 60 s traces to scope the next audit. R is a
colour staging request, C begins a row-copy batch and F requests a
flip. Rectangular colour bytes are width times height times four,
excluding driver padding, depth and any additional host movement.

| Measure | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| R / F | 17413 / 3481 | 17426 / 3481 |
| Colour bytes | 3870431024 | 3073151908 |
| MiB per F | 1.060 | 0.842 |
| Another R before an intervening C | 5010 | 7 |
| Flush calls / cumulative wall seconds | 17413 / 7.570 | 17426 / 6.908 |

These markers identify overlapping staging starts, not hardware
parallelism. C can occur multiple times per group. Flush wall time
includes driver and scheduling and cannot stand for fence wait.
Separate Vista list grouping from actual dependency stalls in S29.
One connected display adapter reported by PnP, AMD Radeon 890M.
Only the SP2 installed Vista disk is present. No second adapter
or RTM pass inferred. Joint qualification remains pending.

### S29 P4 - graphics transfer ledger

Single VP SP2 gpu29v and SP1 gpu29w, development 1.18 Overlay,
hardware Glass on the 890M. Same native 1080p60 overlapping windows,
4560 moves per guest, central 60 s. Normal shutdown. Temporary
markers count logical bytes, excluding padding and driver copies.
The first offline decoder reused a variable name. Fixed and read
the same files. No baseline rerun.

| Measure | Win7 | Vista |
| --- | ---: | ---: |
| DWM frames / refreshes | 3599/3599 | 3599/3599 |
| Flip requests / staging groups | 3469/17350 | 3431/17166 |
| First issue to Flip median / p95 ms | 7.613/9.169 | 7.627/9.334 |
| ROI changes per s | 57.75 | 56.98 |
| Gap p95 / p99 / max ms | 18.292/33.734/66.375 | 18.592/34.188/216.150 |
| Above 33.3 / 50 ms | 53/1 | 78/13 |
| Process CPU s | 38.391 | 44.500 |
| Source equality hits / lookup attempts | 28963/42098 | 36101/70711 |
| Full / partial upload bytes | 1788460800/2457353304 | 571443752/867590984 |
| Target seed bytes | 3945179072 | 2539508300 |
| Colour staging bytes | 3855622412 | 3029993752 |
| Upload / seed / staging MiB per Flip | 1.167/1.085/1.060 | 0.400/0.706/0.842 |
| GPU inherited bytes | 220235360 | 175828 |
| Second staging starts / maximum outstanding | 3707/2 | 4/2 |
| Nonblocking query calls / wall ms | 28981/49.96 | 26118/51.01 |
| Successful query return to Map marker total ms | 176.32 | 245.20 |
| Flush call wall ms | 7208.26 | 6798.30 |
| Staging request to Map median / p95 ms | 0.889/1.891 | 0.638/1.672 |

Outstanding spans start before staging copy and end after ordered
CPU publication. They can include already finished GPU work.
One Vista group remained across the right boundary. No explicit
blocking fence wait in this steady path. GetData uses DONOTFLUSH
and Map uses DO_NOT_WAIT. Flush wall spans include driver work and
scheduling. No estimate of GPU busy from these spans. Guest fence
ACKs, individual draws and filter rows need not equal query count.

Vista stacked 2070 two-filter and 3431 four-filter groups. All
17864 inputs had row padding, bypassed shadow comparison and
uploaded 490547568 bytes. They use distinct row destinations and
share one ordered collection per group. The second-list decoder
accepts draws only. Offset views of the preceding output require
visible data. Earlier posted filter trials sub30v and filter28v
lost cadence. Retain the existing visibility boundary. Target
seeding remains necessary for blending and uncovered pixels.
P2 contained forwarding never fired in these two desktop traces.

In 3598 complete scan intervals per guest, 128/169 without Flip
also lacked a first issue, 3/0 had one. This is not an input
or final acceptance result. Preserve the gaps for T45. All 1901
Win7 full uploads were 940800 bytes, each preceded since the prior
upload by one or more inherited GPU regions. Forwarding drops
the matching packed view shadow. Investigate isolating transient
copies from that view without changing the cache limit or trusting
guest addresses for content.

### S29 P5 - retain packed texture contents across GPU forwarding

Use the existing transient padded layout for a forwarded view.
It has no retained pixel shadow. The packed view stays in the
same bounded LRU until eviction and still compares actual bytes
after CPU or DMA access. Slot zero keeps its exact-binding proof
only in one synchronous submission. No new resource type, cache
budget, API, guest or ordering change. Production +8/-6, test +23.
Scanout and hardware GPU checks passed. The posted-list test first
caches packed pixels, forwards another generation with the same
address, then verifies both the retained shadow and a changed guest
texel on reuse. Shorter view, clip and reset cases retained.

Win7 SP1 view29w, same single VP 1.18 Overlay and native 1080p
overlapping Glass, exit zero. In the central minute all 42025
content checks had a packed shadow, 28828 matched. Zero full
uploads, 13197 partial uploads totaling 2569481504 bytes.
Source MiB/Flip 1.167 to 0.710 (-39.2 percent), seed 1.080,
staging 1.061. 3565 second requests with maximum depth two.
Comparison plus shadow wall 1344 ms, Flush 7094 ms. P2's
additional contained region check had no desktop hits.

DWM 3599/3599, 3452 Flips, 3441 changed scan positions all
matching KVM. All 3440 matched issues used the latest entered
movement coordinate. All 3440 interior host position changes match
scan order, with an initial external position and last scan at
59992.338 ms outside the paired set. This checks movement rather
than every pixel. Issue to Flip p50/p95/max 7.617/8.767/12.322 ms.
Of 3598 complete scan intervals, 148 lacked Flip and first issue,
zero had first issue without Flip. ROI 57.35/s, p95/p99/max
22.858/33.829/67.189 ms, 67 above 33.3 and six above 50.
QPC -0.01933 percent, process CPU 39.625 s. Retain the transfer
reduction. No frame-rate gain inferred. Keep all timing misses.

### S29 P6 through P10 - Windows publication and serviced guests

Use Vista Ultimate SP2 and Windows 7 Ultimate SP1 x86 per owner.
Earlier RTM results remain historical. Limit hardware findings to
Radeon 890M. No second adapter was tested or needed to run the guests.

Full impact from 580982afd7 included S28 Shared P25. First delivery
run-93c059cb-af29-4ca3-9f65-ea733aebafad failed after 295.998 s.
The allocation fixture needed the two WDK register macro bindings
already used by the mode test. Fixed the two exact names. The gate
passed independently. Recovery run-5ea8b99d-1715-41dd-bf98-66974dca0e27
rejected the changed fixed inputs before tests. No bypass.

Delivery run-c7e31f91-e61d-45d8-9875-1ef38783a573 published
run-22c4f3b6-3b32-4353-98be-59dba6145ecc. 186.224 s wall,
build 12.378, discovery 1.222, verification 2.370, publication
0.378 and tests 160.836 s. 173 batches, foundation 25, gates 17,
L0/L1/L2/L3 256/867/224/162 all passed. P6 NXVM 891ccd7187,
P7 MyNES 26d1764353, P8 MyRaidenII d0cacaa4ab, P9 RunOS
73c5c81adc. Verified remote after each fast-forward. All 16 images
retained. Exact release bytes used on both desktops.

- nxvm64.exe f1bb9ab98a05030cfd38e4ee2e19d97baa621e62137aa9882a65ced14bcde200
- runoswhp.dll 3a7b1d650e7978efb9f9905b41e9ba236839a7b0372923be42994aaa908b5b9c

Serial single VP 2 GiB, 256 MiB VRAM, isolated network, installed
disk Overlays, native 1920 by 1080 at 60 Hz. WDK guest drivers
1.18 built separately. Verified RunWDM, RunUMD and DWM on each
desktop after restart. Vista first showed 1.18/1.9 with DWM off
while Setup awaited restart. Excluded that state. No base disk edits.

| Release measurement | Win7 | Vista |
| --- | ---: | ---: |
| DWM frame / refresh delta, moves 480 to 4079 | 3606/3606 | 3610/3610 |
| Distinct frame values in those 3600 samples | 3474 | 3160 |
| Host ROI changes in 60 s excluding initial sample | 3463 | 3261 |
| Effective changes/s | 57.72 | 54.35 |
| Gap p95 / p99 / max ms | 23.575/33.923/65.181 | 33.092/50.451/300.792 |
| Gaps above 33.3 / 50 ms | 70/1 | 153/35 |
| Motion / idle process CPU seconds | 50.063/2.094 | 56.922/7.156 |
| Key to pixel median / p95 / worst ms | 28.550/32.182/40.366 | 62.678/64.024/94.638 |
| Resize to four markers median / p95 / worst ms | 372.197/926.495/2469.617 | 656.459/714.638/720.670 |

Host DC sampled at nominal 120 Hz in a 540 by 160 motion region.
Guest index bounds and host wall intervals differ. Sampling can
merge changes and shift intervals. No panel or exact GPU busy claim.
Neither trace shows sustained half rate. Neither meets the cadence
or latency targets. Zero changes in the idle region cannot prove
zero submissions. Idle CPU 3.49 and 11.93 percent of one core.
Do not assign the Vista maximum to a particular service without
a matched trace. Use P4/P5 for instrumented cost and QPC evidence.

Twenty posted X keys to alternating visible colour at full resolution.
Twenty maximize/restore requests between 658 by 504 and 1920 by 974,
all reached changed dimensions and all four guest markers. Posted
modifier messages initially left Win7 in fullscreen and the first
request timed out at 1920 by 1080. The window reads GetKeyState.
Used real Ctrl+Alt+F on the verified foreground instance to exit
and return to fullscreen. Four corners are a redraw proxy.
Both desktops showed Start, Explorer scrolling, overlapping windows,
Flip 3D from Quick Launch and return. Both processes exited zero.
Win7 Notepad prompted on shutdown. Exclude this from power timing.

The separate workload audit found duplicate producers for the
diskless wrapper and test entry in the x64 monitor and POST tests.
P10 092a74c417 shares fixture objects, preserving both executable
links and the GNU wrap. No receiver changed. Test-only delivery
run-889a89ad-4254-4d07-b906-331e3387f0ba failed in guest-dos,
guest-qualify and guest-pci before expected VGA output, status 7.
Changing job count invalidated run-8c956dc4-8098-45fe-839c-1c4c02377258
before tests. Same publication run-d172b566-b53a-41ad-8640-f6dbe7bad895,
original budget and explicit continuation
run-d2dff4a9-6cd5-4f96-aa69-e03ebfc66d65 passed 1 gate, 8 units
and 21 integration cases in 20.987 s including retained passes.
The new workload report confirms one object per fixture source.
Keep the startup limit failures open for attribution. No change
to timeouts. Verified remote and accepted baseline 092a74c417.
Since 580982afd7 RunOS production +357/-82 and tests +311/-36.

### S29 P12 - separate WDDM resize from legacy tray repair

One VP Overlays. Keep the same 658 by 504 to 1920 by 974 four-corner
test and include the initial switch. The first Win7 diagnostic ended
before measurement when foreground ownership failed. Launch normally
windowed for this investigation. Both drivers verified at 1.18 with
composition active. GetTickCount inside the helper is coarse and not
aligned with host QPC. Do not subtract independent clock intervals.

Win7 returned success for 18 known reverse changes without forced
enumeration. Most calls reported 62 to 110 ms, one 438. Host corner
p95 315.182 ms, first 763.130. First-use delay persists. A new
session mode cache would duplicate the KMD pair and the gain is not
isolated. No Win7 cache change. Preserve forced enumeration.

Vista delivered monitor notifications and changed modes successfully.
The two synchronous Explorer calls after ChangeDisplaySettingsW took
up to 313 and 500 ms respectively in this sample. These are not
prerequisites for painting. Dispatch legacy taskbar repair only for
the RunVBE service. Use the already opened volatile service key to
identify the binding. No OS guessing or new timeout. Keep mode
enumeration on Vista. No driver or installed disk change.

New helper on Vista passed all 20 switches, restored the tray and
opened Start. Resize p50/95/worst 600.101/718.582/1623.477 ms,
first switch worst. Retain removal of synchronous calls from the
WDDM worker. No measured tail improvement. Windows mode setting
alone reached hundreds of ms in the diagnostic. More work needed
to separate guest scheduling, mode setting and post-change redraw.
Both WDK builds and add-on checks passed. The two packaged x86
helpers match the tested executable byte for byte. Production
+6/-5, no new persistent state. Only resize adds one decision.

### S29 disposition

T44 closed under the approved graphics boundary. S29 P11 f30945c909
records the joint run and P12 03e73fb599 removes redundant tray work.
No claim of sustained 60 distinct updates/s. Retain S26 direct presentation
as deferred pending an authorized change to frozen frame exchange.
Use the S29 P6 through P10 table above as the release baseline, including
the old helper for both systems. The P12 Vista helper result stands separately.
No permanent installation or other host GPU qualification claimed.

P12 scoped delivery run-96f3dedd-10d5-4b6c-976f-cc833335a914
published run-09d59452-2bf4-417e-9332-6df7b9396860.
Build 17.813 s, tests 48.959 s, total 83.176 s.
One gate, eight units and 21 integrations passed, including all three
previous startup failures. Workload check passed. Verified accepted
delivery run-697d93d9-cfa5-470a-a1fe-72f040f6a9f4.
Final runoswhp.dll SHA-256
805a6536ca01fe1cdb3dba5cd52d18bdec2f57aee6e4ef6908d5c4a735bb102c.
Both images are 806091 bytes. Only ten bytes changed at offsets
136-137, 216-217, 501198, 501201, 501203-501204 and 615940-615941
in PE timestamps, checksum and build text. Reuse desktop evidence.

#### Eight review gates

Review from b7d8037b18 through 03e73fb599 in the three intervals
below to exclude intervening repository reorganizations. Count
touched paths in each interval, including removed implementations.

1. Performance accepted for graphics. S29 P4 and P5 separate
   query wall time from blocking. Two in flight, ordered completion,
   no blocking fence wait in the measured steady path. Retaining
   packed content cut Win7 source bytes per Flip by 39.2 percent.
   Keep blend seeds and CPU-visible readbacks. Both release DWM
   deltas reached 1:1, with long gaps still visible. No transfer
   saving assumed for Vista padded filters.
2. Complexity reviewed. UMD send grew from 14 to 58 for compatible
   groups, splits, limits and ordered dispatch. Retain distinct
   dependency and fallback checks. P12 adds only the service decision.
   Peaks are fixtures checking FDC deadlines, reset and queue ordering.
   See function counts below.
3. Ownership verified. UMD batches primitives, KMD owns allocation
   and completion, Machine owns GPU views and collection. Board
   retains scan and IRQ ordering. RunGuest owns legacy shell repair.
4. Simplicity verified. Removed redundant tray work, duplicate fixture
   compilation and repeated packed texture uploads. Keep byte checks
   where guest writes can invalidate a view. Rejected P70 remains
   withdrawn. RunOS production +2241/-423, tests +1591/-100.
   Shared production +285/-67, tests +133/-10. Build and tools
   +63/-58. Exclude documentation, manifests, bindings and binaries.
5. Dependencies verified. S28 P25 removes false Soft dependence
   from WHP link selection. Host D3D11 and guest WDK remain separate.
   No dependency from shared Machine to the App or frozen edits.
6. Test ownership verified. P5 posted-list mutation checks and P10
   distinct monitor and POST entries cover different outcomes.
   Joint 1551/1551 and scoped 30/30 passed with no case waived.
   P10 parallel startup failures preceded Running. Preserve possible
   contention for T45 if repeated. No proven memory cause.
7. Execution reviewed. Reuse S17 and S28 traces. P6-P10 records
   rejected recovery, required repeat and 186.224 s successful run.
   P12 used affected scope only. Keep original budgets.
8. Symmetry verified. Both guests preserve visibility before
   completion and release state on reset. P4 documents the different
   filter layouts. P12 limits old taskbar repair to the binding
   that needs it. No guest-name switch or new lifetime state.

T45 owns missing first issues, wake and timing attribution including
P71, Vista stalls, idle CPU and response tails. Keep Windows mode
change and redraw separate from scheduling. Recheck the P12 first
switch and complete pixels in T46. Track any confirmed rendering
fault with the graphics owner. Retain all numeric challenges.

#### Changed function counts

Windows sources on both sides, lexical union of conditional paths.
One plus if, loop, non-default case, ternary and short circuit terms.
Count CHECK, STEP and REQUIRE or RELEASE macro decisions once and
CLEAN twice. Exclude comments, strings and directives. Group by file
with common RunOS prefixes shortened. Before/after, dash for absence.
Each interval ends with count, decision sums and peak scores.

~~~text
b7d8037b18 to facb3d3434

src/app-runos/addon/wddm/adapter.c | start 18/22, query 11/11, interrupt 11/13, dpc 2/3, render 14/32, one -/19
src/app-runos/addon/wddm/draw.h | send 14/58, geometry 35/33, flush 1/3, set_display_mode 3/4, present_surface 18/19, equal -/3, append_vectors -/2, join -/12, primitive -/13, group_limit -/14
src/app-runos/addon/wddm/mode.h | snapshot 9/9, monitor 6/6, reuse_monitor -/5
src/app-runos/addon/wddm/present.h | draw_locations 29/30
src/app-runos/addon/wddm/primitive.h | layout 12/16, strip_bytes 7/4, inputs 17/15, pack_strip 31/38, field_bytes -/4, move -/2, screen -/19, long_program -/4, vector -/4, clip_position -/5
src/app-runos/addon/wddm/queue.h | cancel 1/1, retire 4/5, request_preempt 3/4
src/app-runos/addon/wddm/resource.h | destroy_resource 11/12, lock 41/42, unlock 5/6
src/app-runos/addon/wddm/runtime.c | destroy_client 2/3
src/app-runos/addon/wddm/shader.h | slot 12/11, vertex_input -/2
src/app-runos/addon/wddm/submit.h | kick 1/5, submit_locked 3/2
src/app-runos/board/control.c | control_read 17/18, control_write 24/30, render_packet 30/40, transfer_pixels 27/29, display_service 6/9, display_finish 3/7, display_ack -/4, list_start -/8, display_follow -/7, display_accept -/1, display_second -/9
src/app-runos/board/display.c | decode_changed 4/4, pixels_write 1/1, scanout_write 10/10, display_retrace 5/5, display_install 8/8
src/app-runos/board/transfer_interface.h | list_length -/2, batch_count -/4, mesh_bytes -/1, mesh_length -/3, mesh_valid -/10
src/app-runos/machine/console.c | capture 28/35, clean_primary -/1
src/app-runos/machine/driver.c | wake_destroy 5/5, reset_epoch 1/1, set_heartbeat 1/2, run 49/46, deliver 6/6
src/app-runos/machine/driver_interface.h | budget_us -/6
src/app-runos/machine/gpu.c | release_target 5/5, release_input 3/2, gpu_destroy 15/18, gpu_create 4/5, gpu_target 7/13, depth_target 8/8, sources 15/16, blend 10/13, extended 1/2, strip_bind 35/40, texture_view 13/19, same_source 6/12, upload 11/12, inputs 11/16, draw_box 8/11, image_program 6/13, stretch 24/45, gpu_submit 11/25, collect_rows 2/2, gpu_collect 9/11, gpu_service 10/16, retain_view -/2, find_input -/13, changed_box -/15, seed -/3, extend -/17, inherit -/3, forward_pixels -/2, projection -/22, unit_projection -/4, pixel_origin -/13, coverage -/18, filter_program -/15, native_pixel -/8, atlas_uv -/6, atlas_point -/14, uv_slot -/27, sample_box -/35, source_clear -/10, filters -/9, pending_source -/4, exchange -/1, forward -/11, issue_second -/19
src/app-runos/machine/heartbeat.c | settle 15/20, delay_us -/2
src/app-runos/machine/scanout.c | key_activity 3/4, scanout 17/17, copy_rows -/9
src/app-runos/machine/strip.hlsl | run 92/98, vs 1/1, psImage 2/6, psFilter -/3
src/app-runos/product/host_ports.c | com_number 7/-, port_device 7/7, port_collect 9/6, port_resolve 6/-, host_ports 8/8
src/app-runos/product/main.c | main 4/4
src/nxvm-hardware/board-base/board_deadline.c | nxvm_hardware_board_base_deadline_observe 39/3, nxvm_hardware_board_base_other_deadlines -/27, nxvm_hardware_board_base_dma_deadlines -/11, nxvm_hardware_board_base_isolated_floppy_dma -/12
src/nxvm-hardware/board-base/dma_bus.c | nxvm_hardware_board_base_dma_no_competitor -/3, nxvm_hardware_board_base_dma_channel_exclusive -/6
src/nxvm-hardware/chips/fdc8272/fdc.c | nxvm_hardware_chips_fdc8272_dma_byte_active -/13
src/x86-core-base/machine/memory.c | x86_core_base_machine_rom_page 2/2, x86_core_base_machine_memory_borrow_page 6/6, x86_core_base_machine_memory_overlay_page 20/21, x86_core_base_machine_memory_map_page 26/26, x86_core_base_machine_memory_map_next 15/16, x86_core_base_machine_memory_map_storage 1/1
src/x86-core-base/machine/memory_routes.c | x86_core_base_machine_memory_register_device_route 23/24
src/x86-core-base/machine/runtime.c | x86_core_base_machine_take_clean -/3, x86_core_base_machine_set_session_active -/3
src/x86-core-base/machine/scheduler.c | x86_core_base_machine_advance_to_next_deadline 7/1, x86_core_base_machine_advance_bounded -/9, x86_core_base_machine_settle_host_time -/3
src/x86-core-base/plan.c | x86_core_base_region_valid 9/12
src/x86-core-whp/executor.c | x86_core_whp_map 4/7, x86_core_whp_update 30/31, x86_core_whp_refresh 23/24, x86_core_base_executor_reset 7/7, x86_core_whp_sync_parity 7/-, x86_core_whp_enter 8/8, x86_core_whp_consume_dirty -/10, x86_core_whp_unique_loan -/10, x86_core_whp_take_clean -/9
src/x86-core-whp/machine.c | x86_core_whp_input_words 9/10, x86_core_base_machine_execute_budget 26/28, x86_core_whp_set_session_active -/5, x86_core_whp_machine_take_clean -/2
src/x86-core-whp/management.c | x86_core_whp_management_window 5/5
src/x86-core-whp/store.c | x86_core_whp_prove_spill 10/11, x86_core_whp_stage 15/16, x86_core_whp_ram_operand 14/15
test/app-runos/addon/wddm/allocation.c | check_queue 47/58
test/app-runos/addon/wddm/mode.c | run 44/51
test/app-runos/addon/wddm/runtime.c | submit 48/85, rgb565 25/38, pairs 16/24, stream_offset 27/27, solid 31/32, semantics 32/44, triangles 28/38, shaders 12/13, run 24/28, invalid_positiont -/4, positiont -/46
test/app-runos/integration/machine/bar.c | solid_draw 25/42, gpu 29/33
test/app-runos/integration/machine/control.c | exercise 17/19
test/app-runos/machine/console.c | resize 10/10, window_roundtrip 1/3
test/app-runos/machine/draw.c | verify_row 4/4, packed_colors 6/6, sparse_rows 7/6, main 1/1
test/app-runos/machine/gpu.c | gpu_submit 1/1, gpu_finish 3/4, gpu_samplers 3/3, gpu_linear 10/11, gpu_refresh 3/10, gpu_image 2/3, gpu 24/24, gpu_batch -/9, gpu_mesh -/6, gpu_filter -/4, gpu_coverage -/48, gpu_list -/47
test/app-runos/machine/scanout.c | capture 3/3, deadline 1/1, keyboard_pacing 6/7, main 5/5
test/app-runos/product/host_ports.c | usb 2/-, host_ports 9/7
test/nxvm-hardware/board-base/board_fdc_smoke.c | main 134/136, nxvm_hardware_test_board_base_fdc_competing_deadline -/1, nxvm_hardware_test_board_base_fdc_deadline -/2
test/x86-core-base/machine/memory_routes_smoke.c | x86_core_base_test_machine_mapping_runs 13/13
test/x86-core-base/plan_smoke.c | main 3/3
test/x86-core-soft/machine/machine_scheduler_smoke.c | x86_core_soft_test_machine_scheduler_attachment_before_fpu 26/28
test/x86-core-whp/integration/executor_smoke.c | main 57/57, x86_core_whp_test_integration_check_tracked_window -/2
test/x86-core-whp/integration/machine_smoke.c | x86_core_whp_test_integration_check_local_apic 18/20
tools/runos/shaders.c | wmain 7/7
216 [ 1862, 2849 ] [ 134, 136 ]

03b702ca88 to 7ddedddb4d

src/dll-runos/machine/driver.c | dll_runos_machine_run 46/46
src/dll-runos/machine/gpu.c | dll_runos_machine_filter_program 15/16, dll_runos_machine_uv_slot 27/36, dll_runos_machine_unpacked_filter -/8, dll_runos_machine_gpu_resume -/4
src/dll-runos/machine/strip.hlsl | psFilter 3/5
src/x86-core-whp/executor.c | x86_core_whp_enter 8/6, x86_core_whp_run_interval 38/39, x86_core_base_executor_run 4/4, x86_core_whp_run_scheduled 2/2, x86_core_whp_begin -/5
src/x86-core-whp/machine.c | x86_core_whp_service_once 9/9
test/dll-runos/machine/gpu.c | dll_runos_test_machine_gpu 24/26, dll_runos_test_machine_gpu_unpacked -/7
test/integration/whp/machine_smoke.c | x86_core_whp_test_integration_hold 1/2, x86_core_whp_test_integration_check_reset 79/83
test/integration/whp/poll_smoke.c | __wrap_x86_core_whp_run_scheduled 5/5
17 [ 248, 286 ] [ 79, 83 ]

3d2a8a8d73 to 03e73fb599

src/app-runos/addon/wddm/adapter.c | start 22/22, interrupt 13/12
src/app-runos/addon/wddm/queue.h | read_irq -/4, issue -/7
src/app-runos/addon/wddm/submit.h | kick 5/3
src/app-runos/addon/winnt/runguest.c | resize 8/9, follow 23/23, start 7/7
src/app-runos/board/control.c | control_read 18/22, control_write 30/34, transfer_pixels 29/30
src/app-runos/board/display.c | decode_changed 4/4, extended_write 4/4, pixels_write 1/1, scanout_write 10/11
src/app-runos/board/display_interface.h | written -/16
src/app-runos/board/power.c | read_port 4/7
src/app-runos/machine/console.c | clean_primary 1/14, capture 35/34
src/app-runos/machine/driver.c | set_heartbeat 2/6, run 46/46, driver 1/2
src/app-runos/machine/driver_interface.h | retrace_wake_us -/7, render_event -/3
src/app-runos/machine/gpu.c | gpu_destroy 18/18, texture_view 19/20, extend 17/14, forward_pixels 2/3, inputs 16/18, stretch 45/42, gpu_submit 25/26, collect_rows 2/2, gpu_collect 11/11, gpu_service 16/17, gpu_cold -/3, flush -/2, flush_join -/3, contains -/4
src/app-runos/machine/heartbeat.c | sample_host 3/3, ticks -/1, sample_ticks -/3
src/app-runos/machine/scanout.c | same_row 9/16, copy_rows 9/13, scanout 17/30, equal_block -/2
test/app-runos/addon/wddm/allocation.c | check_queue 58/76
test/app-runos/integration/machine/bar.c | gpu 33/41, snapshot -/1
test/app-runos/integration/machine/control.c | check_time 1/1
test/app-runos/integration/machine/power.c | check_power 8/11, sample_ticks -/1
test/app-runos/integration/product/main.c | main 3/2
test/app-runos/machine/console.c | window_roundtrip 3/5
test/app-runos/machine/draw.c | verify_row 4/4, packed_colors 6/6, sparse_rows 6/6
test/app-runos/machine/gpu.c | gpu_list 47/51, gpu 26/29
test/app-runos/machine/scanout.c | capture 3/3, main 5/5, retrace_wake -/1, partial_rows -/8, columns -/5, primary_pair -/14
64 [ 629, 785 ] [ 58, 76 ]
~~~
