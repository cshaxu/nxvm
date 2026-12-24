# M2 T35 Host optical throughput

### M2 T35 S1 Device ceiling and attribution

| Field | Required record |
| --- | --- |
| Identifier Mode | New after T34 at 7f6ecdd78b. |
| Admission And Approval | Owner ordered optical throughput before Vista installation. Joint delivery after implementation. |
| Objective | Measure host device reads and locate avoidable work in guest I/O. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](../proposals/m2-optical-throughput.md). |
| Files And ABI Surface | RunOS Storage, Board and tests, shared x86-nxvm optical transports and tests only as needed. No frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Host device timing, real NT5 and NT6 media, one Windows Large by impact with only RunOS integrations. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Attribute the dominant cost and select S2 work. |
| Original Owner Request | Optimize only Windows optical device access. |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |
