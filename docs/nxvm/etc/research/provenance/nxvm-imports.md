# NXVM Import Index

## T564 S1 Canonical SoftPC Frame Import

Owner-authorized MIT transfer from SoftPC
`dfc85aac4387600033d3ed11d7fb26e74b9eb631`: exact same-path src/test pairs
for lib, emulator, x86-debug and x86-ibmpc. Preserve all notices; no sibling
App, recovered implementation, protected input or binary is imported. The
canonical roots stay unmodified; receiving PC/NES adapters adopt RGB32,
four-slot exchange and direct Console production in their own owners.
Root test infrastructure retains its stronger local dependency checks.
The [task proposal](../../../proposals/m5-softpc-rgb-frame-import.md) records
the exact receiving scope and qualification predicate.

## T561 S1 Canonical SoftPC Split

Owner-authorized project MIT import from SoftPC
`3af1955932fcb9e61ceec3456493580e316a12c9`: src/test pairs for lib, emulator,
x86-debug, x86-ibmpc and x86-nxvm. Lib/Emulator are already identical. Old
src/x86 tools and Product are replaced by the three split packages without
changing their canonical bytes or source notices; Core receivers adapt their
namespaces and NXVM capability/lifetime boundary. No protected input or App
source is imported. [S1 evidence](../../evidence/t561-s1-softpc-ten-tree-import.md)
records exact file counts, normalized code review and verification.

The NXVM copyright holder authorizes imports into this repository under the
root MIT License. The source foundation is NXVM commit
`6d6b7d70ab6ed83ab973d27aeea6db88f4e87e4f`; its original complete M1 manifest
covered 75 `src/` files copied byte-for-byte, excluding guest media, payloads,
Bochx, root build files, and upstream documentation.

M3--M5 then moved or adapted those units into the current `core/`, `vm/`, and
`vdm/` ownership model while preserving source notices. Each import/move commit
records the source and destination paths, authorization, changes, and focused
verification. The detailed per-unit manifests were consolidated by M5 T208 to
avoid treating migration paperwork as current architecture; they remain
recoverable from Git history. Future `mantle/` or `dos/` work must identify
whether it derives from NXVM or is project-owned before admission.

For an exact unit record, use `git log --follow -- <current-source-path>` and,
when needed, `git log --all -- docs/etc/research/provenance/`. New imports must record the
same facts in their commit and in this index's next bounded update. The current
distributable notice set is [`THIRD_PARTY_NOTICES.md`](../../../../../THIRD_PARTY_NOTICES.md).
Independent third-party notices still require a separate review before import.

## T539 S12 Project-Owned BIOS Recovery

Owner-authorized recovery from this repository's historical revision
`1cf34c1f452f4e76b7a6e88eccb0953c70ba9cd9`,
`src/vm/profile/default_profile/firmware/{bios.h,fdc_firmware.h,hdc.h,qdkeyb.h,rtc_firmware.h,post_firmware.h}`
and the keyboard tables in `bios.c`, into `src/app-nxvm/firmware/`.
This is the owner's MIT source, not third-party ROM reverse engineering.
Copyright notices are retained. C-string assembly becomes readable guest
assembly; a standalone builder emits ROM templates and code, not host BIOS
services. The source README maps units; [S12 evidence](../../evidence/t539-s12-fdc-drive-status.md)
records byte comparison, subsequent protocol corrections and verification.
Raw vendor ROMs are excluded; executable publication follows the explicit
owner exception in the source policy.

## Canonical Shared Library

M5 T530 initially imports the project-owner-provided shared library from
SoftPC commit `3cabea6a6a0ce931a5480f3549599ebb74f3681d`, source path
`src/lib/`, to this repository's `src/lib/` byte-for-byte. M5 T531 S2 then
replaces that entire 93-file corpus byte-for-byte with the clean
`e140ec55bbc4cd40956948e57e58dc678e54f699` revision after its exact source
review. Both source revisions are project-owned MIT material and carry no
independent third-party notice. These imports exclude every other SoftPC path,
including app/MVDM code, tests, firmware, media and binaries. T530/T531
evidence records consumer adaptations and verification.

