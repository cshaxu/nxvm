# Unplanned debt

- Quantify clock drift, late wakeups, timer callback cost and PIO exit counts
  before considering batching. Check against the [performance plan](../design/PERFORMANCE.md).
- Determine firmware redistribution terms and which video ROM can be paired
  with the selected VGA model. Capture exact input hashes before qualification.
- Resolve legacy CPU identification and memory reporting limits. Validate
  later ACPI, APIC and x64 requirements with actual media.
- Evaluate host projection capacity, long names, consistent reads, deletion
  and crash recovery. Keep raw host volumes outside the guest write path.
- Consider persistent differencing disks only after fixed-image interoperability.
