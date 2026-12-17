# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M0 T3 S2. |
| Admission And Approval | Approved M0 hardware profile after bf9afcbfd. |
| Objective | Verify profile v1 against public AT wiring and firmware discovery. |
| Non-goals | No device registration, ROM import, configuration parser or disk. |
| Reference Baseline | bf9afcbfd. T baseline ced2caa46. |
| Candidate Proposal | [Profile](../proposals/m0-hardware-profile.md). |
| Files And ABI Surface | App test/board, test build and RunOS docs only. Main integrates A and B findings from S1. Independent read-only review before acceptance. No ABI change. |
| Applicable Rules | Guide, shared execution, architecture, coding, documentation, source policy and contributing. |
| Verification | Large scoped x64 Release including conflict and alias tests. T closure seven gates and check duration. Verify preview hash. |
| Expected Markers | No collisions with reserved ranges. FDC and ATA absent. |
| Asset Needs | Main owns build/.ninja/runos. Serial tests, 60 s cases, 5 min idle, 20 min total. |
| Reporting Requirements | Report assumptions, measurements, limits and delivery. |
| Stop Conditions | Overlap, incorrect alias or device, unverified discovery assumption presented as fact. |
| Exit Criteria | Versioned layout, T audit, verify preview and archive. |
| Original Owner Request | Use no arguments or paths, publish each implementation round. |
| Similar-Issue Sweep | Check sparse AT ports, IRQ and DMA exclusions, ROM holes. |
