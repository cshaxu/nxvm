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
