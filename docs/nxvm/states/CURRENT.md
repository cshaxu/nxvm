# M5 T594 - Shared x86 execution architecture and latency

S65 closed. S66 active under the [proposal](../proposals/m5-x86-execution-latency.md).

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S66, one coordinator and executor session. |
| Admission And Approval | Owner standing approval to continue PC110 optimization and accept bounded S work after d98ad595c. No exceptions. |
| Objective | Attribute worker cost and elapsed time separately through the pen prompt and select a safe shared optimization direction. |
| Non-goals | No product or host configuration changes, release changes, PGO changes or guest shortcuts. |
| Reference Baseline | S65 published x64 MyPC110 and S64 observer. |
| Candidate Proposal | Compare thread CPU under default scheduling and child-only mask 4. Inspect the shared refresh and dispatch owners. |
| Files And ABI Surface | NXVM records and temporary observations only. No production or public changes. |
| Applicable Rules | Guide, execution, contributing, queue, roadmap, documentation, architecture, coding, layout and source policy. |
| Verification | Check image and input hashes, native DOS and pen markers, process and thread times, lifecycle, documentation, LF, diff and push. |
| Expected Markers | Pen CRC 68a22286 at 640x475, clean exit, unchanged originals. |
| Asset Needs | Private copies of S65 inputs only. |
| Reporting Requirements | Attribute CPU shares separately from wall time, disclose sampling limits and inspect duplicate work. |
| Stop Conditions | Own build/t594-s66, 256 MiB, 180 seconds to prompt per launch, 265 seconds per child. Stop on mismatch or failure. |
| Exit Criteria | Reviewed measurements, concrete next decision, archived evidence, scratch cleanup, scoped push. |
| Original Owner Request | Improve x86 performance and PC110 boot through direct data flow and eliminating redundant work. |
| Similar-Issue Sweep | Compare before and after DOS, process versus active thread cost, CPU and Machine ownership. |
