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
