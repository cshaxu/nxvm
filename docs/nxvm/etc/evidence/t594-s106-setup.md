# T594 S106 Three DOS setup paths

[Measurements](t594-s106-setup.json) from 27bf71ffa. Released EXEs in
private hidden Consoles, clock from sending start, process cycles from
just after submission. Marks hold elapsed milliseconds then cycles.
Separate processes pinned to logical CPU 2 for standard, 6 for Turbo
and the additional Enter check, 4 for counting. Jobs sometimes overlapped.
Single observations compare phases, not isolated causal speedups.
No pre-PGO candidate or firmware change. Both IBM INIs are byte copies.
DeskPro uses Console in a copy instead of Window. Only disposable overlay
media, checked against source hashes. No installation on original disks.

| Product | Width | First KB | Setup detecting | Welcome prompt | Turbo detecting / prompt |
| --- | --- | ---: | ---: | ---: | ---: |
| My5160 | x64 | 3672 | 32718 | 35125 | 14047 / 15172 |
| My5160 | x86 | 3672 | 32735 | 35032 | |
| My5170 | x64 | 1313 | 23984 | 25578 | 20125 / 21110 |
| My5170 | x86 | 2078 | 35625 | 37281 | |
| MyDeskPro386 | x64 | 21859 | 78625 | 81000 | 61984 / 63984 |
| MyDeskPro386 | x86 | 30687 | 95234 | 98140 | |

My5160 uses the configured 360K disk. The other two use the same 1200K
image. The first KB marker is a displayed counter, not POST completion.
No measured boot required an F1 acknowledgement. Excluded a DeskPro pilot
that misread Setup help as a POST prompt and canceled its queued x86 run.
IBM endpoints are ENTER=Continue. DeskPro endpoints are the complete
in-body instruction to press Enter. **Do not claim interactive success**
from that alone. The strict footer check returned 4 for DeskPro even
after reading the full 120 by 30 buffer. The helper subsequently paused
and exited the guests. Separate Enter attempts (-e) reached that instruction
at 83063 and 125625 ms, but 20 half-second checks found no next screen.
These failures are retained. No real Window qualification here.

An x64 diagnostic observing the existing Machine publish path logged
changed snapshots before presentation. It saw 1401 frames with 25 rows
and 15 with 24. The last welcome frame was 80 by 24. The footer is
already absent upstream of Console, whose measured buffer was 120 by 30.
Guest capture log SHA-256
278958bf0f04ea9cb15117c970be4870f464883f81a370ba1c6ffb78476f3999.
Check EGA vertical display, maximum raster register, actual scanlines and
row 25 in VRAM before attributing this to hardware emulation or guest mode.
This does not explain why Enter did not visibly advance the installer.

## Dynamic attribution

A disposable CPU translation unit counts ExecIns calls by entry linear
address modulo 1 MiB before and from the first 7C00h entry. Opcode
histograms include prefixes and repeated string iterations. These are
execution steps, not retired architectural instructions or time fractions.
Combined with cached libraries, the counter is for attribution only.
Use the early DeskPro stop. Waiting for its absent footer inflated the
post-boot sample from 17.03 to 45.12 million steps, dominated by polling
the BIOS keyboard head and tail. No idle keyboard loop is a boot target.

- My5160 before boot has 9.87M steps. Six instructions at FE69Fh through
  FE6A7h read, check and rewrite memory 1,392,640 times (84.7%).
- My5170 before boot has 17.18M steps. Four instructions at F1A3Bh
  sample port 61h bit 4 1,245,831 times (29.0%). The memory pass includes
  798,720 each of REP STOSW iterations, LODSW, XOR and LOOPE.
- Both IBM BIOS images use the same TEST byte at DS:003Eh bit 7, JNZ,
  LOOP sequence after boot. Those sites contribute 4.09M of 6.09M and
  7.70M of 9.78M steps respectively. Do not cache a guest flag across IRQ.
- DeskPro before boot has 41.86M steps. Eleven memory test sites have
  983,040 hits each. FC6FAh starts a frequent PIT channel 0 latch/read
  sequence (918,796 calls). After boot F90E1h through F90FAh latch via
  43h, read 40h twice and compare elapsed counts. Fourteen sites with
  730,564 visits each account for 60.1% of the 17.03M steps.

## Decision

All three bindings default to standard. The factory applies initial speed
and Machine pacing waits for guest time. Turbo removes this host throttle,
not device timing. My5160 shows the largest pacing sensitivity. Leave
the user-selected speed policy intact. Prioritize a fixed-work non-PGO
PIT latch/read and port dispatch study for DeskPro, then the shared
memory TEST, short branch and LOOP path on both IBM profiles. Preserve
each device edge, interrupt boundary and memory read. Compare the same
guest work, ticks and final state before any release claim. No BIOS
address shortcuts. Track DeskPro input/display separately.
