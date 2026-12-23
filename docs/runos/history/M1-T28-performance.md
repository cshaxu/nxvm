# M1 T28 paired NT5 performance

[Packet](../proposals/m1-paired-performance.md). P1 d5b9fb0318. Baseline
b86b0593ff from verified receipt run-4bb3afd5-221e-43ba-8642-cb19a7b93528.
The intervening work through c060f2178b and admission did not change
RunOS production. Private Machine and matching tests only.

## S1 release

Windows Large run-8b860cd9-bddc-4ab9-b25c-1ab583596829, publication
run-99ddf33e-51ae-4384-8279-4faf59ae1d71. Wall 43.851 s, preparation 4.780,
build 10.091, discovery 0.070, publication 0.025, tests 23.352.
8 units, 21 integrations and 1 check passed, no peer App integrations.
T26 S6 took 47.945 s (build 13.555, tests 22.913). Different inputs.
Preview 780014 bytes (+977), SHA-256
fd5a0e107bb728cfec6ada5088ae0f9ccacd65407efa37c106c379359f7dcb45.

## Installed systems

One serial Overlay each per dwell on the signed-in SP3 and SP2 images.
No argument, no other INI setting, no service, HAL or animation edits.
Isolated Windows desktop and 664 by 521 client. QPC from before
CreateProcess through visible taskbar and Ctrl+Esc menu. Dwell from
dismissal. Confirmation to process exit includes teardown. S28 used
S5 and a shorter navigation interval. CPU is process seconds, load
from host system times. Single observations, not percentiles.

| OS dwell | Load | Bar | Start | Closed | Confirm | To exit | Wall | CPU |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| XP 8 | 14.72% | 7.284 | 7.363 | 7.385 | 17.601 | 4.757 | 22.357 | 9.781 |
| XP 30 | 10.26% | 6.950 | 7.033 | 7.051 | 39.282 | 3.807 | 43.089 | 10.953 |
| SP2 8 | 12.12% | 12.305 | 12.444 | 12.500 | 22.969 | 20.491 | 43.460 | 12.703 |
| SP2 30 | 9.86% | 12.163 | 12.295 | 12.362 | 44.857 | 9.508 | 54.366 | 12.609 |

All exited zero. XP 8 desktop foreground comparison false on the private
desktop, menu edges present. Remaining samples confirmed window-thread
focus. SP2 stale boot HWND timed out at 27 s, then an exact desktop
return failed at 16.705 s. Reacquired visible HWND and used menu colour
area independent of loading icons. One command quoting failure and one
missing generated include stopped probes before guest launch.

## Costs and limits

