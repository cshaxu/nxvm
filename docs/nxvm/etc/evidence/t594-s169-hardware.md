# M5 T594 S169 hardware device exits

S169 remains open. P2 through P6 qualify the native executor and refresh
the software release. No WHP App is shipped in this batch.
See [qualification receipts](t594-s169-hardware.json) and the
[delivery contract](../../proposals/m5-x86-execution-latency.md#six-pc-whp-delivery).

## Boundary review

Relative to eac6113fc, Base gains the memory transfer, pending/vector
pair, mapping replacement and two exit reasons. The pair must be present
or absent together. Device state stays with the caller. The owner may
replace aligned mappings between runs and must retain borrowed backing
until teardown succeeds. See Microsoft's
[WHvMapGpaRange contract](https://learn.microsoft.com/en-us/virtualization/api/hypervisor-platform/funcs/whvmapgparange).
No platform type crosses Base. Neither Base nor WHP links Soft.

The WHP executor uses one native instruction completion service for port
and trapped memory operations. This removes the separate scalar accumulator
and IP update path. A native REP OUTSB invoked a second transfer before
the first implementation completed the first one. Complete accepted
operands in order, including the last accepted prefix on error. Preserve
the device's error and forbid re-entry until reset. Re-evaluate pending
interrupts before entry, requesting a window on masked or shadowed
delivery. Only acknowledge an injectable interrupt with a free pending
slot. No synthetic retirement count or concurrent device owner.

Real x64 tests exercise the transfer sequence and second-operand failure,
page replacement including an A20 alias, memory access, interrupt shadow,
halt, interrupt delivery, IRET, cancellation and reset. A cancellation
check does not establish a deadline bound. The two implementation units
and manifests plus the integration test change by +372/-56 overall
(net +316, including headers and build registration). GCC optimized CFG
comparison across plan and executor changed from 10 functions / 60 total
to 18 / 98. Port dispatch fell from 8 to 4. Run grew from 8 to 10 and
plan validation from 12 to 13. Return tokens rose from 39 to 61. This
batch consolidates execution paths but adds capabilities and branches.
It does not establish a net complexity or latency reduction.

## Temporary hardware composition

An isolated x64 probe linked the generated default firmware, device
implementation, selected machine bus and scheduler functions and the real
WHP executor. It omitted processor-specific paths and the Soft machine,
CPU and FPU archives. The Ninja link command printed for discovery listed
those archives before filtering. Symbol inspection of the resulting
executable confirmed WHvRunVirtualProcessor and no software CPU/FPU
symbols. The MS-DOS overlay reached A:\> with 46,592 exits including
24 interrupt windows and 415 cancellation exits. Memory and ROM were
page-aligned for this experiment. The low 640 KiB alias and artificial
exit costs were sufficient for this path only. This was neither a
released Machine implementation nor a timing comparison.

Additional firmware probes used copied mappings and disposable media
overlays. The numbers below are diagnostic variables only.

- My5160 displayed 101 and 601. At 50 and 80 microseconds charged per
  ordinary exit, 101 disappeared but 601 and the F1 prompt remained.
  A separate 15 s test driving device ticks from host elapsed time
  including VM exit overhead showed 101 and a halt.
- My5170 reached POST 2A after processor reset. At 50 microseconds it
  reached 2B and 2C before repeated 107. At 80 microseconds it exhausted
  the probe budget at 11. A host elapsed test reached 11 and halted.
  IBM Personal Computer AT Technical Reference (March 1986), BIOS
  listing lines 1913–1955, polls port 61h bit 4 across 256 refresh
  cycles and checks CX against both bounds. The error path includes
  HLT. The checkpoint is consistent with that path. The experiment
  did not sample CX at the comparison.
  IBM Personal Computer AT Technical Reference,
  March 1986, BIOS listing (PDF pages 284–285), tests channel zero
  with different counts and bounded CPU loops. A compute-only interval
  need not produce any port exit. Neither a fixed exit cost nor the
  independent 10 ms diagnostic kick proves correct interrupt timing.
- MyDeskPro386 exited on a write at F0A10 during the protected-mode
  transfer at F000:8A32. The address equals GDTR base F09F3 + 18h + 5,
  the access byte of the selected descriptor. The native instruction
  byte count was zero. A disposable mapping experiment allowing access
  bit changes passed this point and reached reset and an unconnected
  NMI path. The original ROM was unchanged. Writable ROM and BIOS
  patches are excluded from the production solution.
- No MyOB300 or MyPC110 hardware boot result in this batch.

## Remaining work

Share actual device routes and the single deadline timeline. Connect
DMA, aliases, ROM semantics, reset, NMI, hardware cancellation and
elapsed budgets without claiming software retirement accuracy. Continue
the six hardware deliveries and serial x64 standard-speed comparisons
after those prerequisites. All sixteen refreshed artifacts are software
builds. The machine-readable record lists build commands, elapsed times,
JUnit counts, checksums and probe digests. Non-EXE assets matched the
pre-publication inventory. No x86 performance or integration run.

## Batch receipts

Shared 76dc908ef, NXVM a4f24f9d9, MyNES a99f89dab, MyRaidenII ee73038b5.
The focused pass ran seven tests. Cached PGO production qualification
passed 724 x64 unit, 49 x64 integration and 723 x86 unit cases without
skips. The executor test also appears in the integration suite. The
sixteen deployed PE files matched their build hashes, names and widths.
