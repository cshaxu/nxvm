# T594 S152 - Retained transfer target preview

[Receipts](t594-s152-preview.json) and [candidate study](t594-s151-preview.md).

## Decision

Keep the S151 candidate E. The exact source hash matches the private
trial. One eligibility calculation serves normal fetch and preview.
Complete retained targets avoid a CPU image copy. A partial target
continues from the first missing byte without rescanning its initial
length. A predicted address mismatch still takes the refill path even
inside the retained range. No new state, API or alternate timing path.
Production +43/-25, bus regression +22, two manifests +2/-2.

The two pre-feedback builds each passed nine focused tests. Per width
688,128 cases reproduced 173,683 unavailable outcomes and 1,271,581
observations with digest f1ce7808d5bdcfce. The bus test distinguishes
retained bytes from backing memory at an offset and checks continuation
and mismatch. The prior x64 study measured a 7.1% lower DeskPro preview
cost but 1.0% higher My5170 preview cost. No universal speedup inferred.

## Release comparison

Compare eef0d7b1e assets to the new feedback-trained assets, once each,
old then new per machine, serially, x64 affinity mask 4. Time from
start to first matching stable display in seconds, excluding the
additional one-second confirmation. Process CPU seconds and cycle
change cover that interval. Same private media copies within pairs.
The first PC110 speed query returned turbo. No guest started in that
attempt. PC110 and OB300 both default to turbo. Set speed standard,
then independently read it back before start. The other four already
reported standard. No turbo result included.

| Product | Old s | New s | Elapsed change | CPU s old / new | Cycle change |
| --- | ---: | ---: | ---: | ---: | ---: |
| nxvm | 1.375 | 1.406 | +2.3% | 1.328 / 1.359 | +3.4% |
| my5160 | 35.297 | 35.297 | +0.0% | 29.562 / 31.359 | +5.0% |
| my5170 | 23.110 | 18.063 | -21.8% | 19.859 / 17.219 | -14.3% |
| mydeskpro386 | 65.828 | 58.406 | -11.3% | 59.375 / 54.672 | -7.4% |
| myob300 | 103.165 | 87.175 | -15.5% | 70.328 / 71.672 | +1.2% |
| mypc110 | 48.047 | 47.023 | -2.1% | 44.391 / 44.203 | -1.6% |

Console on private copies for NXVM (DOS A prompt) and My5160, My5170,
MyDeskPro386 (Setup welcome, then Enter confirmed defaults).
Window on private desktops for MyPC110 (640x475 calibration, full
CRC 68a22286) and MyOB300 (640x480 Program Manager, rows 80 through
439 CRC 302f07c5). Sampled Windows roughly every 100 ms. Rechecked
both final captures, console logs and original input hashes after
the outer retry log remained empty. No interactive RDP test.

These are single observations with host scheduling, link placement
and retraining effects. The My5170 and DeskPro wall and cycle results
agree in direction. OB300 took less wall time but more CPU time.
NXVM took 31 ms longer and My5160 used more cycles at unchanged
wall time. Track those costs on the next matched batch. Do not
attribute every change to preview or compare across endpoints.

## Qualification

The owner changed scope during publication after both training runs.
Retained both cached builds, all sixteen PE identity checks and 41
unchanged non-EXE inputs. Passed 718 x64 and 717 x86 unit tests and
48 x64 integrations without skips. The original runner stopped on
an explicit cancellation record before x86 integration. The revised
suite verified the actual logs and JUnit independently. No x86
integration or x86 release timing claimed. No new x86 optimization
experiment. The existing local shortcut is unrelated and excluded.
