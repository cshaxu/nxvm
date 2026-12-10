# M5 T594 - Shared x86 execution architecture and latency

No active S packet. S13 is closed after coordinator review under the owner's
2026-12-10 automatic optimization acceptance authorization. T594 remains open.
[Proposal](../proposals/m5-x86-execution-latency.md) ·
[Task history](../history/M5-T594-x86-execution-latency.md)

| Progress | Retained baseline and remaining work |
| --- | --- |
| S13 RTC alarm search | Release 6ee8347e5, Shared dd10ef8e2; sixteen published EXEs, 716 unit and 48 integration passes per width. Existing valid-alarm and malformed-time semantics preserved. |
| Performance | Immediate x64 Windows desktop interval CPU cost falls 13.6%; no overall boot speedup claimed. First DIR remains above one second. Physical mouse/RDP latency and x86 Windows timing remain unmeasured. |
| Next receiver | Investigate generic protected-mode and desktop execution cost against the S13 release; preserve fixed guest work, states and ticks before selecting changes. |

[RTC evidence](../etc/evidence/t594-s13-rtc-alarm-search.md) ·
[Release receipt](../etc/evidence/t594-s13-rtc-release.json)
