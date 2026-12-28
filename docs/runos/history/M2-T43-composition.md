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
