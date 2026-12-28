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
