# M1 T7 Interactive DOS

Baseline f0b55ea33 after receiver migration, previous preview SHA-256
eb64bd3d5904745d011a2ff9dbe87fdd5f4d1a259fe7e206fcdc98b7ab7fea54.
[Contract](../proposals/m1-dos-interaction.md).

## Entry coverage ledger

| Owner | Fixture | Required evidence | Open at entry |
| --- | --- | --- | --- |
| S1 product | DOS 5 native isolated Console and Window | Type in each view and inspect client pixels and returned cells | Window typing |
| S2 board and product | DOS graphics workload | Mode, client pixels, pointer movement and buttons | All |
| S3 product | Active view changes | Focus, release, reset, input, shutdown and media | Transitions |
| S4 machine | Matched release and diagnostic workloads | M0 controls, polling, REP, IDE, time, exits, VGA and LFB feasibility, actual paint and persistence | Full pre-NT matrix and seven gates |

Preserve baseline and failed samples. Before measurements declare matched
work, host, sample count, response bounds and noise rule. No NT acceptance
until the complete matrix and interactive behavior qualify.

## S1 Native text

Published 0.1.0007 WHP x64 SHA-256
6e76094413a90019df48ad3292f696a1e3a3c024f6b13c22e31a897ce2fe09df.
App Large Release 17/17 in 13.58 s including both links. Kept the native
test on its isolated desktop and disposable DOS 5 VHD. After Console VER,
scroll and CLS, CAF showed the prompt and underline. Three Window key
pairs each lit the next cell above the cursor scan lines. Console then
read C>ver in the same row, cursor three cells farther right. Enter
produced Version 5.00 and a new prompt. CAD, CAP and shutdown passed.
The actual release copy passed lease checks and imports match the T6
preview. Local t7s1-native and t7s1-tests logs. No new component, media
or ABI change. Frozen trees match the import baseline. Graphics, mouse,
focus and the performance matrix remain open.

S1 accepted 67562be83. Updated the historical resources link after header migration.

## S2 DOS graphics and pointer feedback

The private DOS 5 clone contains a one-cluster test COM assembled locally.
No installed mouse driver, firmware patches or physical host input. In the
isolated desktop, the test sends raw Console movement and button records.
The guest polls AUX for nonzero motion, left down and release, then sets
VGA mode 13h via INT 10h. Only the completed sequence reaches three color
bands. The native test reads actual Window pixels at three heights, sends
Space to the Window and requires mode 3 DOS output and a new prompt.
Window pointer capture and focus remain S3 concerns.

The first probe timed out after DOWN. WHP trace showed OUTW 0E04 to
3C4, 4005 to 3CE and the return to BIOS keyboard wait. Only the register
indices arrived. Reuse the existing VGA adjacent-data path for both
index ports. The same test then passed RGB 170/0/0, 0/170/0, 0/0/170
and AUX RELEASED. EGA and C&T routing unchanged. No new API, platform
code or production guest binary. Original disk, local INI and ROMs
excluded. P57 successor trees unchanged against f0b55ea33.

Release 0.1.0007 SHA-256 14180423556993fb54db9adf6d9a1d1ce530d5a58c5b9e1a8ec4a6353d26f08b.
App Large 17/17 in 14.95 s with both Machine links, plus the isolated
text and graphics checks and deployed lease check. Local build/t7s2
contains native, graphics, app-tests and shared verification logs.

Shared source from b2259e79a plus the paired-port change. Windows x64
build 264 s and x86 247 s, strict 550/525 with zero deferred. All list
entries matched by name. Unit x86 710/710 in 396 s, x64 716/716 in 457 s,
integration x64 65/65 in 167 s. No skips. Release directory, PE,
backend, banner, revision and published hashes checked. NXVM WHP
prompt and control, MyOB300 lifecycle (302f07c5), MyPC110 DSTN fresh
and lifecycle (68a22286) passed with first inputs. Both lifecycles
produced three desktop frames. Prior POST 102 remains open.

