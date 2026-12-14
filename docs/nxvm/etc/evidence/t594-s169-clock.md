# T594 S169 P52 through P56 - one service clock conversion

[Previous service evidence](t594-s169-service.md) and [current receipts](t594-s169-clock.json).

## Scope and review

The previous host counter to 100 ns to guest tick pipeline maintained two
remainders. The plan now requires a positive nominal rate. WHP converts
counter deltas directly to Machine ticks using the existing rational
domain. The Machine alone decides when to advance devices. A zero
interval cannot be submitted to the positive-only scheduler. The preview
skips that submission and returns a halt to the existing waiting path.
No host pause is billed and no nominal rate qualifies physical timing.

The Base clock classifies a settled deadline without re-querying devices.
Soft still samples FPU, WAIT, refresh and attachment deadlines in order.
The native executor completes an exit before publishing the result.
Failed admission does not publish a partial result. The existing masked
halt and IRQ/NMI checks now also exercise an unmasked halted VP with a
non-CPU write to shared backing. Re-entry with no interrupt consumes
zero ticks. After IRQ the guest sees the byte and resumes at the next
instruction. This proves visibility, not a full DMA arbitration test.

Reviewed against 3484bbc33. Source trees including manifests and README
changed +94 / -71, net +23. Test trees including manifests changed
+44 / -16, net +28. GCC CFG for plan, executor, scheduler and clock shows
executor run 17 to 13, total 344 to 348 across 50 to 52 functions, source
returns 135 to 137. Exit classification and clock observation are now
separate responsibilities. No aggregate complexity or throughput gain
is claimed.

## Verification and limitations

The cached PGO paths retained their existing instruction and memory
counters. Neither profiled source changed. Base passed 9 cases per width,
Soft Machine 53 per width, native WHP 1 on x64. The full software graphs
passed 726 x64 and 725 x86 unit cases plus 49 x64 integration cases.
No x86 integration or x86 performance run. Commands, exit status, log
hashes and JUnit hashes appear in the receipts.

The x64 standard-speed MyOB300 private-desktop probe used the same
staged inputs as probe 89. Probe 90 reached the Main group at 40.041 s
with the expected region CRC. Its 224 differing pixels were confined
to row zero, x 416 to 639. The cause remains unproven. Probe 91, the
stripped deployed build, reached it at 34.630 s and matched the complete
640 by 480 reference PNG pixels. Both paused, resumed and exited with
unchanged staged media. These individual observations do not replace
the matched non-PGO and release performance comparisons.

The cached publication ran `cmake -DPRODUCT=all -P cmake/BuildProducts.cmake`
for the software pairs and `cmake/PublishProduct.cmake` separately for
the inspected x64 WHP preview. All 17 deployed hashes were checked.
The [required set](../../../rules/EXECUTION.md#required-release-variants)
remains incomplete. Six WHP files are absent. MyOB300 still uses temporary
Machine assembly and lacks debugger, power hotkey and regular product
build wiring. Its artifact does not qualify a production hardware row.
The task and S remain open for the shared implementation and comparisons.
