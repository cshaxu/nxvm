# M5 T594 S169 mapping withdrawal and mobile bring-up

Continuation of the [shared routing work](t594-s169-ports.md).
S169 remains active. See the [receipts](t594-s169-mappings.json).
The [six hardware endpoints](../../proposals/m5-x86-execution-latency.md#six-pc-whp-delivery)
are still required.

## Production boundary

A20 reassertion can put device pages under an address that used to map
RAM directly. Replacing RAM with a different writable page cannot restore
a device callback. The existing executor mapping call now accepts a
page-aligned region with no backing and no write permission to withdraw
a live mapping. The initial plan still rejects unbacked entries. A
writable region with no backing is always invalid. Validate the actual
region, without constructing a synthetic one-entry execution plan.

WHP calls [WHvUnmapGpaRange](https://learn.microsoft.com/en-us/virtualization/api/hypervisor-platform/funcs/whvunmapgparange)
at the existing quiescent mapping boundary. Subsequent accesses exit
through the same device handler. The change adds one pure region
validator and no additional owner, mapping table or execution path.
Argument rejection leaves the executor usable. A failed native map
change still requires recovery before another run.

The native test executes the same read/increment/write against direct
RAM and then a device. The first run changes byte 17 to 18 with zero
device accesses. A malformed update is rejected. After withdrawal, the
second run reads and writes through two device exits. The deliberate
failure on the third device access still leaves the old RAM at 18.

## Diagnostic observations

All bring-up experiments below use transient adapters, not shipped
machine implementations. The PC110 trials exercise the existing board,
read-only firmware and disposable storage overlays. No guest ROM patches
or forced ready values. The exit counts identify particular runs, not
guest instructions, simulated hardware times or performance results.

- MyOB300 used the actual executor withdrawal for the upper RAM window
  on A20 reassertion. It reached POST 1Ah, read port 64h at F000:B969
  and exhausted the 1,800-kick budget after 1,111,902 exits. The firmware
  polls keyboard output readiness there. The Windows desktop was not verified.
- MyPC110 required system management entry. A private feasibility probe
  mapped the board's management storage, packed the register image using
  the existing 486 layout, entered at SMBASE + 8000h and handled a trapped
  invalid opcode only for the RSM instruction in the active aperture.
  The 20 MiB trial recorded five returns from 3800:5BC8 to F000:DD11,
  matching the [software observation](t580-s53-power-receiver.md).
  That particular run advanced past a protected-mode fault seen with
  partial RAM. A later run saw the fault again. RAM coverage alone does
  not explain it. This is not a reusable SMM implementation. The image
  and restart semantics, exception delivery and ownership still require
  a common design before production use.

## PC110 timer boundary

The immutable firmware and trace 31 explain why a later wait can
conceal an earlier failure. The first POST 4Ah observed the timer and
continued. The BIOS cleared port 61h bits 0 and 1, wrote B0h to PIT
control, reached 4Bh, then 4Ch. It re-entered 4Ah without programming
a new channel 2 count. This is consistent with the [earlier stopped
timer experiment](t582-s26-pc110-emu-measurement.md).

At F000:6972 the firmware selects 320 iterations. The routine at EA86h
counts changes of port 61h bit 4. At 6983h and 6989h it bounds the PIT
counter difference to 1614h through 1868h (5,652 through 6,248).
The selected board models a toggle every 498 ticks at 33 MHz, about
15.09 microseconds. A host interval covering multiple transitions cannot
preserve every observable edge. Do not patch the ROM or force a bit.
The diagnostic also stopped resuming masked HLT as though a maskable
interrupt could wake it. No assertion of one unique cause for every run.

An uncapped repeat also passed 4Ch once. A further experiment bounded
the host contribution per run to ten microseconds and folded upper
memory with A20. It reached 4Eh, 66h and later 71h, then ended at
2,600,000 exits. It did not reach the digitizer. These trials differ
in both timeline and mappings. The cap is not a hardware constant or
a production clock policy. The next implementation must distinguish
time in the VP from host servicing cost and respect the board's deadlines.

## IBM firmware trials

For My5160 the timer check after the OUT at F000:E36F polls a flag in
RAM for just 22 iterations. There is no mandatory I/O exit in that
interval. The first two trials halted with interrupts disabled. In
trial 37 an experimental 50 microsecond charge per transfer allowed
vector 08h at E371. The controller reset writes 08h and 0Ch at port
3F2h were followed by vector 0Eh, but no command write at 3F5h.
The guest stopped at 256 KB OK and error 601.

My5170 reached POST 3Fh and 512 KB OK, then 301, 601 and 162 in
trial 37. This guest did send recalibrate and sense-interrupt commands
and read status 20h and cylinder 0. The same displayed diskette
error does not establish the same cause. Neither guest entered Setup.
The DeskPro trial 35 stopped in the diagnostic cancellation path.
The next harness serialized cancellation against processor replacement.
These are negative results, not speed comparisons. No fixed cost per
exit or BIOS-specific address test was added to production.

## Verification and review

The native x64 case used the hypervisor. The aggregate suites ran
725 x64 units, 49 x64 integrations and 724 x86 units without skips.
The standalone Base and selected Soft cases passed 7 each on both
architectures. These overlap the aggregate coverage. No x86 performance
or integration run. Checked all sixteen published software images
against the publisher hashes and PE architecture, all non-EXE asset
hashes and the DOS floppy digest. No WHP App was released here.
The production delta includes manifests. The additional unmap branch
replaces no other device path. Plan and update share the arithmetic
checks, with no new persistent state or retry.

- Shared production, 5 paths, +25 / -11, net +14.
- Shared tests, 4 paths, +19 / -3, net +16.