| File | Backend | Revision | SHA-256 |
| --- | --- | --- | --- |
| assets/my5160/my5160_0_5_0600_x64.exe | software | 0.5.0600 | 256552df8dc7102c2b7d2ad119e966258d8fc47bd4625fa4a09875e31c562631 |
| assets/my5170/my5170_0_5_0600_x64.exe | software | 0.5.0600 | 7099189965f2edb763d86971c68d5cf8006d1ad401fc3034f11bda73ddbba761 |
| assets/mydeskpro386/mydeskpro386_0_5_0600_x64.exe | software | 0.5.0600 | 632165aade23f67920dbc93e0de05d543dcda7067fb2295eb92035a77403d629 |
| assets/nxvm/nxvm_0_5_0600_whp.exe | WHP | 0.5.0600 | e61d4b4d6797342f7ebb740fc292f4d6cd36dc2e0b5ba2105bca02ce4e69993d |
| assets/nxvm/nxvm_0_5_0600_x64.exe | software | 0.5.0600 | 61f699ed3d2b7716a5e31fcda98343de644ff74e5c9c45484cfec7373e80319b |
| assets/mypc110/mypc110_whp.exe | WHP | 0.5.0600 | ec45c1d2f063b7023d3fcd3825568112a1b7fd401bc1866af9774b9884f1e192 |
| assets/mypc110/mypc110_x64.exe | software | 0.5.0600 | fcac38fbc47a48409f9e1cce00b58c8d86c7ec5af7400f634f1a5f38006e542b |
| assets/myob300/myob300_0_5_0600_whp.exe | WHP | 0.5.0600 | 1d528bdbd903e268dcdf59ac0fc603e86c1baae7998c5b5163448883a4a839d4 |
| assets/myob300/myob300_0_5_0600_x64.exe | software | 0.5.0600 | 8ddc910c04f3026ce206b12ace80e16155be57229b34f3b33611f1da79ccc1ab |
| assets/mynes/mynes_0_0_0044_x64.exe | software | 0.0.0044 | 61987498ddb58c71c0c7473be0595ea4afef4ea35a88adec4e3563b05dc1d395 |
| assets/myraidenii/myraidenii_0_0_0007_x64.exe | software | 0.0.0007 | d3da315dc7dbece434deaa37b368b0a30d6dbbb7dd6ba7cb8d0c7fda9db2e86d |
| assets/my5160/my5160_0_5_0600_x86.exe | software | 0.5.0600 | 0a0a4a522b85d4a82b45e68546688c4db56559c90416362518f802db04405dbc |
| assets/my5170/my5170_0_5_0600_x86.exe | software | 0.5.0600 | e80df71f84f106769703c7d626cef3a4c1058585b47d95722efb16664cee091e |
| assets/mydeskpro386/mydeskpro386_0_5_0600_x86.exe | software | 0.5.0600 | 53a15cac0db971a741e85f19357f7a07fb3edb1459651373dc624e95f1a5a2b3 |
| assets/nxvm/nxvm_0_5_0600_x86.exe | software | 0.5.0600 | e6439b1c1cabf43b3dbdbacda9746238f2b57ab6d31eeeb44d01c5233ca2409d |
| assets/mypc110/mypc110_x86.exe | software | 0.5.0600 | 6b1fff79d74a6c218a339455902fc9f7624880af7b2a53f79253c1605b5ddcbb |
| assets/myob300/myob300_0_5_0600_x86.exe | software | 0.5.0600 | a0ff6dd998a49ebdd76a56ce98da96e07186935b3a28e417d30adeb77bb8c44c |
| assets/mynes/mynes_0_0_0044_x86.exe | software | 0.0.0044 | 0ca7e7bab6015ee377686135dcc0b60444b5b8bdd718a6c5dc5f2b7016e9da2f |
| assets/myraidenii/myraidenii_0_0_0007_x86.exe | software | 0.0.0007 | 551526eb8ae782935144af921f7b1bd461273c4275e5b4584a390346f2f05c0a |

S2 accepted. Shared b07b2a990, NXVM 2356985de, MyNES bfd3f768e, MyRaidenII 2aad23ad6 and runos adc46808c verified on master.

## S3 Focus and transition verification

An isolated desktop delivered click pairs to the running client. Windows
GetGUIThreadInfo reported that HWND as capture owner and no owner after
CAM. Recapture succeeded. Holding Shift for V, then delivering WM_KILLFOCUS
without a Shift release cleared capture. Window typing of e and r then
restored C>Ver in Console at the expected cursor. DOS accepted the command.
The uppercase first letter proves the modifier reached DOS before loss.
This is message-level focus delivery without switching the user's desktop.
CAD returned to the date prompt, CAP paused and quit completed. The
mode 13h case returned via Space to text. No claim about physical devices.