M5 T531 S10 replaces the same complete 93-file corpus byte-for-byte with
SoftPC commit `2ea35ce87bb538a6cc520be1353641a99a94d427`, revision
`shared-t55-s20-p2`. The source remains project-owned MIT material with no
independent third-party notice. The import again excludes every SoftPC path
outside `src/lib/`; its unrelated working-tree asset change is not an input.

M5 T531 S11 replaces the complete corpus byte-for-byte with SoftPC commit
`987d82e5e87559a00b910a21d2c715d4b844dcae`, revision
`shared-t55-s21-p2`. This 94-file project-owned MIT corpus renames the neutral
`ui-*` component roots to `kvm-*`; it remains free of independent third-party
notices. The import excludes every SoftPC path outside `src/lib/`, including
the unrelated dirty `assets/binary/softpc.ini` worktree asset.

M5 T535 S2 replaces the complete six-tree Lib/Common/x86 source-and-test
corpus byte-for-byte with SoftPC commit
`1c5a47146dd4fd87b09423b7a7b960becb50cd67`. The project-owned MIT import is
`src/{lib,common,x86}` and `test/{lib,common,x86}` only; it excludes SoftPC
App/MVDM code, firmware, binaries and the unrelated dirty media worktree.
The 97-file Lib adds the neutral PCM audio component, Common corrects one
presentation-state rule, and x86 is unchanged. The exact inventory and
verification are recorded in [T535 S2 evidence](../../evidence/t535-s2-canonical-six-component-import.md).

M6 T41 S12 updates only the canonical audio slice from clean SoftPC commit
`df9d1cf8`: `src/lib/audio/{stream.c,stream.h,linux/stream.c,win32/stream.c}`,
`src/lib/types/win32/audio.h`, and
`test/lib/{audio_stream_smoke.c,audio_native_smoke.c}`. The pre-existing public
`stream_interface.h` is retained byte-for-byte. This is project-owned MIT code
with no independent notice; it excludes every SoftPC App, test outside the two
listed conformance tests, firmware, media, binary, or product asset. The exact
parity, platform-boundary, manifest and dual-architecture unit evidence is in
[T41 S12 canonical audio refresh](../../evidence/m6-t41-s12-canonical-audio-refresh.md).

M6 T41 S13 imports the one-line Raw-CRT negative-fixture correction from clean
SoftPC commit `2ef228f8`, `test/x86/verify_negative.cmake`: its probe calls raw
`memcpy` rather than the permitted `lib_memory_copy` facade. The source remains
project-owned MIT material with no independent notice. The S13 audit treats
NXVM as the canonical corpus; it does not replace NXVM-only manifest revisions,
test aggregation, or documentation merely for byte parity. The complete
six-component comparison and dual-architecture verification are in
[T41 S13 Raw-CRT reconciliation](../../evidence/m6-t41-s13-softpc-raw-crt-reconciliation.md).

M5 T538 S4 imports the reviewed project-owned Console repair unchanged from
SoftPC b79769c19b9b69d2c751fad942f4bc3a1490e7c2. Same-path transfer updates
src/lib/console-broker/win32/console.c, src/lib/README.md, both Lib manifests,
test/lib/console_broker_display_smoke.c and lib_console_io_contract_smoke.c.
Existing MIT authorization and notices are retained; no recovered-machine or
third-party unit is introduced. The other four roots already match unchanged.
[S4 evidence](../../evidence/t538-s4-console-import.md) records the full 227-file
six-root parity, tests and receiving artifacts.

## T538 S5 Shared Input Reset Import

Owner-approved unchanged transfer from SoftPC
40da7d0059c97e7f3a5026d16c128417e48e74b7; twenty same-path units are enumerated in
[S5 evidence](../../evidence/t538-s5-input-reset-import.md). Existing neutral
project-owner MIT corpus; no independent notice, recovered-machine source or
protected asset is imported. Source/test manifests and both receiving Apps
are verified together; sibling checkout is not a runtime dependency.
The owner subsequently approved a local test-only boundary correction for
SoftPC to import. No imported production source is changed; evidence enumerates
the eight differing test paths, including deletion of the cross-owner fixture
and admission of INPUT_RESET in the native retirement regression.

