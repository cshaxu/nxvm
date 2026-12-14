# M5 T594 S169 P30 through P34 - Hardware pages and halt reporting

## Scope

Baseline 91263eb09. [Receipts](t594-s169-pages.json) contain the exact source
commit, log hashes, standalone and aggregate results, artifact identities and
experimental hashes. The sixteen software releases do not contain WHP.
The six accelerated products and paired performance series remain open.

## Ownership and regression cases

Base applies the existing raw window, alias, decode and page classifier
before offering a frozen page. ROM is read-only. Observed RAM writes stay
on the dispatch path. No overlapping bypass, guessed read/write response
or per-App page whitelist is used. Recompute affected routes between VP
runs, including A20 changes. The CPU owner needs to withdraw prior loans
before changing their lifetime.

A real My5170 VP with read-only parity RAM reached an SIDT store that the
native instruction completion helper rejected. Plain writable RAM would
silently stale the parity store. Base only offers a writable parity page for
a full, directly decoded, observer-free page with matching parity. WHP
accepts one fixed contiguous parity bank. It rejects changes to that bank
and rejects a disjoint bank. It does not assume holes are clean. Before
device callbacks and successful exit delivery, it queries changes in at
most 256-page chunks and refreshes only dirty pages through Base. The
ordinary physical writer uses the same parity calculation. A failed
query aborts that run. Do not continue on a failed VP or reuse its
unchecked memory. Fault injection into borrowed memory during a run is
outside this contract.

