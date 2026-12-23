# M5 T611 hardware isolation

### M5 T611 S1 hardware dependency isolation

Identifier Mode: New. Owner approved after T610 closed at 888525c3db.
Follow the [proposal](../proposals/m5-hardware-dependency-isolation.md),
NXVM guide, architecture, coding, source policy and shared documentation
and execution rules. One joint delivery covers XT ownership, disk protocols,
display and floppy review, then the consumer matrix. P1 admission, Shared
implementation and tests, product bindings and publication by owner,
then NXVM evidence and closure. No Machine ABI or frozen tree change.

Both Board variants currently link XT keyboard and PPI even for RunOS.
My5160 selects XT and Xebec, My5170 WD1003 and RunOS 8042 and ATA.
Check headers, objects, symbols, impact selection, actual Windows actions,
historical device behavior and overlay boots. Require full Windows Large,
17 products and preview, seven quality gates, cleanup and remote checks.
Stop on unintended consumers, missed dependencies, timing or test loss.
