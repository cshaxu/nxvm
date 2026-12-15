# S173 production and lifetime audit

[Machine contract, functional runs, deployment and raw checks](t594-s173-audit.json).
Use [S172](t594-s172-review.md) for paired timing and
[MyRaidenII](../../../myraidenii/etc/evidence/t594-s173-release.md)
for the ownership change and closure check. Functional replays below
overlap build and test traffic. Do not derive paired speeds from them.

## Release identity

Inventory the exact deployed set against both Git blobs and the
approved hashes. Keep the S171 sources and publication commits for
the unchanged 14 files. AT has the S172 PIO fix. Only the two
MyRaidenII 0007 executables changed here. Stage each from the selected
GNU Release publication input, run the owner probes and deploy those
same bytes via PublishProduct.cmake. Check both product roots and the
aggregate. Preserve the other 17 files and all non-executable assets.

Each receipt identifies path, product, source, publication commit,
PE machine and subsystem, backend, version, embedded banner, SHA-256
and adjacent INI. All are Windows console subsystem images. MyNES
uses its own software processor and stripped binaries. Check its PE
imports and twelve x64 integrations. For the other software builds
check the software timing symbol and absence of WHP imports. For all
three native builds verify_machine_links.cmake checks the Machine
and executor entries, hypervisor and emulation imports, and absence
of software CPU and FPU constructors. Only those three import the
VP run entry. The common consumer refers to 154 declarations. The
same x64 object linked and ran against both implementations. Repeat
the [ABI controls](t594-s169-contract.md#focused-verification-procedure)
at both widths. No execution-mode selector in any consumer.

## Worker ownership

Repeat the [AT failure sequence](t594-s170-at.md#evidence-and-limitations)
against the current service session link. Wrap executor create, run
and destroy. Before acquisition, after real creation, and with the
first destruction refused, no guest run occurred. Two acquired
executors released exactly once. Both AT lifecycle integrations pass.

Repeat the [notebook probes](t594-s171-receivers.md#worker-failure-and-final-release)
on the same S171 diagnostic binaries, matching the original traces.
In each product mode 0 stops before acquisition and mode 1 after a
real VP. Both report failed start despite orderly monitor exit.
Mode 2 withholds release on the first refusal and frees once on retry.
Mode 3 refuses both attempts and retains ownership to process exit.
Both cleanup failures give exit 1. No silent retry as software or
claim of recovery after permanent failure.

MyRaidenII checks both construction rollback and normal shutdown.
The borrowed executor is no longer cached across failure. Retain
devices, audio and storage on executor failure. Retry the remaining
operations after join and unbind. No V30 WHP target. Both widths
match db1f73fa40511ae0 after 2000000 instructions. Staged and
deployed Console probes pass. Gameplay and sound fidelity remain
outside this check.

## Guest acceptance

- AT x86, x64 and WHP pass Console A prompt, echo, two pauses with
  resume, exit and the separate Window capture. The two BMP hashes
  are the cursor phases classified in [S172](t594-s172-pio.md).
- My5160 and My5170 advance to floppy settings and MyDeskPro386 to
  hard disk settings on Enter at the full DOS Setup prompt. Standard
  x64 Soft, original media with overlays, two pause acknowledgements
  around resume and clean exit. No WHP variant for these PCs.
- MyOB300 x64 Soft and WHP reach complete Main at CRC 302f07c5 on
  initial start, reset and stop/start. Send the Window chord. In
  separate runs inspect Microsoft Word Document1 after Enter.
- DSTN MyPC110 x64 Soft and WHP each pass empty CMOS setup with two
  Enter inputs. Check 128 bytes, equipment 25h or 27h and checksum.
  Reuse each guest's own saved CMOS with no setup keys for three
  starts including reset and stop/start. Check Starting PC DOS and
  Digitizer 68a22286 separately. Preserve original media, settings,
  pause, resume and exit. No TFT qualification.

The WHP profiles expose host ISA and x87. Strict reload and the
bounded repeated-input policy apply only to the PC110 host profile.
Historical Soft timing stays mandatory. The [paired review](t594-s172-review.md)
retains timing-dependent extra floppy reads, timestamp differences,
AT echo and PC110 pre-DOS regressions. No claim of identical faults
or hardware timing. The full comparisons are the serial S172 runs
on these exact PC binaries. No shared or PC input changed after them.

## Verification and inherited budget

| Check | x64 | x86 |
| --- | ---: | ---: |
| Full unit suite | 736 | 730 |
| Specialized direct compilation, zero deferred | 544 | 519 |
| Full external integration including native | 60 | Outside scope |
| Independent Base, Soft, X86-NXVM | 10 + 193 + 222 | 10 + 193 + 222 |
| Independent WHP | 7 | Outside scope |

No skipped rows. The independent total is 857. Do not add overlapping
suites as unique cases. All 16 source and test manifests matched
including file inventory. The eight P57 trees match 0a3df3fc1.
Review of eight implementation and test paths against d915cf78f
counts 152 additions and 36 deletions. No new Shared dependency.
The [App sweep](../../../myraidenii/etc/evidence/t594-s173-release.md#similar-issue-sweep-and-closure-check)
records every production owner and the check for ignored status.

Repeat the [S172 DOS fixture](t594-s172-input.md#myob300-dos) on the
actual Soft executables after the other tests ended. One serial sample
per width, x64 first. Both confirmed Standard, echoed all 14 inputs,
returned the file size and free space and paused in 16 ms. No Windows
or RDP timing from this run.

| Soft | DOS prompt ms | Longest key ms | File shown ms | First DIR to prompt ms |
| --- | ---: | ---: | ---: | ---: |
| x64 | 18000 | 156 | 94 | 1500 |
| x86 | 24812 | 188 | 109 | 1953 |

Both exceed the 1000 ms first DIR target. The remaining interval after
file display dominates. The current WHP result cannot satisfy either
Soft requirement. One sample per width is a threshold check only.
Keep the original budget and timing requirements. The [T proposal](../../proposals/m5-x86-execution-latency.md)
requires an owner decision for closure with this miss. The WHP
coverage and 19-file inventory are independently verified.