[T25 S28](M1-T25-native.md#s28-installed-release-timing) at 8/30 s:
XP Start 6.454/6.351 and S5 3.983/4.052, SP2 Start 10.018/10.093
and S5 20.443/9.958. Both Starts flag the historical investigation
threshold, as does XP early exit. XP stable and SP2 stable process
exits beat those S5 intervals by 245 and 450 ms respectively. Keep
T27's 3.610 and 20.484 s observations separate. SP2 early shutdown
still costs about eleven seconds more than settled. [T23](M1-T23-xp.md)
traced the service wait and WINMM registration retry separately.

Historical maxima and minima are challenges across configurations.
Both S28 media changed in T26 S6, and T26 added functional COM1 and
LPT1 drivers. The same installed baseline has no previous paired Start
record. No WHP production delta since S27 of T25. [S22](M1-T25-native.md)
accounted 222 ms at eight PAE pages and 898 ms of 914 ms port 608h
inside VP entry. Keep learning, register checks, PIC and the real guest
waits. The APIC comparison remains historical. No new WHP ratio,
native throughput or QEMU claim.

Separate release diagnostics sampled Machine clock, halt flag, DMA
and parallel control at approx. 15 ms, no guest writes. XP first active
sample at 783 ms with 12 ms guest, SP2 896 with 9 ms. First XP window
1.404 s, first DMA sample 3.511 s. LPT control transitions 4.614 to
4.754 s, DMA read flat at 84504 KiB. Start 6.951, confirmation to
exit 4.743 s. SP2 first window 4.355, first DMA sample 6.513.
1575 KiB through 7.513, LPT control 6/12 three times 7.930 to
8.363 at 1621 KiB. 29414 KiB stationary 10.513 to 12.013.
Start 13.081, confirmation to exit 20.444. No sampled DMA fault or
halted flag. These plateaus locate work and waits, not exclusive
charges to a driver or proof against short halts. No evidence for
disabling ports or accelerating guest time. Historical Start differences
cannot be fully apportioned without matching images and earlier traces.

## Responsiveness

QPC ms to visible menu area or title confirmation. Nearest rank
p50/p95/max. 20 keyboard pairs and 10 controls per system. Include
first response. Window capture, private desktop. SP2 keyboard used
coarse Sleep(3), XP requested 1 ms timer resolution in observer.
Menu area thresholds differ for XP wallpaper and SP2 grey. No
cross-OS latency inference.

| Path | XP | SP2 |
| --- | --- | --- |
| Ctrl+Esc | 10.2/15.7/18.8 | 50.1/65.7/71.2 |
| Escape | 11.9/18.9/20.9 | 17.2/19.8/20.0 |
| Pause | 9.1/10.5/10.5 | 9.1/14.9/14.9 |
| Resume | 2.3/4.5/4.5 | 3.5/9.3/9.3 |

Posted modifiers alone did not trigger CAP (1309.9 ms timeout).
Used the deployed console shortcut and r command. Existing control
qualification, 21 pairs, busy/HLT p95 pause 16.069/16.163, resume
16.109/15.646, max clock debt 0.498/7.245 ms. No frozen-time or
10 ms beat assertion failed.

XP captured right click to context paint 23.4/28.1/163.7 (20).
SP2 captured left press outside Start to menu dismissal 15.5/22.4/23.3
(20). Different operations. An uncaptured first click only takes
capture. SP2 right-click changed 8280 pixels once, then zero on the
second attempt, including with 50 ms hold. No right-click percentile
or conclusion about guest delivery from a centre or whole-frame diff.
Keep this diagnostic limitation with the physical mouse follow-up.

Five viewport requests per guest. Taskbar detection ms in order:
XP 800x600 77.2, 960x640 106.5, 832x620 77.1, 720x560 81.9,
664x521 82.4. SP2 800x600 73.7, 1024x768 timeout 3619.2,
832x620 84.8, 720x560 74.4, 664x521 83.1. 1280x720 desktop cannot
contain the 768-line client. 824x616 visible at the 650 ms diagnostic
check. No full-frame, DPI, drag or dropped-frame extrapolation.
Retain T25 viewport evidence separately.

Seven samples at ten second intervals before interaction. XP 60.035 s,
5125.0 ms CPU (8.54% of one processor), handles 433 to 427, working set
200668 to 201628 KiB. SP2 60.041 s, 4609.4 ms CPU (7.68%), 442 to
433 and 191168 to 191348 KiB. No threshold crossing. Separate pause
console guest/active seconds XP 59.932/59.932, SP2 59.922/59.922.
XP diagnostic host load 27.1%, excluded from release times. No clock
drift detected at that resolution. Idle target missed on both. No
login-screen idle claim with automatic sign-in.

## Seven checks and disposition

1. Removed the redundant elapsed event and thread-pool round trip
   per timed HLT. Kept interruptible legacy wait, deadline, failure
   propagation and busy VP callback drain.
2. Machine owns wake and image. No new header outside its private
   interface, ABI, device policy, dependencies or frozen-tree changes.
3. One timer. Single row comparison for each representation and
   one complete copy to a rotating writer. No second publisher.
4. HLT no longer branches in the callback. Row comparisons have a
   dedicated helper. Dense changes can still cost a full comparison.
5. The auto-reset ordering and lease invariant are documented.
6. For one changed row at 664x521, converted pixels fall from 345944
   to 664. This saves 1381120 bytes of conversion writes, not the final
   copy. No attribution of boot changes to these operation counts.
   Production +58/-68, matching test +22. Under 20 ms control tails.
7. Sparse rows, held frames, padding, ignored high byte and row end
   covered. Single Large, separate diagnostic qualification and installed
   observations. No comparison build or warmup.

P2 ca966cea5b, review run-8cbdb76e-e572-4766-a5ae-6e5c9b919c35,
commit run-bfbca7eb-e8e4-424c-b00e-d27c18e33d07 and push
run-e48e3f47-d6c0-4a5d-ac7a-cfcb545c0725. All ten tree IDs match the
b6a183ee record. After process exit verified empty slot including the
aborted compiler lease. Five VHDs. Both installed hashes match T26 S6
before and after. O free above 278 GiB at checks. Keep receipts and
caches. No duplicate image, INI change or guest modification.

## One authorized comparison

After P2 the owner approved exactly one pass of the published pre-T28
binary from d5b9fb0318 (b86b0593ff preview, SHA-256
71a36bc882eb3b852546b5efe8f98e9ec2e172cd318892e1b30f10a73034bd56).
Same disks, slot, input and observation protocol. No rebuild, replay
of the new preview or timing-based sample selection. A stale pointer
observation declaration failed probe compilation before guest launch.
The 8 s controls exceeded 25% host load. Keep both as diagnostics only.

| Prior OS dwell | Load | Bar | Start | Closed | Confirm | To exit | Wall | CPU |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| XP 8 | 42.27% | 6.994 | 7.055 | 7.071 | 17.303 | 4.731 | 22.034 | 9.547 |
| SP2 8 | 53.43% | 12.753 | 12.880 | 12.957 | 23.450 | 20.483 | 43.934 | 12.828 |
| XP 30 | 22.21% | 6.654 | 6.746 | 6.762 | 38.989 | 3.730 | 42.719 | 10.906 |
| SP2 30 | 16.06% | 12.780 | 12.913 | 12.980 | 45.468 | 9.481 | 54.949 | 12.703 |

## T28 disposition

The two 30 s observations on each system are the primary matched
comparison (one per binary). SP2 Start improved by 618 ms (4.8%),
total by 584 ms, CPU by 94 ms. Exit increased by 27 ms. XP Start
increased by 287 ms (4.3%), total by 370 ms and exit by 77 ms.
No matched change crosses both 10% and 250 ms. XP first response
83.0 vs 91.1 ms, SP2 131.7 vs 133.1 ms. The 8 s observations
show similar directions on Start but cannot establish improvement.
Observed XP early exit delta 26 ms. Both earlier installed profiles
already show delays relative to T25, including the SP2 Start gap
at moderate load. This localizes the historical issue before P2
without identifying one cause across different disks and hardware.

Retain the direct wait and lower sparse write volume. Accept the
matched stable profiles with the limitations above. No general speed
record. Carry XP boot and first click, SP2 keyboard and secondary
button evidence, early-exit noise, idle CPU and full viewport tail
coverage to the M1 review. P3 closes S1 and T28 only. No M1 exit.

### M1 T28 S2 input delivery synchronization

Identifier Mode: Corrective. Owner reopens T28 after 1228a1e190 with no
successor to correct the shared input path used by S1 interactions.
Audit and import all ten SoftPC trees unchanged at
b1e72c7ba0983c043c4b86f0879a1c40751d3522. Follow the four product
guides, current packets, architecture, coding, UI and source policies,
RunOS Queue, roadmap and performance plan, CONTRIBUTING and shared
execution, documentation and coding rules. Preserve S1 evidence.
P1 admission, Shared P2 snapshot, NXVM P3 freeze record, receiver and
release commits by owner, then RunOS review. Verify original tree and
manifest identity, raw Console records, hotkeys, held keys, repeats,
character and physical input, shutdown and input isolation. Windows
Large by shared impact, both widths, 17 releases and preview, all
affected units and checks. Only RunOS integrations per owner. No
Linux, guest edits or timing control runs. Use canonical slots and
retire transient outputs after exit. Stop on incompatible contracts,
gate failure, stale publication or less than 275 GiB free.

## S2 audit

P1 81127085c5. The owner requested direct synchronization after S1.
SoftPC main and its remote agreed on b1e72c7ba0983c043c4b86f0879a1c40751d3522.
Reviewed both changes since b6a183ee, feb62a2c then b1e72c7b.
Shared P2 10acd8ac0d imports unchanged project-owned sources under
the existing shared-component terms. NXVM P3 bc273142d1 records the
freeze. Staged and committed tree IDs matched all ten sources and
tests. Rechecked 375 entries and 365 manifest hashes. Six trees
changed across Lib, KVM and Emulator. Both x86-debug and x86-ibmpc
pairs already matched. No local edits inside the snapshot.

### Seven checks

1. Preserve raw key units at the transport boundary. Leave unmatched
   break filtering to Session. MyNES checks reset once for key input.
2. Lib supplies layout and decoder services. KVM owns source state
   and hotkey decisions. Session projects character chords to guest
   key edges. No application consumes the Console broker directly.
3. Removed separate TEXT delivery and the KVM layout bridge. The
   guest ledger borrows held modifiers by source and emits breaks
   only for new keys. Physical identity wins in the NES receiver.
4. Session separates projection, repetition and retirement. Chord
   synthesis can produce at most eight edges per repetition. Follow
   repeated records on the pending matcher path for memory growth
   if a host repeats an unresolved modifier indefinitely.
5. Preserved zero counts on transport with one effective make.
   The ordinary keyboard mappers retain scan-set policy. NXVM linear
   diagnostics inject a character make through the Machine queue.
6. Snapshot delta including manifests and guides: src +346/-326,
   test +586/-316. Receivers +18/-15 including tests. No private
   RunOS source change. Preview 780342 bytes (+328).
7. Smoke coverage follows decoder, matcher, queue and consumers.
   MyNES checks mapped presses and ignores character-only releases.
   The main build compiled its manual probe on both ABIs and the
   x64 NXVM linear diagnostic. No duplicate diagnostic run.

### S2 Windows qualification

Windows Large run-60cc0c95-b3c8-4fa2-a3c8-dfd240e672d0, accepted base
ca966cea5b, all owners affected. Scope includes both Windows widths,
standalone contracts, governance, units and RunOS integrations alone.
No peer integrations or Linux. 101 batches, 1353 JUnit cases (1308
unit, 24 checks, 21 integration) and 83 additional mapped occurrences.
316.644 s total, 4.516 preparation, 194.620 build, 1.606 discovery,
0.401 publication, 108.530 tests. No second build or control group.
GCC reports serial LTRANS and no LTRANS locking. No concurrent
manual writer. Publication run-81769216-7a00-4331-b356-dd6c9961a8fc,
all 17 formal Windows files and preview checked against final.txt.
RunOS SHA-256 ab66e666bb4eac99eadd4e1c5ff25eaa61e9f0c283f91d157fdaebee3a22411e.

Installed Overlay, one isolated desktop each. No guest installation.
Taskbar, Ctrl+Esc, Escape, eight seconds, console Ctrl+Alt+P, monitor
resume, visible titles, Start shutdown and automatic exit zero.
Times in seconds except control edges in ms. High host load excludes
performance qualification. Keep S1 timing and limitations intact.

| System | Load | Start | Pause / resume ms | Confirm to exit | Wall | CPU |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| XP | 58.41% | 7.119 | 15.1 / 15.4 | 4.220 | 22.333 | 9.359 |
| SP2 | 45.40% | 12.378 | 15.3 / 15.8 | 20.521 | 44.187 | 11.641 |

Both hashes unchanged against T26 S6. Empty verified slot after exit.
Observed O free minimum 276.24 GiB, over 278 GiB after release.
Retain receipts, publication and persistent caches. No new media.

### S2 closure

P4 cd0fb10115 NXVM, P5 bd57cba690 MyNES, P6 0747f9221c MyRaidenII,
P7 c90b9dde9a RunOS. Accepted baseline and push
run-53675df6-a110-4bfb-b781-c6ee265564c3. P8 records this review,
closes S2 and T28 again and leaves M1 acceptance unallocated.