The [WHP bitmap API](https://learn.microsoft.com/en-us/virtualization/api/hypervisor-platform/funcs/whvquerygparangedirtybitmap)
was tested on this host. A query over two pages separated by a hole
returned 80370305. A query of the written page alone returned bit 0,
then a clear bitmap with no further write. After unmapping the page,
the query failed with 80370305. The existing native test now exercises
the actual page classifier, mapped and trapped accesses, read-only ROM,
A20 aliases, IF-clear versus interruptible HLT, and a two-page parity
bank. It verifies a hardware store on page two, rejection of remapping,
and detection of a corrupted byte after withdrawal. The controller must
keep IF-clear HLT asleep until an appropriate event such as NMI or reset.

## Native follow-up experiments

An isolated real VP halted with IF clear. Injecting NMI vector 2 ran
the handler, incremented a RAM byte and returned by IRET to the next
masked halt. A second injection raised the byte to two. After processor
recreation, setting a hidden CS base of FFFF0000h with selector F000h
and IP FFF0h executed the marker at FFFFFFF0h and wrote 45h to low
RAM. This is direct SDK diagnostic evidence only. The production
reset plan still uses ordinary real-mode segment addressing. Neither
board NMI arbitration nor high reset alias wiring is claimed.

## Timing research

The [VP counters](https://learn.microsoft.com/en-us/virtualization/api/hypervisor-platform/funcs/whvgetvirtualprocessorcounters)
were sampled separately from host elapsed time. Subtracting hypervisor
runtime from total runtime is an experimental signal only. It is neither
an instruction count nor a CPU clock. The diagnostic with one OUT per
1, 256, 8192 or 65536 loop iterations changed the measured interval
substantially. Charging the same amount on every exit cannot recover
the time spent between exits.

## IBM AT diagnostic

No firmware bytes or source media changed. An isolated test linked
selected board and machine services without the software CPU or FPU.
It used temporary glue, private instrumentation, an overlay installation
disk and experimental virtual time policies. It is not a production
Machine, performance baseline or acceptance run.

* Resuming a masked HLT in the old diagnostic obscured the earlier
  failure. Varying service cadence changed the PIT refresh and IRQ0
  checks. The BIOS depends on both bounded compute loops and port polls.
* POST 162 came through two distinct call sites in the interleaved BIOS.
  The stack at the CMOS diagnostic update showed return offsets 13E3
  (drive B configuration) and 14D4 (coprocessor configuration). Changing
  board defaults alone left the loaded seed at 21h. Advertising the
  detected x87 in the probe's private CMOS copy with the adjusted checksum
  changed the observed equipment byte to 23h and removed the latter call.
  No production profile or no-FPU contract changed.
* A late keyboard reply timed out. An immediate reply could also fail
  with CX still zero. The IRQ must be delivered during the guest wait.
  Advancing floppy deadlines eagerly produced an incorrect drive
  detection. Removing advancement entirely exposed a 601 timeout.
  One step per cancellation completed a short seek but missed cylinder
  22h. Servicing successive deadlines at a cancellation reached that
  cylinder with a successful sense result. This is not permission to
  drain arbitrary future events or special-case any firmware offset.

## AT checkpoint

The supervised x64 diagnostic (vp50) reached DOS 5.00 Setup from the
real BIOS. The earlier footer-only and welcome-title observations were
premature. After the final instruction line was drawn, the probe sent
Enter via keyboard scan set 2 at exit 1801216. The board delivered 1Ch
and 9Ch. At exit 1821696 the screen contained "Setup has determined
the following default settings". No install or media write-through
followed. The image imported WHvRunVirtualProcessor and
WHvQueryGpaRangeDirtyBitmap. No software CPU execution or FPU library
was on the link line.

The diagnostic charged 656 ticks for a port write and 16 for other
transfers, requested a 125 microsecond timer, and used synthetic
delayed keyboard completion and forward service of floppy deadlines.
These are sensitivity experiments, not hardware constants or release
settings. The guest did not require a BIOS patch, manual F1 or
software instruction fallback. Reaching this checkpoint does not
demonstrate stable service timing. A shared deadline controller, reset,
DMA and NMI wiring and six real App packages remain outstanding.

## XT checkpoint

The My5160 diagnostic (vp55) reached the DOS Setup welcome page but
lost Enter. At F000:FA2C to FA35, 2956h iterations of the clock-low
loop received only 241 guest ticks in one run. The selected XT keyboard
requires 12.5 ms at 4772727 ticks/s. The BIOS read zero instead of AA
at FA50 and again at E238, incremented 0412h, and selected the F93Ch
timer handler at E40Eh. Its alternating writes of bit 6 on port 61h
repeatedly reset the keyboard. After the two scan bytes were queued,
the FIFO went from two to zero during self-test without a ready byte.
A response delivered too early also failed the second check at E3B7h
when CX was zero.

A separate diagnostic (vp59) advanced the clock-low duration and
arranged a bounded wake during the self-test response interval. The two
BIOS reads returned AA with CX 8493h and DF6Bh. Setup received scan
set 1 Enter at exit 218624. The guest read 1Ch and 9Ch and displayed
the default settings page at exit 231936. The probe used a private
keyboard observation, targeted wake and synthetic time advancement.
None ships. The permanent solution must schedule actual device deadlines
without referencing BIOS offsets or injecting synthetic key results.
No operating system installation or original disk update was requested.

## Complexity review

GCC 16.1 C11 O3 NDEBUG tree CFG, same count as
[the prior batch](t594-s169-memory.md), for Base memory.c, plan.c
and WHP executor.c, including whp_ locals. Defined functions 71 to 75,
summed complexity 456 to 499, decisions excluding per-function baseline
385 to 424, return keywords after removing comments 196 to 212.
The page classifier measures 17 and executor run goes from 10 to 13.
Sharing the route and parity computation avoids a second physical
implementation but does not lower aggregate complexity. No performance
improvement is claimed. Keep the processor-specific software retirement
path separate from shared transaction and deadline work.

* Linked probe vp50 reported the scan pair at guest ticks 464531966
  and 464534348. The quote above is a checkpoint, not a full install.
  The x87-compatible seed and altered reply cadence were diagnostic inputs
  only. Neither the software releases nor the original fixtures changed
  those policies.

## Verification

Independent Base and Soft tests ran on both widths. The standalone
x64 hardware executor and both cached software graphs passed. The
aggregate tests covered 726 x64 units, 49 x64 integration cases and
725 x86 units without skips. Both PGO profiles were regenerated.
PE widths, all sixteen publication hashes and unchanged non-executable
asset hashes were checked. No x86 performance or integration, user
desktop, six-way WHP qualification or speed comparison was performed.

## Source delta

- Shared production, 8 paths, +143 / -20, net +123.
- Shared tests, 5 paths, +149 / -41, net +108.
