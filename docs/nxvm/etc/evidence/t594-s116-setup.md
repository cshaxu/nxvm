# T594 S116 - Setup input readiness

[Seven trace summaries](t594-s116-setup.json) extend the
[S115 release comparison](t594-s115-idle.md). My5160 already accepted
Enter on both widths. The two AT failures involve different 8042 paths.

## Method

Base 28395f9c9. Hidden x64 diagnostic builds used the App main,
binding, generated firmware and cached release libraries with private
trace objects. Observe native keyboard delivery, controller I/O and
periodic guest PC and BIOS ring pointers. The second traces include
controller and PIC state. Use the existing Console process fixture,
private copies of the same media, original INI except DeskPro Console
presentation. Confirm standard speed before start. No firmware input.
Wait for unchanged welcome and Enter text for one second. Send Enter
make and break through WriteConsoleInputA about 30 ms apart. Observe
the next screen for up to 30 s, pause and exit. The second diagnostics
allow a second tap after four seconds if unchanged.

The initial two-machine launcher expired during DeskPro. Its children
completed and logged pause. Treat that trace as supplemental. Repeated
in separate runs and verified media hashes including leftover copies.
Instrumentation and concurrent load preclude boot performance conclusions.

## My5170

The descriptor requires one status read and zero delay. The chip
gates command replies until the poll count expires. Setup issues F2
three times at 10462h. The final reply stays pending until Enter.
Port 60h reads 1C FA AB 41 9C in the first trace. BIOS consumes two
words and Setup stays on welcome for 30 seconds. In the second trace
4100h precedes 1C0Dh. Break delivery returns invalid state during ADh
inhibition. Repeating 1C goes past defaults after one tap. A changed
screen alone cannot establish success.

Replacing the poll gate on interrupt-enabled replies with a 48-tick
delay reached defaults in 156 ms. Changing only the My5170 descriptor
to 48 ticks and zero polls reached defaults in 125 ms. One F2 at the
Setup site, both events accepted, 1C 9C and one 1C0Dh consumed.
48 is exploratory L1, not a measured response time. Verify the board
delay independently of the output pulse. Audit inhibited releases
separately even if the corrected identification avoids this race.

## MyDeskPro386

The D4 A5 special read left B4h pending without OBF or IRQ. When F2
at 10EE2h published a keyboard reply, read_data returned the special
byte ahead of FA. Three identifications accumulated nine bytes with
IRQ1 held high. Timer interrupts continued. Even a second tap caused
no port 60h read and the BIOS ring stayed empty. Welcome remained
unchanged for 30 seconds. Clearing stale special data on successful
FIFO enqueue in a diagnostic copy yielded 1C 9C, one 1C0Dh consumed
and the expected default settings page in 31 ms.

## Decision

Proceed to a board reply timing fix and controller output precedence
review, including immediate special reads and already occupied output.
Require the actual defaults screen after one tap. These are x64
counterfactuals only. No production changes, product release, x86
repeat, Window or RDP qualification in this study.
