# M2 T43 Desktop rendering

## S1 admission

Baseline 6f43cd4ecd. [Scope](../proposals/m2-composition.md). T42 passed hardware 9Ex rendering on both guests. Composition was disabled and scaled presentation failed on Win7. No Glass claim.

## S1 disposition

Admission 11b1dae27c, probes 334b549a0f. Both WDK checks passed
(Vista 7.767 s, Win7 6.343 s), new probes compiled strictly.
Visible serial Overlay using T42 host. Win7 reports DDI 9Ex, WDDM
1.0 and D3D enabled in DxDiag but WinSAT graphicsop.cpp:263
reports non-WDDM. Selecting Aero left DWM off. After reboot event
9007 still reports no WDDM (win7-dxdiag.png, win7-9007.png).
Vista WinSAT skipped DWM citing missing PS 2.0 and D3D9 despite
HAL success. First real shared create failed 80070057. After reset
to 384x288 the 320x240 Present failed 80004005 like T42 Win7.
See vista-winsat.png, vista-share.png and vista-scaled.png.
Neither system proves DWM submission. Keep this open through S3.
Both exited normally. Reuse the authorized WDK inputs and guest
staging recipe, remove spent packages. No release at diagnosis.

## S2 presentation

P1 5288dfcecd admitted implementation. P2 9692a5ea7d restored
historical fields changed outside the active packet. S2 first WDK
build lacked the fixture device definition and then the variable
length copy required CRT memcpy. Included device definitions and
used the actual fixed clip size. Both strict builds passed (5.862
and 5.805 seconds). Targeted BAR and D3D11 checks passed, including
a clipped 3x2 to 5x3 stretch. Visible Vista and Win7 Overlays
both passed /scaled with the 384x288 buffer on a 320x240 window.
See vista-scaled-ok.png and win7-scaled-ok.png. These prove four
back buffer reads and successful PresentEx. Host tests check the
destination pixels. Neither proves composition.

Vista pfnAllocateCb returned 80070057 (vista-allocation.png).
Four additional bytes of shared flags failed to help and were
removed. Win7 KMT shared allocation returned C000000D. Win7
/share failed in d3d9.dll with C0000005 before create returned.
See win7-kmt.png and win7-share-fault.png. Keep S2 open.

Win7 check.exe isolated CreateAllocation from DestroyAllocation.
An ordinary 16x16 ARGB resource returned a device handle and freed
successfully. The shared variant returned C000000D from create with
both handles zero. An explicit driver resource handle did not help.
The second probe counted successful handle lookups inside OpenAllocation
only. Four failing shared creates advanced allocation, lookup and free
from 3/3/1 to 7/7/5, with describe unchanged at two. Supplying both
resource and allocation private data did not solve it. See
win7-handles.png and win7-open.png. Both Overlay sessions exited
normally. No diagnostic handle or counter belongs in the driver.

The optional allocation usage hint made no difference. Both ARGB
16x16 and XRGB 1024x768 failed with paging fixed at eight calls
and standard requests fixed at four. The query counter was missing
and its column is unusable. See win7-usage.png and win7-page.png.
Win7 9Ex also returned 8876086C once with matching guest DLL bytes
(win7-share-invalid.png). The earlier exception remains unexplained.
Use transfer.exe /share to separate KMT create from glass.exe /share.
Both are required to pass before accepting shared resources.

## S2 event queries and shared resource lifetime

The owner allowed driver trials on the scratch volume with a temporary
273 GiB floor on the repository volume. Integration resumed above 275 GiB.
All trials used visible disposable sessions. No installed image changed.

On Win7 the DWM adapter queried the event list after a count of zero.
Accepting the empty list alone did not lead to device creation. Vista
adapter queries succeeded without observed DWM device creation. Expose
the one implemented EVENT through the existing marker and fence path.
Reject a wrong data size without writing to the caller. Both Vista SP2
and Win7 SP1 completed the real 9Ex event after drawing, released the
query and device to zero references, reset and passed all four pixel
checks. See vista-event-pass and win7-event-pass in the S2 archive.
The test deadline bounds waiting only, it cannot produce a pass.

Both desktops still reported composition off. The first Win7 identity
probe lacked a runtime dependency and was rebuilt freestanding. D3D9Ex
and DXGI then agreed on the adapter LUID and 256 MiB. Adding DLL version
metadata changed 0 to 6.0.0.2 but left composition disabled after an
enable request returned success. No version workaround retained.

The Win7 standard graphics trace had only a header. Classic events
did not decode the cause. The test driver instead recorded callback
order. A single KMT share created and opened one allocation successfully,
then closed and destroyed it before returning C000000D. The allocation
data was 20 bytes at both calls. Supplying separate runtime and resource
records as well changed the resource size from zero to 20 at both calls
with the same outcome. No shared handle reached the caller. See
win7-life-result and win7-format-result. Windowed ARGB, both XRGB/ARGB
conversion directions, target blending and filter queries all passed
(win7-format-hal). These queries do not prove rendering or Flip.
Keep the earlier shared texture failure open. No tracing in production,
no claim of DWM submission and no S2 acceptance.

## S2 board scanout and guest qualification boundary

Board revision 7 adds one register to post a byte address for the
next retrace. The existing scanout path validates the visible extent.
Immediate origin changes and mode changes cancel the pending page.
The x64 BAR check passed with zero, 8192 bytes (2048 pixels), a page
crossing the end of VRAM, immediate replacement and mode cancellation.
No second clock or worker. The board and BAR delta is +49/-18 lines.

The candidate addon and its strict checks took 5.634 s for Vista and
5.683 s for Win7. These are development times. KMT reported software
flip queue length 30 on both, but the Vista SP2 raw shared create still
returned C000000D. The fullscreen 9Ex probe failed during CreateDeviceEx
on both guests. Application events identified d3d9.dll and C0000005.
Win7 logged a successful 0x81 back buffer allocation and Flush, with
no SetDisplayMode entry. The separate Win7 share probe completed HAL
creation and failed at a different offset without a logged shared
texture create. Neither diagnostic priority nor residency was observed.
No conclusion about the cause from the module name or offset alone.

See win7-entries-list, win7-share-front3, win7-entries-event,
vista-flipresult43d and vista-flip-event43 in the S2 archive.
Both visible Overlay sessions shut down normally. No installed image
or release changed. Keep guest flip advertising out of the board
delivery. Shared creation, fullscreen and DWM remain unaccepted.

## S2 isolated target and flip diagnostics

Separate /target from /share and /flip. The first requests one shared
ARGB render target through CreateRenderTargetEx, checks its token and
releases it. It never substitutes a system-memory texture. The second
still requires a two-process exchange. The last requires two fullscreen
clears, two successful presents and an event. The 12,800-byte x86 probe
built with warnings as errors. Test delta +45/-1.

Win7 SP1 Overlay on the board revision 7 candidate with the candidate
driver returned HAL success, device caps A0000000 (sharing bit present),
shared target 80070057, token zero, device references zero and exit 1
on the stock runtime. See win7-target43-run. No crash is needed to
reproduce rejection. A separate diagnostic observed no calls to the
31 additional typed graphics callbacks in the retained window
(win7-missing-confirm). No diagnostic stubs retained.

The licensed June 2010 SDK 6.1 x86 debug runtime was process-local.
Its render target result agreed with stock. A texture attempt separately
reported a system-memory condition and 8876086C (win7-dbg43-share).
Discard the flip labels in win7-dbg43-fliptext and win7-ex43-done.
A space before output redirection selected share in the scratch launcher.
Corrected fullscreen invocation reported a missing primary surface
before HAL returned (win7-realflip43text). The earlier DirectDraw blit
warning also appears for successful windowed HAL creation. No attribution
to that warning. Both shared resource admission and primary acquisition
remain open. This is development evidence, not a driver release.

## S2 primary sharing and alpha views

Win7 SP1 and Vista SP2 both returned a shared primary on source zero.
Query, open and reference release passed on each guest. Both supplied
one allocation with 20 bytes of driver data and zero bytes of runtime
and resource data. This establishes existing primary access only.
The raw new share still returned C000000D. On Win7 a separate diagnostic
counted one successful create, open, close and destroy callback each
around the failing request. No failing callback was recorded. The
temporary counters are absent from delivery.

Initialize the shared texture output before runtime entry. The Win7
texture probe now exits with 80070057 and zero device references.
Do not infer a cross-process pass. An AlphaOverride open now keeps
its opaque view local through texture submission. Tests cover two
views and unmodified allocation metadata. Fixed the fixture's reused
DMA cursor after its first failure. Strict development builds and
checks took 5.988 s for Vista and 6.131 s for Win7. Source +4/-1,
tests +70/-2 lines. No installed image or release changed.

Evidence in the S2 archive includes win7-prim43-run, win7-ntstatus-run,
vista-primary43-result and vista-primary43-only. Both guests exited
normally. Publication, fullscreen and actual DWM use remain open.

## S2 creation refusal and retry

A Win7 diagnostic with zero allocations failed for both local and
shared resources (win7-empty43-run). This cannot isolate sharing.
A second probe built a DX9 context on node zero, engine affinity one.
Context creation and destruction succeeded, the intervening single
allocation share returned C000000D (win7-renderctx43-run). Missing
context alone cannot explain the error. The first build required a
CRT helper. Static scratch storage removed that dependency. Discarded
an intermediate package before testing because the cleanup macro
would overwrite a shadowed result. Neither scratch probe ships.

The runtime fixture now checks rejection without a runtime owner,
failure after an allocation slot was filled, retry with the original
owner and exactly one release. The two strict addon checks passed
(Vista 5.362 s, Win7 5.191 s). This is callback coverage only.
No successful global publication or DWM composition observed.

## S2 adapter inventory and runtime identity