## T539 S15 Video Extraction

Project-owned MIT source at 8831f05c5, app-nxvm/devices/vadp.c/h and the copied
values in display_interface.h, moves to x86/devices/video. Existing copyright
notices are retained. Original owner tests move from test/app-nxvm/unit/core/
devices to test/x86/devices/video; board-only cases remain NXVM-owned. This is
an owner-approved internal extraction, not imported emulator or vendor code.
The [S15 evidence](../../evidence/t539-s15-video-extraction.md) identifies the
transport, typed-memory, construction and verification changes. No original
commercial ROM, media or generated firmware byte source enters Shared.

## T539 S16 FPU Extraction

Project-owned MIT source at c0722284b, app-nxvm/devices/fpu.c/h and
fpu_interface.h, moves to x86/devices/fpu. This is an owner-approved internal
extraction, not new third-party source or expanded x87 implementation.
Arithmetic and timing function bodies retain the original algorithms; opaque
lifetime and CPU pairing ownership replace the machine-private connection.
[Evidence](../../evidence/t539-s16-fpu-extraction.md) maps the original
cases, independent tests and completed receiving verification. No asset enters
the Shared source/test corpus.
# T547 S1 — SoftPC shared-test reconciliation

- Source: project-owned SoftPC commit `c6413911`.
- Imported paths: `test/register.cmake`, `test/lib/CMakeLists.txt`, and
  `test/lib/console_broker_display_smoke.c`.
- Reason: private CTest work directories, a narrow native-desktop resource
  lock, and host-actual viewport capture make independent shared test runs
  reliable without changing runtime behavior.
- Authorization: root MIT project policy; no third-party notice, firmware,
  media, ROM, INI, binary or App source is imported.
- Reconciliation: NXVM retains its newer T546 `src/x86`, `test/x86` and
  `test/ibmpc` repairs rather than replacing them with SoftPC's older paths;
  `docs/nxvm/etc/evidence/t547-s1-softpc-eight-component-reconciliation.md`
  records the path-level disposition.

## T562 S1 — Committed SoftPC Audio And Shared Quality

- Source: project-owned SoftPC `44cad54822316ca57fb66f937607db29b80bf3f1`.
- Exact initial transfer: src/test Lib, Emulator, X86 Debug and X86 IBM PC.
  Export uses Git archive, not the sibling working tree; every copied file
  was SHA-256 compared before local repairs. Upstream uncommitted heartbeat
  and Sound Blaster changes are excluded.
- Root MIT owner authorization and existing notices are preserved. No App,
  recovered-machine source, firmware, media or third-party payload is imported.
- Derived changes: formatter/path/failure contracts and owner/project naming;
  direct MyNES PCM receiver. X86 Core/NXVM names change locally, not by import.
- [Evidence](../../evidence/t562-s1-shared-import-quality.md) records the
  baseline, finite repair ledger and receiving qualification.

## T563 S9 — Committed SoftPC Eight-Tree Transfer

- Source: project-owned SoftPC `4a675c00390af2efb9adb9c5d0607d569ab0ba05`.
- Transfer: same-path source/test pairs for Lib, Emulator, X86 Debug and
  X86 IBMPC, from a committed archive with byte/hash inventory. Root test
  registration is adopted; production-owner test checks are merged into the
  stronger six-package receiving infrastructure rather than weakening it.
- Root MIT owner authorization and existing notices are preserved. No App,
  firmware, media, third-party payload or sibling artifact is imported.
- Actual X86 NXVM/MyNES callers are adapted locally; X86 Core CPU work remains
  intact. Known input-ownership cleanup awaits the owner's second upstream
  import. [S9 evidence](../../evidence/t563-s9-shared-import.md) distinguishes
  native MIDI classification from actual endpoint qualification.

## T563 S10 — Base Input Ownership And PCM Gain Transfer

- Source: project-owned SoftPC `1451522f42efc8152d4d4e75fbf97f80015e297b`.
- Same-path unchanged transfer: `src/{lib,emulator,x86-debug,x86-ibmpc}` and
  matching `test` packages, exported from committed Git objects. Root helper
  files are unchanged upstream; stronger local receiving checks remain intact.
