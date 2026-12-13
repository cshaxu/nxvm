# T594 S117 - AT keyboard identification

[Receipts](t594-s117-replies.json) and [baseline fault traces](t594-s116-setup.md).

## Changes and review

My5170 now uses the existing clocked reply model with no status-read
prerequisite. At 8 MHz, 800 ticks correspond to the nominal 100 us
controller/device service cadence in 86Box 4fef696a4eead1d55a28d6ac0e5bd2864e5454da,
src/device/kbc_at.c lines 727 and 738, consistent with the independent
[PC110 review](t580-s55-ata-guest-route.md). Other-L2 only. No imported
code, BIOS hook, guest speed change or use of the unrelated pulse duration.
Other profiles retain their existing controller settings. T552 delay plus
poll semantics remain available.

X86 NXVM 8042 commits a special read only on an empty output port.
Publication of the first normal byte invalidates stale special data
before IRQ delivery. FIFO origin, acknowledgement and reset stay on
the existing path. Checked immediate A5, unread A5 before F2, A5 while
ID bytes are queued and AA clearing the latch. Fixed an inverted test
success predicate and its self-test reply expectation (55h). The
My5170 test checks the descriptor, effective deadline and three ID
bytes without a status read. Initial test draft referenced an unavailable
fixture field, replaced by actual bus operations. Both revised tests
failed against previous x64 production and passed on both new widths.

Actual source +10/-6, tests +24/-4, manifests +2/-2. No new API or state.
Review covered both manifests (161 and 306 entries), actual diff,
both strict matrices (497 entries each), verification gates and product
identities. All 16 cached Release EXEs match publisher hashes and Git
with correct widths and versions. Preserved 40 non-EXE assets.
x64 passed 718 unit and 48 integration, x86 717 and 48. No skips.

## Standard-speed release verification

Hidden Console launches with private media copies and overlays, same INI
except DeskPro Console presentation. Check speed before start. No firmware
input. A is S115 at 28395f9c9 and B is the current release. Each width ran
on its own logical processor, x64 AB and x86 BA. One pair per cell.
Measure start to welcome with Enter prompt unchanged for a second,
excluding confirmation. No key injection in these timing runs.

| Machine | Width | A seconds | B seconds | B minus A |
| --- | --- | ---: | ---: | ---: |
| My5170 | x64 | 27.734 | 27.031 | -0.703 |
| My5170 | x86 | 43.578 | 40.078 | -3.500 |
| MyDeskPro386 | x64 | 95.781 | 88.953 | -6.828 |
| MyDeskPro386 | x86 | 132.000 | 131.688 | -0.312 |

Wall times vary across sessions. DeskPro x86 process cycles to prompt
actually rose about 1% in this pair. These retained-profile user
measurements do not establish a throughput gain. No independent non-PGO
speed claim. Acceptance concerns guest keyboard readiness.

Separate launches used the same stability rule, then one Console Enter
make/break 30 ms apart. Require both default settings text and the
confirmation option, no welcome text, for a second. Times from key down
include injection and observation granularity, exclude confirmation.

| Machine | Width | Welcome seconds | Defaults ms |
| --- | --- | ---: | ---: |
| My5170 | x64 | 31.406 | 265 |
| My5170 | x86 | 45.063 | 328 |
| MyDeskPro386 | x64 | 84.781 | 265 |
| MyDeskPro386 | x86 | 130.844 | 500 |

All paused and exited cleanly. No manual, Window or RDP claim.
The independent inhibited-release race remains assigned to S118.