Only the test and instructions changed. Keep the hand-testable S2 WHP
release, rechecked SHA-256 14180423556993fb54db9adf6d9a1d1ce530d5a58c5b9e1a8ec4a6353d26f08b.
Large App x64 build and 17/17 in 14.37 s plus native text and graphics.
Local t7s3-shift, t7s3-graphics and t7s3-tests logs. No receiver inputs
or frozen interfaces changed.

S3 accepted c4b2c0074. No change to the published product bytes.

## S4 Pre-NT qualification

[Samples and distributions](M1-T7-measurements.json) from build/q7.
Windows 10.0.26300.10253, Ryzen AI 9 HX 370, Balanced, x64 WHP,
one VP, 128 MiB. Compare f0b55ea33 (old SHA-256
eb64bd3d5904745d011a2ff9dbe87fdd5f4d1a259fe7e206fcdc98b7ab7fea54)
with the S2 release above. Same firmware and pinned DOS 5 image.
Serial, one warm pair then five alternating pairs starting new first.
Row zero is warm. No release failures. No equivalent old graphics path.

Raw and report use milliseconds except percentages and nested guest/host
seconds. Report arrays give median, p95 (= maximum at five), range.
Confirmation and control arrays give median, p95, max, range. Noise above
25% range/median. Investigate increases over both 15% and 10 ms, one
confirmation. No speed claim. Prompt under 10 s and controls under 1 s.
Each case bounded to 60 s, batch to 30 minutes.

| Release marker | Old median | New median | New p95 and max |
| --- | ---: | ---: | ---: |
| Diskless POST | 258.04 | 246.13 | 261.66 |
| DOS prompt | 1530.05 | 1507.75 | 1584.76 |
| G command through checked busy | 210.75 | 207.66 | 210.18 |
| Pause busy | 16.10 | 16.23 | 16.30 |
| Resume | 14.89 | 15.42 | 16.28 |
| Key to masked marker | 49.78 | 48.43 | 130.60 |
| Reset response | 47.83 | 48.29 | 64.62 |
| Quit | 55.75 | 57.05 | 62.37 |
| Text wall | 5031 | 5015 | 5094 |
| Text CPU | 3406.25 | 3468.75 | 3578.13 |
| Graphics wall | unavailable | 2687 | 2766 |
| Graphics CPU | unavailable | 1046.88 | 1078.13 |

Busy process CPU through first pause 96.4 to 98.1% of one core.
Masked HLT interval from cumulative CPU and active time 18.46 to 18.42%,
noisy, substantial residual work. Active host minus guest at idle pause
13 to 12 ms. Direct reset and reopen, Overlay discard and footer checks
passed in storage/dos.cjs. G verified all 16384 bytes before reset and
DIR found that length after reset. The separate storage marker proves
persistence across process restart.

### Paint investigation

Coarse 20 ms sampling flagged r (47 to 62 ms). One display confirmation
used QPC and 2 ms polling on both releases. V/e/r medians in ms changed
from 59.534/39.616/63.071 to 70.802/37.671/63.053. V now flags but
was 94 on both in the first block. Both V ranges exceed 33 ms and
p95 was 91.194 vs 90.242. Graphics release to visible RGB median
176.037, maximum 193.543 ms in confirmation. The V change cannot
establish a sub-frame speed difference. Host capture is gated at
16.667 ms in machine/console.c. Diagnostic port 60h reads during
Window typing are often about 15–17 ms apart. The changed 3C4h/3CEh
word-write count held at 29 across paints 2–5 and reached 58 on reset.
Neither flag repeated on the same operation. All six text trials
per version and protocol including warmup in each protocol showed correct
input and paint. Accept interactive response within budget with frame
phase variation, no assertion of equal individual keystroke latency.

### Diagnostic attribution

The control CSV rows store masked flag, frequency, span ticks, CPU
100 ns, reset/pause/resume/stop ticks, elapsed and lag ns. Discard
only the first pair from summaries of 21 alternating pairs. Busy and
masked synthetic stop maxima 32.551 and 20.639 ms. Layer rows are
work, layer, setup and elapsed QPC ticks (10 MHz), reads, writes,
stores and edges in layers_smoke.c enum order. Five blocks retained.
Use these as controls only. The synthetic masked case had zero
measured CPU, unlike the complete DOS machine.

