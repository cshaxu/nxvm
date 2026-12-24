# Shared SVGA device and VBE BIOS

M2 T32 after [T31 optical](../proposals/m2-optical.md), before Vista Setup.
[Queue](../states/QUEUE.md#m2-implementation) owns order. Reconcile the T31 exit tree against the audited 5c94fbb593
baseline before implementation. Target Windows x64 WHP with 32-bit x86
guests. Retain the shared host ABI matrix and PAE coverage.

## Outcome and scope

Move both the reusable SVGA implementation and original VBE option ROM
source, generator, build targets and matching tests into x86-nxvm. One
opt-in adapter extends existing VGA. RunOS is the first production user.
A standalone package fixture must operate it and build its ROM without
any App source, installed disk, Emulator or backend-private dependency.
No new historical product binding, new GPU model, display ABI revision,
NT6 driver, acceleration or retro timing changes. Preserve the
[T25 disposition](../states/TODO.md#t25-display-follow-up) and
[T26 RunVBE identity](../history/M1-T26-devices.md#s6-runvbe-identity).

## Dependency audit

Paths below are relative to src/app-runos unless qualified. The
[S18 audit](../history/M1-T25-native.md#s18-display-ownership-and-entry-audit)
found one production consumer. Current dependencies explain why moving
files alone would leave a product-specific component.

| Current owner or dependency | Coupling to remove or retain |
| --- | --- |
| board/display_interface.h and board/display.c | runos_surface combines Board and PIC pointers, workspace, viewport, interrupt enable, pixel storage, palette and mode state. runos_display also embeds the App PCI function. Separate the register machine from the PCI and UI owners. |
| machine/session.c, machine/driver.c, machine/console.c, product/main.c and product/controls.c | Session supplies aligned VRAM and Board. Driver, console and product code directly read or write chip fields for timing, capture, logging and hints. Replace field reach-through with device operations and a borrowed raster view. Retain policy in RunOS. |
| machine/scanout.c | Mixes packed pixel reading, RGB conversion and comparison with KVM frame storage, heartbeat and input scheduling. The adapter describes the pixel format without KVM types. Keep host paint and dirty publication in RunOS. |
| board/power.c and firmware/acpi.c | PIC source and ACPI routing agree on IRQ11 and slot 3. Keep routing and viewport notification in RunOS. |
| firmware/vbe.asm and firmware/vbe.h | NASM checks 5255:0004, embeds the slot selector 80001800h, 16 MiB limits, OEM text, mode and EDID data. It chains the original INT 10h handler and provides both protected interfaces. Extract build-time profile inputs and retain the guest ABI. |
| firmware/firmware.c and firmware/fwcfg.c | RunOS publishes genroms/vbe.rom alongside the existing VGA image and ACPI files. Preserve file capacity, absence behavior, load order and one hook. |
| addon/common/vbe.c and addon/winnt | Guest parser, RunVBE INF and miniport bind the existing ID. The fallback uses AX=4FF0h and BX=5256h. RunGuest consumes notifications. None link into the host or become shared firmware. |
| src/x86-nxvm/board-base/machine_display.c and chips/video | Existing VGA window, planar/latch and DAC ownership. Reuse them. No global EGA or C&T reroute. |
| src/app-runos/CMakeLists.txt and tools/runos/vbe.cmake | runos-vbe currently inherits product flags. One raw image is converted to a C array with a reserved checksum byte. Move generation and compilation to the package. |
| test/app-runos/CMakeLists.txt | DDC, firmware and Soft checks share the ROM object. BAR, control, draw and scanout checks reuse App objects. Retarget them without duplicate compilation or lost fault probes. |

## Target architecture

This candidate extends the [existing partition](../design/ARCHITECTURE.md#vbe-ownership) to include BIOS ownership. Update the architecture record at the S4 cutover. RunOS continues to own ROM selection and loading.

1. **Device.** Add an opt-in x86-nxvm chip target under
   src/x86-nxvm/chips/svga with a narrow _interface.h boundary. One
   instance owns mode, pitch and origin in pixels, bank, period, pending
   flip, sequence and candidate restore validation. Use scalar and
   borrowed storage types. No Machine loop, PCI bus, Board pointer,
   PIC, Session, KVM types or host window API in the chip.
2. **Board.** Reuse board-base VGA aperture and DAC services. Translate
   device changes into bank mapping on the owning Machine thread.
   Keep the existing PCI bus, BAR registration, decode, IRQ wiring,
   memory provider and relocation lifetime with RunOS. Use the existing
   Machine callbacks. No new generic bus framework or per-pixel dispatch.
3. **Presentation.** The chip supplies a read-only raster with origin,
   dimensions, stride, format and optional palette. Consume it within
   the current capture, never across decode changes, reset or teardown.
   Keep one aligned 16 MiB allocation for BAR0 and banked views. The
   session owns storage through final unmap. WHP retains direct ordinary
   pixel access. No direct mapping of register effects. Keep conversion
   and dirty comparison fused where splitting would require another pass.
4. **Firmware.** Add an optional firmware/vbe target under src/x86-nxvm
   with package-local NASM source, image recipe and byte-array interface.
   No reverse include, compiler property or build dependency on RunOS.
   Give firmware and device a common reviewed register layout. Validate
   mode descriptors against the device limits. The guest reads runtime
   PCI BAR assignments. Never bake relocated addresses into the image.
5. **Composition.** Supply PCI identity, BDF, permitted geometry and
   memory, branding, mode preferences and extension flags as profile
   inputs. Keep live monitor/workspace policy and IRQ wiring outside the
   chip. The shipped profile must keep slot 3, 5255:0004, RunVBE strings,
   OEM discovery, existing EDID behavior and viewport protocol.
   A second test-only profile changes BDF and identity with workspace
   notification disabled. Prove ordinary VBE operation and rejection of
   an absent or mismatched endpoint without creating a second product.

### Register and lifecycle invariants

- BAR0 stays prefetchable. Validate the complete access range, reject
  wrap, preserve fallback access, direct mapping, read span and revoke
  before rebinding. Never clear VRAM on a preserve-memory request.
- BAR1 is 16 bytes of I/O. Share mode, pitch and origin. Keep +12
  workspace/viewport and mask, enable, synchronize and acknowledge
  semantics in the App adapter. Preserve tagged hints, latest value,
  deassertion and byte-lane reads. No IRQ on the fixture without a sink.
- BAR2 is 32 bytes of extended I/O, distinct from retired MMIO.
  Preserve 64 KiB bank mapping, bank zero behavior, period bounds,
  deferred origin with zero sentinel, sequence and restore validation.
  Only aligned dword writes mutate the current register contract.
  Preserve immediate updates cancelling pending flips. Retrace commits
  a pending origin once and advances sequence. Machine supplies time.
- Capture exact cold, warm and decode transitions before extraction.
  Check invalid writes leave state unchanged, correct bank revocation,
  VGA recovery, absent interrupt source, reset with a pending flip,
  partial installation failure and destruction with no stale references.
  Do not infer a wholesale register clear from the term reset.

### Build and firmware invariants

Keep the current 8192-byte extension, 55 AA 10 header, final checksum,
interrupt chain, protected-mode offsets and checksums. The BIOS is the
original extension only. Leave stock SeaBIOS and VGA binaries untouched.
Move the generator beside its inputs and make all NASM includes,
profile data and generator dependencies explicit. Produce one image per
distinct profile and one linked object per compatible ABI and build
configuration. No generated binary in Git. Require NASM only for selected
firmware consumers. Keep legacy targets free of new ROM or SVGA linkage.
Compare the default image byte-for-byte with the existing artifact where
available. Explain every difference and require guest-level equivalence.
Keep firmware injection and fw_cfg outside the package. Follow the
[source policy](../etc/operations/policy/source-policy.md).

## Candidate S sequence

Each row names its prerequisite, candidate P groups in order and exit.
Allocate actual P by target and delivery. Do not merge Shared and RunOS
ownership. At each implementation exit apply the [queue scope](../states/QUEUE.md),
publish the [manual preview](../README.md#preview-delivery) and reconcile
affected coverage. Keep all eight frozen trees at the then-accepted pin.
Windows only. Shared changes expand affected builds, units, independent
package checks and required releases. Only RunOS integrations execute.

| S | Candidate P groups | Exit and stop conditions |
| --- | --- | --- |
| S1 contract inventory after T31 | RunOS admission and ledger → characterize register and ROM contracts with existing tests → review manifests and consumers | Pin current sources, image digest, modes, ABI, traces, fixtures and comparable performance evidence. Stop on unresolved identity, T31 changes or missing baseline. |
| S2 device extraction after S1 | Shared chip and mirrored unit target → RunOS replace state, port logic and direct field access → review App and package coverage | Single working path, independent chip tests, no shadow registers or product dependency. Check BAR1/2, palette, restore, invalid inputs, phase and ordering. No unused second implementation. |
| S3 aperture and scanout after S2 | Shared raster and bank boundary with focused tests → RunOS memory routes, Board wiring, capture and teardown → verify mapping and performance | Prove relocation, aliasing, revocation, no pixel exits on direct writes, identical colors and frame ordering. Stop on an extra frame copy, stale mapping or legacy linkage. |
| S4 BIOS extraction after S3 | Shared ROM source, profile and generator with package tests → RunOS consume image and remove old recipe → audit graph and independent fixture | Build and exercise both profiles. Verify option ROM chain, VBE and PM entry points, fallback, checksum and selective rebuild. No App-owned VBE BIOS copy or NASM requirement on unrelated products. |
| S5 integration and closure after S4 | RunOS guest and package verification → address proven defects by owner → evidence, eight-area review and handoff to Vista | Reconcile the ledger against the actual release, installed disks and optical boot. Block on lost behavior, missing proof or unexplained regression. Reuse eligible results and do not rerun for archival. |

Keep each intermediate tree buildable. When P ownership requires adding
a shared provider before switching an App, stage the switch as a bounded
handoff in the same S. Do not ship dual production paths or leave an old
copy at exit. Move device assertions to test/x86-nxvm, retain PCI, driver,
firmware loading and real guest assertions in test/app-runos. Update
package manifests, owner selection, independent build and test discovery.
Inspect compile, link and test inventories for repeated work, including
the Soft link consumer and the observable Board graph.

## Convergence ledger

Freeze the following rows at S1 against the actual T31 exit. Track row
IDs and observations in the single task history at admission. Each
unit is one named operation or transition per applicable profile and
caller. Record preconditions, command, resulting state or pixels,
timing, failure evidence, owner and test or receipt. Start unverified.
Use accepted with direct proof, inapplicable with reason, deferred with
named receiver and admission route only outside scope, or blocked with
cause and owner. Log evidence-backed scope refinements before work.
No missing, blocked or deferred in-scope item at closure.

| ID | Frozen coverage and proof owner |
| --- | --- |
| D | Shared units. Mode limits, 8/16/32-bit layouts, pitch, origin, bank boundaries, DAC, restore, retrace and every register lane including invalid ranges. |
| M | RunOS BAR and Machine tests. Relocation, decode off/on, bank and linear alias, direct and fallback pixels, reset and teardown, with and without disk. |
| F | Shared ROM and RunOS callers. Inventory every implemented 4F00h–4F0Bh subfunction, 4F15h, 4FF0h, both PM interfaces, legacy chain, absent PCI and unsupported returns. Retain [caller evidence](../history/M1-T25-native.md#s23-vbe-caller-acceptance) and scope limits. No expanded conformance claim. |
| G | RunOS guest integration. DOS real and protected calls, all shipped modes, banked/linear writes, save/restore, page flip, DDC, VGA return and reboot. Check T31 optical boot through the existing Setup screen without installing Vista. |
| N | RunOS installed SP2 and XP SP3 on Overlay. Verify RunVBE and RunGuest, animated cold boot, first interaction, fixed and adaptive resize, fullscreen and restore, pointer, pause/resume, restart, final VGA and actual power-off. Observe stock fallback separately. |
| B | Shared and RunOS build owners. Standalone package without App sources, independent firmware fixture, both supported host widths where applicable, release graph and hashes, no added legacy dependencies. Verify unchanged frozen trees and remove obsolete build inputs. |
| P | RunOS performance. Use the [existing scorecard](../states/TODO.md#m1-performance-follow-up) and matched release evidence. Record VP exits, direct writes, CPU, frames, memory passes, cold Start, early and settled power-off, resize p50/p95 and drops. State uncertainty and retain failures. Avoid extra control builds. |

Keep all five approved disks and the free-space floor. No guest driver
replacement or new media requirement. Check before/after identities,
temporary output cleanup, the [eight gates](../../rules/CODING.md#eight-review-gates),
commit ownership and actual remote before closure. No change to the
Vista, Windows 7, WDDM, GPU or Aero acceptance requirements.