Win7 WMI reported a blank AdapterRAM despite KMT reporting 256 MiB.
Publish the validated byte capacity at start in the adapter's own
[software key](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/dispmprt/ns-dispmprt-_dxgk_device_info)
for [Win32_VideoController](https://learn.microsoft.com/en-us/windows/win32/cimwin32prov/win32-videocontroller).
The package previously used 6.0.0.2 and no PE version. Use the
[WDDM DirectX 9 series](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/version-numbers-for-windows-vista-display-drivers)
with INF as the sole version source for both resources. No ABI change.

Strict addon builds with checks took 6.661 s Vista and 6.320 s Win7.
Both x86 Overlays reported 268435456 bytes, version 7.14.1.3 and one
openable shared primary. Both Direct3D 9 and 9Ex independently found
runumd.dll 7.14.1.3 with HAL PS FFFF0200 and Caps2 A0000000.
See vista714-clear and win7-714-d3dfinal. Development checks only.

Win7 WinSAT dwm returned zero but graphicsop.cpp line 263 aborted the
test. Even after reboot the features XML paired the RunVBE PCI ID and
correct memory with a 2006 driver version 6.1.7600.16385, DX9 and LDDM
both zero. PnP showed only RunVBE at 7.14.1.3. See win7-ver714-run,
win7-714-tail, win7-714-xmltype and win7-714-pnp. No proof that this
mismatch causes resource refusal. The independent shared allocation
still failed C000000D. A disposable blank global texture with NonSecure
also failed (win7-public43-run). No access policy change retained.
No installed disk, driver score or formal release changed.

## S2 Win7 driver selection

The visible Win7 SP1 Overlay at b93f5fa666 enumerated one attached
RunVBE device. A read-only SetupAPI probe enumerated SPDIT_COMPATDRIVER
for the same display instance. The signed-driver WMI class returned
oem5.inf 7.14.1.3, IsSigned FALSE, in that same console. See
win7-rank-live and win7-rank-list in the S2 archive.

| Compatible INF | Version | Rank (hex) |
| --- | --- | --- |
| display.inf | 6.1.7600.16385 | 00FE2004 |
| oem1.inf | 5.2.0.0 | C0FF0003 |
| oem4.inf | 6.0.0.1 | 80F60003 |
| oem5.inf | 7.14.1.3 | 80F60003 |

The [lowest rank](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/how-windows-ranks-driver-packages)
matches the earlier WinSAT version and date. This explains why the
standard VGA version remains a candidate. It does not prove which
API WinSAT uses, or that DWM or allocation sharing depends on rank.
Keep the package score, installed drivers and trust policy unchanged.
The WDK's D3DDDI_ID_NOTAPPLICABLE is zero, already the source value
used by non-primary allocations. No alternate value trial needed.
Strict Win7 development build 6.662 s. The probe was rebuilt without
UCRT before use. Normal guest shutdown. No production change.

## S2 XRGB conversion

Win7 SP1 at 3126f931e6 accepted format conversion but preserved the
undefined X byte 34 in ARGB during both point scaling and 1:1 StretchRect
(win7-fmt2-result). Earlier GetRenderTargetData returned 8876086A without
isolating the stage. Use an independently lockable destination instead.

Revision 8 takes the source view from the UMD and carries the conversion
through the normal two-allocation validation and relocation path. Read
BGRX with the host GPU instead of copying padding into alpha. Alternate
XRGB and ARGB at each size in glass /scaled, clearing the destination
between tests. Keep ordinary same-format copies and Basic scanout.

| x86 Overlay | Strict WDK build and tests | X to A 16→32 and 32→32 | A to A both | ResetEx and exit |
| --- | ---: | --- | --- | --- |
| Vista SP2 | 18.560 s | FF567890 | 34567890 | 384×288, 0 |
| Win7 SP1 | 14.651 s | FF567890 | 34567890 | 384×288, 0 |

Both used hardware 9Ex. See vista-alpha43-clear and win7-alpha43-result.
The shared pixel helper checks a local surface here. No cross-process
claim. Incremental host build included 16.4 s configure and 3.9 s
generation. No performance comparison. Production +35/-14, tests +29.
No released image or installed disk change. S2 remains open on sharing.

## S2 disposition

Candidate after cd51328b5a. Win7 SP1 previously returned C000000D after
creating and opening a shared allocation. A disposable driver distinguished
only the probe allocation and cleared CpuVisible. The byte-checked
driver returned a global handle and destroyed the resource successfully
(win7-cpu43-final). No diagnostic marker in production. The private ABI
now carries the actual SharedResource bit. No BAR, score or trust change.

Use the existing WDK builds (Vista 6.243 s, Win7 5.934 s). A further
negative callback check propagates rejected mapping without publishing
a pointer (focused tests Vista 0.690 s, Win7 0.624 s). Static allocation
checks cover CPU-visible local surfaces and GPU-only shared textures.
The existing local readback copy synchronizes exchange on the graphics
queue. No new thread or polling path.

Win7 SP1 (win7-abi13-result) and Vista SP2 (vista-abi13-clear)
both passed glass /share. A separate process opened the texture,
read FF226688 and wrote FF884422. The parent read the second value.
Both devices released to zero references, peer and parent exited
zero. Together with the scaled and clipped results above this closes
S2 implementation. One old setup screenshot name collided on Win7,
so only the new abi13 captures were used. Preserve both old failures
and the new results.

The separate desktop probe on each OS returned HAL success and
DWM 0, opaque 1, visible 0, exit 1 (win7-abi13-dwm and vista-abi13-dwm).
Keep desktop admission, fullscreen primary acquisition and composition
work in S3. No hardware Glass claim. Production +6/-3 and test +9/-1.
No changes to frozen trees, installed disks or release package.
Joint qualification remains pending after implementation.

## S3 primary and synchronized flip candidate

Admission 05444b8957. Follow the WDK
[SetDisplayMode](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dumddi/nc-d3dumddi-pfnd3dddi_setdisplaymode)
and [MMIO flip contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dkmddi/ns-d3dkmddi-_dxgk_flipcaps).
Translate an explicit primary to its allocation. Accept one immediate
or next-vsync page through the existing retrace interrupt. No DMA
flip, extra worker or timing delay. Exercise selection error propagation,
wrong geometry, end-of-memory rejection and deferred register writes.

Strict WDK builds and checks for the mode callback took 8.015 s Vista
and 7.651 s Win7. The flip fixture initially needed a security cookie in
the standalone allocation entry. Use static storage as in adjacent
cases without relaxing compiler protection. Checks passed in 7.838 s
and 7.161 s respectively. Production +47/-5, tests +59/-3.

A Win7 SP1 Overlay fullscreen application failed with the callback
alone and with the MMIO path (win7-mode1-result, win7-vsync1-result).
A Z-only test UMD initially resolved the wrong event header. Corrected
include order and traced our own entry points. Even allowing a GPU-only
NotLockable back buffer, creation logged 81 and allocation S_OK, then
the process exited C0000005 before logging an open, mode selection or
Present (win7-trace3-return). Do not retain the allocation experiment.
No proof of a successful flip or DWM activity. All Overlay sessions
exited. No installed disk changes or release. S3 remains open.

## S3 legacy queries from interface 9

Win7's recorded WinSAT query sequence includes DDRAW and
DDRAW_MODE_SPECIFIC on interface 9 (win7-winsat-calls). Return dynamic
textures and a single head with no overlay or color key. A nonexistent
head fails without overwriting the caller's index. Do not open older
interfaces. Runtime +10 lines, paired tests +10. Strict WDK builds and
checks passed in 10.825 s Vista and 9.951 s Win7.

In the Win7 SP1 Overlay, fc matched the installed runumd.dll and
the D3D9Ex HAL probe succeeded. Selecting Aero left composition off
and the old 21:25:11 event unchanged. WinSAT dwm still skipped graphics
assessment for no LDDM. Restarting UxSms produced a fresh 9007 at
21:28:23 reporting WDDM not in use. See win7-dd9-check, -theme, -after,
-winsat and -restart under the S3 archive. The two queries alone do
not enable composition. No evidence of a DWM draw or performance gain.
Normal exit 0, installed disk unchanged. Keep S3 open.

## S3 active adapter versus desktop policy

Extend transfer /primary by nine test lines to print the kernel's
[driver model](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dkmthk/ne-d3dkmthk-_qai_driverversion)
and status on the same adapter as the shared primary. This diagnostic
is independent of the package version and does not replace the required
mode, memory, flip or shared-primary checks. Strict builds and fixtures
passed in 7.004 s Vista and 6.708 s Win7. No production change.

| Overlay | Model query | Current mode | Shared primary | Desktop result |
| --- | --- | --- | --- | --- |
| Win7 SP1 | success, 1000 (WDDM 1.0) | 1024x768 | opened, exit 0 | same P3 driver as the 9007 observation |
| Vista SP2 | C000000D, no value | 800x600 | opened, exit 0 | 9016 hardware/configuration assessment, HAL S_OK, DWM off |

Both returned format 21 at 60 Hz, 256 MiB, flip queues 0 hardware and
30 software, interval flag 0, source 0 and one 24-byte allocation
descriptor. See win7-model-primary, vista-model-details and
vista-model-verify. Kernel recognition on Win7 contradicts a literal
absence of WDDM. It does not prove that desktop admission succeeded.
The [D3D9 enumeration rules](https://learn.microsoft.com/en-us/windows/win32/direct3d9/converting-to-directx-9)
treat alpha and non-alpha variants equivalently. Do not infer a
format rejection or change the format table from that observation.

## S3 fullscreen exchange boundary

Keep /flip and add /discard to the same probe. Both use the current
mode, a single non-lockable XRGB buffer, interval one, two clears and
PresentEx calls, the event fence and release checks. Only the requested
swap effect differs. Strict x86 build 1.885 s. Test +6/-4, production
unchanged. A scratch-only callback trace initially duplicated CloseAdapter
during source assembly. Corrected before building the diagnostic DLL.
The second FAT12 package contained the exact probe and invocation.

Win7 SP1 Overlay results with the same diagnostic UMD:

| Path | First resource flags | Last observation |
| --- | --- | --- |
| Windowed /hal | 1081 | buffer and initial state callbacks, exit 0 |
| Fullscreen /flip | 81 | allocation succeeded, Flush, exit C0000005 |
| Fullscreen /discard | 81 | allocation succeeded, Flush, exit C0000005 |

All numbers in the flags column are hexadecimal. Both fullscreen
sequences opened only interface 9, with successful adapter checks and
one XRGB surface. Neither entered open-resource, primary creation,
set-display-mode, clear or present. The last logged entry does not
identify the faulting operation. Changing the swap effect alone is
insufficient. Inspect exclusive source ownership and the primary
handoff before attributing a failure to the display engine or DWM.
See win7-callseq-result, win7-callseq-halfirst, win7-callseq-hal and
win7-discard-result. Both hosts exited 0, no persistent disk changes.

## S3 source ownership

The standalone transfer probe uses the documented
[ownership and release](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dkmthk/nf-d3dkmthk-d3dkmtsetvidpnsourceowner)
calls, then reopens the standard desktop primary. Strict builds and
fixtures took 6.489/6.141 s Vista/Win7. A combined test stopped at
the shared request on Win7. Disregard the host-expanded echo in
win7-owner-result. Split the two requests into independent commands
(+29 test lines total, unchanged production). Strict builds and checks
passed in 6.819/7.388 s. In-guest batch results on Win7 SP1 Overlay:

- /exclusive obtained source 0, released it successfully and reopened
  the shared desktop primary, exit 0. Start menu interaction recovered.
- /owner requested shared ownership from an ordinary process and
  returned C0000022, exit -1073741790. Do not infer DWM's access from
  that result or elevate the probe. No workaround for access checks.

See win7-exclusive-result and win7-exclusive-menu. Exclusive acquisition
alone works. The test does not set a new primary while exclusive.

## S3 exclusive primary selection

Add transfer /scanout. Unlike /exclusive it calls the shipping UMD's
CreateResource and SetDisplayMode while exclusive, using the active
size, rate, scan order and orientation, then releases ownership,
destroys the XRGB primary and opens the GDI primary again. This is a
guest DDI fixture, not a replacement for Direct3D device creation.
Test +56/-5, no production changes. Strict builds and checks took
7.338 s Vista and 6.462 s Win7.

Both x86 Overlay runs created a primary, selected it, released the
source, destroyed the allocation and reopened the desktop primary,
all with status 0. See win7-scanout-result, vista-scanout-selected.
The first Vista capture had no usable client area. Cancelled a repeat
setup prompt and ran the fixture in the same boot. The Start menu
opened but untouched desktop areas stayed black after dismissal
(vista-scanout-start, vista-scanout-redraw). Win7 also had black areas
on return. Do not claim complete redraw. Both hosts exited 0 via
window close. There is still no observed fullscreen D3D9Ex primary
request. Raw KMT selection is insufficient to explain this difference
or to demonstrate DWM use.

## S3 legacy capability diagnosis

Win7 SP1 x86 Overlay with a disposable interface 7 adapter, using
the existing T42 DirectDraw hardware probe. On the P3 implementation
context creation was available and device creation succeeded.
DirectDraw returned 02000000 flags and zero video memory. Queries
8 (192 bytes) and 11 (116 bytes) returned E_NOTIMPL. The following
desktop check was interrupted by RunOS settle status 4, VP 0, detail
0, linear 0, BAR0 E0000000/1, mode 20300400, armed 0, IDE 00, faults 0,
clock 4. Exited via monitor. Status 4 is LIB_STATUS_NO_MEMORY,
also possible on input queue saturation. No proven cause. Retain
win7-dd7ctx-result and do not count a desktop result from that boot.

The WDK size assertion rejected the nested description alone.
The [query contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dumddi/ne-d3dumddi-_d3dddicaps_type)
requires D3DHAL_GLOBALDRIVERDATA and D3DHAL_D3DEXTENDEDCAPS.
The corrected scratch build reported both sizes exactly, with a
legacy d3dtypes include advisory. Reporting the existing 32-bit
render and texture limits made both queries succeed. DirectDraw
returned 848007C1 flags, 268435456 bytes and exit 0. This does not
prove rendering. Fullscreen 9Ex still failed after Flush. WinSAT
still skipped DWM and a UxSms restart left DWM 0, opaque 1, visible 0.
See win7-dd7data-result, -log, -winsat and -dwm. Normal host exit.
No legacy code retained in production. No evidence of DWM benefit
or justification for a second interface in this delivery.

## S3 resource residency

Win7 SP1 Overlay. The real 9Ex device accepts XRGB and ARGB texture,
render target, post-blend, filter, wrap/mip and dynamic checks. sRGB
read/write and automatic mip generation returned 8876086A. No evidence
that any of those failures determines desktop eligibility. A local
DWM-Core service restart trace had zero lost events. XML identifies
event 63's first 0xC as pThis, not a documented rejection code.
See win7-req-res, win7-req-fields, win7-req-xml4 and win7-req-names2.

Implement [priority](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dumddi/nc-d3dumddi-pfnd3dddi_setpriority)
and [residency](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dumddi/nc-d3dumddi-pfnd3dddi_queryresourceresidency)
through runtime callbacks for VidMm surfaces, without shadow state.
Keep CPU-only buffers out of VidMm. Use the runtime resource when
present for residency and the current allocation otherwise. Unit
fixtures cover both handle forms, callback failure and all three
residency results. The Win7 diagnostic CheckResourceResidency call
on a standalone shared render-target surface returned 8876086C
with either implementation. An ordinary texture returned 08760875
(S_NOT_RESIDENT). The failure boundary for standalone surfaces is
unknown. Preserve /target as the original publication and release
test. Exercise residency in /share on both texture owners before
the two-way pixel check. See win7-p9-ready and win7-p9b-result.

Strict Vista/Win7 builds with fixtures took 6.974/7.085 s, then
7.452/7.563 s for the handle distinction and 6.719/6.292 s for
the final shared texture fixture. Visible Overlay with the matching
UMD verified by fc before the exchange. Both peers opened the
texture, reported S_OK for their residency query and read FF226688
then FF884422. Producer verified the second color, peer and exchange
exit 0 on each OS (win7-p9c-exchange and vista-p9-exchange). The
first Win7 setup confirmation missed focus, completed in the same
boot. Vista still passed HAL and both shader pixels but composition
was off, exit 1 (vista-p9-dwm). Win7 9007 and composition off on
the same driver (win7-p9b-result). No evidence of DWM submission,
priority use by DWM or performance change. No installed disk writes.
Production +38 lines, tests +46/-1. No extra threads, state caches
or fallback paths. Joint acceptance remains pending.

## S3 Win7 active path identity

Win7 SP1 x86 visible Overlay. A disposable read-only probe in the
interactive session compared [QueryDisplayConfig](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-querydisplayconfig)
with [GetAdapterLUID](https://learn.microsoft.com/en-us/windows/win32/api/d3d9/nf-d3d9-idirect3d9ex-getadapterluid)
on the default 9Ex adapter. One active path, source 0 and target 1
throughout. Both calls returned success. Compare identifiers only
within each observation. Reinstallation and reboot can change them.

| Observation | GDI display | Active source and target | 9Ex | Composition |
| --- | --- | --- | --- | --- |
| Installed disk | DISPLAY1 | 0:4345 | 0:0 | off |
| P9 after setup | DISPLAY3 | 0:3e9d7 | 0:3e9d7 | off |
| P9 after guest restart | DISPLAY1 | 0:3f1b | 0:3f1b | off |

See win7-ccd-installed2, -new, -reloaded. The installed disk's zero
value has no assigned cause. A fresh event 9007 after restart coexists
with matching active paths, runumd.dll, Composition preference 1 and
a working HAL (-event, -prefs and -hal). A resize via RunGuest from
664x521 through 1023x766 to 1024x768 did not activate composition.
Control Panel and D3D agree on the final size. Both hardware shader
pixel checks passed, DWM 0 opaque 1 visible 0, exit 1 (-1024 and
-1024-dwm). This rules out a persistent wrong adapter on P9 in this
sample. No evidence that the initial size is sufficient to explain
the failure. No score, policy, installed driver or host display change.

Report the 9Ex LUID and display name in glass and the KMT LUID and
source in transfer. These are diagnostic fields. The table above is
from the standalone probe, not a KMT reading. Strict builds and
fixture checks passed in 7.073/6.949 s (Vista/Win7). The first scratch
build caught DWORD instead of UINT32 for CCD counts. Corrected before
use. Host exited 0. No production delta or speed claim.

## S3 fixed texture cascade

The adapter exposed one fixed blend stage despite 16 programmable
samplers. The [level 9_1 requirements](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/required-direct3d-9-capabilities)
identify eight texture stages. This is an interoperability gap,
not proof that DWM requires level 9_1. No level claim.

Reuse the existing pixel program, texture slot mapping and command
queue. Eight fixed stages take at most 24 of 64 inline instructions.
Use r0 for a sample and r1 for the previous result, keeping diffuse
distinct from CURRENT. Preserve the small packet for slot zero.
Only the supported select and modulate operations are advertised.
No new host state or ABI. Tests cover the eighth stage with sparse
textures and intermediate CURRENT, termination at the second stage,
the invalid ninth stage and the previous per-channel checks.

Vista SP2 and Win7 SP1 strict builds and fixtures passed in 6.186
and 6.197 s. On each visible Overlay the verified UMD passed 9Ex HAL,
220000 and 000088 programmable pixels, then 052949 from squaring
226688 in the second fixed color stage. This is a real two-stage
readback. The eight-stage result is from the packet fixture. Both
returned device success with zero remaining references. Both still
reported DWM 0 opaque 1 visible 0, overall exit 1. See
vista-stages-result and win7-stages-result. Both hosts exited 0.
No user disk changes or speed claim. Production +57/-48 and tests
+43/-3. No parallel renderer, extra validation pass or new lifecycle.
Cleanup verified. S3 remains open.

## S3 WinSAT package selection

Win7 SP1 x86 visible Overlay, P11. Raised only the guest's
[SetupAPI diagnostic level](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/setting-the-event-level-for-a-text-log)
to 0x7070 for both logs. The original scratch script encoded it
incorrectly. Excluded that line before running it. No DWM policy,
test mode, assessment values or boot configuration changes.

After binary comparison, recorded just the SetupAPI log increment
for winsat features -xml. The app log explicitly names that command
and DIF_SELECTBESTCOMPATDRV for PCI 5255:0004. It selected [vga]
in display.inf (00FE2004) ahead of the two 80F60003 candidates.
This explains the generic driver version in the inventory despite
a working HAL. A subsequent UxSms stop and start did not add any
lines to the 2055-line app log. An extra attempt to filter the
empty delta lost the plus sign. Only the two identical line counts
are used. Do not infer that DWM performs the same ranking operation.
See win7-sat12-admin, -log, -rank, -restart and -dwm.

Isolated Win7 Overlay only. Generated a catalog using the T41 WDK
7.1 kit (SHA256 5edc723b50ea28a070cad361dd0927df402b7a861a036bbcf11d27ebba77657d).
Private material removed before packaging. No host trust or persistent
guest change. A stale medium was closed unused after a packaging error.
The first guest clock was outside certificate validity (800B0101).
Corrected guest local time and publisher import before retrying.
Strict builds took 7.578 s Vista and 7.009 s Win7. No production delta.

With the same binaries the WinSAT features selection explicitly named
runwdm.inf at 00F60003. The later display.inf line is outside the
selected block. WinSAT dwm still logged 8876086A in dx9misc.cpp:1030
and aborted at graphicsop.cpp:263. After restarting UxSms, all three
HAL pixel checks passed with zero references remaining. Composition
was still off. Ranking alone does not resolve this. See win7-cat-finalrank,
win7-cat-fulllog and win7-cat-glass. Host exited 0. Removed scratch
media, tools and kit. No signing dependency added. S3 remains open.

## S3 D16 and desktop assessment

Revision 9 and guest ABI 14 use the existing draw, relocation and
completion path. Keep color-only rendering separate from the pixel
entry with SV_Depth, sharing the same instruction implementation.
One D16 attachment, eight comparisons, masked writes and partial
clears. No stencil or multisample claim. A bound depth attachment
costs up to six more host bytes per target pixel for view storage,
upload and staging. Full depth copies are needed for this path.

The initial WDK fixture wrote a const length. Split the inputs.
The first hardware test failed at completion 36. An unconditional
write returned 0 even though the calculated depth was 1 and shader
assembly exported oDepth. A dedicated constant pixel shader returned
BFFF for 0.75. Rebinding the original shader alone failed. Separate
entry points passed the original checks including FFFF, preserved
neighbors and write inhibition. Kept shader model 4 and shortened
HLSL identifiers after the strict 4095-character limit caught the
first split. Removed diagnostics and passed GPU again. BAR passed.

Visible x86 Overlay, isolated network. Discarded the console-only
launch and the Vista comparison before installation completed.
Strict builds with fixtures took 6.961 s Vista and 7.509 s Win7.
After installation both kernel and UMD bytes matched, transfer
passed, 30 vblanks took 500 ms. Vista model query still C000000D.
Each 9Ex HAL returned 220000 with occlusion then 000088 after a
depth-only clear. Event complete, zero remaining references. See
win7-depth13-res, -result and vista-depth13-binary, -final.
Both retained the three color checks and DWM 0 opaque 1 visible 0
(-dwm). Both host processes exited 0.

Win7 WinSAT dwm -v now reached DX9Init and OnCreateDevice, then
reported texture creation failure (win7-depth13-dwmout). The
8876086A lines in the old log belong to earlier processes. This
is assessment progress only. Neither compositor admission nor a
speedup was established. S3 remains open. Production +326/-97,
tests +211/-34. Matching fixtures cover allocation rights, padded
pitch, bounds, relocation, GPU readback and real guest pixels.
No WDK types in Board, no additional thread or wait, no disk writes
to the installed images. No formal release yet.

## S3 system texture upload

Win7 SP1 isolated x86 Overlay with a temporary resource callback log.
The candidate DLL matched byte for byte. PID 2440 requested one
1144x915 ARGB texture, one level, system pool with supplied memory.
The only observed creation failure was 8876086A (win7-r14-bytes).

Borrow this memory for the lifetime of the resource. Both TexBlt
and equal-size plain uploads use one row copy through the existing
VidMm lock. Do not submit system pointers or sample them as video
resources. Tests cover pitch, padding, bounds, source mutation after
creation, offsets and unlock. No extra backing allocation or thread.
Strict builds caught MAXULONG outside kernel headers and implicit
memset. Corrected before use. Fixtures passed in 6.538 s Vista and
6.077 s Win7. The scratch logger first included a WDK header instead
of the local event header. Corrected include order before guest use.

PID 2728 now returned success for the same texture geometry. WinSAT
reported simple vertex shader creation failure instead. See
win7-tex14-eval, -status, -dwm and -hw. Three HAL pixels passed,
DWM remained off. Both hosts exited 0. No throughput claim, Vista
guest upload remains to verify. Production +65/-9, tests +35/-1.

## S3 WinSAT shader admission

This trial permits 273 GiB free on the repository volume by owner
exception. Driver experiments remain on the configured temporary
volume. No change to normal space policy.

Win7 SP1 WinSAT sent a 116-byte VS 1.1, then a 28-byte PS 1.1
after vertex admission (win7-vs15-shader, win7-vs11-log and
win7-vs11-sat). Support implicit operand lengths and lower TEX
and r0 output into the same bounded shader program. This subset
does not claim all 1.x instructions. Keep guest token handling
inside the UMD and use the existing host renderer. No new packet,
runtime log, polling or persistent state.

Isolated Win7 Overlay with scratch logging, runumd.dll matched.
PID 1144 submitted the vertex program and two PS 1.1 programs.
WinSAT dwm completed in 15.84 s, video memory throughput 277.38
MB/s. This is the first successful assessment here, not a speedup
measurement. Three 9Ex pixel checks passed, DWM 0 opaque 1 visible
0. A new 9007 followed UxSms restart at 23:47:37. See win7-ps11-log,
-wait, -sat, -dwm and -event. Host exited 0. No installed disk change.
Separated texture and color lowering after this observation.
Strict builds with valid, truncated and invalid-register tests
passed in 6.899 s Vista, 6.629 s Win7. Production +81/-3, tests +32.
Real composition remains open on both systems.

## S3 desktop process attribution

Temporary UMD callbacks on isolated Overlays recorded process,
interface, capability query and device completion. DLL bytes
matched in both guests. Win7 Dwm.exe 1168 after service restart
logged 21 records, including three D3D9 capability queries. The
observed format and query lists succeeded. No device completion
in that capture before assessment. See win7-cap16-service and
-count. Do not extend this observation to the post-WinSAT interval.

Vista SP2 Dwm.exe 1488 also queried gamma capabilities. No device
completion before assessment. WinSAT dwm completed in 14.09 s,
5.62 frames/s and 297.16 MB/s. Then the log showed three successful
WinSAT device creations, one each for Dwm.exe 1488 and 3572 and
one for the probe. Three HAL pixels passed but DWM stayed off.
Event 9016 is a generic assessment notice. See vista-cap16-first,
-count, -sat, -devices, -dwm and -event. Both hosts exited 0.
No production or test size change. No formal acceptance yet.
A second Vista Overlay logged completed creation, presentation,
device destruction and failed callbacks for Dwm.exe only. The DLL
matched. After starting WinSAT, both desktop PIDs (1488 and 2080)
recorded device and resource success without a recorded Present
or device destruction. Tasklist subsequently found no compositor.
Application Error 1000 names Dwm.exe 2080 and d3d9.dll, C0000005.
See vista-ops17-match, -result and -error. The last completed
callback does not identify the cause. Preserve the fullscreen
reproducer separately. RunOS exited 0. No system dumps collected.
Vista scratch-only completion logging then recorded successful
CreateResource and Flush for PIDs 1596 and 1684. None of the
instrumented missing pre-video entries reported a call. A new
application error was visible. This rules out neither
other operations nor failures before callback return. See
vista-op18-match, -result and -wide. No diagnostic stubs retained.

The separate Vista /flip probe stopped working with an error
dialog. Resizing left portions of the prior surface visible.
The obscured callback trace was not recovered before normal
ACPI shutdown. See vista-primary19-flip and -wide. Both host
processes exited 0. Do not infer a shared cause from the Win7
fullscreen and Vista desktop observations. Next isolate the
primary handoff with durable probe observations independent
of the guest screen. No performance or release claim.

## S3 presentation intervals and primary boundary

Win7 SP1 x86 Overlay, isolated networking. Scratch /flip error UI
remained despite setting the test process error mode. Rebooting
inside the same Overlay restored the display and preserved both
logs. PID 2192 entered and returned from creation of one surface
with flags 0x81 (not lockable render target, no Primary), then Flush.
No entry into OpenResource, SetDisplayMode, capture handle query
or another CreateResource. See win7-primary20-real and -flip.
The post-reboot WinSAT measurement at 664x521 is not comparable
to 1024x768. Desktop PID 1220 present, composition still off even
after selecting Aero. Host exited 0.

Advertise only [immediate and interval one](https://learn.microsoft.com/en-us/windows/win32/direct3d9/d3dpresent).
The UMD ABI already requires depth revision 9, newer than MMIO
flip revision 7. Both paths pass the same allocation and context
to PresentCb. Test error propagation and rejection of interval two.
The new fixture initially missed const on the WDK callback input.
Strict checks passed in 5.967 s Vista and 5.862 s Win7 after correction.
Production +1, tests +23/-1. No ABI change or new scheduling.

Win7 non-logging Overlay DLL matched. D3D9Ex HAL reported
8000000F, not the raw UMD mask 80000001. Do not equate runtime
support with the separate kernel
[FlipInterval bit](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dkmddi/ns-d3dkmddi-_dxgk_flipcaps)
for scheduling two through four syncs. That bit stays clear.
The /flip test still stopped working. See win7-int21-hal and
-flip. Host exited 0, no installed disk writes. This aligns the
capability contract but does not fix fullscreen or prove Glass.

### S3 P19 raster phase

Expose the existing frame deadline to GetScanLine without adding a
clock or polling. Targeted Ninja 15 steps, BAR_PASS, strict driver
and fixture builds Vista 7.416 s and Win7 6.791 s. Production +40/-11,
tests +39/-1. Both Overlay SYS and DLL comparisons matched. Transfer
including live scan line passed, 30 retraces took 484 and 500 ms
respectively with variable individual intervals. Both HAL probes
matched all three pixels. Composition remained off on both and Win7
fullscreen still stopped working. See vista-phase22-check and -glass,
win7-phase22-check, -glass and -flip. No speedup inferred.

### S3 P20 raster capability

At e87e34901c a Win7 Overlay diagnostic recorded the D3D9 device
entry points plus explicit unsupported returns for absent rendering
operations. It excluded video, overlay and extension functions.
WinSAT dwm was invoked and Aero selected. Dwm.exe 1232 opened the
adapter repeatedly without a device creation in the captured log.
The unelevated service restart was denied. GLASS.EXE 3272 /flip
still stopped after the first 0x81 resource and successful Flush.
None of the additional functions logged a call. Rebooting within
the Overlay recovered the log and showed the WDDM not in use
event again. See win7-ddi23-events, -restart, -flip, -real and
-evt. Host exited 0. No diagnostic callbacks shipped.

The miniport could answer scan line queries but both mode and
hardware caps still denied support. Bind the two reports to the
negotiated adapter and exercise old and new adapters together.
Targeted host build 15 steps, BAR_PASS. Strict checks Vista
7.584 s and Win7 7.462 s. Production +16/-10, tests +15/-3.
Win7 /hal returned S_OK with Caps 00020000 and active line 214.
Vista returned the same caps and active line 269. Both transfers
passed and all three pixel checks matched. Both reported DWM 0,
opaque 1. See win7-raster24-hal and -glass, vista-raster24-hal
and -glass. Both Overlay hosts exited 0. This closes the raster
query discrepancy only. No performance or composition claim.

### S3 P21 Windows 7 desktop API

[Windows 7 desktop graphics](https://learn.microsoft.com/en-us/windows/win32/direct3darticles/graphics-apis-in-windows-vista)
motivated an explicit D3D10CreateDevice1 hardware 9_1 probe. Late bind
to keep prior Vista commands independent. In the Win7 SP1 Overlay the
probe returned 80004002 before a device. Its post-call module check
returned zero. An in-call diagnostic in the scratch UMD established
that d3d10level9.dll was loaded at OpenAdapter in both GLASS.EXE 580
and Dwm.exe 1224. Both showed two interface 9 opens at 2003 hex,
then successful queries 13, 3, 4, 6, 7 (D3D9 caps, formats, queries).
The visible DWM sequence repeated. See win7-level25-check, -order
and -status. No evidence of which particular capability failed or of
DWM's HRESULT. No Vista inference. Host exited 0.

Respect [reserved CreateResource inputs](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dumddi/nc-d3dumddi-pfnd3dddi_createresource)
and [GDI primary refresh](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dukmdt/ns-d3dukmdt-_d3dddiarg_createresource).
Test backbuffer versus primary, mip and multisample scope. No claim of
fixing /flip. Strict builds Vista 8.226 s and Win7 8.115 s. Final
GDI-match change reran just the two UMD fixtures in 1.385 and 1.408 s.
Production +11/-5, tests +64/-2. No performance claim.

### S3 P22 linear stretch

Implement the [9_1 filter requirement](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/required-direct3d-9-capabilities)
through the same relocation and bounds checks. Retain integer Load
for point sampling. Compile the linear pixel shader on first use and
bind [linear clamp](https://learn.microsoft.com/en-us/windows/win32/api/d3d11/nf-d3d11-id3d11devicecontext-pssetsamplers)
without inheriting the preceding draw state. No new threads, staging
surfaces, frame polling or fallback. Production +62/-27, tests +99.

Ninja 19 steps including host GPU and BAR tests, both passed. Host
checks cover XRGB, alpha interpolation, minification and return to
point sampling. Vista fixture compile caught assignment to a structure
with const members. Reset only output cursors. Strict builds and tests
7.715 s Vista and 7.413 s Win7. Win7 SP1 Overlay /scaled hardware
ARGB 2x2 subrect to 3x3 and 1x1 both returned FF808080 at the center,
four corners correct, reset and release passed. The 9_1 request still
returned 80004002. Fullscreen /flip still stopped working after the
P21 resource correction. See win7-linear26-check, -level-result and
-flip. No desktop or throughput claim.

### S3 P23 triangle depth bias

Extend the existing packet using two former padding words. Ignore
the tail on compact draws, lines and points. Apply normalized constant
bias and the larger absolute screen derivative times slope scale to
interpolated Z before explicit pixel depth. Advertise Gouraud fog
already exercised by host checks 34 and 35. New checks 44 through 48
cover D16 positive and negative bias, explicit depth, a descending
Y gradient and no stale bias after returning to compact draws.

The first build exceeded the C99 string literal limit. Keep the depth
entry separate and join the two fixed strings once when compiling
that shader. No guest program enters the compiler. Host BAR and GPU
checks passed. Strict Vista and Win7 builds with fixtures took 8.501
and 8.089 s. The final fog report delta reran just the UMD fixtures
in 1.467 and 1.514 s. Production +41/-13 and tests +98/-10.

Win7 SP1 Overlay at 1024x768 returned black, black and red with
constant 0.25 and scales 0, -48 and -72. After reset the original
red and blue checks and release passed. Hardware 9_1 still returned
80004002. Host exited 0. See win7-bias27-check and -level.
Vista SP2 Overlay at 800x600 passed the same five depth colors,
event and release. Both SYS and DLL matched. The P22 linear
upscale and downscale each returned FF808080 with all four corners
correct, including reset and release checks. See vista-bias27-files,
-depth and -scaled. Host exited 0. Neither result proves composition
or a runtime speedup. No installed disk or frozen changes.

### S3 P24 D24S8 and two-sided stencil

Extend the existing packet without changing its size. Select D24S8
only with revision 13 and ABI 18. Older adapters keep D16. Validate
allocation format and write ownership before relocation. The host
uses the same depth staging path for both formats. Stencil-only
and depth-only clears preserve the other plane and row padding.

BAR and hardware GPU fixtures passed including reversed winding,
masked operations on pass, fail and Z fail, read-only binding and a
compact draw after an extended draw. Both strict driver builds and
fixtures passed in 8.577 s for Vista and 9.074 s for Win7. Production
+266/-120 and tests +250/-28. No new guest services or polling.

Win7 SP1 Overlay at 1024x768 passed all five 9Ex hardware stencil
readbacks, event completion and zero references. Hardware feature
level 9_1 still returned 80004002. Host exit 0. See win7-stencil28-check
and -level. This removes a missing render capability without proving
that it was the admission failure.

Vista SP2 Overlay at 800x600 returned the same five values (black,
220000, black, 220000, 000088), event complete and zero remaining
references. See vista-stencil28-check. Host exit 0. Neither installed
volume was changed. Joint release qualification remains pending.

### S3 P25 window-to-exclusive diagnostic

The new /resetflip probe creates a windowed hardware device and then
uses ResetEx with the same current display mode and flip parameters
as /flip. Both check exclusive format support. A successful switch
still requires two clears, two presentations, event completion and
release. Strict x86 probe build passed. Tests +31/-10, production unchanged.

Vista SP2 Overlay reported an application failure on this path
(vista-flip29-check). Redirecting the report inside a second Overlay
and using process error mode did not recover the final marker on
screen (vista-flip30-check and -output). Discard the error mode change.
Neither observation establishes which call failed, nor proves a
common cause with DWM. Both hosts exited 0 after ACPI close. Retain
the negative result separately from the P24 hardware pixel evidence.

### S3 P26 luminance texture sampling

[Required DXGI formats](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/required-dxgi-formats)
include L8 at 9_1. Implement only the single-level 2D part here.
Format selection and row widths follow allocation metadata. Keep
sampling and format validation on the existing draw path. Native
R8_UNORM feeds RGB with opaque alpha. XRGB uses native opaque views.
Cube, volume, mip and BC formats remain separate requirements.

The CRT-free KMD fixture first failed to link security-cookie symbols.
Moving arrays alone was insufficient. Use static packet and command
storage as in adjacent fixtures, retaining compiler protections.
Vista and Win7 strict builds and fixtures passed in 8.039 and 8.074 s.
BAR and GPU fixtures passed including padded rows, end of memory,
same-size format replacement and independent slots 0 and 15. Production
+141/-63, tests +199/-36. No packet growth or new runtime dependency.

Win7 SP1 Overlay at 1024x768 sampled 333333 and CCCCCC, event complete,
zero references and exit 0. Hardware 9_1 still returned 80004002.
See win7-luma31-check. In this same session /resetflip created the
windowed HAL and passed CheckDeviceType for 1024x768 at 60 Hz before
application failure. No ResetEx return was captured. See win7-luma31-reset
and -after. This narrows the failure to the transition or later,
without establishing a particular callback. Host exit 0.

Vista SP2 Overlay at 664x521 passed the stencil regression, both
luminance pixels, event completion and release. Guest DLL matched.
See vista-luma31-check and -result. Host exit 0. These are targeted
functional checks only. No throughput or composition claim.

### S3 P27 block-compressed texture sampling

The P26 format reference also requires BC1/2/3. Use D3D11 native
sampling without CPU decompression. Check allocation, pitch, partial
lock, padded upload, same-format copy, block alignment and final VRAM
bounds. The flip path rejects non-color sources. Slot 15 and slot 0
can mix formats. Revision 15 adds no DMA bytes. Earlier hosts retain
their existing format tables.

First Vista fixture failed at runtime.c line 277. The larger partial
upload left data in the shared pixel array at the following ARGB test's
untouched sentinel. Initialize that test's destination explicitly and
retain the sentinel assertion. Both strict builds and fixtures passed,
Vista in 8.474 s and Win7 in 8.124 s. BAR and GPU fixtures passed.
Production +137/-50, tests +216/-37.

Win7 SP1 Overlay returned FF0000/0000FF, AA0000/0000AA and
660000/000066 with red and blue weighted by the sampled alpha.
Presentation, event and release passed. Hardware feature level 9_1
still returned 80004002. See win7-bc32-result and -level. Host exit 0.

Vista SP2 Overlay returned the same six colors with event completion,
zero references and exit 0. See vista-bc32-result. Host exit 0.
Neither result proves desktop composition or full format coverage.

### S3 P28 scanout gamma

[Level 9_1](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/required-direct3d-9-capabilities)
requires FULLSCREENGAMMA. Advertise it with the matching RGB256x3x16
DDI capability only after negotiation. Commit and live update borrow
the path, validate its table and stage 256 RGB values before publication.
The identity mapping bypasses per-pixel conversion. No raster rewrite,
polling, extra worker or persistent guest change. Production +145/-21,
tests +197/-14.

BAR, GPU, draw and scanout passed including mid-upload visibility,
unchanged frames, channel ordering and identity restoration. The first
CRT-free mode fixture build needed memset for automatic WDK structures.
Use test-local static storage. Strict builds and fixtures passed in
6.892 s on the Vista target and 7.829 s on the Win7 target.

Win7 SP1 Overlay identified Caps2 A0020000 and matched all 768 words
after applying and restoring the test curves. See win7-gamma33-result.
A GDI round trip alone does not establish scanout behavior. Hardware
9_1 still returned 80004002 and /resetflip still failed in the
application (win7-gamma33-exclusive). Gamma alone is insufficient.

Vista SP2 Overlay also reported A0020000. At 800x600, HAL and scan
line, all three ramp operations and release passed. See
vista-gamma33-result. Neither guest test changed installed media.
The remaining level 9_1 capability gaps include cube maps, mipmaps,
volume extent and anisotropy. Format tables are still limited to
the tested layouts. No desktop admission or performance claim.

### S3 P29 explicit mip chains

Revision 17 and ABI 22 keep one allocation for all 2D levels. The
miniport supplies the level count, including for slot zero. The board
rejects chains crossing VRAM even when their first BC block fits.
Upload handles whole chains and individual level updates. Fixtures
cover descriptor lifetime, padded system rows, invalid geometry,
sublevel locking and the final one-block BC levels. GPU cases 62 to
67 cover filter selection, fractional LOD blending and changed contents
with a reused texture. No claim of automatic mip generation.

The first BAR build caught a duplicate fixture identifier. Strict WDK
caught a signed comparison and CRT-free linkage caught an implicit
memset in the lock fixture. Explicit initialization fixed the latter
without adding runtime dependencies. BAR and hardware GPU passed.
Vista and Windows 7 strict addon builds including fixtures took
8.271 and 7.742 seconds respectively.

Win7 SP1 and Vista SP2 Overlay both returned green, blue and red
through 9Ex HAL for implicit level one, minimum level two and level
zero with anisotropic minification. Events completed and device
references returned to zero. See win7-mip34-check and vista-mip34-check.
This checks level selection, not anisotropy quality. Win7 hardware
9_1 still returned 80004002 (win7-mip34-level). Vista HAL succeeded.
Production +290/-110 and tests +220/-10. DWM remains unproven.

### S3 P30 cube maps and packed vertex inputs

Revision 18 and ABI 23 add six face-major chains. GPU cases 68
through 76 check all six directions on a 3 by 3 cube, a tail level,
reuse of the same slot for a 2D texture and mixed sampler dimensions.
The driver fixtures cover multi-level uploads by face, final subresource
locking, sampler declarations, unsupported shapes and old hosts.
The packed vertex fixture checks all six extra SHORT and UBYTE
representations at the packet boundary including -32768 and byte order.

The first host build exceeded the C99 string length guarantee.
Shorter shader identifiers kept strict compilation. A partial fixture
failed at line 2088 during concurrent format changes and the completed
cube fixture required explicit initialization to avoid CRT memset.
Final targeted BAR and GPU checks passed. Vista and Win7 strict builds
and fixtures passed in 7.137 and 7.506 seconds. Production +194/-103,
tests +237/-14.

On both Win7 SP1 and Vista SP2 Overlay, the hardware 9Ex shader
read FF0000, 00FFFF, 00FF00, FF00FF, 0000FF and FFFF00 from the
six axes. The event completed and device references reached zero.
See win7-cube35-check and vista-cube35-result. Hardware 9_1
creation still returned 80004002 on Win7 (win7-cube35-level).
Volume textures remain outstanding. No desktop composition claim.

### S3 P31 volume textures

Revision 19 and ABI 24 use native D3D11 volumes. A shared layout
calculation bounds the entire allocation and packet. The BAR test
rejects a second slice outside VRAM and clears stale depth on the
next compact draw. GPU cases 77 through 83 cover W addressing, mip
depth, opacity, switching dimensions and padded L8 on sampler 15.
Hardware GPU and BAR passed. Driver fixtures verify nontrivial row
and slice pitches, box locks, upload and mip geometry. Strict addon
builds with fixtures took 6.920 s on the Vista target and 6.539 s on
the Win7 target. Production +274/-115, tests +254/-17.

Win7 SP1 Overlay /volume sampled 112233, 445566, 778899, AABBCC,
completed the event and released the device. /level9 still returned
80004002. The subsequent public 9Ex caps and earlier 9Ex device
report contain all 14 required 9_1 flag subsets when compared with
the WDK d3d9caps definitions. Max dimensions 2048 x 2048 x 256,
anisotropy 2, eight stages and eight textures. See win7-vol36-check
and win7-vol36-level. This does not establish format support.
The [required formats](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/required-dxgi-formats)
include signed normalized textures, sRGB and mip generation.
The runtime has not identified an individual rejecting check.

Vista SP2 Overlay /volume returned the same four colors in order,
event complete, zero references after release and process exit zero
(vista-vol36-check). Both guests used isolated networking. No
installed disk updates or desktop composition claim.

### S3 P32 signed, premultiplied and sRGB input formats

Revision 20 and ABI 25 expand the format table from eight to twelve.
GPU checks 84 through 92 cover signed channel arithmetic, sRGB cache
changes, volume addressing and compressed reads. BAR checks distinguish
the last two RG texels from an oversized RGBA pair. Both passed.
The allocation fixture initially inherited eight additional levels
from the prior volume case. Reset the level count before the single
level odd-width V8U8 test. Strict Vista and Win7 builds including
fixtures passed in 9.436 and 9.142 seconds. Production +88/-32,
tests +211/-30.

Win7 SP1 and Vista SP2 Overlay /formats both returned the expected
eleven RGB values. The shader reversed signed U and W before
clamping. Identical grey input decoded to 373737 with sRGB and
808080 after clearing the flag. Alpha-weighted DXT2 and DXT4
red and blue samples returned channel values 2C and 1A. Both events
completed with zero device references. See win7-formats37-check and
vista-formats37-check. Win7 /level9 still failed with 80004002
(win7-formats37-level). [sRGB writes](https://learn.microsoft.com/en-us/windows/win32/direct3d9/gamma)
and [automatic mip generation](https://learn.microsoft.com/en-us/windows/win32/direct3d9/automatic-generation-of-mipmaps)
remain separate capabilities. No DWM or Glass claim.

### S3 P33 color output and generated levels

Revision 21 and ABI 26 retain the packet layout. The hardware fixture
passed checkpoints 93 through 99, covering channel masking, linear
alpha, stretch and clear isolation, regeneration and cube strides.
Invalid mask, explicit chain, L8 and volume generation were rejected.
BAR passed. Strict Vista and Win7 addon builds with fixtures passed
in 8.908 and 9.127 seconds. Production +86/-27, tests +187/-5.

Win7 SP1 Overlay /output returned 888888 from the generated level,
C1C1C1 with sRGB write enabled and 204080 after changing the top
level and disabling conversion. Event complete, zero references.
Hardware 9_1 still returned 80004002. See win7-output38-check and
-level. The [format matrix](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/required-dxgi-formats)
also lists V16U16 for 2D shader loads at 9_1. SHORT2N vertex
declarations alone do not cover that texture format.

Vista SP2 Overlay /output returned the same three values with
a completed event, zero references and exit zero (vista-output38-check).
Both guests used isolated networking. No DWM or Glass claim.

### S3 P34 two-channel signed 16-bit input

Revision 22 and ABI 27 use the previously invalid V8U8 cube code
for flat V16U16. Test rejection on old hosts and for cube allocation.
Both BAR and GPU passed, including the last-word boundary and
signed 16-bit channel readback. Strict Vista and Win7 addon builds
and fixtures passed in 8.599 and 8.331 seconds. Production +34/-16,
tests +41/-19.

Win7 SP1 Overlay /formats exited zero with all thirteen colors.
The separate 9_1 hardware request changed from 80004002 to
8876086A. See win7-rg39-final. This is still a failed request.

A second isolated Win7 Overlay with diagnostic logging in the UMD
recorded successful CreateDevice calls for Dwm.exe and GLASS.EXE,
followed by DestroyDevice. The probe logged failures in
SetTextureStageState. A search for 8876 in the result log gave
375 matches for DWM and 75 for the probe. These counts alone do
not identify the failing state. See win7-gate39-check, -ddi and
-stat. Both Overlay sessions exited zero. No composition claim.

### S3 P35 Win7 device initialization

Per-state logging on a disposable Win7 Overlay identified the
rejected initial values. LASTPIXEL zero, the 32 zero stipple rows,
MULTISAMPLEMASK zero and SEPARATEALPHABLENDENABLE one account
for 35. For each of eight stages the two third arguments select
TEXTURE and the two bump diagonal values and luminance scale are
1.0. This explains the other 40. See win7-state40-check, -rs and
-next. The isolated probe and DWM both previously created devices.
Do not infer a successful draw from CreateDevice alone.

Host BAR and GPU passed, including independent destination alpha,
coverage suppression, resumed writes and malformed packets.
Strict addon builds passed in 9.036 and 9.172 seconds. On Win7 the
instrumented build first returned S_OK from D3D10CreateDevice1 with
10Level9 loaded, but the probe terminated abnormally. The application
report names KERNELBASE and 00000879. Both clients logged eight
SetStreamSource errors and ZFUNC zero. DWM also sent FILLMODE zero.
See win7-blend41-hr, -report and -dwm. No successful DWM draw.
The next fixture stopped at line 1293 because stream 8 had become
valid. Move rejection to 16 and exercise stream 15 with real data.

The corrected fixture passed with both packages in 8.034 and 8.027
seconds. Win7 returned S_OK and the requested level. No stream
failures remained. The probe failed during Release, with CULLMODE
zero rejected. DWM logged the same state and a viewport error.
See win7-reset42-release and -dwm. Both sessions exited normally
at the host. After adding cull reset and distinguishing the empty
viewport from a partial size, targeted strict UMD builds and
fixtures passed in 1.584 and 1.632 seconds.

Win7 SP1 isolated Overlay with the same diagnostic callbacks
now reports hardware 9_1 S_OK, matching level, loaded 10Level9,
release to zero and process exit zero. Dwm.exe created and
destroyed devices without logged rejections before switching
themes. The 9Ex probe retained hardware colors, but composition
was off. Choosing Aero then left a black image. Host exit zero
after a prolonged delay with close and pause requests. Do not
count this as successful recovery or normal shutdown latency.
See win7-clear43-check, -result, -wide and -late. Production
+118/-52, tests +101/-8. Vista runtime and composition remain open.

### S3 P36 draw rejection

Timed host fixture diagnostics recorded 1313 and 1828 ms for
the first shader pair and repeated compilation after malformed
draws. Local packet rejection now clears context bindings without
discarding the device and compiled programs. API failures still
destroy the device. No pending event is retained on rejection.
The strict fixture build first caught missing struct tags on
forward declarations. After correction the incremental executable
and checks built and the hardware GPU fixture passed in 3.239 s,
including device and pixel program retention, fault, unchanged
completion and subsequent valid work. This measures the fixture,
not DWM. Production +14/-9, test +4. No guest ABI change.

### S3 P37 scheduler flip modifier

Win7 SP1 isolated Overlay, Aero theme selection. Steps 44 and
45 completed thousands of GPU jobs despite a black desktop.
On job 600 of step 45, 2444 grid samples had nonzero RGB at
0x300000, zero at the active page 0. Gamma was disabled. No
sampled pending flip through job 7500. Step 46 lacked firmware
diagnostic output with a hard disk attached. Step 47 enabled
the diagnostic sink only in scratch. Of 94 logged kernel events,
25 Present calls had flags 0x0c, interval one and C00000BB.
All 23 sampled source address calls selected zero. Steps 44–47
timed out closing and required termination of the owned Overlay.
No installation disk was changed.

Accept FlipWithNoWait as a modifier on an MMIO flip. The observed
Win7 request occurred without advertising command buffer flips.
Do not claim that capability or insert a wait. Preserve the
scheduler's source address path, format and size checks. Strict
Vista and Win7 builds and fixtures passed in 9.778 and 7.936 s,
including combined flags, conflicting blit and unsupported interval.
Production +6/-1, tests +8.

Step 49 now records successful source address changes to
0x300000 and back to zero. At job 1200 the actual display and
latched scanout were both 0x300000 while rendering to zero.
The desktop still returned to black. No visible composition pass.

### S3 P38 constant blend color

Win7 SP1 step 49 did not recover. Steps 50–52 correlated scratch
user and kernel callback results. The first probe missed multiline
declarations. With 49 callbacks covered, step 51 confirmed successful
DrawPrimitive, DrawIndexedPrimitive and Present, failed SetRenderState
8876086C and Blt 8876086A. Step 52 recorded states 19 and 207 with
factor 14. The blit failure did not recur in that sample. All four
Overlay sessions required termination after close timeout.

Revision 24 and ABI 29 transport ARGB through the old extended padding
word, retaining packet sizes. Source and destination accept constant
and inverse constant in both equations. Short packets cannot use
either. Default white, explicit color, older capability limits,
invalid factors and hardware output BF123456 covered. The first
fixture compile found an incorrect short packet constant name.
After correction strict Vista and Win7 builds and fixtures passed
in 8.079 and 7.460 seconds. Incremental host GPU test 3.383 s.
Production +58/-17, tests +43/-3.

### S3 P39 DWM redirection and readback

With P38, step 53 on Win7 SP1 now visibly composed the theme,
reported DWM 1 opaque 0 and alternated pages zero and 0x300000.
See win7-step53-late, -ready and -glass2. Hardware draws and
Present succeeded, but the probe failed at line 618. The diagnostic
captured a single 320x240 XRGB redirection copy with flags 0x500
and a 1x1 ARGB readback into system memory. Neither was supported.
The host exited normally after X.

Use the existing immediate rectangle path for DWM boundaries and
the existing resource lock for matching region downloads. Retain
format, pitch, extent and unsupported scaling checks. Vista and
Win7 strict builds and fixtures passed in 6.966 and 6.818 seconds.
Production +40/-1, tests +25.

Step 54, uninstrumented Win7 Overlay, reproduced the transparent
theme. Hardware colors 220000, 000088 and 052949 matched, device
release succeeded and DWM reported enabled and nonopaque. The
three background samples were zero, visible 0 and exit 1. X closed
normally. See win7-step54-theme, -full and -colors. Glass remains
unverified.

### S3 P40 independent desktop witness

Keep the 9Ex swap chain separate from the GDI background.
The old static control could repaint black over the foreground
test's requested background. The new window paints its selected
color on WM_PAINT. Report the outside and inside samples on
timeout. Preserve the 3000 ms bound per change, red/blue/red
channel and equality tests and the independent 9Ex requirements.
Strict Vista and Win7 builds and fixtures passed in 7.038 and
6.928 seconds. Test +43/-13, production unchanged.

Step 55, uninstrumented Win7 SP1 isolated Overlay, selected the
stock Aero theme, closed personalization and ran glass.exe on
the settled desktop. 9Ex HAL at 1024x768 returned 220000, 000088,
052949 and released to zero. DWM 1 opaque 0 color 140c131a
visible 1. BGR 6969ff ff6969 6969ff, process exit zero.
The window restored with desktop content. Maximize had black
margins in the captured frame. No adaptive latency claim.
Personalization close animation was visibly slow. See
win7-step55-aero, -test, -max2 and -restored. This is an
Overlay development result, not an installed driver release.

### S3 Vista resource boundary

Vista SP2 step 55, same driver sources and isolated Overlay.
Windowed HAL pixels matched. The Windows Aero selection returned
to Basic. Both Dwm.exe application events 1000 named d3d9.dll
6.0.6002.18005, C0000005. See vista-step55-result,
-colors, -aero and -events. In step 56 the separate /flip probe
also stopped working. The stale desktop prevented a reliable
event read. Both hosts exited zero.

The Vista public symbol identifier from the guest debug directory
was F2F2C4AF28264AE38E0F6B59235D37F22. Microsoft symbol server
d3d9.pdb, local DbgHelp attribution only, no redistribution or
import. See vista-step56-guid and -flipdone.

Step 57 used the same production driver with a scratch version
of our /flip application reporting only D3D9 frame positions via
StackWalk64. The 800x600 XRGB 60 Hz device type succeeded. The
process failed with C0000005. The public call path resolved to
CreateDeviceEx, CreateDeviceImpl, Init, EnableFullscreen,
D3D9SetDisplayMode and D3D9SetDisplayModeLH +94. Repeating the
Aero selection on that desktop and fitting the event text within
the visible window confirmed 0003CC60 in Dwm.exe, identical to
the probe. Discard the cropped reading CC60. No resource constructor
attribution. See vista-step57-functions, -frames and -desktop.
Host exit zero. This localizes the transition and does not yet
identify the missing prerequisite. No memory dumps or disk updates.

### S3 fullscreen shared primary and mode inventory

Apply [Fullscreen](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dumddi/ns-d3dumddi-_d3dddi_openresourceflags)
to the reopened primary view only. Ordinary shared opens still cannot
select scanout. Test both paths including error propagation and release.
Report immediate legacy flipping consistently with existing MMIO
immediate support. No new synchronization or scanout path.
The 9Ex test now reports matching modes and /primary lists KMT
modes at the current dimensions. Strict builds and fixtures took
8.977 s Vista and 9.137 s Win7. Production +4/-2, tests +65/-3.

Vista steps 58 and 59 on isolated Overlay, diagnostic UMD. KMT
800x600 ARGB primary and current mode, both ARGB and XRGB listed
at 40000000/663168 Hz. 9Ex selected XRGB 60 Hz progressive and
found a matching entry. Reversing source format enumeration left
the current mode unchanged. Dropped the ordering change. Both
probes still received only a non-primary 0x81 request, one valid
allocation and kernel resource, Flush, then the P41 failure.
Neither called OpenResource nor SetDisplayMode. See vista-step58-list,
-call and vista-step59-primary, -flip. Both host exits zero. These
contract corrections do not resolve the 9Ex mode transition.

### S3 single-format diagnostic rejected

Step 60 changed only a temporary Vista miniport source list to
XRGB alone. After confirming the install prompt, no running window
was available for /primary. The host process remained alive without
an enumerable top-level window. No conclusion about the selected
mode or guest status. Console interruption did not finish it.
Stopped only the test process after verifying PID and executable
path (exit 60). This is a failed experiment, not a shutdown pass.
No change to either supported format. Retain both in production.
The experiment used disposable Overlay and isolated networking.
Preserved the three small submission logs and selected screenshots.
Removed the owned scratch tree after exit. No release or Large run.

### S3 GPU wake and Win7 interactive evidence

The executor checked completion after a VP slice or halt wait.
Wake it on host GPU completion while retaining scheduled checks,
the query and reset cancellation. One wait per engine, one event
per Context3 device. No new thread or guest ABI. Test the first
submission on a recreated device to exclude a stale notification.
Signal alone leaves the command queued. Targeted hardware test
3.908 seconds after moving the assertion. Strict Vista and Win7
addon builds and fixtures 7.832 and 8.015 seconds. Production
+35/-14, test +5.

Step 61 Win7 SP1 Overlay, isolated network, normal desktop.
Stock Aero theme at 1024x768. HAL results 220000, 000088, 052949.
DWM 1 opaque 0 visible 1, BGR 6969ff ff6969 6969ff, exit zero.
Personalization still fading at 4.521 s, gone at 4.762 s.
Start menu absent at 1.644 s and visible at 1.878 s. These
single samples include input helper startup and host capture.
No paired speedup claim. Menu dismissed, host X exit zero.
See win7-step61-theme, -close, -glass, -menu and -return.
The high interactive latency remains open. No installed disk
changes or formal release. Vista remains blocked at P41.

### S3 ordered indexed draws on Win7

Step 62 sampled completion of host draws in the P44 development
build. At 10 MHz the 6,616 three-vertex packets with pixel/vertex
lengths 3/15 spent 5,814 ms in submission and 3,435 ms from return
through collection. This includes waiting, not just GPU time.
No four-vertex packets in that group. Two neighboring triangles
with a common edge in reverse order fit the existing strip packet.
Rotate cyclically to preserve winding and vertex attributes. No
reordering between primitives, draw calls or state changes.

Step 63 same diagnostic, 5,857 four-vertex packets in that group
and no triples, 6,021 + 3,743 ms. Per triangle 1.398 to 0.834 ms
(-40.4 percent). Different interactions, no desktop speedup claim.
The installer dialog remained open behind the desktop. Dismissed
it explicitly before checking the command prompt. Exclude these
input timings. HAL results 220000, 000088, 052949 and DWM 1 opaque
0 visible 1 with BGR 6969ff ff6969 6969ff, probe exit zero.
See win7-step62.txt, win7-step63.txt and win7-step63-pixels.
Both used isolated Win7 Overlay. No Vista runtime claim.

The initial fixture displaced a cumulative count at line 625.
Run pair cases after texture controls, restore bindings and check
the subsequent solid draw by its own delta. Opposite winding and
unrelated indices stay separate. Strict Vista/Win7 builds and
fixtures 9.498/6.902 seconds. Production +26, tests +26/-1.
No protocol or new lifecycle. No Large or release yet.

### S3 Vista fullscreen entry isolation

Step 64 Vista SP2 Overlay, standard P45 build, no timing or format
changes. RunGuest dynamically selected 1280x649. KMT current and
both listed modes have 64958400/1082640 Hz (exactly 60). One
shared primary allocation with 24 bytes of private data. The 9Ex
/flip probe still stopped working. Fractional timing is not
required to reproduce that symptom. The task scheduler and
compatibility assistant held shutdown. Confirmed Shut down now
in the guest. See vista-step64-screen, -flip and -close.

Step 65 same package, separate temporary Direct3DCreate9 (not Ex)
HAL fullscreen FLIP with one XRGB backbuffer at the current 800x600
60 Hz and hardware vertex processing. One adapter in group 0,
ordinal 0. GetDeviceCaps, GetAdapterDisplayMode and CreateDevice
returned S_OK. The combined Clear/Present result 08760877 is
S_PRESENT_MODE_CHANGED. This is not proof of a displayed frame.
9Ex /discard also stopped working, so the symptom is not specific
to FLIP. See vista-step65-status and -discard. The two paths have
[different primary acquisition contracts](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/full-screen-mode-behavior).
No exception offset inferred from the dialogs. Both isolated
Overlay launchers exited zero. No installed disk or driver changes.

### S3 desktop texture reuse

Step 66 isolated Win7 SP1 Overlay. The first sampler reuses its
D3D11 view by dimensions, format, levels and transfer flags. Even
when that view survived, each packet uploaded the entire source.
For a tightly packed, flat, single-level ARGB/XRGB image compare
the actual bytes before reuse. Never infer equality from a guest
address. The single VP is outside guest execution during submission.
Keep at most one copy (2048 squared times four bytes). A different
view, padded upload or device release drops the copy. Other samplers
and subresource chains retain the unconditional path.

Development trace win7-step66.txt extends step 63 by hit flag,
comparison/copy ticks and pitch. For 1357x780, 4 vertices and
pixel/vertex lengths 3/15, 4383 of 4420 uploads skipped. Mean
submission 736 us including 211 us comparison/copy, collection
460 us. Step 63 was 1028 and 639 us over 5857 draws. Mean clip
areas 355019 versus 387824 pixels, so no matched speedup claim.
A 4/3/10 group with 132 misses spent 755 us per snapshot.
Therefore defer snapshot creation until a view is used again.
Grouping the trace by consecutive dimensions and pitch suggests
7331 of 7776 hits remain. This estimate lacks full format keys.
The initial 54x40 submission still cost 1.322 s. No attribution yet.

Aero, menu open/close and HAL RGB matched. Glass BGR 6969ff,
ff6969, 6969ff, DWM 1 opaque 0 visible 1 and probe exit zero.
See win7-step66-glass, -menu and -return. Launcher exited zero.
This trace predates deferral. Both revisions passed targeted
hardware checks including packed, padded, repeated and single-bit
changes on row two. Final incremental graph seven steps. Machine
+31/-1 and fixture +24. No guest or protocol changes. No Large yet.

### S3 fixed shader compilation

Step 66 first four-vertex draw (2/9 pixel/vertex, 54x40 input,
1024x768 clip) spent 1322.476 ms submitting. Timing the two
D3DCompile calls in the hardware fixture gave 743.790 and
879.912 ms versus 1.119 and 1.706 ms creating the objects.
These are separate samples. Move all six fixed entry points to
a single Ninja rule. No new SDK installation or runtime files.

Extracting the existing shader strings initially gave byte-identical
output at all six entries. X4000 also occurred on the original fetch
switch. Put the zero fallback inside the switch. The two affected
pixel blobs each shrank by 976 bytes. The other four instruction
streams matched. With warnings fatal all six SHDR chunks match the
corrected sources. The warning case exited 1 without leaving an
output header. Final incremental build 11.867 s. Hardware GPU fixture
1.803 s. LTO linker still warns about missing cache file locking.

Step 67 isolated Win7 SP1 Overlay, same first draw fields, 187.911 ms
submission (-85.8 percent). No total boot claim. The P47 deferred
copy hit 2864 of 2912 1357x780 4/3/15 draws, mean submission 765 us
including 215 us comparison/copy, return through collection 479 us.
HAL and Glass pixels matched step 66, DWM 1 opaque 0 visible 1,
exit zero, menu opened with the console visible through it. Launcher
exit zero. See win7-step67.txt, -aero, -glass and -menu.

GPU C +15/-164, extracted HLSL +256, generator +57, product CMake
+16/-2, test CMake +5/-5. No changes to guest binaries or PCI ABI.
This is targeted evidence. Vista admission and joint Large remain open.

### S3 Vista fullscreen callback boundary

Step 68, isolated Vista SP2 Overlay at 800x600 XRGB 60 Hz. Added
temporary stdout markers to our UMD callbacks. No changes to the
installed disk, mode table, runtime or production code.

* Classic HAL FLIP reported four CreateResource entries. CreateDevice
  and Clear each returned S_OK. First Present returned 08760877
  (S_PRESENT_MODE_CHANGED), without entering the UMD Present callback.
  A diagnostic second Present did not return. Application Error 1000
  recorded CHECK.EXE, d3d9.dll 6.0.6002.18005 at 000555DC.
* The 9Ex /flip probe passed CheckDeviceType and reported a single
  CreateResource followed by Flush. No OpenResource, SetDisplayMode
  or Present marker before the failure. Application Error 1000 for
  GLASS.EXE recorded 0003CC60, matching the earlier DWM location.
  The classic retry is a separate symptom. It cannot substitute for
  validating 9Ex device initialization. No frame or speedup credited.

See vista-step68-classic-log, -ex-log and -offsets. The normal desktop
returned after closing the two error dialogs. Host launcher exited
zero. No Large, release, protocol change or production line delta.

### S3 short texture programs

Step 69 captured short validated pixel instruction words and host QPC
intervals on the Win7 SP1 Overlay. An earlier boot was shut down before
setup because its scratch floppy still contained Vista files. Repacked
and checked the Win7 SYS, DLL and probe bytes before installation.
3779 samples used TEXLD r0,t1,s0 then MUL r0,r0,t2 and MOV oC0,r0.
1234 omitted MUL. Specialize these two complete patterns for flat
ARGB/XRGB without depth or fog. Keep all normal validation, sampler,
blend, scissor and vertex processing. Compile the image entry offline,
create it on demand and release it with the D3D11 device.

Initial constant-index fetch failed X3507. The restricted 2D entry now
samples slot zero directly. Filled explicit source fields after strict
C initialization warnings. Incremental build 6.224 s, hardware fixture
0.951 s including tint, changed swizzle fallback and copy. The previous
LTO cache locking warning remains. Host and generator +32/-2, tests
+35, no protocol, guest or frozen changes.

Step 70 used that implementation. In win7-step69-cost and -70-cost
JSON, group by vertices, pixel and vertex lengths, clip and input
dimensions and pixel words. Values are count, mean host submit,
return through collection and nested source comparison in microseconds.
Weight common groups by the smaller count. Four vertices, 3/15
modulation (2548) took 1246 then 1208 us. Four vertices with the
two-op copy (487) took 1092 then 1040 us. The 1024x768 modulation
group alone (598 each) took 1758 then 1749 us. Four vertices with
3/10 (91) took 2663 then 2687 us. These are observed command costs,
not shader-only times, confirmed selection counts or desktop FPS.

Both overlays passed HAL RGB 220000, 000088, 052949 and Glass BGR
6969ff ff6969 6969ff with DWM 1 opaque 0 visible 1. Probe and host
exits zero. See win7-step69-glass, win7-step70-result and both menu
captures. No installed disk updates. Vista and joint acceptance open.

### S3 live thumbnail and source visibility

The WDK defines D3DDDI_ID_ALL separately from D3DDDI_ID_UNINITIALIZED.
Accept source zero and the former on visibility changes. Exercise
all-source hide and restore, including a changed address while hidden.
Reject the uninitialized sentinel without changing scanout. No new
capabilities. The transfer fixture now passes driver data, creates
a KMT resource when given a runtime handle and returns hKMResource.
Destroy by resource, not by the allocation that can change on discard.
Keep the handle-list path for standalone allocations.

Add a [live DWM thumbnail](https://learn.microsoft.com/en-us/windows/win32/dwm/thumbnail-ovw)
outside both test windows, sampling its center on the same three
background changes as the transparency test. In Win7 step 71 the
owned glass popup also appeared in the thumbnail (6969ff instead of
0000ff). Keep the strict pixel requirement and give the glass popup
independent ownership. Step 71 restore was not demonstrated: the
command shell consumed the caret. No timing claim.

Step 72 Win7 SP1 Overlay, /scanout acquired exclusive ownership,
created, selected, released and destroyed successfully. The shared
desktop primary reopened but areas of the screen were black until
the theme transition. Preserve win7-step72-kmt-end as a recovery
gap. After normal Aero selection the guest reported 1024x768,
1280x649 maximized and 664x521 restored. All three HAL RGB sequences
matched. Thumbnail BGR 0000ff ff0000 0000ff, glass 6969ff ff6969
6969ff, DWM 1 opaque 0 visible 1, exit zero in each mode. See
win7-step72-result, -max and -restore. Both Win7 launchers exited
zero. Strict Vista/Win7 WDK builds and fixtures 8.075/7.942 s.

Step 73 Vista SP2 Overlay, transfer reached GetQueryData with
00000000, 30 blanks in 500 ms. The resource-backed exclusive
/scanout acquired, selected, released and destroyed successfully
and reopened the 800x600 primary. Black areas visible after release.
9Ex /flip still stopped at fullscreen entry. Closing the error dialog
restored background pixels. No cause inferred from that redraw.
See vista-step73-transfer-end, -scanout, -flip and -closed. Host
exit zero. No update to installed disks. Production +1/-1 and tests
+60/-31. Neither the sentinel correction nor the KMT result closes
Vista admission. Joint Large and release remain pending.

### P52 direct ownership probe repaint

Step 74 Vista SP2 Overlay reproduced the black desktop even with
/exclusive alone, without creating a primary. At 800x600 the temporary
host observer sampled every 127th pixel. Nonblack samples went from
1940 to zero across hide and restore, same address zero, no clear
bit. Opening and closing Start repainted only its area without another
register write. See vista-step74-registers lines 79-84 and -redraw.
This isolates a repaint obligation in the direct KMT test, not the
writer of the cleared surface. Request desktop and child invalidation
after successful exclusive release, before reopening the primary.
Keep all resource and status checks. Production unchanged, test +6.
Strict WDK builds and fixtures Vista 8.166 s and Win7 8.005 s.

Step 75 Vista SP2 /scanout and /exclusive both returned zero with
the desktop repainted. Separate /flip using temporary UMD diagnostics
still failed. Caps queries succeeded, resource flags 81 format 16
(hex), runtime handle present, allocation returned both handles and
S_OK. Last marker flush, no primary create observed. See
vista-step75-scanout, -exclusive, -flip and -return. This does not
explain Vista fullscreen admission yet.

Step 76 Win7 SP1 uninstrumented /scanout and /exclusive returned zero
with the desktop repainted at 1024x768. Stock Aero then displayed live
Alt+Tab previews. HAL RGB 220000 000088 052949, thumbnail BGR 0000ff
ff0000 0000ff, glass 6969ff ff6969 6969ff, DWM 1 opaque 0 visible 1,
exit zero. See win7-step76-kmt, -exclusive, -switcher and -result.
All three launchers exited zero. Overlay only. Removed the temporary
observer, diagnostic build and capture scratch. Keep the S3 fixture
for Vista investigation. Joint Large and release still pending.

### S3 Vista primary callback ordering

Step 77, Vista SP2 did not export D3DKMTCheckVidPnExclusiveOwnership
by that name from GDI32. No ownership inference and no fullscreen
attempt in this session. See vista-step77-observer.

Step 78, temporary paired host and guest observation in an isolated
Vista SP2 Overlay. The scratch miniport emitted numeric markers on
the unused active-mode BAR1+12 writes. The temporary host logged those
and existing mode/origin writes. Marker high nibbles 1 to 7 mean
standard request, allocated format, width, height, described format,
refresh numerator and denominator respectively. Host ticks are for
ordering only. See vista-step78-ddi.txt (one-based lines).

| Path | Lines | Observed sequence at 800x600 |
| --- | --- | --- |
| Direct KMT /scanout | 44-71 | Hide, allocate XRGB, describe XRGB 40000000/663168, enable, release and restore ARGB |
| 9Ex /flip | 72-112 | Allocate XRGB before hide, then standard shadow and primary ARGB restoration twice |
| Stock Windows Aero selection | 113-156 | Two XRGB allocation and hide sequences, each followed by ARGB restoration |

Neither failed path reached a description of a new XRGB primary.
Do not change DescribeAllocation refresh rounding to explain a call
that never arrived. Hide alone does not identify the exclusive owner.
The final windowed HAL check still matched 220000, 000088 and 052949.
DWM 0, opaque 1, visible 0, exit 1. Preserve this failure and Basic
fallback. See vista-step78-scanout, -flip, -return, -color, -aero and
-result. Both launchers exited normally. No installed media writes,
production or test changes. Removed scratch binaries, local observers
and raw frames. Retain the active fixture and selected evidence.

### S3 P54 Win7 composition progress

The guest test now requires RunOS PCI identity and successful 9Ex
LUID discovery. Reuse the identity check in classic enumeration and
gamma. Require the desktop-wide DWM submitted frame number to advance
across the existing live pixel sequence, reporting the confirmed
number separately. Compare full counters, print low words. See
[DWM timing fields](https://learn.microsoft.com/en-us/windows/win32/api/dwmapi/ns-dwmapi-dwm_timing_info).
This supplements host GPU evidence. It cannot identify individual
submissions or measure motion FPS.

Step 79 Win7 SP1 x86 isolated Overlay, adapter 5255:0004, LUID low
00038186. Basic passed all HAL pixels but returned DWM 0 opaque 1
visible 0 and exit 1 as required. Selected the stock Aero theme.
Each row below also passed HAL 220000 000088 052949, live thumbnail
0000ff ff0000 0000ff and glass 6969ff ff6969 6969ff, DWM 1 opaque 0
visible 1, exit zero.

| Window | Submitted | Confirmed | win7-step79 evidence |
| --- | --- | --- | --- |
| Initial 1024x768 | 6826 to 6899 | 6825 to 6899 | result |
| Maximized 1280x649 | 7617 to 7690 | 7608 to 7690 | max |
| Restored | 8056 to 8118 | 8051 to 8118 | restore in progress, restored final |

Host exited zero. Strict x86 probe build 2.518 s, 28160 bytes.
Reused guest driver pair. Production unchanged, test +24/-3.
Manual branch scores check_adapter 7 to 8, identity 4 to 5, gamma
14 to 13, desktop 8 unchanged, matches_adapter 2 and composition 4
new. No new polling or sleeps. Removed staging copies and raw capture.
Keep active S3 fixtures and screenshots. Vista admission remains open.

### S3 P55 desktop restart and shell switching

Used the P54 guest test (strict x86 rebuild 2.603 s and 2.476 s)
with the existing uninstrumented driver pair. Each guest restarted
normally inside one network-isolated Overlay. No second setup at login.
These are guest restarts, not cold starts from modified installed media.

Step 80 Vista SP2 returned as DISPLAY1 rather than the live install's
DISPLAY3. PCI 5255:0004, HAL and raster succeeded at 664x521. At
1280x649 the stock Windows Aero selection still left DWM 0 opaque 1
visible 0, exit 1 despite all three HAL pixel matches. A fresh Application
Error 1000 at 07:57:16 identified Dwm.exe and d3d9.dll 6.0.6002.18005,
C0000005 at 0003CC60. Live driver replacement is not necessary for
this failure. See vista-step80-login, -halend, -select, -aero and -event.

Step 81 Win7 SP1 selected the stock Aero theme once before restarting.
No theme or policy change after login. Both desktop probes passed the
adapter check, three HAL pixels, independent red-blue-red thumbnail,
6969ff ff6969 6969ff glass samples and DWM 1 opaque 0 visible 1.

| Window | Submitted | Confirmed | Probe exit |
| --- | --- | --- | --- |
| Before restart 1024x768 | 6172 to 6233 | 6169 to 6227 | 0 |
| After login 664x521 | 1848 to 1934 | 1835 to 1927 | 0 |

See win7-step81-before-end, -after-end, -menu and -previews. The
synthetic Windows+Tab sequence did not show Flip 3D even with the
extended key flag. Do not credit that shortcut. The stock Quick Launch
Window Switcher opened Flip 3D, Tab rotated the stack from the command
window to Notepad and Enter activated Notepad. See -links, -shellflip,
-rotate and -selected-pad. X prompted for the test document. Cancel
returned to the desktop. Closed the unsaved test document without
saving and a new X exited normally. Exclude the interrupted shutdown
from timing. See -shutdown, -cancel and -closed-end. Both host processes
returned zero. Removed the scratch input tool, raw capture and staging
copies. No production or test source change. S3 remains open for Vista.

### S3 P56 Vista backbuffer accounting

Steps 82 and 83 used the same temporary Vista SP2 x86 UMD with
CreateResource entry markers before validation and the fullscreen
alpha capability enabled for diagnosis only. The second scratch probe
requested two backbuffers instead of one and checked fullscreen ARGB
compatibility separately. The initial scratch compile lacked program.h.
Giving GCC the original test include directory fixed it (2.628 s,
28160 bytes, strict). Single-buffer probe build 2.309 s, 28160 bytes.

| Requested | CreateResource flags and format | Allocate results | Last callback |
| --- | --- | --- | --- |
| 1 | 0x81 XRGB once | S_OK with both handles | Flush |
| 2 | 0x81 XRGB twice | S_OK with both handles twice | Flush |

See vista-step82-flip, -log, vista-step83-flip and -count. The
second CheckDeviceType for an ARGB backbuffer succeeded. Both
CreateDeviceEx attempts still ended in the guest error dialog.
No Primary entry, OpenResource or SetDisplayMode was logged.
The extra allocation follows the requested count. Neither allocation
is evidence of a front buffer under the
[9Ex contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/full-screen-mode-behavior).
Do not synthesize a primary from either one. The capability alone
was insufficient. Discard it and the extra probe. No change to the
published driver, normal test or installed disks. These are diagnostic
runs, not desktop performance samples. Vista admission remains open.

### S3 P57 expose the implemented XRGB to ARGB conversion

The S2 copy path already expands X to opaque alpha. Pair the source
and destination [FORMATOP flags](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dumddi/ns-d3dumddi-_formatop)
for exactly that operation. Only XRGB remains a display mode. No
new rendering path, packet or feature probe on the hot path. Strict
x86 WDK builds and direct fixtures took 7.723 s Vista and 7.597 s
Win7. The shared guest test built in 2.099 s (28672 bytes). Assert
the exact two masks in the callback fixture. In /scaled, require
CheckDeviceFormatConversion and still check the actual pixels.

| Isolated Overlay | X to A | X and A at both sizes | Linear up and down | ResetEx |
| --- | --- | --- | --- | --- |
| Vista SP2 step 84 | S_OK | FF567890 and 34567890 | FF808080 | 384x288 S_OK |
| Win7 SP1 step 85 | S_OK | FF567890 and 34567890 | FF808080 | 384x288 S_OK |

See vista-step84-pixels, -select, -aero, -event. Vista /scaled
exited zero. Selecting stock Windows Aero still produced Dwm.exe
Application Error 1000 in d3d9.dll at 0003CC60. This capability
corrects the format description but does not fix primary acquisition.
Win7-step85-scaled shows the query and pixel results, not the final
exit line. After the standard Aero theme selection, win7-step85-result
shows PCI 5255:0004 on DISPLAY3, HAL pixels 220000 000088 052949,
thumbnail 0000FF FF0000 0000FF, glass 6969FF FF6969 6969FF, DWM 1
opaque 0 visible 1, submitted and confirmed 8695 to 8712, exit zero.
These counters are not FPS. Both hosts exited normally. Removed raw
capture and staging copies. Production +2/-2, test +8/-2, one extra
test branch and no new production branch. No installed disk changes.
S3 stays open for Vista. Joint acceptance remains pending.

### S3 P58 preserve a queued flip on redundant visibility

The mode port resets both scanout origins. A subsequent immediate
origin write publishes the saved page even when it was only queued
for vertical blank. On an already visible matching mode, a second
show now reads the mode once and writes neither port. A real reveal
still publishes the saved mode and origin. Source validation, hidden
address updates and device power restoration remain separate. No new
state or timer. This corrects presentation ordering after acquisition,
not the earlier Vista creation failure.

The first Vista fixture stopped at line 194. The preceding gamma
commit made the source visible, then the old test assigned an
unpublished origin directly. Exercise the hide and address callbacks
instead and retain the restore checks. Stack zeroing the large test
argument then required memset in the CRT-free fixture (LNK2019).
Keep its original static storage. The regression requires zero writes
for repeated show with 2048 pixels active and 4096 pending. Both
strict builds and allocation, mode and runtime fixtures passed
(8.420 s Vista, 8.630 s Win7). Driver +3, test +26/-19 including
unindent. Two mode writes become one read on the duplicate path.
No measured desktop latency claim.

### S3 P59 Win7 composition recovery

Add an explicit /recover diagnostic for an already composited NT6
desktop. It temporarily disables composition for that session via
[DwmEnableComposition](https://learn.microsoft.com/en-us/windows/win32/api/dwmapi/nf-dwmapi-dwmenablecomposition).
Require WM_DWMCOMPOSITIONCHANGED and the matching state on each edge.
Always request restoration after the disable attempt, including a
missed notification. Use the window message queue with a bounded
wait and then the ordinary hardware, live preview and glass checks.
No configuration edits, guest startup changes or extra polling.

Step 86 Win7 SP1 isolated Overlay with the P58 driver. Strict x86
probe build 2.194 s, 30208 bytes. Selected the standard Aero theme.
Off message 187 ms (state 0), on message 94 ms (state 1), both
queries S_OK. Guest tick times end at observation, not completed
frame latency. See win7-step86-log and -result. DISPLAY3 5255:0004
1024x768, HAL pixels 220000 000088 052949, preview red-blue-red,
glass 6969ff ff6969 6969ff, DWM submitted 8935 to 9001 and confirmed
8928 to 8992. DWM 1 opaque 0 visible 1, exit zero. A synthetic
Ctrl+Alt+F afterward left the client at 996x781, so no fullscreen
return credit. Normal X shutdown, host exit zero. Staging copies
and raw capture removed. Test +47/-1, no production edits. This
test cannot establish Vista admission or replace the joint gate.

### S3 P60 Win7 window and fullscreen round trips

Step 87 used the P58 driver and P59 probe (2.258 s strict compile)
on a single isolated Win7 SP1 Overlay. The Step 86 helper posted
individual messages, but Lib Window observes Ctrl and Alt through
GetKeyState. Use the existing product native window chord fixture
for F scan 21 hex, scoped to the guest HWND, PID and executable.
No changes to the shared window implementation or guest configuration.

| State | Host style | Client pixels | Guest mode | Submitted | Confirmed |
| --- | --- | --- | --- | --- | --- |
| Fullscreen | 94000000 | 1920x1080 | 1280x720 | 7508 to 7552 | 7508 to 7552 |
| Return to ordinary | 14cf0000 | 996x781 | 664x521 | 8214 to 8266 | 8210 to 8266 |
| Return to maximized | 15cf0000 | 1920x973 | 1280x649 | 9116 to 9147 | 9115 to 9147 |

Ordinary outer size 1020x840 matched the starting window. Maximized
outer size 1944x1032 and style matched before and after the second
1920x1080 borderless transition. All three observations were on
DISPLAY3 5255:0004 LUID low 385b0 hex. HAL pixels 220000 000088
052949, live thumbnail 0000ff ff0000 0000ff and glass 6969ff ff6969
6969ff all matched. DWM 1 opaque 0 visible 1 and exit zero each time.
See win7-step87-ready, -full, -fullhal, -return, -returnhal and
-max-return. These are settled states, not transition timings or a
guest exclusive swap chain. Normal X exit zero. Removed the temporary
chord harness, staged files and raw capture. Documentation only.

### S3 P61 Vista different-resolution exclusive request

Step 88, Vista SP2 isolated Overlay. The previous /flip probes asked
for the desktop mode. A temporary x86 probe (2.467 s, 30208 bytes)
selected the first larger enumerated XRGB mode with matching refresh
and scan ordering. It requested 1024x768 at 60 Hz progressive from
800x600 at 60 Hz. The temporary P57 UMD logged one CreateResource
entry, flags 81 hex, SurfCount 1, XRGB, width 400 and height 300
hex, runtime resource present. Allocate returned S_OK and both handles.
Last marker Flush. No Primary entry, OpenResource or SetDisplayMode.
Application Error 1000 for GLASS.EXE at 08:47:02 still identified
d3d9.dll 6.0.6002.18005 C0000005 at 0003CC60. See vista-step88-log,
-event and -providers-end. The failure does not require the requested
mode to equal the current one. This does not establish a completed
switch or a driver fix.

Corrected a missing hyphen in the diagnostic provider query.
The installed DxgKrnl publisher metadata listed HighPagingLevel,
ExcessiveMemoryTransfer and an unnamed task-zero event. No named
mode-selection or primary-allocation event there. See -dxgend,
-metainfo, -meta2 and -meta3. No trace session started. Closed
normally, host exit zero. Removed scratch source, staging binaries,
image and raw capture. No code or installed disk change.

### S3 P62 Disabled source pointer and Vista handoff

Step 89 used a disposable COPY chain with one lockable 800x600 XRGB
buffer on Vista SP2. Flags changed from 0x81 to 0x01, allocation
succeeded and Flush was still the last observed operation. Event 1000
reported d3d9.dll 6.0.6002.18005 c0000005 at 0003cc60 again.

Step 90 restored the regular /flip probe. The three observed adapter
opens all requested interface 9. No failed caps query was logged.
The diagnostic miniport recorded the low 20 status bits of 13 callbacks
in the existing temporary trace. After XRGB allocation at record 281
(one-based), path update, pointer positioning and hiding returned zero
in those bits. No scanline query, standard allocation or Describe
intervened before the next path update and GDI restoration. These are
ordering observations, not timings or proof about unobserved callbacks.
Both runs used isolated disposable overlays. Screens and the step 90
DDI trace are in the local S3 evidence archive.

Independently align disabled-source positioning with Microsoft
[DxgkDdiSetPointerPosition](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dkmddi/nc-d3dkmddi-dxgkddi_setpointerposition).
Keep invalid source rejection and software cursor ownership. A hidden
but committed source is still enabled. The mode fixture checks all four
cases. Strict x86 builds and addon checks passed in 8.721 s on the
Vista target and 8.693 s on the Win7 target. Production net zero lines,
test +9. No Glass or performance gain claimed. S3 remains open.

### S3 P63 Preserve vertical phase on a hidden source

BAR3 now reports the Machine deadline while an enhanced source is
hidden, consistent with the vertical interrupt that continues in that
state. A deadline outside the current period returns unavailable instead
of overflowing the Q16 frame range. The miniport still checks its own
committed mode. No new device state or clock. The runos.bar fixture
checked a full frame while hidden, an obsolete deadline and pending
IRQ preservation. Two objects rebuilt and one executable linked in
one targeted build, followed by a successful bar invocation (10.0 s
combined including tool launch). No parallel link used the LTO cache.
Production net zero lines and test +5. Step 90 did not observe a
scanline query in the failing interval, so this fixes a separate
contract discrepancy. No performance claim or final acceptance.

### S3 P64 Confirmed composition after recovery

The Glass witness now requires both submitted and confirmed desktop
frame counters to advance around the live pixel checks. No additional
wait, new guest feature or host polling. Test net +1 line. The strict
probe build took 2.251 s. Relinked the P63 development host with one
timestamp object. The LTO cache warning was retained, no concurrent
link. Verified the four packaged files against their build outputs.

Win7 SP1 step 91, isolated Overlay, P62 driver pair, stock Windows 7
Aero theme, glass /recover at 1024x768. Device 5255:0004, 9Ex LUID
00000000:00038e9e. HAL creation and three pixel checks succeeded,
resource refs zero. Thumbnail BGR 0000ff/ff0000/0000ff and glass
6969ff/ff6969/6969ff. Submitted 7229 to 7258 and confirmed 7225 to
7257. Counters have different starting backlogs and imply no FPS.
DWM enabled, opaque false, visible true, exit zero. See win7-step91
-selected, -result, -done and -after for the stock theme, live probe,
result and overlapping transparent window. Host exited zero after X.
The capture shows a crop of the guest. No persistent disk change or
Vista result. Joint acceptance remains pending.

### S3 P65 Windowed 9Ex front buffer boundary

The new glass /front probe uses the existing shader draws and event,
checks device state and display mode, then requests an ARGB system
memory surface for GetFrontBufferData. Compare the final pixel at
client center mapped to screen coordinates. Keep this separate from
the default desktop probe and exclusive presentation.

Vista step 92 completed the event but returned 8876086a before the
front copy report. The UMD admitted only textures in system memory.
Allow plain color surfaces through existing size, pitch, ownership
and download handling. Keep render targets, shared and primary
requests out of this pool. The fixture rejects a system render target
and checks the plain download against a padded destination. Strict
addon tests passed in 8.694 s for Vista and 7.803 s for Win7.

| Isolated x86 Overlay | Desktop | Front (192,152) | Exclusive /flip Event 1000 |
| --- | --- | --- | --- |
| Vista SP2 step 93 | 800x600 Basic | 052949, S_OK, refs 0 | d3d9.dll 6.0.6002.18005 c0000005 +3cc60 |
| Win7 SP1 step 94 | 1024x768 Aero | 052949, S_OK, refs 0 | d3d9.dll 6.1.7601.17514 c0000005 +497d3 |

See vista-step92-front, vista-step93-front and -event2, win7-step94-read,
-flipped, -order2 and -evt. Both desktops can read the presented image.
Win7 composition still displayed the task switcher after probe failure.
Neither guest passed exclusive device creation. Matching symptoms do
not prove a shared failing instruction. Keep the separate direct KMT
selection result. All three hosts exited zero. Production +3/-1,
test +48/-3. No additional frame in normal desktop checks, no new
allocation path or protocol change. No speed claim. S3 remains open.

### S3 P66 Exclusive scanout and desktop ownership

Vista steps 95 and 96 used an ARGB back buffer with an XRGB mode.
CheckDeviceType and queries 0d,03,06,22,04,07 succeeded at 664x521
and 800x600, but CreateDeviceEx returned 8876086c before driver
device creation. Discard the scratch alpha fullscreen cap. Rejection
does not resolve the XRGB exception. See vista-step95-trace and
vista-step96-trace.

Extend transfer /scanout through color fill, UMD Present, kernel
flip, vertical blank and completed PresentCount 1. Release ownership
and destroy both resources even on failure. Preserve Basic shared
primary checks. On a composed desktop require composition before and
after and pair with the live glass probe. No production change.

- First freestanding link required memset. Use SecureZeroMemory.
  Strict addon builds took 8.305 and 8.319 s. Vista step 97 with
  a nonprimary back page returned c000000d across the combined
  operation, exact stage unknown. Added stage diagnostics and two
  scanout eligible pages. Vista step 98 passed including GDI reopen.
- Win7 step 99 confirmed the flip and cleanup but the old GDI
  postcondition failed 80004005. Query succeeded with no shared
  handle. Same LUID 00000000:00037a83 ran live composition with
  confirmed frames 7769 to 7793. Basic had a handle and passed.
  Reapplying Aero removed it before another flip. See win7-step99
  return, primary, glass, basicflip and aerobefore.
- Final strict probe compile and link 608 ms Vista and 551 ms Win7.
  Vista SP2 Basic 800x600 reopened one primary. Win7 SP1 Aero
  1024x768 retained composition on LUID 00000000:000380b9, HAL refs
  zero, thumbnail red-blue-red, glass changed, opaque zero, submitted
  7488 to 7504 and confirmed 7487 to 7504. Both passed flip, release
  and both destroys. See both step100-scanout and win7-step100-result.

All isolated Overlay hosts exited zero. Test +94/-9. No driver,
protocol or disk change. Direct scanout success does not establish
9Ex exclusive creation or Vista composition. Joint gate pending.

### S3 P67 Single-command composed desktop handoff

Run glass.exe /handoff beside transfer.exe in the guest test directory.
Require active composition and one adapter, execute transfer.exe /scanout
with the existing message-aware child wait, then open a fresh 9Ex instance
and require the same adapter LUID and active composition. Run the full
desktop HAL, live transparency, thumbnail and timing checks after release.
This keeps raw scanout separate from 9Ex /flip device creation.

Strict build initially rejected EqualLuid in the guest toolchain.
Compare both fields directly. Strict addon tests and builds took
8.278 s Vista and 8.378 s Win7. Compared all 18 single-probe option
and enum pairs to P66, identical after conversion to a lookup table.

Win7 SP1 x86 step 101, isolated Overlay, 1024x768. Basic rejected
handoff with exit 1. After stock Aero selection transfer reported
flip, release and both destroys zero. Adapter 5255:0004, KMT and
9Ex LUID 00000000:00038062. HAL readbacks 220000, 000088, 052949.
Thumbnail BGR 0000ff, ff0000, 0000ff. Glass 6969ff, ff6969, 6969ff.
Submitted 7519 to 7580, confirmed 7517 to 7574. Opaque zero, visible
one and process exit zero. The existing /share exchange read ff226688
and ff884422, both processes exited zero. See win7-step101-negative,
-selected, -result, -exit and -share. Host exited zero after X.

Tests +78/-24. Reuse the child launcher, bounded wait and desktop
assertions. No runtime, release package or persistent guest changes.
No Vista composition or performance claim. S3 and joint gate remain open.

### S3 P68 Bidirectional desktop surface conversion

The two 32-bit color formats already share the copy and stretch path.
P57 only exposed XRGB to ARGB. Pair source and destination bits on
both color entries under the Microsoft [FORMATOP contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dumddi/ns-d3dumddi-_formatop).
Keep DISPLAYMODE and 3DACCELERATION on XRGB alone. No new hot path,
allocation, host packet or ABI. Production +3/-3 and tests +14/-2.
Check exact masks and both CheckDeviceFormatConversion directions.
Fill the ARGB target with 12765432, stretch back into XRGB and return
through ARGB to check RGB replacement and opaque expansion without
relying on the X byte. Keep the original independent checks.

Strict x86 addon builds and fixtures took 8.052 s Vista, 7.872 s Win7.
Isolated Overlay evidence on both systems at 16 and 32 pixels:

| Guest | Both conversions | X to A | A to X to A | A to A | Linear | ResetEx |
| --- | --- | --- | --- | --- | --- | --- |
| Vista SP2 Basic step 102 | S_OK | ff567890 | ff765432 | 34567890 | ff808080 | 384x288 S_OK |
| Win7 SP1 Aero step 103 | S_OK | ff567890 | ff765432 | 34567890 | ff808080 | 384x288 S_OK |

See vista-step102-pixels and win7-step103-colors. Win7 /handoff
passed on 5255:0004 with live glass and thumbnail transitions,
submitted 7898 to 7934 and confirmed 7895 to 7934. See -handoff.
Both /flip invocations still produced the application failure dialog
(see both -flip captures). Vista showed the Start menu over the
black background and the dialog persisted after keyboard dismissal
attempts. No clean desktop recovery credited for those failures.
Both hosts exited zero on X. Removed staged binaries, raw capture
and temporary image after exit. No installed disk change. This
closes a missing conversion declaration only. Exclusive creation,
Vista composition and joint acceptance remain open.

### S3 P69 Source handoff order and both flip intervals

Vista SP2 x86, isolated Overlay. Step 104 lost the preflight text
behind the /flip error dialog. Step 105 stopped the diagnostic before
CreateDeviceEx. DISPLAY3 was the primary output, the probe window
was on it, foreground and top-level. 9Ex XRGB at 800x600 60 Hz
matched GDI 32-bit dimensions and frequency. CDS_TEST with
CDS_FULLSCREEN succeeded. This excludes a simple monitor or focus
mismatch in the sample. It does not validate device creation.

A separate step 105 fixture created an ordinary 0x81 XRGB render
target and flushed before acquiring exclusive ownership. Creation
of a distinct Primary, SetDisplayMode and fill succeeded. Present
of the ordinary page returned c000000d. Release and both destroys
succeeded. A new process reopened the ARGB desktop on the same LUID.
See vista-step105-preflight2, -early and -reopen. The initial scratch
build lacked the test include directory. Corrected build 611 ms,
preflight 2.386 s. The failure occurs later than the observed 9Ex
failure before Primary creation. Keep ordinary targets distinct.

Extend /scanout to require a synchronized flip and immediate return
with completed counts one and two. Request desktop repaint after
release even if presentation or resource teardown failed.

WDK 7.1 exposes FlipImmediateMmIo for both builds while the current
[flip caps page](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dkmddi/ns-d3dkmddi-_dxgk_flipcaps)
lists Win7 onward. The step 106 candidate cleared that bit only for
Vista. Strict build 8.690 s. The two-page test caused guest STOP
119 with first arguments 2 and c00000bb (vista-step106-scanout).
The [scheduler code](https://learn.microsoft.com/en-us/windows-hardware/drivers/debugger/bug-check-0x119---video-scheduler-internal-error)
indicates command submission failure. This is consistent with submit.h
rejecting DMA flips, not a direct trace of the flag. The Overlay
rebooted and exited normally after recovery. No dump collected.
Rejected the candidate and restored adapter.c byte for byte.
Step 107 rebuilt Vista in 7.125 s. At 800x600 Basic, both counts
completed, both resources retired and GDI primary reopened.
See vista-step107-scanout.

Step 108 Win7 SP1 x86 isolated Overlay used the unchanged Win7
build (8.867 s). At 1024x768 both flips completed. Release, destroys
and peer all returned zero. Stock Aero recovered, thumbnail and
transparency changed twice. DWM submitted 8370 to 8435, confirmed
8336 to 8425, opaque zero and visible one. See win7-step108-counts
and -result. No performance comparison. All hosts exited zero.
No installed disk change. Removed the temporary probes, extra object,
media image, loose binaries and raw capture. Test +19/-9. Production
unchanged. No credit for 9Ex exclusive creation or Vista composition.

### S3 P70 Win7 composed flip boundary

Add an explicit /flipex diagnostic using the
[9Ex windowed flip model](https://learn.microsoft.com/en-us/windows/win32/direct3darticles/direct3d-9ex-improvements).
One window, two non-lockable buffers, interval one, no destination
override. Reuse the exclusive clear and present sequence. Require
both visible center colors with active composition and the event
fence. Leave normal desktop, exclusive and KMT checks independent.

Win7 SP1 x86 isolated Overlay, stock Aero at 1024x768.
Strict MinGW probe 1.996 s, 31744 bytes. Step 109 HAL creation and
first clear succeeded. First PresentEx did not return. Windows
reported GLASS.EXE stopped. See win7-step109-flipex and -after.
Subsequent windows were partially obscured. No usable event attribution.
Step 110 added a temporary process-only error reporter (1.891 s).
The same first present failed with c0000005 in d3d9.dll at 0001bf53,
distinct from the exclusive 000497d3 site. No dump or inference
of a common cause. See win7-step110-report.

Same boot and adapter LUID 00000000:00037e56, regular desktop
returned zero with RGB 220000, 000088, 052949 and zero references.
Thumbnail BGR 0000ff, ff0000, 0000ff. Glass 6969ff, ff6969, 6969ff.
DWM submitted and confirmed 7855 to 7874, opaque zero, visible one.
See win7-step110-final. Both hosts exited zero. Removed the reporter,
temporary media, loose binaries and raw frame. Test +36/-3,
production unchanged. No new performance claim. Composed FlipEx
remains failing. No credit for exclusive 9Ex or Vista DWM.

### S3 P71 Composed handoff after completed rendering

Win7 SP1 x86 isolated Overlay with stock Aero, same driver sources
as P70. Trace only our test's UMD callback entries, allocation
results and PresentCb boundary. Step 111 windowed FlipEx created
three 320x240 XRGB textures (flags 10881 hex, one allocation each).
All three returned S_OK with nonzero kernel resource and allocation.
API Clear succeeded. No driver Clear or Present marker appeared
before d3d9.dll +0001bf53. See win7-step111-trace.

Step 112 held the diagnostic driver fixed and inserted the existing
event query after Clear in the temporary test. The driver now logged
Clear. The runtime used a 1x1 XRGB allocation, lock, flush, lock,
unlock and destroy. EVENT returned S_OK, complete one, references
zero. The same exception followed before any recorded Present entry.
See win7-step112-trace. Waiting for prior drawing cannot by itself
fix this handoff. Do not serialize production rendering.

In the same session the normal desktop probe used OpenResource,
Flush and Blt with no Present entry either. Device and API released,
three RGB and live thumbnail checks passed, glass changed twice,
submitted and confirmed 8503 to 8520, opaque zero, exit zero.
See win7-step112-desktop. Absence of a driver Present alone does not
prove a missing callback. The next distinction is how the runtime
obtains a shared presentation surface versus a redirected blit.
Do not attribute this windowed failure to Vista exclusive mode.

Both RunOS processes exited normally. No VHD change, performance
comparison or acceptance credit for FlipEx. Removed temporary trace
sources, objects, media, loose binaries and raw capture. No production
or permanent test code change. O free 280.74 GiB.

### S3 P72 Shared XRGB texture transport

Extend /share with a 320x240 XRGB render-target texture matching the
P71 dimensions and format. Keep the original 16x16 ARGB texture live
alongside it. Pass only the two runtime tokens to one peer. Write
different colors and read each through a local lockable ARGB target
before and after the handoff. Release both partial and complete pairs
through one cleanup path. No production changes or extra process.

Strict MinGW 1.924 s, 31744 bytes. Test +63/-46. Isolated serial
Overlays with the normal driver builds, identical probe executable.

| Guest | Create and open | Producer before fill / peer residency | Device refs and exits |
| --- | --- | --- | --- |
| Win7 SP1 Aero step 113 | both S_OK | both 08760875 / both S_OK | both zero |
| Vista SP2 Basic step 114 | both S_OK | both 08760875 / both S_OK | both zero |

Both processes on both systems read ff226688 and ff3579ac before
the peer update, then ff884422 and ffac7935 after it. See
win7-step113-result and vista-step114-result. This establishes
ordinary shared texture exchange at the observed size and format.
It does not test system ownership of a presentation queue or prove a
FlipEx or exclusive present. Keep both failures open. No benchmark.
Both launchers exited zero. Removed temporary media, loose binaries
and raw capture. Installed disks unchanged. O free 280.72 GiB.

### S3 P73 Visible exclusive page order

P69 used the same fill on both pages. Retain both present counts,
intervals and release assertions but distinguish synchronized back
RGB 226688 from immediate primary RGB 884422. Strict x86 transfer
build Vista 0.438 s and Win7 0.464 s. Test +4/-4, production unchanged.

Independent temporary host observation checked the window PID and
image path, then sampled GetPixel at 1/6, 1/3 and 1/2 of each client
dimension. Require all three points to agree on BGR 886622 followed
by 224488, within ten seconds. No delay added to the guest. Fixed
signedness and indentation warnings before the strict observer build.

| Isolated Overlay | Host observations in ms from input completion | Result |
| --- | --- | --- |
| Vista SP2 Basic step 115 /scanout | 3234 then 3250 | 217 samples, two pages, desktop primary reopened at 664x521 |
| Win7 SP1 Aero step 116 /handoff | 4313 then 4329 | 286 samples, two pages, composition restored |

These are host sample times including process startup, not flip
latencies or sustained cadence. Both releases and both pairs of
destroys returned zero. Win7 thumbnail BGR 0000ff, ff0000, 0000ff.
Glass 6969ff, ff6969, 6969ff. DWM submitted 6304 to 6333, confirmed
6302 to 6332. Opaque zero, visible one, peer and desktop exit zero.
See vista-step115-result and win7-step116-result. Only the direct
DDI/KMT path has this two-page proof. Keep 9Ex exclusive initialization,
Vista composition and windowed FlipEx failures distinct and open.

Both hosts exited zero. Installed disks unchanged. Removed temporary
observer, raw capture, loose binaries and media. O free 280.70 GiB.

### S3 P74 Screen fill contract and flip dispatch boundary

The [Present input](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dumddi/ns-d3dumddi-_d3dddiarg_present)
allows a screen color fill without a source. Forward absent allocations
as zero and validate subresource indices only for supplied surfaces.
Keep the existing callback, context, miniport color and result. No new
packet or fallback. Tests cover implicit and explicit destinations,
invalid supplied indices, missing flip/blit sources and callback errors.
Production +6/-3 lines and fixtures +22/-3. Strict Vista and Win7 builds
with allocation, mode and runtime checks passed in 6.523 and 6.447 s.

In visible isolated Overlays, step 117 recorded no preceding failing
return among 49 instrumented UMD operations on Vista. Steps 118 and
119 added temporary typed reporting for 34 unassigned non-video entries
in the test package only. None reported before failure. Both exclusive
tests allocated one ordinary XRGB target (flags 0x81), then Flush and
c0000005 in d3d9.dll at 3cc60 on Vista SP2 (800x600) and 497d3 on
Win7 SP1 (1024x768). Win7 stock Aero was visible. Its windowed FLIPEX
allocated three 320x240 shared targets, cleared successfully and failed
at 1bf53. No Present entry observed. These results narrow dispatch
in the test process only. Color fill is a separate correction, not a
fix for primary acquisition. Retained vista-step118-results and
win7-step119-selected, trace and exclusive captures. Both processes
exited zero after shutdown. Removed the temporary instruments and media.
S3 remains open. No joint acceptance or installed disk changes.

### S3 P75 Outstanding event completion

Use the existing x86 UMD fixture to observe an event still drawing
before each terminal result. Cover destruction while pending, a lost
device on lock, removal on unlock and successful completion of a new
event. Require exact callback results, no unlock after failed lock
and no completion on error. Keep the rejected Begin and unsupported
query checks. Reset injected results before unrelated tests.

The first Vista fixture stopped at line 449 on the next IssueQuery.
The simulated runtime returned success for a marker without returning
the next command buffer or allocation list. Real submission adopts
the returned buffers. Route the marker through the same fixture return
as draws and check write ownership. No production change. Strict addon
builds and allocation, mode and runtime tests passed on both targets
(Vista 6.431 s, Win7 6.366 s). Tests +49/-23 lines. This covers the
driver callback boundary, not a hardware reset. No guest boot, package
release or joint qualification in this step.

### S3 P76 Win7 feature-level swap chain and 9Ex separation

On Win7 SP1 the same hardware that fails 9Ex exclusive creation can
acquire a primary through the compositor's 10Level9 interface. Step 120
used D3D10.1 hardware 9_1, BGRA8 and an instrumented UMD. Windowed
presentation opened a resource and blitted. The exclusive transition
sent 0x9001 (primary, discard render target and render target), format
0x15, 1024x768, followed by SetDisplayMode. Resize, Present and window
restoration succeeded. This is a separate API and surface contract
from P74. Do not infer that ordinary 0x81 allocations are primaries.

Keep /dxgi in the existing guest glass program, late bound like
/level9. The test links the texture interface identifier via dxguid.
Require exact windowed and fullscreen Present success, actual exclusive
state on both edges, successful ResizeBuffers, hardware level and final
reference release. Use a window without background painting for this
and /flipex following the [flip window guidance](https://learn.microsoft.com/en-us/windows/win32/direct3darticles/direct3d-9ex-improvements).
Inspect the actual 9Ex chain, surface and device state before Clear.
Keep the original two color checks and event.

Win7 SP1 step 121 on the normal driver and stock Aero, scratch test
exception reporting only. /dxgi passed, including actual states 1/0.
The 9Ex chain reported effect 5, count 2, flags 0, 320x240 XRGB and
state S_OK. Clear succeeded. PresentEx still failed at 1bf53. Removing
GDI painting did not resolve it. The subsequent desktop test on the
same adapter passed, thumbnail and Glass pixels changed and returned,
submitted and confirmed counts 7464 to 7481, opaque 0, exit 0.
See win7-step120-dxgi and win7-step121-dxgi, -flipex, -desktop.
Both Overlays shut down normally. No installed media changes.

Strict addon builds and fixtures passed in 8.556 s Vista, 8.022 s
Win7. Guest test binary 31744 to 55808 bytes. Test and build +125/-8
lines, no production edits. No Vista DXGI result or 9Ex fix claimed.
Temporary media removed. S3 and joint acceptance remain open.

### S3 P77 Exclusive DXGI page confirmation

Step 122, Vista SP2 isolated Overlay with P76 glass and normal WDDM.
Hardware 9_1 returned DXGI_ERROR_UNSUPPORTED (887a0004) before the
swap chain. System32 had d3d10, d3d10core, d3d10_1 and d3d10_1core
but no d3d10level9 or d3d11. Microsoft requires the
[platform update for 10Level9 on Vista](https://learn.microsoft.com/en-us/windows/win32/api/d3d10_1/ne-d3d10_1-d3d10_feature_level1).
No update installed. Both 9 and 9Ex identified runumd.dll 7.14.1.3.
9Ex HAL creation, raster query and release passed at 800x600.
See vista-step122-runtime, -hal and -adapter. This rules out using
the Win7 probe on this image. It does not explain the native Vista
9Ex failure.

Step 123, Win7 SP1 isolated Overlay with stock Aero and normal WDDM.
Extend /dxgi to distinguish the two P73 colors. While exclusive,
check each new submitted count against [frame statistics](https://learn.microsoft.com/en-us/windows/win32/api/dxgi/nf-dxgi-idxgiswapchain-getframestatistics)
after vblank. Skip disjoint readings within the existing three-second
test budget. Windowed blits do not use this query. Require release
of the output even on a failed page and retain P76 ownership checks.

| RGB | DXGI count | Refresh | Three-point host witness from command input |
| --- | ---: | ---: | ---: |
| 226688 | 2 | 1855 | 7172 ms |
| 884422 | 3 | 1856 | 7203 ms |

466 host samples with the P73 observer. Times include startup and
transition, not latency or throughput. Both exclusive states matched,
release and exit zero. Subsequent desktop test passed, DWM submitted
and confirmed 7047 to 7065. Thumbnail and transparency samples
changed and returned, opaque 0, visible 1. See win7-step123-dxgi and
-desktop. No credit for 9Ex exclusive or FlipEx. S3 stays open.

Tests +49/-4, production unchanged. Strict guest executable 2.566 s,
55808 bytes unchanged. Reused P76 drivers. New confirm and page loops
score 8 and 5 by manual decision count. No change to production waits,
device state or driver dependencies. Both hosts exited zero. Removed
scratch media, observer and raw capture. O free 280.57 GiB.

### S3 allocation association and exclusive handoff

Step 124 Vista SP2 x86, isolated Overlay. In a temporary UMD only,
associate standalone nonshared, nonprimary render targets with the
device instead of a runtime resource via
[Allocate](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dumddi/ns-d3dumddi-_d3dddicb_allocate).
Keep the existing allocation-list release path. No change to primary,
texture or shared allocation handling. At 800x600 60 Hz the 0x81
XRGB request returned zero kernel resource, a valid allocation and
S_OK. Flush was still the last observed callback before d3d9.dll
C0000005 at 0003CC60. See vista-step124-device. This change alone
did not unblock primary creation. Discarded the diagnostic build.
Host exited zero. No production change or performance credit.

Step 125 Vista SP2 x86, isolated Overlay. Reused the normal miniport
and traced the UMD without the step 124 allocation change. Scratch
/resetflip used a window with no background brush and a nonlockable
800x600 XRGB DISCARD buffer. Clear and windowed PresentEx returned
S_OK. ResetEx with fresh parameters for the same enumerated 60 Hz
mode released the 0x1081 buffer and allocated 0x81 successfully.
Flush again preceded C0000005 at d3d9.dll 0003CC60 with no primary
callback. See vista-step125-reset and -tail. This isolates the
transition from initial HAL creation. It does not identify why the
runtime has no primary. The earlier mode order investigation at
step 59 already covered reversed order. No additional boot for it.

Strict probe build 2.611 s, 56320 bytes including diagnostic reporting.
Host exited zero. Removed scratch binaries, sources, raw frame and
floppy image. O free 280.52 GiB. Documentation only. No installed
disk, code, dependency, test coverage or publishing scope change.

### S3 Win7 installed Aero desktop

Owner authorized installed disk updates as needed after P78. Step 126
used Direct only on Win7 Ultimate SP1 x86, isolated network. No backup.
Installed the same development RunWDM package and selected Windows'
own aero.theme. No score or policy override. The installer reported
success and Personalization selected Windows 7. The last two captures
of the console did not show the intended key actions. No input credit
from these. Window close led to normal process exit zero.

Step 127 started a new host with Overlay on that disk, still isolated.
The test floppy was present. No setup or theme command. Ctrl+Esc
opened a transparent Start menu. From there launch cmd and run
glass.exe. HAL, three expected pixels and zero references on release.
Thumbnail BGR 0000ff / ff0000 / 0000ff and glass 6969ff / ff6969 /
6969ff before and after resizing. DWM active, opaque zero, visible
one, exit zero. Same adapter LUID 00000000:00003ef8.

| Window | Guest | Submitted | Confirmed |
| --- | --- | --- | --- |
| Initial | 664x521 | 2473 to 2493 | 2473 to 2493 |
| Maximized | 1280x649 | HAL and raster only | No counter claim |
| Restored | 664x521 | 4105 to 4131 | 4101 to 4131 |

Host client 996x781 to 1920x973 and back. The fixed-width crop was
invalid at maximum. Replaced with a scaled capture using actual host
dimensions. See win7-step126-ready and -selected, win7-step127-cold,
-glass, -actual and -restore. Host exited zero. No timing inference
from differences in counter values or scripted waits.

Step 128 repeated cold startup without installation or probe media in
a separate four-file engineering preview. Ctrl+Esc opened the translucent
menu, Escape and Ctrl+Esc reopened it. See win7-step128-menu. The local
capture helper initially used its previous binary after strict rebuild
diagnostics. Fixed indentation, unsigned PID conversion and bitmap
initialization, rebuilt with warnings as errors and recaptured the menu.
Normal X exit zero. Installed image modification time unchanged through
both Overlay boots. No changes to Vista or the published XP config.

| Development input | SHA-256 |
| --- | --- |
| RunOS | 55be7eed59c0f3868a259efc75c55f85cba8969e2c913e550b16296706ff2c8e |
| RunWDM | 8589ab8b2ab9e4e04ee0f178bfa72df00e795af310ab3e01f325781e46057dcc |
| RunUMD | 8df565a021d114f8f5da40327fb1a84defaeac29f5713ddfb61232911b33a7cf |

No product or test source delta. Strict glass probe 2.449 s, 55808
bytes. Removed temporary helper, raw frame and test media. S3 owns
the isolated Overlay preview (1254577 bytes) until replacement by
the qualified host. O free 280.49 GiB. No release or joint acceptance
credit. Vista remains open.

### S3 desktop hardware and blend gate

Step 129 on installed Win7 SP1 x86 in isolated Overlay. The shared
adapter predicate now requires runumd.dll and the 7.14 driver family
in addition to the PCI pair. Report the full runtime version. The
9Ex probe requires hardware rasterization and transform/lighting.
These fields alone do not identify a build. Exercise the negotiated
constant blend operation on the desktop before fixed-function draws.
After DISCARD clear to blue. Source red 34 times 120/255 gives 16,
destination blue 255 times (1 - 191/255) gives 64. Readback 100040
matched and the original three colors passed. See win7-step129-test.

Step 130 after separating the depth and color fixtures. Same installed
driver 7.14.1.3 on 5255:0004. Depth reads 0, 0, 220000, 220000,
000088. Event completed, references zero. Recovery observed composition
off at 390 ms and on at 32 ms from the respective requests. These
measure notifications and state checks, not first paint. RGB 220000,
000088, 100040, 052949 matched. Live thumbnail and transparent pixel
returned to their starting values. Submitted 3459 to 3497, confirmed
3452 to 3492. Exit zero. See win7-step130-depth-end, -messages and
-verified. Both hosts exited zero.

Test only +74/-33. Strict MinGW final build 2.447 s, 56320 bytes
(+512). Count each REQUIRE failure branch once, excluding its fixed
do-while(0). Render 50 to 33, new depth planes 10, color stages 9,
factor 7, adapter match 2 to 4, identity 5 to 4, adapter check 8
unchanged. Render still owns references and cleanup. No new production
state or dependency. Removed test media and scratch output. O free
280.48 GiB. No Vista, full qualification or performance credit.

### S3 device output table and negotiated adapters

CreateDevice initializes the complete negotiated Vista callback table on
success before installing its supported functions. No ABI change, no
placeholder callbacks. A nonzero destination now checks three unused
slots. Strict addon builds Vista 9.773 s and Win7 7.402 s. Step 131
Vista SP2 isolated Overlay with this DLL still failed exclusive 9Ex
XRGB 800x600 60 Hz at d3d9.dll +3cc60 (c0000005). Windowed HAL passed
all four colors. Composition off, opaque, not visible. Host exited
zero. See vista-step131-ready, -flip and -basic. This rules out stale
table contents as a sufficient fix. Installed Win7 remains at P79.

Replaced seven duplicated open and close sequences and the mutable
test version global with per-handle versions. Kept the current adapter
open throughout, checked distinct handles, versions, counts and
version-specific capabilities. Both x86 runtime fixtures rebuilt
and passed after refactoring. Production +2/-0, tests +70/-65.
Device complexity remains 7, test run 69 to 24, compatibility 36
(count CHECK once). No new dependencies or production hot loop.
Removed temporary media, helper and raw capture after host exit.
O free 280.42 GiB. No joint acceptance credit.

### S3 reproducible guest probe media

Replace the one-off guest media recipe with the existing FAT12 packer.
Only the verification build requests glass.img. No driver files in that
image and no probe files in the WDDM driver package. The guide covers
cold verification and recovery on installed guests. On the strict P81
outputs, read the two FAT copies and follow each file chain. Both tests
and all four package files per OS matched their input bytes. Driver
image hashes unchanged. Combined packing and readback took 254 ms
Vista and 235 ms Win7. The NT5 verification build retained seven
entries and the normal package six. Removed the NT5 scratch outputs.
No guest rerun, host or guest binary delta, or release credit.
Tool scripts +12/-6. Existing JS packer keeps a single file loop and
FAT writer. One new output-name decision and one default mode
selection. No C or guest dependency changes.

### S3 P83 published host and Win7 cold verification

The desktop preview was previously staged only in temporary storage.
The owner requested immediate delivery and authorized replacing the
running preview. The old Overlay process remained after WM_CLOSE and
was terminated. Automatic selection could not isolate pending historical
outputs (run-0e1a164f-c61f-462d-a531-9ffd274e6191). Used accepted T42
close 6f43cd4ecd as the cumulative base. RunOS only.

- run-292a7cfa-e783-4eec-94a9-82f6a1fb521d passed 32 checks including
  one governance, nine unit and all 22 integrations. Total 75.230 s,
  build 33.119 s, publication 0.027 s, tests 28.840 s.
- Publication run-bde2990e-b368-4892-a877-ca9d8bbdfc03, review
  run-aac1bc7b-005f-4658-a419-365dea5b0ad8, commit e86a5e39fc,
  push run-d6d8b0ec-3226-4f78-b13d-03d0f3e4367b. Only runos.exe
  changed, 898107 to 953411 bytes. SHA-256
  141d0ceb66af376f364930bf5f1addeb4a9ef9952643b8eef98223428791ecef.

Step 132. Noninteractive console input ended during firmware startup.
Interactive cold boot with identical published bytes, isolated network,
LSI, Win7 SP1 x86 Overlay and verification floppy. No driver or theme
change. Transparent Start menu. Recovery messages off 125 ms and on
47 ms. Four colors matched. Live thumbnail and glass changed and
returned. DWM submitted 4068 to 4172 and confirmed 4046 to 4171,
enabled one, opaque zero, visible one. Guest check and normal host
exit zero. See win7-step132-console, -recover and -end. Installation
mtime unchanged. Removed old scratch preview, staged test host, floppy
and raw view. O free 280.42 GiB. Vista composition remains open.

### S3 P85 cumulative review checkpoint

Base 6f43cd4ecd through P84 plus this fixture correction. This is
an intermediate review. S4 still needs both desktop paths.

1. Win7 released host e86a5e39fc on the installed driver passed the
   step 132 cold, recovery and shutdown checks. Notifications 125/47 ms
   versus 390/32 in step 130 vary in both directions. They do not
   measure first paint or a performance gain. Vista remains blocked.
2. Changed C production bodies have 860 to 1738 decisions, peak
   103 to 80. The added HLSL has 94 decisions, 92 peak in the bounded
   instruction dispatcher. The build helper adds 11, peak 7. Tests
   732 to 1987, peak 130 to 149. The transfer sequence retains 77
   checked operations and 17 conditional releases with first-error
   preservation. Preserve stage identity and partial cleanup. Neither
   its score nor the shader score is a target for mechanical splitting.
3. Board owns packets and limits, Machine owns the hardware D3D11
   context and completion, the guest runtime owns reported formats.
   No software fallback was added to the hardware device creation.
4. Product +2688/-566, tests +4345/-213, tools +86/-9. Replaced
   positional DXT checks and repeated flag comparisons with one ordered
   format expectation and a uniform loop. No production table import.
   Retain all 13 IDs, exact operations, zero multisample and private
   fields, truncated buffers and repeated capability queries. Fixture
   score 81 to 59 in this correction. Test only +28/-24.
5. No new dependency for this correction. Host shader compilation
   belongs to the build helper. The guest fixture links no host GPU
   implementation. Tests consume the public adapter entry and exercise
   negotiated versions independently.
6. P83 covered 32 registered cases. The separate x86 WDK fixtures
   exercise the addon outside that CTest inventory. Rebuilt and ran
   only runtime.exe against each corresponding DLL after the change.
7. Vista fixture 1.621 s and Win7 0.819 s including compile and link.
   No product or media regeneration. Reuse P83 for unchanged artifacts.
8. Compare identical format expectations on both x86 targets, while
   retaining distinct WDK library and driver interface selections.
   Win7 success does not qualify Vista exclusive mode or composition.

#### Changed functions through S3 P85

C, HLSL and build helper body scores against 6f43cd4ecd. Prefixes follow the file owner. Dash means absent. Count one plus branches, loops, cases, conditional and short-circuit operators. Ignore comments, literals and fixed macro loops. Include one decision per CHECK, STEP, REQUIRE and RELEASE, two per CLEAN. Compare lexical bodies in both trees.

| Path | Function before/after |
| --- | --- |
| src/app-runos/addon/wddm/adapter.c | start 18/18, query 9/11, render 11/14, inventory -/2 |
| src/app-runos/addon/wddm/allocation.h | allocate 8/36 |
| src/app-runos/addon/wddm/contract.h | depth_format -/2, signed_format -/3, encoding -/11, compressed -/1, aligned -/2, units -/1, texture_format -/4, block_bytes -/2 |
| src/app-runos/addon/wddm/contract.h | byte_offset -/1, pitch -/1, extent -/2, level_count -/1, level_offset -/1, volume_offset -/1, subresource_offset -/2 |
| src/app-runos/addon/wddm/draw.h | send 10/14, bind_sources 7/14, geometry 17/35, fill 4/4, blt 6/24, present_surface 6/15, target 5/5, clear 6/18 |
| src/app-runos/addon/wddm/draw.h | pair -/5, clear_plane -/5, color_target -/5, upload -/13, tex_blt -/18, vol_blt -/18, blt_flags -/4, download -/7 |
| src/app-runos/addon/wddm/draw.h | set_display_mode -/4 |
| src/app-runos/addon/wddm/mode.h | offer 4/4, update 5/7, commit 9/8, address 7/10, visibility 5/7, scanline -/9, check_gamma -/8, gamma -/4 |
| src/app-runos/addon/wddm/mode.h | set_mode -/2, commit_path -/7, position -/4 |
| src/app-runos/addon/wddm/output.h | position 3/-, scanline 1/- |
| src/app-runos/addon/wddm/present.h | location 10/3, present 22/34, textures 8/8, operation 9/14, source_location 4/17, translate 25/53, relocate -/3, region -/10 |
| src/app-runos/addon/wddm/present.h | stretch -/22, sample_view -/4, draw_locations -/29 |
| src/app-runos/addon/wddm/primitive.h | set_texture 5/6, layout 12/12, combine 7/8, stage 7/8, strip_bytes 8/7, inputs 15/17, color 1/-, pack_strip 21/31 |
| src/app-runos/addon/wddm/primitive.h | pixel -/1, uses_factor -/5, unpack -/10, pack_blend -/3 |
| src/app-runos/addon/wddm/resource.h | view 2/5, open_resource 5/9, create_buffer 11/11, create_resource 15/34, destroy_resource 10/11, lock 26/40, unlock 4/4, levels -/30 |
| src/app-runos/addon/wddm/resource.h | surface_supported -/55, generate_mips -/3, priority -/2, residency -/7, region_valid -/9, box_valid -/8 |
| src/app-runos/addon/wddm/runtime.c | hardware 2/13, caps 7/26, device 4/7, OpenAdapter 5/6, srgb_read -/2 |
| src/app-runos/addon/wddm/shader.h | declaration 10/14, decode 23/28, program 5/9, vertex 1/1, pixel 1/-, vs11_length -/12, tex11 -/3, color11 -/11 |
| src/app-runos/addon/wddm/shader.h | ps11 -/16 |
| src/app-runos/addon/wddm/state.h | fixed_raster 103/80, render_state 19/50, viewport 3/7, depth 2/3, fixed_stage 32/26, sampler 24/40, stencil_face -/6, blend -/16 |
| src/app-runos/board/control.c | display_retrace 4/-, control_read 12/17, control_write 17/24, present 11/14, textures 6/4, render_packet 22/30, transfer_pixels 21/27, display_gamma -/2 |
| src/app-runos/board/control.c | gamma -/4, sample_area -/13, face_valid -/8, depth -/16, stretch_region -/7 |
| src/app-runos/board/display.c | scanout_write 10/10, display_retrace -/5 |
| src/app-runos/board/transfer_interface.h | block_format -/2, sample_bytes -/5, sample_format -/2, sample_cube -/2, sample_levels -/1, sample_depth -/1, level_rows -/2, level_pitch -/1 |
| src/app-runos/board/transfer_interface.h | level_count -/2, volume_bytes -/5, chain_bytes -/1, texture_bytes -/17, stencil_writes -/2 |
| src/app-runos/machine/console.c | capture 28/29 |
| src/app-runos/machine/driver.c | on_deadline 1/-, wake_destroy 4/5, wake_create 5/6, drain_deadline 1/-, wait_halted 3/5, run 45/49, yield_slice -/1, drain_wait -/1 |
| src/app-runos/machine/gpu.c | release_target 4/5, release_input 2/3, gpu_destroy 10/15, gpu_create 2/4, gpu_target 6/7, compile 4/-, blend 9/10, raster 7/7 |
| src/app-runos/machine/gpu.c | texture 2/6, sampler 11/23, strip_bind 29/35, stretch_program 1/6, stretch_input 5/-, inputs 6/11, stretch 9/24, gpu_submit 8/11 |
| src/app-runos/machine/gpu.c | gpu_collect 6/9, gpu_service 9/10, release_depth -/5, depth_target -/8, stencil_face -/1, depth_bind -/7, blend_field -/4, factor -/5 |
| src/app-runos/machine/gpu.c | factors -/3, rgba -/1, extended -/1, texture_levels -/2, texture_view -/13, same_source -/6, upload -/11, image_program -/6 |
| src/app-runos/machine/gpu.c | collect_rows -/2 |
| src/app-runos/machine/scanout.c | same_row 6/9, scanout 15/17, gamma_color -/1 |
| src/app-runos/machine/stretch.hlsl | vs -/1, ps -/1, psLinear -/1 |
| src/app-runos/machine/strip.hlsl | fetch -/1, readArg -/2, run -/92, vs -/1, shade -/2, ps -/1, psImage -/2, psDepth -/1 |
| test/app-runos/addon/wddm/allocation.c | check_present 16/16, check_render 32/36, check_textures 12/19, entry 21/68, scaled_present -/26, check_depth -/22, check_luma -/16 |
| test/app-runos/addon/wddm/glass.c | sample 7/8, glass 8/10, draw 8/3, render 20/32, check_adapter 4/8, reset 9/10, hardware 14/26, desktop 8/8 |
| test/app-runos/addon/wddm/glass.c | enumerate 2/5, start 13/28, midpoint -/4, linear -/13, convert -/17, paint -/2, preview -/6, strip -/4 |
| test/app-runos/addon/wddm/glass.c | pixel -/4, readback -/1, bias -/8, stencil -/20, blocks -/10, texels -/8, sample_texture -/16, formats -/13 |
| test/app-runos/addon/wddm/glass.c | solid -/3, mip -/17, sample_xyz -/3, cube -/6, volume -/6, output -/14, factor -/7, depth_planes -/10 |
| test/app-runos/addon/wddm/glass.c | color_stages -/9, matches_adapter -/4, fence -/9, front -/8, visible -/8, flip_chain -/12, exercise -/24, fullscreen -/8 |
| test/app-runos/addon/wddm/glass.c | composition -/5, changed -/2, transition -/9, recover -/7, identity -/4, ramp -/6, gamma -/13, runtime_caps -/3 |
| test/app-runos/addon/wddm/glass.c | dxgi_frame -/3, dxgi_confirm -/8, dxgi_pages -/5, dxgi_mode -/3, dxgi -/6, swap_chain -/5, level9 -/6, select_probe -/3 |
| test/app-runos/addon/wddm/glass.c | active -/5, handoff -/11, window -/4 |
| test/app-runos/addon/wddm/mode.c | run 21/44, scanline -/12, acquire_path -/3, release_path -/2, topology -/1, gamma -/19 |
| test/app-runos/addon/wddm/runtime.c | query 3/3, submit 19/38, allocate 6/17, lock 14/24, unlock 3/3, dynamic 13/14, pending_event 8/-, shared_view 12/17 |
| test/app-runos/addon/wddm/runtime.c | solid 31/31, invalid_semantics 11/11, streams 29/32, fixed_stage 14/14, sparse 30/53, implicit 26/26, triangles 26/28, shader_caps 16/27 |
| test/app-runos/addon/wddm/runtime.c | adapter_formats 38/59, sampler_defaults 6/6, render_defaults 7/10, run 26/24, present -/8, display_mode -/3, priority -/6, residency -/9 |
| test/app-runos/addon/wddm/runtime.c | primary -/30, upload -/27, ps11 -/5, vs11 -/5, event_completion -/14, shared_retry -/9, pairs -/16, depth -/30 |
| test/app-runos/addon/wddm/runtime.c | stencil -/35, packed -/9, chain -/20, block_lock -/7, sample -/29, mips -/33, cube -/20, volume -/20 |
| test/app-runos/addon/wddm/runtime.c | autogen -/23, blend -/27, compatibility -/36 |
| test/app-runos/addon/wddm/shared_process.h | shared_pixel -/5, wait_peer -/9, child -/2, peer -/3, shared_open -/6, exchange -/15 |
| test/app-runos/addon/wddm/shared_view.h | allocate_shared 5/8, lock_shared 3/4, share 20/22 |
| test/app-runos/addon/wddm/transfer.c | allocate 3/3, deallocate 2/2, map 5/2, display 3/3, run 130/149, report_mode -/1, list_modes -/9, primary -/17 |
| test/app-runos/addon/wddm/transfer.c | share_allocation -/4, select -/1, failed -/1, flip -/6, page -/2, scanout -/7, owner -/13, desktop_flip -/8 |
| test/app-runos/integration/machine/bar.c | solid_draw 16/25, gpu 17/29, clipped_stretch -/8, gamma -/4 |
| test/app-runos/machine/draw.c | verify_row 4/4, formats 1/1, packed_colors 6/6, sparse_rows 7/7, main 1/1, gamma -/1 |
| test/app-runos/machine/gpu.c | gpu_reject 3/5, gpu_samplers 3/3, gpu 21/24, gpu_depth -/13, gpu_clipped_stretch -/6, gpu_linear -/10, gpu_bias -/1, gpu_stencil -/11 |
| test/app-runos/machine/gpu.c | gpu_sample -/1, gpu_luma -/1, gpu_blocks -/1, gpu_mips -/5, gpu_cube -/4, gpu_volume -/2, gpu_signed -/1, gpu_srgb -/9 |
| test/app-runos/machine/gpu.c | gpu_srgb_write -/1, gpu_autogen -/1, gpu_blend -/1, gpu_refresh -/3, gpu_image -/2 |
| test/app-runos/machine/scanout.c | capture 3/3 |
| tools/runos/shaders.c | emit -/3, compile -/4, wmain -/7 |

### S3 P86 installed launch path

Step 133 launched assets/runos/runos.exe directly without arguments
or guest test media. The ignored configuration selected the installed
Win7 SP1 x86 disk in Overlay, PCscsi and initial fullscreen. This
covers a different startup path from the LSI windowed probe in P83.
Release SHA-256 matches P83. Reconciled the original JUnit files with
the receipt, 32 distinct names, no failures, errors or skips.

At 144 host DPI the physical client measured 1920x1080, then
996x781 after the product Ctrl+Alt+F chord, then 1920x1080 on
return. The same final client measured 1280x720 from the logical
coordinate space. The transparent menu remained usable at all three
states. See win7-step133-full, -window, -back and -logical. The first
window DC capture requested physical dimensions from the logical
surface. Do not interpret its unfilled margins as physical desktop
pixels. The foreground check declined a physical screen capture.
The logical capture used the whole reported client. No exclusive
swap-chain claim. This supplements the release pixel and timing probe.

The temporary capture helper required gdi32 and used the display
DPI reported by GetDeviceCaps after the initial header selection
did not expose GetDpiForWindow. No product changes. X shutdown
exited zero. INI hash and VHD modification time remained unchanged.
Removed scoped helpers and raw capture. Temporary root 2.95 GiB,
O free 280.41 GiB. No new Vista result.

### S3 P87 driver update identity

Step 134 on isolated Win7 SP1 Overlay exposed a package identity
problem. P79 and P81 shared 7.14.1.3. Windows reported a successful
install, but the runtime DLL differed from the P81 file before and
after restart. The first typed comparison after restart lost input.
Use the comparison in the guest command file for the result. See
win7-step134-confirm, -result and -checked. No P81 upgrade credit.

Step 135 increased the INF DriverVer to 7.14.1.4 for both generated
PE resources. Strict addon builds and host fixtures passed in 7.467 s
Vista and 6.614 s Win7. Same e86a5e39fc host. After selecting the
driver in a fresh Win7 Overlay, Windows requested a restart. The
original capture size no longer applied across the guest restart.
At 664x521 both driver files compared byte for byte with the new
media using fc /b. See win7-step135-report and -matched.

| Win7 file | SHA-256 |
| --- | --- |
| RunWDM.sys | 861bd3bc6588e0c1e7b568858119470f2a3760ad8de3ab6f104507f2aa5d6701 |
| RunUMD.dll | 8777d90336602176665b238fc0ad9349c2b7d379214a65e86dea64eb3e4fca81 |

Recovery messages off 140 ms and on 32 ms. Four HAL pixels matched,
references zero, thumbnail and transparent sample returned, DWM
submitted 3173 to 3260 and confirmed 3164 to 3253. Enabled one,
opaque zero, visible one. Probe and X exit zero. See win7-step135-recover
and -verified. This verifies the update path, not a timing gain.

One metadata line replaced, no code, branch, ABI, link or host change.
Keep the P83 host tests. No changes to the installed P79 disk, mtime
unchanged. Removed temporary verification files, media, raw capture
and host copy. O free 280.34 GiB. No Vista desktop credit.

### S3 P88 Win7 installed package and cold desktop

Step 136 used the owner-approved Direct update of the existing Win7
Ultimate SP1 x86 installation after P87. Same published e86a5e39fc
host bytes, same 7.14.1.4 binaries as step 135, LSI and isolated
network. No backup, theme change, score override or host driver.
Windows requested a restart. After restarting in Direct, both binary
comparisons matched. See win7-step136-finish and -check. X shutdown
exited zero. This replaces P79 on the installed sample.

Step 137 removed the test floppy and started a fresh process in
Overlay. The translucent menu opened without theme or driver setup.
Win32_VideoController reported 7.14.1.4. See win7-step137-menu and
-video. X shutdown exited zero. Full VHD SHA-256 unchanged across
this Overlay, 32.904 and 33.081 seconds for streaming reads. No extra
disk copy. Removed staged binaries, media, raw capture and temporary
comparison script. O free 280.30 GiB.

Use the P87 matching package run for HAL pixels, DWM submission and
confirmation, thumbnail and recovery. Use P83 for the host suite and
P85 for the cumulative quality checkpoint. P86 fullscreen evidence
is for the previous guest package. No executable or code delta here.
This confirms Win7 persistence only. Vista and joint S4 remain open.

### S3 P89 Vista installed-file and theme check

Step 138, Vista SP2 x86 isolated Overlay with the published P83 host.
RunWDM 7.14.1.4 reported successful installation. Both installed
binaries matched the Vista package with fc /b. Selected the original
aero.theme and confirmed Windows Vista in Theme Settings. The
maximized desktop was 1280x649. See vista-162, -164, -165 and -168.

The live adapter 5255:0004 reported runumd.dll 7.14.1.4. Windowed
9Ex HAL and all four RGB readbacks passed, device references zero.
Desktop probe failed with DWM 0, opaque 1, visible 0 and exit 1.
Selecting the theme alone did not enable Glass. No recovery credit.
The host session ended during the subsequent color settings check
(System 1074, StartMenuExperienceHost). No guest shutdown result or
new application event was collected. Do not infer a guest failure
from that interruption. No Direct write, Win7 change or timing claim.

### S3 P90 Disconnected display contract

[IsSupportedVidPn](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dkmddi/nc-d3dkmddi-dxgkddi_issupportedvidpn)
requires support for a null desired topology, just as for the existing
zero-path case. Accept it without querying the interface. Non-null
plans retain every check. Test success and support independently.
The adapter fixture has no topology callback for this request.

Strict guest package and addon checks passed in 9.557 s Vista and
7.871 s Win7. Vista SP2 isolated Overlay, P83 host. At replacement the
window changed size during capture. Discard that capture. A partial
command in the first prompt failed. The fresh comparison matched both
files. Selected Windows Aero explicitly in Color Settings. At 1280x649
the four windowed RGB checks passed, zero references. DWM 0, opaque 1,
visible 0, exit 1. Application Error 1000 at 13:49:11 names Dwm.exe
and d3d9.dll 6.0.6002.18005, C0000005 at 0003CC60. The later LoadPerf
1000 is informational. No Glass credit. See vista-p90-installed2,
-aero, -applied, -result and -error. X shutdown returned zero.

Driver +2/-2, matching test +3. Same branch count and no new state,
dependency, repeated validation, host work or shader path. No speed
claim. P56 already traced CreateResource before validation, including
two separate backbuffers. A missing primary cannot be attributed to
the multiple-surface check on that evidence. Installation media and
private scratch removed. No installed driver replacement or release.

### S3 P91 Vista native DWM adapter and surface requests

Vista SP2 x86 isolated Overlay. Scratch UMD on P90 recorded PID,
OpenAdapter interface and versions, GetCaps type, byte count and
HRESULT, CreateDevice interface and flags, OpenResource and
CreateResource at entry. The first scratch compile selected a WDK
event.h instead of the local header. Corrected include order.
No OS files, installed media or production instrumentation changed.

The native Windows Aero selection produced two sequences, PIDs 05d4
and 0f78. Application Error 1000 at 14:25:35 identifies 0f78 as
Dwm.exe with d3d9.dll 6.0.6002.18005 at 0003CC60. All recorded
adapter opens for both were interface 9, runtime and driver 0x0c.
All capability returns were S_OK. After CreateDevice the last queries
included types 13, 3, 6, 34, 4 and 7. A single CreateResource with
flags 0x81 (non-lockable render target), XRGB, one surface. No
OpenResource and no Primary. The independent 664x521 exclusive test
reached the same sequence (0d44), while windowed 0adc also allocated
vertex and index data. Later interface 7 requests came from different
PIDs. No evidence for accepting an unsupported legacy interface to
repair DWM. See vista-p91-nonq, -errors, -event, -dwm-only, -probe
and -both. X shutdown returned zero.

A second Overlay tested the existing non-overlapping rectangle copy
path without NoScreenToScreenBlt. Retained NoOverlapScreenBlt. The
installed SYS matched, production UMD. Windows Aero selection still
gave Dwm.exe 14:32:42, same module, exception and offset. See
vista-blt-install-ok, -selection, -selected and -event. Host exit zero.
Discarded both experiments and removed the staged media, scratch
sources and outputs. No installed disk writes, production changes,
performance or acceptance credit. No Win7 run.

### S3 P92 Queue declaration and guest graphics events

Isolated Vista SP2 x86 Overlay. Tried the render-after-flip declaration
against separate MMIO scanout and the existing command queue in a
temporary UMD. Vista reported DevCaps 0009AA00 at 800x600. All four
9Ex HAL pixel checks passed, zero references. DWM 0, opaque 1,
visible 0. Application Error 1000 at 14:36:52 in Dwm.exe reported
d3d9.dll C0000005 at 0003CC60. See vista-queue-color, -result and
-event. X exit zero. Removed the temporary driver and declaration.

Separate P90 Overlay, Microsoft-Windows-DxgKrnl level 5 with all
keywords, 16 MiB circular ETL inside guest temp. A duplicate start
reported the existing session. Stopped that session after Aero
selection. Application Error 1000 at 14:42:09, same DWM failure.
Tracerpt reported only one EventTrace header in 79 seconds with
zero lost events. This provider did not explain the transition.
See vista-etw-choose, -summary and -event. X exit zero. No ETL kept.

Vista-generation DirectX SDK debug check (Microsoft download 6812,
package SHA256 705271dc83bfee54d9b94e028426e288d5f070784b7446d164f48ecfbb2a02cb).
First staging missed runumd.dll. Repacked all eight entries. Guest
expand retained the CAB name (load 126), corrected in guest temp only.
Own x86 /flip at 800x600 60 Hz with RunUMD 7.14.1.4, P90 and private
6.0.6000.16386 debug runtime reached lhddi.c line 4058 assertion
0 != pPrimarySurf. Closed the failed probe via guest Task Manager
taskkill, then X exit zero. See vista-sdk-names93, -restore93 and
-proof93. No host SDK installation or replacement of guest system
libraries. This localizes the missing primary in the debug runtime.
It does not establish the cause or prove DWM composition on 6002.

### S3 P93 Source format order and swap window

Vista SP2 isolated Overlay, disposable XRGB-first source mode list,
both formats kept. Strict scratch compile and link succeeded. FC /b
matched the installed miniport. At 800x600, KMT listed format 22
before 21. Both had refresh 40000000/663168. Current and shared
primary remained 21, source 0, one allocation. The fullscreen probe
still stopped. Order is insufficient to select the GDI format. No
inference about forcing a different desktop format. Rejected the
change. See vista-sdk-order93b, -order93c and -order93e.

Use the existing background-free swap window in all glass probes.
One top-level window class, no additional dependencies or state.
Remove selection of an independently painting static control from
the fullscreen and windowed cases. Thumbnail and transparency
witness windows unchanged. Tests +2/-5, window helper complexity
3 to 1. No runtime path, performance claim or assertion change.
Strict package and addon tests 7.264 s Vista, 6.958 s Win7. New
Vista SP2 Overlay with P90 driver. Windowed hardware returned all
four exact RGB values with zero references. DWM 0 opaque 1 visible 0.
Exclusive /flip still stopped. See vista-sdk-win93b, -win93c and
-win93d. Background painting is unnecessary to reproduce the
failure. Closed only the failed glass probes via guest Task Manager.
Both hosts exited zero via X. No installed disk changes or release.

### S3 P94 Exclusive ownership at failure

P93 repeated the steps 58/59 ordering test. Reuse those results.
Do not repeat the mode-order trial. Step 77 found no source-specific
ownership export. Vista does have the separate system-wide
[ownership query](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dkmthk/nf-d3dkmthk-d3dkmtcheckexclusiveownership).

Two P90 Vista SP2 x86 isolated Overlays, P83 host, own 9Ex /flip
process only. The first command was incomplete, corrected at the
guest prompt. Before 9Ex creation the query returned false. On
failure before the error dialog it returned true. The test reported
the state and left normal error handling in place. See vista-sdk-own94f
and -own94g. No driver or OS instrumentation.

Second probe retained an adapter reference from the display DC,
not a surface reference. Pair the above with
[GetSharedPrimaryHandle](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dkmthk/nf-d3dkmthk-d3dkmtgetsharedprimaryhandle)
on source zero. The DC and 9Ex adapter matched, LUID 00000000:00045c37.
See vista-sdk-own95e and -own95f.

| Observation | Any exclusive | Shared primary handle present | Query NTSTATUS |
| --- | --- | --- | --- |
| Before | 0 | 1 | 00000000 |
| At failure | 1 | 0 | 00000000 |

The two reads are consecutive, not atomic. The first query does
not identify a process. On this one-source desktop the handoff
had progressed to exclusive ownership without a shared GDI surface.
This is consistent with the nonlegacy contract. It does not prove
a new private primary exists. P91 recorded no such creation request
in its own run. P92 identified the unmet assertion in a different
runtime. Do not treat these as a single trace or a driver fix.
Both failed check processes closed in the guest. Both X exits zero.
No installed media change, release or performance claim.

### S3 P95 Inherited device creation on the extended object

Test the inherited CreateDevice method on Direct3DCreate9Ex, without
an extended mode pointer. The temporary Vista SP2 x86 probe requested
a one-page FLIP back buffer, current mode and hardware vertex processing.
On return it would have queried the extended interface, cleared and
presented. No call after creation was reached. Application and trace
UMD built strictly. Visible isolated Overlay, P83 host.

- Source zero LUID 00045743. Before, exclusive zero and shared handle
  present. On failure, exclusive one and no shared handle. Both queries
  succeeded. See vista-sdk-compat95e.
- Filter corrected after a mistyped bracket. The only device and
  creation records were PID 0ec0, interface 9 version 0c flags 1,
  CreateResource 81 format 16 hex count 1. No OpenResource in this
  capture. See vista-sdk-compat95h. The application did not log its
  PID so do not attribute unrelated later capability queries to it.
- A separate extended mode pointer is unnecessary for the symptom.
  Classic creation in step 65 used a different factory. It is not
  evidence that the inherited method on the extended object works.

Closed the failed probe in the guest, X shutdown zero. Removed loose
diagnostic files. No production changes, timing or Glass credit.

### S3 P96 Non-lockable display-sized target

P90 package, P83 host, visible Vista SP2 x86 isolated Overlay.
Temporary freestanding HAL probe. Current XRGB mode. Requested
D3DUSAGE_RENDERTARGET with D3DRTYPE_SURFACE, separately checked
fullscreen D3DMULTISAMPLE_NONE and received one quality level.
Created a windowed 9Ex device and a non-lockable CreateRenderTargetEx
surface at the actual display size. ColorFill FF204080, system-memory
surface, GetRenderTargetData, read-only LockRect and UnlockRect each
returned zero. Compared every RGB triplet using the returned pitch,
ignoring only the undefined X byte. Final device references zero.

| View | Dimensions | Mismatches | Capture |
| --- | --- | --- | --- |
| Restored | 664 x 521 | 0 / 345944 | vista-sdk-read96c |
| Maximized | 1280 x 649 | 0 / 830720 | vista-sdk-read96d |

A normal target of the same format and dimensions is feasible. This
is distinct from a primary allocation, Present and composition.
The earlier Win7 GetRenderTargetData failure did not isolate the
stage. This does not retroactively classify that failure. X exited
zero. Removed loose test files. No source or installed disk change.

### S3 P97 Vista exclusive creation and active display mode

Disposable Vista SP2 x86 Overlays with the published host. No
installed disk modifications or performance credit.

* Using GetAdapterDisplayModeEx and NOAUTOROTATE with DISCARD
  did not return a device. Last captured probe output 1280x649,
  XRGB, 60 Hz, progressive, identity. See vista-sdk-rot97u and
  -rot97z. The file was redirected twice. No separate claim for
  the earlier invocation.
* Temporary ARGB-only VidPN source list, unchanged XRGB API modes.
  The installed SYS matched by FC /b. At 800x600 identity 60 Hz
  9Ex still saw XRGB. Exclusive changed 0 to 1 and shared primary
  presence 1 to 0 with no returned device. Discarded the variant.
  See vista-sdk-mode98d and -mode98g. That observer's handwritten
  current mode layout returned C000000D even before the request.
  Reject both mode queries. Use WDK types for this boundary.
* On the unmodified P90 package a single COPY backbuffer requested
  through CreateDeviceEx did not return a device. A scratch WDK
  observer initially failed to link the MSVC security cookie with GCC.
  Used process-local query storage and caller text. GNU ld warned
  about the MSVC directive section. The 48-byte current display mode
  query now returned success before and at failure. Both samples show
  source 0 LUID 0004f5e1, 800x600 ARGB, 40000000/663168 Hz,
  progressive identity. Exclusive changed 0 to 1, shared primary
  presence 1 to 0 with status zero. See vista-sdk-copy99g, -copy99i
  and -copy99j. The mode survives loss of the GDI primary. This does
  not imply creation of a replacement.

The three test sessions closed normally after ending only guest
CHECK.EXE through Task Manager. No additional swap effect or format
ordering trials planned. No Win7 rerun or production change. S3 open.

### S3 P98 Separate ownership, allocation and scanout

Read-only comparison, no code adapted or linked. Oracle
[VirtualBox 6.0.24 OSE](https://download.virtualbox.org/virtualbox/6.0.24/)
source archive SHA256
603ec8bb8d80e3c29355f9257981b8356ddc3a9daad149180d06be88209aaffc
matches Oracle SHA256SUMS. The inspected graphics files bear GPLv2
notices. The [6.0 manual](https://docs.oracle.com/en/virtualization/virtualbox/6.0/user/E97727.pdf#page=83)
distinguishes Vista and Win7 WDDM Aero support from default XPDM.
The code has a Vista DDI and 9Ex backend. This is not a reference VM
trace or proof of a particular fullscreen result.

Under src/VBox/Additions/WINNT/Graphics/Video, compare disp/wddm
VBoxDispD3D.cpp, VBoxDispD3DIf.cpp, VBoxDispCm.cpp and gallium/GaDdi.cpp
with mp/wddm VBoxMPWddm.cpp and VBoxMPVidPn.cpp.

| Boundary | Reference architecture | RunOS observation |
| --- | --- | --- |
| Runtime | 9Ex backend and DWM presentation handling | Vista native DWM and 9Ex agree through initial target. Win7 DXGI works separately. |
| Adapter and device | Vista UMD table, context through runtime, XRGB API display | Same roles. P91 caps succeed and context precedes target. |
| Nonshared 3D target | Both implementations can allocate on device without kernel resource | Resource-associated by default. Device-only trial below. |
| Shared surface | Kernel resource and allocation, standard surface identified at open | Resource handle retained. No open callback on failing path, consistent with [9L creation](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/full-screen-mode-behavior). |
| Primary and VidPN | Primary bit forwarded when requested, ARGB source, explicit mode callback | XRGB API and valid ARGB desktop. No Primary request or mode callback in P91. |
| Scanout | Reference does not advertise the same MMIO flip queue | RunOS retains the queue. Only the direct path reaches selection here. |

The SDK panel Maximum Validation option still yielded only the P92
assertion from the process-local Vista debug runtime. The verbosity
slider was disabled. No system library replaced. See vista-sdk-level98l,
-level98n and -level98r. Used the P92 package hash, Windows expand after
tar LZX failure and the project's COBJMACROS after a scratch compile error.

One isolated unshipped UMD used [device association](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dumddi/ns-d3dumddi-_d3dddicb_allocate)
for nonshared allocations with matching lifetime. A scratch generation
error failed compilation before packaging and was corrected. PID 0ec0
created one 0x81 XRGB target, status zero, kernel resource zero,
allocation 4000ff00. Still failed with no Primary or OpenResource.
See vista-sdk-alloc98c and -alloc98e. Discarded this variation.

The direct /scanout check now holds a separate display-sized,
non-lockable XRGB target across flush, exclusive ownership, both
scanout allocations and return to desktop. It does not promote that
target or bypass the original presents. Vista SP2 x86 at 800x600
returned two presents, zero flip, destroy, source release and process
status. Shared ARGB desktop reopened. The optional driver version
query remains unavailable (C000000D). See vista-sdk-pre98c and -pre98d.

First demonstrated divergence after acquisition is the explicit
primary request in the fixture versus its absence in 9Ex. No proof
that Vista runtime alone is responsible. The actual swap-chain
decision is above this direct test. No synthetic success or extra
swap parameter trials. All three hosts exited zero. No Win7 guest,
installed disk update, product change or performance claim.

Eight checks: no retries or time threshold, test-to-DDI direction,
one page constructor, separate role and selection decisions, named
lifetimes, strict build plus allocation/mode/runtime tests Vista
7.253 s and Win7 7.294 s, existing scanout case only, test-local
types and no protocol or platform leakage. Production unchanged,
test +31/-14. S3 open.

### S3 P99 Order the target, exclusive ownership and flush

The [fullscreen contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/full-screen-mode-behavior)
separates classic shared opening from 9Ex creation. Check actual order,
without changing formats, caps, or swap effects. WDK 7.1 x86 Vista
interface 0x0c, 99 device function slots. The P91 queries enforce
exact output lengths. No observed slot or length mismatch.

Vista SP2 Overlay, temporary UMD sampled D3DKMTCheckExclusiveOwnership
at callback entry in the same session. This observes whether *any*
source is exclusive, not which process owns it.

- Classic PID 0eb4. Device, 0x81 XRGB 800x600 pool 3, two vertex
  buffers (format 100), one index buffer (101). All observed with
  exclusive false. No Primary or OpenResource. Shared primary still
  present after creation, clear and first Present (08760877), and
  release. QueryInterface for Ex returned 80004002 as expected.
  See vista-sdk-roles99c and -roles99d.
- Extended PID 064c. Device and same ordinary target before exclusive,
  Flush with exclusive true. No further allocation, open, mode or
  present before the error dialog. Closed the failed glass probe
  in guest Task Manager. See vista-sdk-roles99e through -roles99g.
  X exit zero. The response to Flush is unconditional S_OK.
- P98 directly flushed before taking ownership. Correct the fixture
  to flush inside the ownership interval and route failure through
  normal source release. Retain the separate ordinary target, both
  primary pages, flips, cleanup and desktop checks.

Separate Vista SP2 Overlay with uninstrumented driver. At 800x600
the corrected /scanout completed two presents, release and both
destroys with status zero. Reopened the shared desktop primary,
exit zero. Optional driver model query still C000000D. See
vista-sdk-order99bb and -order99c. X exit zero. Both sessions
isolated. First command exceeded the CMD length limit, split source
generation and strict compile before launch. Scratch inputs removed.

Eight checks: one flush, fixture owns sequence, reuse existing
failure reporter, one additional status branch, no time heuristic,
strict addon build and tests Vista 9.257 s and Win7 9.395 s,
existing paired scanout coverage, no new shared types. Production
unchanged. The direct driver path does not explain why the 9Ex
runtime never issues the next primary request. No Glass credit,
installed disk update or performance claim. S3 open.

### S3 P100 Surface lifetime across Vista ResetEx

Vista SP2 isolated Overlay, current P83 host and P90 package with
temporary allocation, destruction, residency and ownership markers.
Test the P9 standalone residency suspicion separately from premature
retirement of the ordinary back buffer. No changed capability,
display mode list, feature selection or new swap effect.

- Process 0ef0 created a windowed 320x240 9Ex HAL device, acquired
  its back buffer and created a shared 800x600 XRGB render target
  and render-target texture. QueryInterface for IDirect3DResource9
  returned 80004002 on both surfaces. No residency call made for
  either. Only the texture exposed that interface (type 3), with
  [CheckResourceResidency](https://learn.microsoft.com/en-us/windows/win32/api/d3d9/nf-d3d9-idirect3ddevice9ex-checkresourceresidency)
  08760875 before fill. UMD observed exactly one query, on texture
  allocation 4000fdc0. This does not trace the earlier Win7 call.
- ColorFill, StretchRect to the actual back buffer, PresentEx and
  extended mode query all returned S_OK. Released test references.
  No ResetEx result before the application error. See
  vista-sdk-res100b, -res100c and -res100d.
- The driver saw windowed Present, destroys for the shared target,
  texture and old back buffer (4000fe40, 4000fdc0 and 4000fec0).
  Before exclusive, new 800x600 XRGB flags 81, allocation 8000fec0
  with runtime resource. Flush with exclusive true. No intervening
  destroy of the new allocation or observed CreateResource with
  Primary, OpenResource or SetDisplayMode. See vista-sdk-res100e
  and -res100f. No evidence of premature UMD retirement. A live
  ordinary allocation does not establish a runtime primary.

Corrected a replacement expression in scratch generation after a
compiler error and failed pack. Strict x86 builds passed before
guest use. Closed the failed check in guest Task Manager. X exit
zero. Removed scratch files. No production or installed disk change,
new benchmark, release or Glass credit. S3 remains open.

### S3 P101 Attribute the ordinary allocation and exclusive flush

Used CaptureStackBackTrace in the disposable UMD only for the project's
glass.exe. Retained only d3d9 frame positions in guest console output.
Local DbgHelp with the matching Microsoft public d3d9.pdb from step 57
(F2F2C4AF28264AE38E0F6B59235D37F22, Microsoft symbol server, local
debugging only, no adaptation or redistribution). Checked the earlier
3cc60 attribution before resolving the new observations. No memory
dump or system binary change. Same Vista SP2 x86 Overlay, 800x600
on the published host.

| DDI entry | Caller chain from outer to inner, hexadecimal module offsets |
| --- | --- |
| Windowed 1001 XRGB | CSwapChain::Reset 22153, CreateWindowed 4ae19, CDriverSurface constructor 2ecbe, DdCreateSurfaceFilter 854c, DdCreateSurfaceLH 8781 |
| Windowed Flush and Present | CBaseDevice::PresentEx c749e, PresentMain 5594d, CSwapChain::PresentMain 4b941 |
| Exclusive 81 XRGB | CSwapChain::Reset 3d544, CreateFullscreen 3d942, same constructor and both surface functions |
| Exclusive Flush | CBaseDevice::Init 3d2a9, EnableFullscreen 3c9db, D3D9SetDisplayMode 3cc09 |

Both creation paths had CEnum::CreateDeviceEx, CreateDeviceImpl,
CBaseDevice::Init and CSwapChain::Init. The exclusive allocation was
made inside fullscreen chain construction, not a windowed fallback.
The last flush was already in mode activation. There was no observed
Primary entry between them. This refines P99 without inferring a
missing flag or blaming scanout. The earlier DWM result is separate,
not a call-stack sample from Dwm.exe.

Windowed HAL matched all four RGB values and released to zero.
DWM 0, opaque 1, visible 0, exit 1. Closed the failed exclusive
probe in guest Task Manager. See vista-sdk-sym101e, -sym101f,
-sym101g, -sym101h and -sym101j. One combined console filter missed
its delimiters, read the two records separately. X exit zero.
Removed diagnostic files and symbols. No production or fixture
change, installed disk write, release, benchmark or Glass claim.
S3 open.

### S3 P102 Vista SDK diagnostic limit

P98 had Maximum Validation, but not the debug verbosity control.
Rechecked the [Microsoft June 2010 SDK](https://www.microsoft.com/en-us/download/details.aspx?id=6812)
under the existing license, SHA256 as P92. Selected x86 dxcpl.exe
(222040 bytes) and the same Vista debug runtime (2650456 bytes).
No redistribution or host SDK install. A temporary launcher argument
edit tripped strict indentation, corrected before packing.

Vista SP2 isolated Overlay only. Two launch attempts from the guest
floppy returned 1. Copied the panel into the guest profile and used
the standard UAC confirmation to launch an administrator console.
Direct3D 9 Debug Output Level and runtime selection stayed disabled
both from the profile and alongside d3d9d.dll in guest temp.
See vista-sdk-panel102m, -panel102o, -panel102s and -panel102t.
Elevation alone does not enable verbose SDK messages. No registry
workaround, system library change, driver installation or repeat of
the same failing fullscreen call. No new DWM or timing result.
X returned zero. Removed this round's SDK, media and scratch tools.
Existing seven disks retained, O above 275 GiB. S3 open.
### S3 P103 Vista system debug runtime

Owner approved the official SDK installer in a disposable Vista SP2
Overlay. Verified the P92 SHA256, supplied the package on a temporary
read-only optical volume, declined CEIP and installed SDK defaults
in the guest only. Resolved a missing import for the scratch ISO
mount utility's vendor GUID before use. Unlike P102, the installed
x86 panel enabled Debug and maximum output. See vista-sdk-sdk103s,
-sdk103v and -sdk103ac for SDK completion, selection and RunWDM.
No hand replacement of libraries. The temporary glass fixture read
debug strings for its own process only.

- Windowed: debug runtime selected, HAL HWVP style b, DoneExclusiveMode,
  S_OK, all four pixels matched. Composition off, test exit 1 as
  expected for a Basic desktop. The stale console title did not
  establish a hang. See -sdk103ag and -sdk103ax.
- Fullscreen: 800x600 XRGB 60 Hz, same HAL selection, window subclass,
  StartExclusiveMode then lhddi.c:4058, 0 != pPrimarySurf. Guest Task
  Manager ended only the failed probe. See -sdk103aw and -sdk103at.
  The DirectDraw blit warning occurs on both paths before successful
  Direct3DCreate9Ex. It does not identify the first divergence.
- [Full-screen behavior](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/full-screen-mode-behavior)
  assigns 9L swap-chain buffer creation to the runtime. P101's
  ordinary target is not evidence of a Primary request. No earlier
  failed resource call identified even at maximum output. Do not
  repeat SDK installation for this trace.

X exit zero, released optical handle and removed local staging.
No permanent guest write, capability change, production modification,
release or speed claim. Vista Glass still blocked. S3 open.

### S3 P104 Device return audit and mode change order

Current P83 host, Vista SP2 x86 disposable Overlay. Strict scratch
builds only. Instrumented the registered adapter callbacks and the
47 distinct device implementations at their call boundary in the
P90 UMD for the two test executables only. Same DDI declarations,
no capability change. Look for an intervening failed return after
target creation and for mode change messages during presentation.

- Windowed reached ordinary resource creation and destruction.
  Exclusive 9Ex at 800x600 on DISPLAY3, LUID low 468f9: device flags
  1, successful creation, last caps queries 0d/03/06/22/04/07.
  Lines 99-102 are create 81, S_OK, flush, S_OK. No other registered
  device function intervened. No primary request or mode call.
  Guest Task Manager closed the failed probe. See vista-sdk-calls104f,
  -calls104g, -calls104m, -calls104n and -calls104o.
- A temporary classic Direct3DCreate9 HAL FLIP probe used current mode
  and a visible popup. Pumped messages around Present. Before creation,
  after creation, after Present, after Reset and after the next Present,
  source zero was nonexclusive at 1280x649x32 60 Hz. Cooperative level,
  Clear and Reset succeeded. Both presents returned 08760877 without
  calling UMD Present. No WM_DISPLAYCHANGE or WM_DEVICECHANGE at the
  probe window between activation and the second result. WM_DISPLAYCHANGE
  at line 1865 followed both results (964 and 1852), with 800x600 at
  release. This does not exclude internal or unrelated notifications.
  See -calls104t, -calls104u and -calls104x. The status alone cannot
  establish an adaptive resize caused failure. The two APIs still
  have distinct ownership paths.
- Filtered recorded returns across the three probes with FINDSTR
  /r /c after correcting a space-delimited pattern. No nonzero
  callback returns found (-calls104w). The minimized host invalidated
  one capture size. Verified the PID and restored the same window.
  Split one overlong staging command. No extra VM restart.

Read-only [Oracle display source mirror](https://github.com/mirror/vbox/blob/master/src/VBox/Additions/WINNT/Graphics/Video/disp/wddm/gallium/GaDdi.cpp)
review, no code imported. Primary is explicit on allocation and mode
selection. The [WDK source-address contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dkmddi/nc-d3dkmddi-dxgkddi_setvidpnsourceaddress)
allows ARGB/XRGB pairing. Neither proves a successful Vista reference
trace. No changes to mode order or shared semantics.

X exited zero. Released read-only probe mount, removed temporary
files, seven disks retained, O above 275 GiB. No production, test
suite or release change, timing credit or Glass claim. S3 open.

### S3 P105 Vista exclusive reference

Owner approved one temporary VirtualBox 7.0.20 reference VM and a
differencing disk outside the usual seven. Held a Windows read handle
denying writes and deletion throughout, verified immutable parent and
separate attached child. Vista SP2 x86 parent SHA256 before and after
654808ddcd4cc30f8ee1fca6ba9e1747f22f077fe5de728575ff18661bb57768.
PIIX4 boot stopped 7B, LsiLogic booted the same child. No network.
Used [Oracle 7.0 extraction](https://docs.oracle.com/en/virtualization/virtualbox/7.0/user/EN-VBOX-7-0-USER.pdf#page=119)
on the bundled CD inside the child. Vista could not verify the publisher
(800b010a). PnPUtil staged oem6 without replacing VGA. Selected matching
NTx86.6.0 WDDM from Device Manager, rebooted, VBoxDispD3D.dll
7.0.20.13906 on 80ee:beef, SVGA3D, host Radeon 890M. No host install.

Scratch glass.c changed only adapter identity predicate to that PCI
pair. /flip and /resetflip each completed exclusive HAL, two successful
Clear/PresentEx pairs, event and release, exit 0. /output separately
failed RGB 404040 vs 888888 at line 589, exit 1. Reference establishes
working exclusive creation only. See vista-oracle105-{check,flip,
resetflip,output,installed,list,stop} and caps record. No internal
Oracle callback ordering inferred.

Identical display probe on reference and RunOS P83 host P90 package
(Vista Overlay, after setup, vista-sdk-compat105e and -compat105i).
Initial pre-setup attempt gave no data. Both report one primary
monitor consistent with adapter name and LUID within each system,
source 0, raster 7e99, 800x600 XRGB 60 Hz progressive identity,
shared primary present, 9Ex NONE quality 1. KMT multisample lists
empty, ARGB success both, XRGB c01e0306 on Oracle and success on
RunOS. P97 ARGB-only failed, so no basis to repeat mode permutations.
No claim about binding after exclusive transition or Glass.

Reference shut down, detached and unregistered, guard released after
hash check. Removed temporary VM, child and tools. RunOS X exit zero,
seven VHDs, O above 275 GiB. No release change. S3 open.

### S3 P106 Exclusive mode availability

On P83 with P90 in an isolated Vista SP2 x86 Overlay, repeat the
P105 FLIP workload using the P99 owner observer. The regular /primary
probe requires a live shared primary before enumeration. Here the
same HDC-derived adapter stays open while checking ownership, shared
handle presence, current mode and D3DKMTGetDisplayModeList independently.
Use WDK 7.1 field names, x86 layout and the same source in both samples.

| CHECK.EXE boundary | Exclusive | Shared | Source, LUID low | Current, list status | Listed count |
| --- | --- | --- | --- | --- | --- |
| Before factory | 0 | 1 | 0, 0004cfc6 | 0, 0 | 14 |
| Failure | 1 | 0 | 0, 0004cfc6 | 0, 0 | 14 |

At both boundaries the current mode was 800x600 ARGB. Matching ARGB
and XRGB entries had integer 60, 40000000/663168 Hz, progressive,
identity, fixed output 0, validated 1, not rounded, pruning reason 7
(driver recommended). 9Ex selected XRGB 60. No evidence of target
mode removal at failure. These samples do not establish intermediate
state, equivalent entries at other sizes or a runtime primary.

The WDK rejected a nonexistent flags union. Used named fields and
static query storage to resolve the cross-compiler cookie link failure.
GNU ld warned about the directive section as in P97. First attempted
launch produced no file. Confirmed the guest media and command window
before the recorded invocation. See vista-sdk-mode106c, -mode106f,
-mode106h and -mode106m. Ended only failed guest CHECK.EXE. Host X
exit zero. No mode, capability, installed disk or product change.
Removed temporary media, observer and raw capture. O above 275 GiB.
No timing or Glass credit. S3 open.

### S3 P107 Reference capability provenance

Reconcile P105 before attributing any mismatch to RunUMD. The 76
DWORDs of vista-oracle105-caps.txt fit the 304-byte x86 D3DCAPS9
layout. They lack a producing call label. Compare the named fields
against the guest console in vista-oracle105-flip, -resetflip and
-output and the respective glass.c call sites. Values in hex.

| Field | Unlabelled words | Vista application | XOR |
| --- | --- | --- | --- |
| DevCaps, API GetDeviceCaps | 001bbef1 | 001baef0 | 1001 |
| Caps2, device GetDeviceCaps | e00a0000 | e0000000 | a0000 |
| PresentationIntervals, device | 8000000f | 80000001 | e |

Streams 16 and VS/PS 3.0 agree. The device sample in /resetflip
precedes ResetEx. In /flip it follows successful exclusive creation.
Use the labelled application values for those calls only. Do not
use the text as a guest driver response or infer missing interval
support from it. Neither establishes what GetCaps returned inside
the driver. Keep the independent /output failure.

The scratch WDK x86 recorder passed strict compilation and local
synthetic checks distinguishing 0x81 from 0x8081, full-screen open,
mode and present failure codes. These are fixture checks only.
Removed source, objects and test binary. No second VM, driver
installation, product or disk change, performance or Glass credit.
S3 remains open.
### S3 P108 Vista reference driver boundary

Owner allowed one more disposable VirtualBox 7.0.20 child to observe
public WDK calls from our own glass.exe. No networking, host driver
change, Oracle binary edit or OS library replacement. The temporary
x86 diagnostic driver built with /W3 /WX. It delegated OpenAdapter
and restricted reporting to the test application.

- On the Oracle desktop /flip again completed creation, clear and
  PresentEx twice. This run emitted no adapter record. It establishes
  application success only, not execution through the recorder.
- With diagnostic registration the guest stalled before a usable
  WDDM desktop. Warm and cold starts, low resolution and two virtual
  CPUs yielded no trace. Aligning InstalledDisplayDrivers with
  UserModeDriverName did not recover the desktop.
- Disabling that adapter in safe mode restored basic desktop access.
  Enabling it there required restart. The guest could no longer
  invoke shutdown by name. SCSI read/write counters stayed at
  1879429120/83423744 bytes through the ACPI request. Ended the
  unresponsive child. No inference about the cause of the stall
  or Oracle primary allocation order.

Detached all media, unregistered the VM, confirmed the immutable
Vista parent SHA-256 before releasing the read guard
(654808ddcd4cc30f8ee1fca6ba9e1747f22f077fe5de728575ff18661bb57768).
Removed the child and scratch tools. Retained vista-oracle108-
installed, -config, -flip and -names screenshots. No product, guest
installation, performance or Glass change. S3 remains open.

### S3 P109 Vista desktop queue provenance

Vista SP2 x86, isolated network, one Overlay. A temporary x86 WDK
client opened the display HDC, queried segment sizes and
[flip queues](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dkmthk/ns-d3dkmthk-_d3dkmt_flipqueueinfo)
and closed the adapter. Every status zero, source zero, dedicated
video 256 MiB, dedicated system and shared system zero, interval
flag zero. Same client before and after the normal driver update.

| Desktop | LUID low | Hardware queue | Software queue |
| --- | --- | --- | --- |
| Installed disk | 00006eb5 | 0 | 0 |
| After RunWDM update | 00064b83 | 0 | 30 |

Do not use the installed desktop as evidence for the candidate.
After the update, both SYS and DLL matched the Vista package with
separate binary comparisons. The software queue agrees with the
earlier Vista and Win7 MMIO observations. Hardware queue length is
not the miniport's pending VSync slot count. This query describes
desktop capabilities only. Neither the exclusive transition nor
a successful runtime primary follows from it. See vista-sdk-
queue109d, -queue109t, -queue109v and -queue109x.

Renamed a scratch macro conflicting with WDK OUT. Strict /W3 /WX
compile and link 0.450 s. Dismissed an unrelated USB serial prompt,
reissued both comparisons without a malformed redirection. X exit
zero. Deleted scratch tools, media, raw output and intermediate
captures. O above 275 GiB. No installed update, product or test
delta, performance claim or Glass acceptance. S3 open.

### S3 P110 Vista transition at the driver boundary

Vista SP2 x86, one isolated Overlay and a scratch RunUMD. For
glass.exe alone, bracket CreateResource, OpenResource, SetDisplayMode
and Flush with read-only KMT queries. Open and close a display adapter
reference per sample. Preserve the original arguments and return code.
Both /flip and /resetflip used adapter 5255:0004, LUID low 00053136,
source 0. Each current mode, queue and shared handle query returned
zero status. Both runs kept 800x600 format 21 and hardware/software
queue lengths 0/30 at all four samples below. API requested XRGB 60.

| Boundary | Exclusive | Shared handle /flip | Shared handle /resetflip |
| --- | --- | --- | --- |
| CreateResource 81 entry and successful return | 0 | 4000ffc0 | c000ffc0 |
| Flush entry and successful return | 1 | 0 | 0 |

ResetEx followed a successful windowed HAL device. Both processes
failed without an intervening primary, open or mode callback. The
handle change occurred between return from the ordinary allocation
and entry to Flush. Neither a lost queue at Flush nor a missing
current mode at that call explains P103. No claim about unsampled
intermediate states, internal runtime decisions or DWM directly.

Corrected WDK event header search order and scratch zeroing before
/W3 /WX compile and link (0.732 s). Dismissed unrelated USB prompts.
A host-expanded guest temp path failed. Used guest profile output
instead. Ended only the two failed glass invocations. See vista-sdk-
q110n, -q110ac, -q110ag, -q110r and -q110ad. X exit zero. Removed
temporary client package, code, objects and raw frame. Archive
retains all 33 captures (3390036 bytes) after cleanup review declined
pruning. O above 275 GiB. No product, fixture, installed media or
Win7 change, release, performance or Glass credit. S3 remains open.

### S3 P111 Vista exclusive acquisition without MMIO flip queuing

P98 identified a presentation architecture difference. P110 now
allows checking whether the runtime chose a different creation path
when MMIO flips and the one pending hardware slot were unavailable.
In a disposable isolated Vista SP2 Overlay, omit the miniport block
that advertises immediate and synchronized MMIO flip and queue depth.
Keep the board, allocation code, mode list, API request and P110
diagnostic UMD unchanged. Use /resetflip for a windowed device
capability report in the same process as the exclusive request.

| Observation | P110 | P111 |
| --- | --- | --- |
| Hardware/software queue | 0/30 | 0/0 |
| Runtime PresentationIntervals | 8000000f | 80000001 |
| Device Caps2 | e0020000 | e0020000 |
| Windowed hardware device | S_OK | S_OK |
| Exclusive 800x600 XRGB | failed | failed |

The application interval mask now agrees with P105, even though the
UMD mask was identical in both RunOS cases. Source zero on LUID low
0004acb3 stayed at format 21. Ordinary 81 creation succeeded with
shared handle 4000ffc0, exclusive false. Flush succeeded with handle
zero and exclusive true. Still no Primary, OpenResource or mode
request. See vista-sdk-mmio111a. Removing queue support does not
resolve the missing request. Keep the shipping accelerated path.
No Oracle internal behavior inferred.

Strict scratch compile and link 0.443 s miniport, 0.768 s UMD.
The guest missed the executable name in the initial command. Only
the corrected command started the fixture. Ended the failed guest
fixture and closed the host with X, exit zero. Removed scratch code,
package, raw frame and temporary preview. O above 275 GiB. Product
and tests unchanged. No Direct write, release, speed or Glass credit.

### S3 P112 Win7 primary creation order

Instrument the same five P110 UMD boundaries in a disposable Win7
SP1 Overlay. Same adapter low LUID d3f9f, source zero, format 21,
queue 0/30. Capture only our glass process. Separate API requests
and desktop sizes preclude attributing causality to a single input.

- DXGI at 1280x649 requests CreateResource 9001 (Primary, discard
  render target, render target) before exclusive ownership, then
  calls SetDisplayMode under exclusive ownership. Both return zero.
  Further 9001 requests, Present 4 and two confirmed refreshes follow.
  The shared primary handle is zero even on this successful path.
- 9Ex /flip at 1024x768 requests only 81 (non-lockable render
  target) before exclusive ownership, then Flush under exclusive
  ownership. No primary creation, open or mode call. Application
  failed as on Vista P110. Ended the failed fixture only.
- Failure precedes processing a primary request. Neither a zero
  shared handle nor a successful ordinary allocation distinguishes
  the paths. DXGI order does not prescribe the 9Ex runtime order.

Scratch UMD compile/link 0.840 s. Same-version install kept the old
35840-byte DLL even after reboot. Exclude that run. Temporary INF
revision 112 and reboot in a fresh Overlay gave binary equality with
the 37376-byte diagnostic package. Corrected input focus after Start
search received a reboot command. See win7-sdk-pair112c/e/f/j/m.
Both X exits zero. Restored scratch Vista INI, removed temporary
package, objects, source, preview and raw frame. O above 275 GiB.
No product, test or installed disk change. No speed, release or Vista
Glass credit. S3 remains open.

### S3 P113 Same-device Vista desktop before ResetEx

P112 identified different sequences across APIs. Check whether the
Vista 9Ex device has already lost its desktop or cannot handle a
display-sized target before entering exclusive mode. Reuse P90 on
the published host, isolated Vista SP2 x86 Overlay. The installed
UMD differed initially. Installed the package in the Overlay and
confirmed binary equality. Formats exit 0. Level9 exit 1 with
887a0004, no Level9 loaded. See vista-sdk-pre113b and -pre113c.

One scratch /resetflip process, LUID low 56870. Device and API both
reported XRGB 800x600 at 60 Hz. Windowed clear and presentation
succeeded. GetFrontBufferData at (192,152) read 052949. Sequential
800x600 XRGB and ARGB render targets were filled on that same device
and downloaded to system memory. Both bottom-right pixels matched
052949. Released both pairs. CheckDeviceState returned S_OK.
The [memory estimate](https://learn.microsoft.com/en-us/windows/win32/api/d3d9/nf-d3d9-idirect3ddevice9-getavailabletexturemem)
was 268435456, not proof of capacity for a further allocation.
Caps3 300, CursorCaps 0. P62 logged a pointer hide with zero low
status bits. Neither observation establishes a cursor failure.

Exclusive type and mode entry succeeded, then the process failed
without a ResetEx result. These checks rule out a preexisting lost
device and inability to render a desktop-sized target in this sample.
They do not establish availability of a primary under exclusive
ownership. No change to ownership policy or format declarations.

Strict scratch guest compile/link 3.286 s. Closed only failed guest
fixture PID 3176. X exit zero. Removed scratch source, package and
raw capture. O above 275 GiB. No installed media, production, test
suite or release change. No speed or Vista Glass credit. S3 open.

### S3 P114 Labeled Vista 9Ex and WDK capability queries

Use one application with the 9Ex factory and inherited IDirect3D9
GetDeviceCaps, then separately query the HDC adapter's UMD name,
OpenAdapter and GetCaps through WDK interfaces. No diagnostic driver
registration. Corrected a scratch ABI error before comparison: the
local WDK 7.1 C Ex declaration lacks the RegisterSoftwareDevice slot
present in the base declaration. The first invalid probe reported
0000:0000 and failed. The production fixture's header includes it.

Scratch /W3 /WX build 0.439 s. RunOS Vista SP2 Overlay initially
returned E_NOINTERFACE on the installed version. After setup and
binary comparison, the P90 candidate opened at driver version c.
API / raw DDI (hex) Caps3 300 / 0 and PresentationIntervals 8000000f /
80000001 differ even on this same adapter. Cursor 0, DevCaps 9a200,
DevCaps2 11 on both. DDraw 0 18 0 0, mode 20 0 0, 13 formats,
ARGB 58e10f and XRGB 58ec1f. Close succeeded. Both RunOS X exits
zero. See vista-sdk-q114b/e. Do not infer raw driver capabilities
from an application table alone.

One owner-approved offline VirtualBox 7.0.20 differential guest.
Staged the bundled WDDM INF as oem6 and selected the matching
VirtualBox Graphics Adapter (WDDM). See vista-oracle114-installed.
The driver logged Vista 6.0.6002 and 3D support. After StartDevice
the display remained black at "Enabling different vbva mode".
A reset and a cold start of the same child both stalled there.
Cold SCSI counters stayed at 133738496 read and 1506816 written
through the ACPI request. Powered off the unresponsive child.
This reproduces a stall without P108's recorder. No Oracle raw
caps obtained. No inference that a particular capability prevents
exclusive creation. Preserve P105 application success separately.

Detached media, deleted only the child and unregistered the VM.
Protected parent SHA256 unchanged before releasing the read guard:
654808ddcd4cc30f8ee1fca6ba9e1747f22f077fe5de728575ff18661bb57768.
Removed reference workspace and scratch outputs. O above 275 GiB.
No changes to host drivers, system libraries, installed disks or
product. No release, performance or Vista Glass credit. S3 open.

### S3 P115 Recover the reference capability producer and handoff markers

P105's original archival command read the temporary reference VM's
VBox.log, selected VBoxMP::vboxUmdDumpDword lines and joined the
payloads in file order. Recounted exactly 76 DWORDs (304 bytes) in
vista-oracle105-caps.txt. P107 was right to separate the application
samples. The log producer can now be identified without a new VM.

Read-only [Oracle 7.0.20 source](https://download.virtualbox.org/virtualbox/7.0.20/),
[verified SHA256](https://download.virtualbox.org/virtualbox/7.0.20/SHA256SUMS)
5cf5979bef66ebab3fcd495796b215a940e8a07c469d4bc56d064de44222dd02.
GPL-3.0-only graphics sources under src/VBox/Additions/WINNT/Graphics/Video.
No code imported, built or adapted.

- GaWddm.cpp:834-883 and 1204 query the backend, adjust the adapter
  capabilities and log the resulting D3DCAPS9. VBoxDispMpLogger.cpp:238
  sends that typed record. VBoxMPMisc.cpp:1131-1174 checks its size,
  suppresses repeats and emits the words. This is a post-adjustment
  adapter record, not a device query by the application.
- VBoxDispD3DIf.cpp:678-701 selects the VMSVGA backend. VBoxDispD3D.cpp:187
  registers GaDdiAdapterGetCaps. GaDdi.cpp:5187 copies that adapter
  capability table for the 3D DDI. This is source-correlated evidence,
  not a trace of a specific process calling GetCaps. The 76 words do
  not include FORMATOP or legacy DirectDraw replies.
- Oracle's table has Caps2 e00a0000, DevCaps 001bbef1, CursorCaps 1
  and intervals 8000000f. P114 RunOS DDI has e0020000, 0009a200,
  0 and 80000001. The extra Caps2 bit is the legacy windowed flag.
  P113 already demonstrates windowed operation. Direct3D provides
  [cursor emulation](https://learn.microsoft.com/en-us/windows/win32/api/d3d9/nf-d3d9-idirect3ddevice9-setcursorproperties).
  The [format contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dumddi/ns-d3dumddi-_formatop)
  excludes alpha display declarations. Do not mirror flags on the
  strength of these differences.

Also recovered P62's original marker generator and command output.
Host clock 118303 shows format 22 at 800x600, Allocate returned
low 20 bits zero. At 118306 the recorded callbacks are path update,
position and visibility, with mode cleared. The next path update
and standard allocation type 2 appear at 118483, then type 1.
There is no intervening standard allocation in this captured interval.
These are host clock samples without a process exit marker. Do not
count the later desktop allocations as an exclusive primary or
infer that the elapsed 177 ms is driver work. To distinguish a
silent kernel allocation failure from recovery, correlate full
status and ownership with the same application's Flush and exit.

Removed the source archive and extracted subset. O above 275 GiB.
No VM, driver, guest media, performance, release or Glass change.
S3 remains open.
### S3 P116 Vista exclusive allocation lifetime

Two disposable SP2 Overlay runs correlated UMD CreateResource and
Flush entry with the KMD callback completion sequence using the low
32 bits of the guest performance counter. Temporary instrumentation
used the [driver private escape](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dkmddi/nc-d3dkmddi-dxgkddi_escape)
to read the adapter trace. No changes to capability or mode selection.
The parent probe first failed to link memset, then used static storage.

- First flip at 800x600 60 Hz: create 81, allocation success, path
  update, pointer off, source off, two releases, Flush. The later
  desktop restoration has standard shadow then shared primary requests.
- Tagged repeat (kt116bk/bl): create 23d905c3, allocation 23d90694
  tag 316 (serial 3, XRGB). Path update 23d93319, pointer and source
  off, releases 23d9340c and 23d934cc for 215 and 115 (old ARGB).
  Flush 23d93c4c. Only later at 23e2bf4c does the shadow query
  appear, yielding 415 then shared primary 515. Both are released
  and replaced by 615 and 715. No release of 316 in these records.
  Captured statuses are successful. Neither run shows a standard
  allocation request between back buffer allocation and Flush.
- Both probes faulted. At the 15 s sample the error dialog was
  still open (wait 102, exit 103, query success, hexadecimal).
  This does not time the fault or identify the owner of each old
  surface. It rules out premature destruction of the new allocation
  in the observed transition. An ordinary render target alone does
  not establish an exclusive primary.

Both hosts exited normally via X. Removed transient binaries, sources
and staging images. O above 275 GiB. No installed disk, production
code, release or performance change. Vista Glass remains open.

### S3 P117 Vista DirectDraw and 9Ex interface selection

P103 reported a DirectDraw blit warning. Test whether a rejected
legacy adapter open or legacy capability query intervenes in the
failing exclusive transition. One Vista SP2 Overlay, same UMD with
temporary entry marks in OpenAdapter (before interface validation),
GetCaps, CreateDevice, CreateResource and Flush. No API policy change.

- A separate DirectDrawCreateEx client requested interface 7. The
  driver declines it. Normal cooperative level, primary creation
  (caps 8a00), offscreen creation, 20x20 fill and Blt to the console
  client all returned zero. Hardware caps 02000000 (DDCAPS_NOHARDWARE),
  video memory zero, emulation caps f4c08241. No accelerated copy or
  pixel fidelity claim. See vista-sdk-dd117p.
- Same boot, glass /flip at 800x600 60 Hz. All three observed UMD
  opens used interface 9. The hex queries d, 3, 6, 22, 4, 7 cover
  D3D9 caps, format and query counts, gamma and the two data arrays.
  Neither DDRAW nor DDRAW_MODE_SPECIFIC was requested. Device entry,
  ordinary create 81, Flush, no primary. The application faulted.
  See vista-sdk-dd117q and -dd117s through -dd117u.
- This excludes a direct interface 7 rejection in the observed 9Ex
  sequence. It does not rule out cached OS state. No justification
  for adding a legacy driver path to repair this transition.

Strict client compile/link 0.418 s. Corrected a diagnostic source
substitution error and consequent missing DLL before packaging.
Driver build and staging 1.076 s. Host X exit zero. Removed scratch
files and raw frame. O above 275 GiB. No installed disk, production,
test suite, release or performance change. Vista Glass remains open.

### S3 P118 Reference 32-bit display formats and allocation ownership

Read the same [Oracle 7.0.20 release](https://download.virtualbox.org/virtualbox/7.0.20/)
as P115, same SHA256 and GPL-3.0-only graphics subset. No code
imported, linked or executed. Follow the selected 3D backend rather
than the fallback base table. GaWddm.cpp:886-1211 selects the 45
static entries. GaDdi.cpp:5074-5080 reports their count and copies
the table. This reconstructs the source contract, not a live query.

Evaluated named operations with the WDK 7.1 definitions. Compare
P114 raw Vista UMD responses, not the application D3DCAPS9.

| Format | Reference operations hex | RunOS hex | Display and 3D mode |
| --- | --- | --- | --- |
| A8R8G8B8 | 98e11f | 58e10f | Neither |
| X8R8G8B8 | 98ec1f | 58ec1f | Both |

Reference explicitly sets SAME_FORMAT_RENDERTARGET on ARGB.
[FORMATOP](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dumddi/ns-d3dumddi-_formatop)
already implies this from OFFSCREEN_RENDERTARGET, present on both.
After expanding implications the XOR is c00000 in both rows:
vertex texture on reference, autogen mipmaps here. Neither identifies
a missing scanout role. Reference also lists R5G6B5 and P8 as display
formats. No observation of either being requested for the failing
32-bit target. Do not advertise those modes or vertex texture support.

GaDdi.cpp:1904-1985 sets the allocation primary flag on a runtime
primary request. RunOS resource.h follows the same condition.
Device-only allocation for an ordinary target was covered by P98.
No basis to promote P116 allocation 316 or change table order.
P117 excludes a fresh legacy open but does not establish 9Ex mode
selection. Further comparison should distinguish a missing primary
request at swap chain construction from a later loss during takeover.

Removed the extracted subset and archive. O above 275 GiB.
No VM run, product change, performance credit or Glass claim. S3 open.

### S3 P119 Vista exclusive back buffer residency

P100 could query only a texture through the application. P116
established allocation lifetime. Check the actual ordinary target
through the WDK [residency callback](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dumddi/nc-d3dumddi-pfnd3dddi_queryresidencycb)
by runtime resource and by its single allocation, after allocation
and on entry to Flush. Temporary UMD instrumentation on the published
host, isolated Vista SP2 x86 Overlay, glass /flip at 800x600 XRGB
60 Hz. No additional ownership request, primary flag or format change.

| Observation | LUID low | After allocation, resource / allocation | Flush, resource / allocation | Result |
| --- | --- | --- | --- | --- |
| Observe ordinary target | 4b915 | 3 / 3 | 3 / 3 | Fault |
| Initialize target through GPU ColorFill | 46fd1 | 1 / 1 | 1 / 1 | Fault |

Both calls to allocate returned a kernel resource. All eight queries
returned S_OK. Status 3 means nonresident and 1 means resident in GPU
memory. In the second session the existing fill path returned S_OK
before the first pair of queries. Both sessions recorded one create
81 then Flush, no primary creation or observed destruction of the
tracked target in between. See vista-sdk-res119j and -res119s.
Early residency is insufficient. Do not retain the speculative fill.
No inference about the contents of the runtime's primary pointer
from the status of an ordinary resource.

Strict scratch UMD compile, link and staging 1.084 and 0.931 s.
Both hosts exited normally via X. Removed the scratch packages, source,
objects and raw frame. O above 275 GiB. No product, installed disk,
test suite, performance or release change. Vista Glass still open.

### S3 P120 Vista pointer plane and fullscreen reset

The P105 reference offers a color pointer. RunOS normally relies on
Windows. Microsoft distinguishes [cursor emulation](https://learn.microsoft.com/en-us/windows/win32/api/d3d9/nf-d3d9-idirect3ddevice9-setcursorproperties)
and [hardware color support](https://learn.microsoft.com/en-us/windows/win32/direct3d9/d3dcursorcaps).
Check whether providing a separate plane suffices for exclusive
creation. No change to swap parameters, formats or residency.

Disposable paired prototype only. Two scratch translation units
replaced the BAR3 control and capture objects in a private host link.
A single-adapter plane accepted staged color pixels, size, signed
position and hide, compositing only into the leased output after
scanout. The matching miniport handled up to 32x32 color pointers
and the UMD reported color cursor support. No guest pixel writes.
No independent proof of shape traffic, cursor fidelity or the final
application CursorCaps field. Do not infer those from a screenshot.

Isolated Vista SP2 x86 Overlay, FC /b matched both SYS and DLL.
See vista-sdk-ptr120h, -ptr120j and -ptr120l. At 800x600 60 Hz
/resetflip reported a windowed 9Ex HAL and device caps success.
Exclusive type and mode entry succeeded. CreateResource 81 at
2127b356 then Flush at 2127f2a2, no primary creation. Application
error before ResetEx returned. This paired implementation did not
repair the transition. Do not ship the prototype or advertise a
hardware pointer in the existing driver.

Host compile and link 9.982 s, KMD 0.574 s, UMD and media 0.942 s.
X exit zero. Removed private executable, link inputs, guest package,
diagnostic code and raw frame. O above 275 GiB. No installed media,
production, test suite, release or performance change. S3 open.
### S3 P121 Vista exclusive surface construction order

Published host, isolated Vista SP2 x86 Overlay, P90 package and
our glass /flip only. Owner accepted the standalone debugging tools
license. Installed Microsoft x86 tools 6.12.2.633 in the guest only.
An initial installer cancellation (1602) and rejected initial-break
processor breakpoints yielded no evidence. Set four execution points
at RunUMD load instead, before device creation, using the matching
Microsoft D3D9 symbols. No system file edits, dumps or driver changes.
Stop at the first fault. See [processor breakpoints](https://learn.microsoft.com/en-us/windows-hardware/drivers/debuggercmds/ba--break-on-access-).

- vista-sdk-dbg121aq and -dbg121as show two CDriverSurface constructor
  entries under CSwapChain::CreateFullscreen, return sites +49a and
  +7fd, separated by IsDX9LBackBufferBehavior (+798). DdCreateSurfaceLH
  occurs once under the second constructor. D3D9SetDisplayModeLH
  follows under CBaseDevice::EnableFullscreen, then the fault.
- vista-sdk-dbg121bd confirms DdCreateSurfaceFilter and CreateSurfaceLH
  once each, both under +7fd. No hit on the observed D3D9
  D3DKMTGetSharedPrimaryHandle or OpenResourceLH symbols. This does
  not exclude inlined paths, other modules or earlier operations.

Two constructor calls do not prove two backing allocations. P101's
single ordinary target is consistent with the second site. No result
of the behavior predicate or role of the first object inferred.
Compare the same sites on a successful Vista path before attributing
the missing primary to the first constructor. X exit zero, read-only
media released, temporary tools, symbols, staging and raw frame
removed. O above 275 GiB. No performance credit, release change
or Vista Glass claim. S3 remains open.

### S3 P122 Vista reference exclusive creation order

Owner approved recurring isolated reference checks. Same read-only
Vista SP2 parent and private disposable VirtualBox 7.0.20 child,
single CPU, 3D VBoxSVGA, Oracle WDDM, no network. Default paravirtual
provider stalled during graphics startup in headless and GUI runs.
Stopped only the stalled child. Review declined a second CPU.
Keeping one CPU and selecting no paravirtual provider reached the
desktop. No conclusion about RunOS scheduling follows.

- Same glass /flip client with only the adapter predicate changed to
  80ee:beef. Without tracing, both Clear/PresentEx pairs and event
  completion passed, final references zero, exit zero. The 76 caps
  words agreed with P105. See vista-oracle122-plain and -driver.
- Same licensed guest tools and matching symbols as P121 on the
  test client only. Both traced runs stalled after takeover and were
  ended in the child. Use only the recorded prefix, never count them
  as successful presentations. See -marks, -first, -second, -bfirst
  and -order. CreateFullscreen+339 called DdCreateSurfaceFilter,
  DdCreateSurfaceLH and CreateSurfaceLH (return site +106) before
  either constructor. The two constructor sites and intervening
  IsDX9LBackBufferBehavior match P121. No observed surface creation
  within either constructor before D3D9SetDisplayModeLH. Neither
  OpenResourceLH nor GetSharedPrimaryHandle appeared in that prefix.
- RunOS P121 lacks this early call. Its first observed creation is
  inside the second constructor (+174 return site), before mode set.
  The difference predates the observed behavior query. The records
  do not establish allocation count, flags or which condition selects
  the early path.
- P117 DirectDraw client here reported hardware 848007c1, emulation
  f4c08241, primary caps 1000c200, fill success and Blt 88760037.
  RunOS reported NOHARDWARE but Blt succeeded. See -dd and -dx2.
  A distinct capability path exists. No interface 7 call was seen
  during P117 exclusive creation, so this alone cannot assign cause.

Normal ACPI shutdown, detached media, unregistered child, removed
difference disk and scratch tree. Parent SHA-256 before and after
654808ddcd4cc30f8ee1fca6ba9e1747f22f077fe5de728575ff18661bb57768
under continuous write exclusion. No shipped code or release change.
Next isolate the prerequisites of early surface creation. Vista
hardware composition remains open.

### S3 P123 Bound the early Vista fullscreen interval

P122 located the missing early surface request. Test whether display
enumeration or conversion checks intervene between CreateFullscreen
entry and the first CDriverSurface constructor. Published RunOS,
isolated Vista SP2 x86 Overlay, glass /flip and the P121 licensed
tools with matching Microsoft symbols. Four groups of four named
execution points on our client, stopping at the first constructor.
Both installed binaries matched the staged 7.14.1.4 package with
FC /B. See vista-sdk-e123s and -e123ac.

| Additional entry points observed | Before CreateFullscreen | Inside interval | Capture suffix |
| --- | --- | --- | --- |
| MirrorDriverExists, IsRemoteDevice | Neither observed | Neither observed | e123y |
| D3DKMTGetDisplayModeList, D3DKMTGetMultisampleMethodList | Repeated mode list only | Neither observed | e123z |
| FindBestRefresh, SetSwapChainDisplayMode | SetSwapChainDisplayMode from Reset+640 | Neither observed | e123aa |
| CanHardwareBlt, CEnum::CheckDeviceFormatConversion | Neither observed | Neither observed | e123an, e123ao |

Each first constructor returned to CreateFullscreen+49a. The last
probe ran after window maximization at 1280x649 XRGB 60 Hz. This
is call ordering only. No conclusion about cached decisions, inlined
checks, other modules or successful display. The P105 multisample
status difference is not evidence of a fresh failed query here.
Earlier Win7 legacy testing obtained P122's DirectDraw hardware
flags but failed exclusive creation. Do not add a second adapter
interface solely on that basis.

Corrected missing host media vendor GUID, replaced the initial
driver-only test disk with a six-file byte-checked diagnostic image
after normal guest exit. Recovered focus from USB setup and fixed
guest command typing before collecting results. Both X exits zero.
Released the temporary optical handle and removed staging, symbols,
tools and raw frame. No production change, timing credit, installed
disk update or release. Vista Glass remains open.

### S3 P124 Vista exclusive allocation multiplicity

Follow P122's early CreateSurfaceLH in the same Vista SP2 x86
reference configuration. Owner authorized recurring disposable
reference checks. One CPU, no network or paravirtual provider.
PnPUtil did not bind the driver automatically. Staged oem6, selected
the matching Oracle WDDM adapter, rebooted and used the same
adapter-only test variation. See vista-oracle124-installed.

- Guest Microsoft tools on glass /flip only. Stop on entry to
  D3D9SetDisplayModeLH. One CreateSurfaceLH, two GDI32
  D3DKMTCreateAllocation calls, two CDriverSurface constructors,
  then mode entry. Both allocations have the same VBoxDispD3D
  caller and CreateSurfaceLH+850, DdCreateSurfaceLH+106,
  DdCreateSurfaceFilter+87 parents. See -mark, -stack and -chain.
  The displayed OpenAdapter+offset is export-relative, not evidence
  that OpenAdapter ran twice. No presentation claim from this stop.
- Same [Oracle 7.0.20 archive](https://download.virtualbox.org/virtualbox/7.0.20/)
  and SHA256 as P115. Read the GPL-3.0-only graphics sources only.
  GaWddm.cpp:501-548 creates individual render targets. GaDdi.cpp:
  1845-1857, 1897-1913 and 1962-2014 allocate nonshared 3D targets
  one surface per callback without a kernel resource handle. Shared
  allocation follows a different branch. Mode setting at 3419-3441
  and present at 585-598 use subresource indices. No code imported.
- The observed pair is consistent with a front and back buffer in
  one early request. This does not directly measure SurfCount or
  Flags. RunOS needs independent same-size primary pages on that
  path. Its rejection of multiple nontexture surfaces cannot cause
  the missing earlier callback because it runs after DDI entry.

Completed the P114 live reference measurement. The x86 client used
the base D3D9 query slots and separate KMT and DDI multisample
arrays (the KMT structure has an additional reserved word). Corrected
a command length issue and a strict type mismatch. /W3 /WX build
0.357 s. See -caps. VBoxDispD3D 80ee:beef, Mesa 21.3.8, OpenAdapter
and CloseAdapter succeeded. Interface version c as on RunOS. Raw
DDraw and mode responses zero, 45 formats. ARGB 98e11f and XRGB
98ec1f match P118. Additional display formats 23 and 41. API vs
DDI intervals 80000001 vs 8000000f, DevCaps 1baef0 vs 1bbef1.
Do not infer the selector from capability differences alone.

Normal ACPI exit. Detached disks, unregistered reference, deleted
only its child. Parent SHA256 unchanged under write exclusion:
654808ddcd4cc30f8ee1fca6ba9e1747f22f077fe5de728575ff18661bb57768.
Removed staging and reference source. No shipped change, timing
credit or Glass claim. S3 open.

### S3 P125 Independent primary pages

A nonshared primary render target can now own same-size pages.
Allocate independently, unwind completed pages on allocation failure,
select by index for mode, target, fill, blit, lock and present, and
retire all handles together. Priority and residency span the group.
Ordinary mip and face indexing stays local to its packed allocation.
No new kernel ABI, mode policy, caps or host execution path.

Both x86 WDK targets built with warnings as errors. Allocation,
mode and runtime passed on both including invalid geometry, partial
failure, second-page selection, invalid index and release. Transfer
and glass clients built. On Vista SP2 Overlay, initial OpenAdapter
80004002 before installing the matching package. After installation
transfer /pair at 664x521 60 Hz acquired exclusive ownership, selected
page zero, filled and presented page one then zero, released ownership,
destroyed the group and recovered a shared desktop primary. Two
presents, status zero. No separate back resource is expected. Local
screens vista-sdk-125q and vista-sdk-e123125r.

Same session stock glass /flip still stopped working. Direct DDI
success proves downstream support only. It cannot select the earlier
runtime path. S3 remains open, no Glass or speed credit. No persistent
guest update. No change to the Win7 release.

### S3 P126 Separate primary allocation from ownership

The paired transfer probe now creates both scanout pages before
requesting exclusive ownership and flushes after acquisition. A denied
owner releases the pair. The standalone scanout probe keeps its
ordinary target and separate post-acquisition allocations. No new
production flags or runtime behavior.

- Strict Vista and Win7 x86 packages built, allocation, mode and
  runtime passed on each. P125 driver, Vista SP2 isolated Overlay.
  Dismissed USB setup and the compatibility assistant. Corrected
  guest command focus. FC /b matched the package UMD. At 1280x649
  on LUID 00000000:0004e2d8 the pair was accepted before ownership.
  Two presents, release, destroy and shared desktop recovery succeeded.
  Same LUID glass /front created the windowed 9Ex HAL, completed an
  event and read 052949 at 192,152 as expected. Exit zero, refs zero.
  See vista-sdk-126m and -126t. This excludes an unconditional
  ownership prerequisite in this KMT path. P124 did not time the
  reference owner call. No inference of stock exclusive success.
- Reviewed the same verified Oracle 7.0.20 source as P115. GaWddm.cpp
  886-902 has zero FlipMsTypes, BltMsTypes and PrivateFormatBitCount
  for both 32-bit entries as here. GaDdi.cpp 4904-4906 leaves async
  lock, unlock and rename unregistered. [Rename](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dumddi/nc-d3dumddi-pfnd3dddi_rename)
  follows asynchronous discard. [GetInfo](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dumddi/nc-d3dumddi-pfnd3dddi_getinfo)
  concerns earlier runtimes. The legacy FLOATTLVERTEX requirement
  in [D3DDeviceDesc V1](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dhal/ns-d3dhal-_d3ddevicedesc_v1)
  does not establish a 9Ex selector. No unsupported caps added.

Host X exit zero. Removed source archive, staging and temporary outputs.
No installed disk update, timing credit or Glass claim. S3 open.

### S3 P127 Locate the first missing fullscreen call

Vista SP2 x86. P125 driver and P126 tests on the RunOS Overlay.
Separate immutable VirtualBox 7.0.20 differencing guest, network off,
same parent and glass /flip with only the reference PCI check changed.
PnP staging alone failed to bind. Selected the listed WDDM device in
Device Manager, rebooted and verified 800x600 XRGB 60 Hz, HAL success,
two PresentEx successes, event completion, zero refs and exit zero
outside the debugger. See vista-oracle127-installed and -flip.

Owner accepted the separate Debugging Tools license. Used the x86
[WDK](https://download.microsoft.com/download/4/a/2/4a25c7d5-efbe-4182-b6a9-ae6850409a78/GRMWDK_EN_7600_1.ISO)
package 6.12.2.633, SHA256
9f181cf77fe113a5186a8789e3256cbc7c369d6c031049100baa3787597eb3ee,
[Microsoft symbols](https://msdl.microsoft.com/download/symbols/d3d9.pdb/F2F2C4AF28264AE38E0F6B59235D37F22/d3d9.pdb)
and [wt](https://learn.microsoft.com/en-us/windows-hardware/drivers/debuggercmds/wt--trace-and-watch-data-)
on our client in temporary guests only. No dumps or system library
changes. Diagnostic stops end before mode activation.

- CreateFullscreen direct calls show HasAlphaChannel (EAX 0) and
  IsLHDriverModel (1) on both. Reference next calls MapMultiSampleType
  then DdCreateSurfaceFilter (0) before allocating the first wrapper.
  RunOS proceeds directly to operator new[] and CDriverSurface.
  Both later show IsDX9LBackBufferBehavior (1). RunOS submits a
  surface request inside the second constructor. See vista-sdk-127y,
  -127ab, -127z and vista-oracle127-calls.
- Reset shows successful SetSwapChainDisplayMode and CreateFullscreen,
  two pixel stride calculations (4), cursor creation and successful
  EnumDisplaySettingsA on both. See vista-sdk-127ap and -127ak,
  vista-oracle127-reset and -reset2. This does not prove activation.
  The missing pair request precedes its DDI. The first visible
  divergence does not prove a multisampling defect or identify the
  cached input controlling the decision.

RunOS exited zero. Reference ACPI shutdown, detached, unregistered,
child deleted. Guard held through parent SHA256 verification matching
P124. Removed temporary discs, MSI, symbols and raw frame. Preserved
diagnostic captures and working notes. No production delta, no timing
or Glass credit. S3 remains open.

### S3 P128 Verify destination blending on both exclusive pages

P114 and P124 differ in Caps3. Of the two extra reference bits,
[0x20](https://learn.microsoft.com/en-us/windows/win32/direct3d9/d3dcaps3)
concerns destination blending on fullscreen FLIP or DISCARD. 0x80
concerns windowed linear presentation. Check actual page behavior
before testing whether the former alone enables exclusive creation.

- Extended transfer /pair only. After setting the mode, fill XRGB
  with zero high byte, bind the actual back page, draw white with
  inverse destination color and zero, check RGB dd9977 at (8,8)
  before the synchronized flip. Draw with destination alpha and its
  inverse on page zero and require white before the immediate flip.
  Read through the selected subresource pitch. Preserve the separate
  /scanout and regular transfer paths. Existing cleanup and error
  propagation cover short circuits. These samples do not establish
  every blend combination or DISCARD.
- Strict Vista and Win7 addon builds, allocation, mode and runtime
  passed. Corrected a host command length failure before compiling
  the changed source. Vista SP2 isolated Overlay with the published
  host and stock P125 driver. FC /B matched the UMD. 800x600, two
  checked draws, two presents, release, destroy and shared desktop
  recovery succeeded. See vista-sdk-128q and -128s.
- Second disposable Vista Overlay. Scratch UMD declaring only that
  additional bit, FC /B matched. The standard /flip still stopped
  working. See vista-sdk-128aa and -128ac. No new exception offset
  or callback trace inferred. Removed the candidate. Both hosts
  exited zero through X. P128 staging removed. No original disk,
  production, release, performance or Glass change. S3 open.

### S3 P129 Delimit Vista capability registration before fullscreen

- Vista SP2 disposable Overlay, published host, stock addon. Strict Vista
  build and allocation, mode and runtime checks passed. Binary comparison
  matched the installed UMD. With licensed x86 Debugging Tools in the
  guest, the interval from UMD load to CreateFullscreen included
  RegisterD3DCaps via GetDX8HALCaps. The ProfileAdapter stop missed,
  so the fallback trace cannot characterize that function. Discard
  early attempts lacking a confirmed end stop. One input sequence
  closed the host normally before its intended log could be read.
- Second Overlay. Inserted a debugger-only stop in the scratch glass
  client immediately before Direct3DCreate9Ex. Confirmed the second
  breakpoint, matching Microsoft symbols and CreateFullscreen entry.
  RegisterD3DCaps fired under GetDX8HALCaps, CEnum and
  Direct3DCreate9Impl. Neither RegisterDDrawCaps nor CanHardwareBlt
  entry fired in that interval. This does not cover inlined decisions
  or operations inside CreateFullscreen. See vista-sdk-129bf6 and -129bg.
- Separate /flip call tree stopped at GetDX8HALCaps. ReadCapsFromCache
  returned 1. D3D8GetMode, UpdateDriverCaps and FetchDirectDrawData
  returned zero, IsD3DHALSupported returned 1 and WriteCapsToCache
  returned 1. IsSupportedOp returned zero without an identified
  operation. See -129bh through -129bn. A cache read did not prevent
  the subsequent refresh. No evidence that stale data or a general
  HAL rejection explains the missing primary. Compare the refreshed
  format operations and presentation contract before drawing a causal
  conclusion. Both hosts exited zero, media released, P129 staging
  removed. No production, release, original disk or performance change.
  Vista Glass remains open.

### S3 P130 Cold capability enumeration and first surface request

Checked the retained P127 reference client against glass.c. Only
the adapter identity predicate differs. Strict Vista addon build
and allocation, mode and runtime checks passed. Diagnostic client
build 3.094 s. P129 tools and matching Microsoft symbols, isolated
Vista SP2 Overlay and published host. FC /B matched the installed
UMD. Processor breakpoints on the client stop at the first wrapper
or DdCreateSurfaceFilter, before activation.

- In the call stacks, IsSupportedOp under FetchDirectDrawData shows
  first argument 4a hex. Under CheckDeviceType and CheckDeviceFormat
  the first argument is 16 hex. Both sets show d hex in the third
  position, consistent with 13 formats. The undecorated symbol gives
  no operation signature. The earlier zero return cannot establish
  that XRGB failed. The first wrapper has CreateFullscreen on its
  stack with 800, 600 and 22. See vista-sdk-130i, -130k, -130m and
  -130n. Do not infer a required depth format from 4a.
- ReadCapsFromCache returned 1. After renaming only the current
  guest user's d3d9caps.dat in the same Overlay it returned 0.
  Both times the first stop was CDriverSurface, with the same
  CreateFullscreen caller and dimensions. On the miss,
  FetchDirectDrawData returned 0, IsD3DHALSupported returned 1,
  RegisterD3DCaps executed and WriteCapsToCache returned 1.
  See -130l, -130p, -130q and -130r. A stale per-user capability
  file is unnecessary to reproduce the missing early pair. Do not
  clear installed caches or change advertised capabilities on this
  evidence. The first directory query expanded wildcard text in
  the host key helper and failed in the guest. Reissued using
  explicit key codes.
- X exit zero, optical handle released and staging removed. No
  production, release, installed disk or performance delta. S3 open.

### S3 P131 Successful Vista capability path

P122 isolation and P130 client stop, matching P127 reference adapter
predicate. Verified read-only Vista SHA256 before and after under
write and deletion exclusion. No NIC, one CPU, no paravirtual provider,
immutable parent and private child. Oracle WDDM 7.0.20.13906, Vista
SP2 x86. Strict scratch client build 3.949 s. See vista-oracle131.

- After binding and restart, untraced 800x600 XRGB FLIP, both
  Clear/PresentEx pairs, event, zero references and exit zero
  (-installed, -flip). Separate diagnostic runs stop before activation.
  With the guest per-user file moved aside, GetDX8HALCaps called
  IsD3DHALSupported and RegisterD3DCaps directly. Neither cache read
  nor UpdateDriverCaps observed there. DdCreateSurfaceFilter preceded
  the first wrapper (-profile and -calls).
- InternalDirectDrawCreate from CEnum requested FetchDirectDrawData.
  All five observed IsSupportedOp returns were zero (-early2).
  Success therefore does not require all those returns to be nonzero.
  The inputs under FetchDirectDrawData include 18, 4a and 4c hex,
  count 2d. The caller frame includes 17 hex in later sequences
  where P130 showed 16 (-ops, -ops2 and -sources2). These values
  coincide with formats in P124, without proving the argument types.
  CEnum shows InternalDirectDrawCreate returning zero before
  GetDX8HALCaps returned 1 (-enum, -enum2 and -enum3). Distinguish
  enumeration from selection of the exclusive pages.
- Normal ACPI shutdown, detached all media, deleted only the child
  and unregistered the guest. Parent still 654808ddcd4cc30f8ee1fca6ba9e1747f22f077fe5de728575ff18661bb57768.
  No release or Glass credit for a reference result.

### S3 Step 132 Vista exclusive surface dependency

- P131 and P124 suggested the missing 0x17 (R5G6B5) display entry.
  P130 client, 3.522 s build. Corrected local header search order
  after an event header collision. Published host, private Vista SP2
  overlays, byte-matched scratch UMD only. Archive vista-sdk-132.
- Adding the 16-bit entry before D16 changed the 32-bit path.
  CreateFullscreen called DdCreateSurfaceFilter at +339 before
  the wrapper at +49a (-g, -j). The format count reached 14 (-k).
  Untraced 800x600 XRGB FLIP cleared and presented twice, event
  completed and references returned to zero (-i). WinSAT DWM
  7.36 FPS, 389.46 MB/s, 13.56 s (-q). DWM active, nonopaque,
  visible, submissions 15115 to 15276 and confirmations 15097 to
  15276 with HAL, thumbnail and blur probes passing (-p).
- Reduced to DISPLAYMODE and OFFSCREENPLAIN alone on a fresh overlay
  (-x, -w). Same FLIP success. WinSAT DWM 7.37 FPS, 390.07 MB/s,
  13.91 s (-y). Submissions 8095 to 8286, confirmations 8032 to
  8286. Thumbnail 0000ff / ff0000 / 0000ff, Glass 6969ff / ff6969 /
  6969ff (-za). Both guests shut down via X, process exit zero.
  This isolates the missing capability for the observed 32-bit path.
  Neither scratch DLL implements the full 16-bit contract. Discarded
  both without deployment. Production requires real scanout and copy.

### S3 RGB565 production path and overlay evidence

Steps 133 and 134 refer to local screenshots (vista-sdk-133 and
vista-sdk-134 prefixes respectively), independent of P identifiers.
RunWDM 7.14.1.5, protocol 1, Board revision 25 and addon ABI 30.
Host scanout supports padded 16-bit rows, origin, flips and gamma.
The miniport enumerates 565 after the 32-bit choices, with matching
stride and residency bounds. The runtime offers display and plain
offscreen only. No new texture, cross-format, shared or 3D capability.
Older interfaces keep the earlier format list. No guest library patch,
theme policy, cached score or artificial capability. The WDK mode test
initially emitted an unresolved memset. Use static DDI test storage.
The local build target name is runos.exe, not runos.

- Vista SP2 x86 (-f through -k). Both binaries matched by fc /b.
  XRGB 800x600 fullscreen HAL, two Clear and PresentEx pairs and event,
  zero references. WinSAT DWM 8.27 FPS, 437.58 MB/s, 13.34 s. Visible
  translucent menu and window. DWM 1 opaque 0 visible 1. Submissions
  8277 to 8508, confirmations 8275 to 8508.
- Win7 SP1 x86 (-x, -zb, -zd, -ze). Initial focus remained outside
  the installer, including a stray browser launch on the isolated
  guest. Confirmed the selected option, restarted in the same overlay,
  compared both files and read runtime version. HAL 664x521 FLIP and
  event passed. Composition recovery passed at 1024x768, DWM 1 opaque 0
  visible 1, submitted 3822 to 3882 and confirmed 3815 to 3881.
- Both returned HAL RGB 220000, 000088, 100040 and 052949, thumbnail
  0000ff / ff0000 / 0000ff and Glass 6969ff / ff6969 / 6969ff.
  Probe and X exited zero. Actual 32-bit composition, not a claim of
  16-bit desktop qualification. Both x86 WDK builds passed allocation,
  mode, runtime and transfer checks including final RGB565 copy,
  0xfc01 fill and mixed-format rejection. No production input changed
  between the overlay runs and adding those fixture assertions.

### S3 joint Windows delivery

- P131 f8ee48277e contains reference step 131 and diagnostic step 132.
  Step 132 is an experiment, not a second Git commit. Shared P132 63ec00aaee applies the two
  WDK mock bindings, generated shader and wire contract checks.
  No generic addon dependency on Board. Negative probes deny another
  Board interface and shader use outside the host GPU owner.
- P133 91f51e186e updates the RunOS implementation, tests and preview.
  First cumulative attempt run-d67cbb18-67f5-4860-9fd8-6e5a30c952e2 used T42 and failed
  repository.component-headers after 146.481 s. The prior release
  changed after T42, so pending-output isolation failed. Reverted
  only the matching generated receivers before correcting the gate.
  Fixed input changes require new qualification.
- Baseline e86a5e39fc. Global checker inputs required all Windows
  builds and units. 22 RunOS integrations only, 147 excluded.
  run-e6a9ab3e-ad71-432e-ac75-ef804491a89b took 82.200 s, including 13.788 s build
  and 0.629 s publication run-cd456bb9-6e28-4c38-88a5-3662540f62f7.
  DOS and qualify failed on reset with execution 5 VP 7 at FFFFFFF0
  before active BAR0. Same signature as T41 and T42. No cause claimed.
  Without the original environment run-ad4b44de-eeb0-48fa-8ac6-b1f59fba1d51 refused
  continuation after 22.820 s. Restored the same baseline variable.
  run-45d4cd0c-90eb-438a-b6fb-b4d765b66565 passed in 119.978 s including 109.266 s
  test phase. No rebuild, timeout or assertion change. DOS 10.705 s,
  qualify 6.111 s. 111 batches, 1305 new checks, 95 retained results,
  90 equivalent checks, 1490 covered. Keep the intermittent reset risk.
- P132 review de584a57, initial quoted message rejected before commit,
  verified push b734ff73. P133 review a9ef2e82, push 06bf8079.
  Published preview 953520 bytes (+109), SHA-256
  24eea6a8ba3a33863f51d96ffea021481bd4bd8065595354ad6252ed1121905f.

### S3 disposition

P133 published RunOS, isolated network and LSI. Owner-approved Direct
updates only after Overlay testing, no backups. Archive vista-sdk-
prefix for steps 135 through 139, including the Win7 screenshots.
Both installed drivers byte-matched the corresponding local package
after installation. Same sources as steps 133 and 134, relinked
after test additions. File versions 7.14.1.5.

| System | RunWDM.sys SHA-256 | RunUMD.dll SHA-256 |
| --- | --- | --- |
| Vista SP2 | 9462fd9e95085f5c0bd5f6324b3809f5cad85c4f94896933002f164fa8aa583f | f8bf12adb80bc69f4011809125aae5d446a0a1c1160af92961d1df1ea09f6de7 |
| Win7 SP1 | c51c2365dba6df470785877ad9646d48139dae228f6a74f7381382d0b7a71082 | d5ca1da4626922174730f9248db0f26805d73487328adae6f45490f80a63f725 |

- Vista 135e/f/h. Normal WinSAT DWM 7.85 FPS, 415.56 MB/s,
  13.61 s. Recovery passed, submitted 8023 to 8259, confirmed
  8021 to 8256. Scratch preparation syntax error left step 136
  in Direct with the installation floppy. Normal shutdown, no credit
  for this start. Required successful preparation and explicit mode
  check before step 137. Cold Overlay without the floppy showed
  driver 7.14.1.5 and translucent menu (137b/c). The independent USB
  serial driver prompt remains.
- Win7 138l/o/p. Normal restart and recovery, submitted 2812 to
  2893 and confirmed 2796 to 2885. Fresh no-floppy Overlay showed
  7.14.1.5 with translucent menu over the console (139a/b).
- Both recoveries reported the same four HAL pixels, thumbnail
  and Glass triplets as the overlay tests, DWM enabled, opaque
  zero and visible one. The counters show activity over the
  sampling interval, not complete drain at its last instant.
  No renderer override. Both cold checks exited normally via X.
  S3 meets the rendering and recovery gate. S4 joins existing
  technical evidence, without additional implementation.

### S4 disposition

Continuation after P133. P1 143a90b75c joins S3 proof. P2 closes
the rendering scope using that same qualification and both installed
guests. No second Large run. Reuse S1 and S2 for shared allocations,
scaled clipping and fences, P85 for earlier review and S3 for the
completed runtime. Both guests actually compose translucent desktop
content on the accelerated path. T44 still owns the broader Glass gate,
including sustained motion, idle submissions, resize tails and loss
under load. Do not infer those metrics from WinSAT or Probe throughput.
Use serviced Vista SP2 for T43, not an RTM result. No product beyond
RunOS received integration credit.

#### Eight review gates

1. Integrated performance. Vista DWM assessment 7.85 FPS on release,
   8.27 on candidate. These single observations do not demonstrate a
   speedup or a desktop refresh rate. New work enables a previously
   failing path. No claim about faster boot, motion or input. Keep
   the low assessment rate and reset failures visible for T44 and T45.
2. Complexity. Recount changed bodies against 6f43cd4ecd including
   additions and removals below. Decisions 1658 to 4102 across the
   affected bodies, not one executable path. Largest test is transfer
   run 130 to 153. Largest production body is strip shader run at 92,
   an instruction dispatch. Largest C production score is fixed_raster
   103 to 80. Added branches cover DDI operations, capability checks,
   formats, clipping, residency and corresponding test assertions.
   Complexity remains concentrated in dispatch and fixture sequences.
   Header audit adds two conjunctions and two file-specific decisions
   overall, with no general permission for addon to include Board.
3. Protocol and scanout remain Board-owned, GPU execution and frame
   conversion Machine-owned. WDDM resource flags belong to the runtime,
   address validation and hardware pitch to the miniport. No new device.
4. Production +2897/-623, tests +4649/-221 under app-runos. RunOS
   tools +86/-9, repository tests +10/-0. Reuse packet copy, two-byte
   fill, stride and page arithmetic. Validate external inputs where
   received. No second renderer or trial capability switch.
5. Dependencies. Addon consumes only the Board transfer contract.
   Generated shader bytes are private to the host. WDK fixtures use
   register substitutes and do not import the host implementation.
6. Matched test ownership. WDK fixtures prove RGB565 pitch, copy,
   fill, bounds, format gates and scanout. Host BAR and Machine
   tests cover flip and gamma. Actual guests verify the distinct
   runtime and compositor contracts. Keep recovery evidence separate.
7. Build and test cost. Use S3 joint delivery for the failed gate,
   correction, publication, interrupted runs and final result.
   No benchmark control or extra warm-up. One integration scope.
8. Compare like obligations. Fresh x86 Vista and Win7 library
   selections remain independent. Both support 32-bit desktop and
   exclusive 9Ex. No claim for unsupported rendering formats or a
   general game compatibility result. No frozen component edits.

#### Delivery hygiene

All guest processes exited. T43 scratch retired (189 entries).
Workspace finish archived 19 receipts and removed 1772 files.
Temporary current empty, build retains .ccache and .ninja only.
Archive 3444692658 bytes including 17 independently hash-verified
non-RunOS candidates held for receiver reconciliation. The shared
checker expanded local publication. No non-RunOS EXE is included
in the Git delivery. Automatic review declined local restoration.
Keep these outputs separate from future work pending disposition.

#### Final changed functions

C and HLSL lexical scores. One plus if, loops, cases, ternary and
short-circuit operators, one per prefixed CHECK, STEP, REQUIRE and
RELEASE, two per CLEAN. Exclude comments and quoted literals.
Owner prefixes omitted. Dash means absent. This final recount uses
the same scanner for both trees. The Shared JS checks add one if
and one conjunction each to verify and check.

| Path | Function before/after |
| --- | --- |
| src/app-runos/addon/wddm/adapter.c | start 18/18, query 10/12, power 9/8, render 11/14, inventory -/2 |
| src/app-runos/addon/wddm/allocation.h | standard 7/7, allocate 8/39 |
| src/app-runos/addon/wddm/contract.h | depth_format -/2, signed_format -/3, encoding -/11, compressed -/1, aligned -/2, units -/1, texture_format -/4, block_bytes -/3, byte_offset -/1, pitch -/1, extent -/2, level_count -/1, level_offset -/1, volume_offset -/1, subresource_offset -/2 |
| src/app-runos/addon/wddm/draw.h | send 10/14, bind_sources 7/14, geometry 17/35, fill 4/4, blt 6/26, present_surface 6/18, target 5/6, clear 6/18, pair -/5, clear_plane -/5, display_surface -/7, upload -/13, tex_blt -/18, vol_blt -/18, blt_flags -/4, download -/7, set_display_mode -/3 |
| src/app-runos/addon/wddm/mode.h | offer 4/4, snapshot 8/9, supported 8/8, source_set 10/10, pinned_source 4/4, update 5/7, enum 12/12, commit 9/8, address 7/11, visibility 5/6, scanline -/9, check_gamma -/8, gamma -/4, row_pixels -/2, program -/4, set_mode -/2, commit_path -/7, scanout_mode -/1, position -/4 |
| src/app-runos/addon/wddm/output.h | position 3/-, scanline 1/- |
| src/app-runos/addon/wddm/present.h | location 10/3, present 22/44, textures 8/9, operation 9/14, source_location 4/18, translate 25/56, relocate -/3, region -/10, stretch -/22, sample_view -/4, draw_locations -/29 |
| src/app-runos/addon/wddm/primitive.h | set_texture 5/6, layout 12/12, combine 7/8, stage 7/8, strip_bytes 8/7, inputs 15/17, color 1/-, pack_strip 21/31, pixel -/1, uses_factor -/5, unpack -/10, pack_blend -/3 |
| src/app-runos/addon/wddm/resource.h | view 2/5, open_resource 5/9, create_buffer 11/11, create_resource 15/42, destroy_resource 10/11, lock 26/41, unlock 4/5, page -/4, subresource -/2, levels -/30, surface_supported -/65, handles -/2, release_pages -/2, allocate_pages -/8, generate_mips -/3, priority -/3, residency -/8, region_valid -/9, box_valid -/8 |
| src/app-runos/addon/wddm/runtime.c | hardware 2/13, caps 7/26, device 4/7, OpenAdapter 5/6, srgb_read -/2 |
| src/app-runos/addon/wddm/shader.h | declaration 10/14, decode 23/28, program 5/9, vertex 1/1, pixel 1/-, vs11_length -/12, tex11 -/3, color11 -/11, ps11 -/16 |
| src/app-runos/addon/wddm/state.h | fixed_raster 103/80, render_state 19/50, viewport 3/7, depth 2/3, fixed_stage 32/26, sampler 24/40, stencil_face -/6, blend -/16 |
| src/app-runos/board/control.c | display_retrace 4/-, control_read 12/17, control_write 17/24, present 11/14, textures 6/4, render_packet 22/30, transfer_pixels 21/27, display_gamma -/2, gamma -/4, sample_area -/13, face_valid -/8, depth -/16, stretch_region -/7 |
| src/app-runos/board/display.c | scanout_write 10/10, display_raster 4/4, display_retrace -/5 |
| src/app-runos/board/transfer_interface.h | block_format -/2, sample_bytes -/5, sample_format -/2, sample_cube -/2, sample_levels -/1, sample_depth -/1, level_rows -/2, level_pitch -/1, level_count -/2, volume_bytes -/5, chain_bytes -/1, texture_bytes -/17, stencil_writes -/2 |
| src/app-runos/machine/console.c | capture 28/28 |
| src/app-runos/machine/driver.c | on_deadline 1/-, wake_destroy 4/5, wake_create 5/6, drain_deadline 1/-, wait_halted 3/5, run 45/49, yield_slice -/1, drain_wait -/1 |
| src/app-runos/machine/gpu.c | release_target 4/5, release_input 2/3, gpu_destroy 10/15, gpu_create 2/4, gpu_target 6/7, compile 4/-, blend 9/10, raster 7/7, texture 2/6, sampler 11/23, strip_bind 29/35, stretch_program 1/6, stretch_input 5/-, inputs 6/11, stretch 9/24, gpu_submit 8/11, gpu_collect 6/9, gpu_service 9/10, release_depth -/5, depth_target -/8, stencil_face -/1, depth_bind -/7, blend_field -/4, factor -/5, factors -/3, rgba -/1, extended -/1, texture_levels -/2, texture_view -/13, same_source -/6, upload -/11, image_program -/6, collect_rows -/2 |
| src/app-runos/machine/scanout.c | same_row 6/9, scanout 15/17, gamma_color -/2 |
| src/app-runos/machine/stretch.hlsl | vs -/1, ps -/1, psLinear -/1 |
| src/app-runos/machine/strip.hlsl | fetch -/1, readArg -/2, run -/92, vs -/1, shade -/2, ps -/1, psImage -/2, psDepth -/1 |
| test/app-runos/addon/wddm/allocation.c | check_present 16/16, check_render 32/36, check_textures 12/19, entry 21/70, scaled_present -/26, check_depth -/22, check_luma -/28 |
| test/app-runos/addon/wddm/glass.c | sample 7/8, glass 8/10, draw 8/3, render 20/32, check_adapter 4/8, reset 9/10, hardware 14/26, desktop 8/8, enumerate 2/5, start 13/28, midpoint -/4, linear -/13, convert -/17, paint -/2, preview -/6, strip -/4, pixel -/4, readback -/1, bias -/8, stencil -/20, blocks -/10, texels -/8, sample_texture -/16, formats -/13, solid -/3, mip -/17, sample_xyz -/3, cube -/6, volume -/6, output -/14, factor -/7, depth_planes -/10, color_stages -/9, matches_adapter -/4, fence -/9, front -/8, visible -/8, flip_chain -/12, exercise -/24, fullscreen -/8, composition -/5, changed -/2, transition -/9, recover -/7, identity -/4, ramp -/6, gamma -/13, runtime_caps -/3, dxgi_frame -/3, dxgi_confirm -/8, dxgi_pages -/5, dxgi_mode -/3, dxgi -/6, swap_chain -/5, level9 -/6, select_probe -/3, active -/5, handoff -/11, window -/2 |
| test/app-runos/addon/wddm/mode.c | check_monitor 5/7, run 21/44, scanline -/12, acquire_path -/3, release_path -/2, topology -/1, gamma -/19, rgb565 -/17 |
| test/app-runos/addon/wddm/runtime.c | query 3/3, submit 19/48, release_view 8/13, allocate 6/24, lock 14/24, unlock 3/3, dynamic 13/14, pending_event 8/-, shared_view 12/17, solid 31/31, invalid_semantics 11/11, streams 29/32, fixed_stage 14/14, sparse 30/53, implicit 26/26, triangles 26/28, shader_caps 16/27, adapter_formats 38/59, sampler_defaults 6/6, render_defaults 7/10, run 26/24, present -/9, display_mode -/4, priority -/6, residency -/9, primary -/42, upload -/27, rgb565 -/25, ps11 -/5, vs11 -/5, event_completion -/14, shared_retry -/9, pairs -/16, depth -/30, stencil -/35, packed -/9, chain -/20, block_lock -/7, sample -/29, mips -/33, cube -/20, volume -/20, autogen -/23, blend -/27, compatibility -/36 |
| test/app-runos/addon/wddm/shared_process.h | shared_pixel -/5, wait_peer -/9, child -/2, peer -/3, shared_open -/6, exchange -/15 |
| test/app-runos/addon/wddm/shared_view.h | allocate_shared 5/8, lock_shared 3/4, share 20/22 |
| test/app-runos/addon/wddm/transfer.c | allocate 3/3, deallocate 2/2, map 5/2, display 3/3, run 130/153, report_mode -/1, list_modes -/9, primary -/17, share_allocation -/4, select -/1, failed -/1, flip -/6, blend_page -/29, page -/5, output_page -/5, scanout -/12, owner -/16, desktop_flip -/8 |
| test/app-runos/integration/machine/bar.c | app_runos_test_integration_machine_solid_draw 16/25, app_runos_test_integration_machine_gpu 17/29, app_runos_test_integration_machine_clipped_stretch -/8, app_runos_test_integration_machine_gamma -/4, app_runos_test_integration_machine_rgb565 -/5 |
| test/app-runos/machine/draw.c | verify_row 4/4, formats 1/1, packed_colors 6/6, sparse_rows 7/7, main 1/1, gamma -/1 |
| test/app-runos/machine/gpu.c | gpu_reject 3/5, gpu_samplers 3/3, gpu 21/24, gpu_depth -/13, gpu_clipped_stretch -/6, gpu_linear -/10, gpu_bias -/1, gpu_stencil -/11, gpu_sample -/1, gpu_luma -/1, gpu_blocks -/1, gpu_mips -/5, gpu_cube -/4, gpu_volume -/2, gpu_signed -/1, gpu_srgb -/9, gpu_srgb_write -/1, gpu_autogen -/1, gpu_blend -/1, gpu_refresh -/3, gpu_image -/2 |
| test/app-runos/machine/scanout.c | capture 3/3 |
| tools/runos/shaders.c | emit -/3, compile -/4, wmain -/7 |