Diagnostic rows in order are the NMI workload, native text and
graphics. Local link probes counted WHvRunVirtualProcessor exits
(1 memory, 2 ports, 7 interrupt window, 8 halt, 2001 cancel in hex),
Machine run and VP intervals, VHD sectors, data-port exits, command
writes, host file flushes and threadpool timer API ticks at 10 MHz.
The irq field counts writes to port 20h, not delivered interrupts.
Ignore the unused ack field. Key rows record ticks, cumulative VGA
index words, produced frames and successful EndPaint calls. Capture
checks, frames produced, non-null mailbox takes including redraws and
completed Window paints differ. Text 374/63/64/5 and graphics
42220/20/19/2 across Console and Window combined. Client pixels
are the acceptance marker. Two diagnostic launches failed with
0xC000041D inside a recursive EndPaint import probe. Resolving the
original User32 entry directly fixed instrumentation. No probe shipped.

Marks A1–A9 record ticks then cumulative ports, REP exits, ATA data
exits, reads and writes. Approximate intervals include markers.

| Guest operation | ms |
| --- | ---: |
| 1048576 LCG rounds plus 16 KiB fill | 2.1262 |
| 1 MiB sequential over 16 KiB | 1.1746 |
| 1 MiB stride 4051 over 16 KiB | 1.0733 |
| 4096 scalar polls (about 94.5k/s) | 43.3353 |
| 4096 INS plus 4096 OUTS, two REP exits | 1.3754 |
| DOS create, write, close, reopen, read and compare | 13.3649 |

Of 2.1766 s Machine calls, VP intervals accounted for 1.8537 s.
17392 port exits including 770 REP and 734 data exits. 246 command
writes, 696 sectors read, 36 written, 36 file flushes. DOS file
phase alone read 62 and wrote 36 sectors. Timer set/drain API time
0.666/0.002 ms. STI HLT resumed. BIOS NMI mask prevented the first
diagnostic injection. On a separate diagnostic clone select CMOS 0Dh
with bit 7 clear before A8 and signal NMI once via Machine on masked
HLT. A9 proves one handler invocation. Ordinary runs retained the mask.
No linear framebuffer in this profile. T599 mapped-store evidence
in [Performance](../design/PERFORMANCE.md) cannot predict banked VGA
or a future VBE device. Keep scalar port and idle costs visible.

### T review

1. Only the generic VGA owner extends legal OUTW handling. No extra
   caller validation. Fixture hash protects a fixed FAT layout.
2. App tests drive the public executable. No reverse include, ABI,
   backend branch, new dependency in production or frozen edits.
3. One shared DOS COM builder. Reuse post.cjs and storage tests.
   Production C +6/-4 including version, no duplicate video handler.
4. Same x64 source count, one plus branches, loops, cases, ternaries
   and short circuits. Changed C decisions 56 to 115, maximum 21 to
   25. Two index choices, capture and focus assertions, bounded pixel
   waits, input transitions and process timing account for growth.
   Extracted per-mode checks keep interaction sequencing explicit.

| File | Function and score |
| --- | --- |
| app-runos/test/integration/product/native.c | switch_view 21→25, interact 21→16, wmain 11→16, painted_letter new→5, wait_capture new→5, capture_mouse new→3, prepare_capture new→4, paint_time_ms new→1, window_ver new→10, pointer_button new→3, painted_bands new→5, graphics_test new→15, text_test new→12 |
| src/x86-nxvm/board-base/vadp.c | video_write 7→9 |

5. Trace disposable image creation through child exit and desktop
   teardown. DOS fails before the busy marker on a mismatch. No
   persistent media shipped. See S2 strict results and S4 native checks.
6. Release comparisons and diagnostic limits above. No material
   reproducible regression in the affected work. Keep polling and
   HLT overhead as measured limitations.
7. Product interaction belongs to integration/product, paired with
   the App entry and host lifecycle. Final App Large 17/17 in 14.15 s.
   Registered lists equal unique passing lists for S2 x86/x64 units
   710/716 in 395.34/456.95 s and x64 integration 65 in 167.59 s.
   No src, test, cmake, assets or App production changes since
   adc46808c. Verified receiver hashes, 19 releases and RunOS x64
   WHP import and S2 hash again. No duplicate suite for unchanged
   inputs. Repetitions above serve the measurement protocol.

S4 accepted 735784835. T7 closed with the unchanged S2 manual preview.
