# M2 T45 Single-VP execution, clocks and scheduling

## S1 measurement ledger

Use the [proposal](../proposals/m2-single-vp-performance.md) and
[T44 release](M2-T44-glass.md#s29-disposition). Keep release ROI
sampling separate from instrumented issue and scan intervals.
All rows open at admission. Require a measurement or justified
exclusion before closing each applicable guest and transition.

| Stage | Guests and transition | Evidence and owner |
| --- | --- | --- |
| 1 Time | Win7 SP1 and Vista SP2 motion to visible change | S28 P71 and S29. RunOS correlate waits and motion |
| 2 Exits | All four, active work to re-entry | WHP and Machine measure per operation |
| 3 Continuation | All four, PIO and MMIO to resume | WHP compare useful steps and native cost |
| 4 Clocks | All four, boot, busy, idle, pause and resume | Board and WHP reconcile drift and deadlines |
| 5 IRQ | PIC and APIC guests, pending to service and reset | Board and Machine trace masking and delivery |
| 6 Halt | All four, quiet desktop to control input | Machine and devices attribute wakes and CPU |
| 7 Stalls | Vista SP2 overlap, resize and background activity | RunOS identify long gaps including S29 300.792 ms |
| 8 Qualification | Win2000, XP, Vista SP2, Win7 SP1 cold start through shutdown | Product acceptance and T46 handoff |
