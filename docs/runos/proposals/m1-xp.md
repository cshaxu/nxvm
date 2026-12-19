# Windows XP on one VHD

Require all [pre-XP deliveries](m1-pre-xp.md) before staging. Recheck
the T19 inventory against actual media at admission.

1. Inventory authorized local media, record digest, edition, service pack
   and architecture. Verify boot and source volumes, available space and
   retention across restarts. Do not change existing accepted disks.
2. Stage Setup on disposable media and run it entirely in the guest.
   Verify text setup, partition choice and first boot. Preserve source.
3. Complete graphical Setup and the first desktop. Confirm processor,
   HAL, AML, PCI, APIC, SCI, display driver and actual IDE mode.
4. Exercise desktop applications, input, display, storage, shutdown,
   restart and independent cold persistence. Explicitly check LBA48
   addressing beyond the boundary and DMA separately. Review all seven
   gates and hand matched measurements to Windows performance.

Apply [Setup](shared-reuse.md#windows-setup), the [M1 roadmap](../design/ROADMAP.md)
and [source policy](../etc/operations/policy/source-policy.md). Only
owner media and explicit edition-specific license decisions. Save new
screens without secrets. Use a disposable writable session or one
continuous Overlay where persistence permits. No live host disk or
host Setup. Retain original failure evidence and the legacy checks.
No success inferred from firmware probes, simulated drivers or SP2.