- Root MIT owner authorization and existing notices are preserved. No App,
  recovered implementation, firmware/media or sibling artifact is imported.
- Base is the sole input-vocabulary owner. Actual X86 NXVM/MyNES callers adopt
  its names without aliases or algorithm changes; X86 Core remains untouched.
  Native PCM gain applies before channel conversion, on the existing worker.
- [S10 evidence](../../evidence/t563-s10-shared-import.md) records canonical
  hashes, whole receiving qualification, current ten artifacts and limits.

## T562 S3 — Selective Executor Heartbeat Correction

- Source: project-owned SoftPC `7a523a42663f6fb236d6c0a99d89448b084f5bf2`.
- Selective derivation: `src/emulator/machine/machine.c` parking/continuation
  gate and `machine_interface.h` callback contract; same-path
  `test/emulator/machine_wait_smoke.c` heartbeat assertions; independent
  failure/disposal counters from `test/x86-ibmpc/product/entry_smoke.c`.
- Root MIT owner approval and existing notices remain intact. No App/Compat,
  recovered DSP, firmware, media or independently licensed source is copied.
- Local additions retain the newer request failures, Debug finalizer, direct
  composition and real long-name tests. Other vocabulary/gate changes are
  derived locally. [Correction evidence](../../evidence/t562-s3-correction.md)
  records the exact scope, receiver tests, counts and limits.

## T587 S1 — Minimal Break Identity Import

- Source: NTVDM64 project-owned MIT commit
  `70e829d880cf897a340af6791c1343b9238748af`; owner approved selective import.
- Source `src/lib-nxvm/{base/input_interface.h,base/win32/input.c,types/win32/input.h}`
  maps to the same paths under `src/lib/`. Four lines add Break identity,
  native VK_CANCEL mapping and its Types alias; existing include paths stay.
- No older Window implementation, App code, media or firmware is imported.
  Receiving tests extend existing fixtures locally rather than copying App tests.
- See [T587 history](../../../history/M5-T587-break-input.md) for verification.

## T587 S3 - Byte-exact SoftPC Eight-tree Refresh

- Source: project-owned MIT SoftPC commit
  `dfe955eb885e66c5549b6cd7823bb262af83ab69`, owner-approved on 2026-11-15.
- Same-path source and destination: `src/{lib,emulator,x86-debug,x86-ibmpc}`
  and `test/{lib,emulator,x86-debug,x86-ibmpc}`; all 296 files are copied or
  retained byte-identically, including eight manifests and existing notices.
- No SoftPC App/Compat, proprietary implementation, firmware or media import;
  no new independent license notice. X86 Core/NXVM packages are unchanged.
- Console restoration, build timestamp refresh and test scheduling retain the
  upstream implementation. [S3 evidence](../../../history/M5-T587-softpc-eight-tree-import.md)
  records receiving qualification and publication.

## T587 S5 - Byte-exact SoftPC Token-contract Refresh

- Source: project-owned MIT SoftPC commit
  `4cd56d018abd5328f0578dbfe0b7524f4bcfcce4`, owner-approved on 2026-11-18.
- Same eight source/test trees as S3, 296 files byte-identical, including
  manifests and notices. Lib has no content change from the receiving baseline.
- Emulator owns monitor tokenization; X86 IBMPC forwards borrowed tokens and
  X86 Debug retains its separate command grammar. X86 NXVM, PC110 and MyNES
  receiving adapters are migrated locally, without an upstream fork.
- No SoftPC App, proprietary code, firmware or media imported. See
  [S5 evidence](../../../history/M5-T587-token-import.md).

## T623 S7 Public verifier refresh

Owner-approved MIT import from SoftPC 9dbc5b74789b5defc113fec562b4ad1dbcb19cc9
and its S6-compatible working snapshot. Same src and test paths for Lib,
KVM, Emulator, x86-debug and ibmpc-product. Preserved notices. No media
or product implementation imported. See [tree IDs](../../../../../tools/nxvm/shared_baseline.json)
and [comparison and Windows evidence](../../../history/M5-T623-io.md).
