# PC Board

Archived T4 proposal under the [common contracts](../proposals/shared-reuse.md).

**Entry** — Frozen hardware profile and qualified lifecycle.

## Proposed stages

Compose existing chip owners through public Board and Machine routes. Verify
PIC cascade, PIT edges, RTC reporting, ISA DMA arbitration, 8042, A20 and PS/2
delivery with synthetic probes.

Compare traces with the frozen table across resets. Require ordered memory
effects and interrupts. Leave the FDC and optical drive absent.

## Work within the active stage

Group PIC, PIT and RTC probes separately from DMA, A20 and keyboard probes. One Board owner integrates the routes and verifies ordering.

**Exit** — Repeatable interrupt, DMA, timer and keyboard traces across reset, with wake and drift measurements.
