# RunOS T25 display proposal

Archived scope. The owner-approved [closure](M1-T25-native.md#t25-closure)
replaces the outstanding holds below. The separate [NT5 proposal](../history/M1-T26-devices-proposal.md) remains queued.

## Display decision ledger

[S8](../history/M1-T25-native.md#s8-standard-display) retired the ATI
experiment. One storage-independent VGA adapter, VBE firmware and the
independent NT5 add-on are the current path. Keep the historical research
as evidence only. Preserve S1–S16 results and failed samples in
[history](../history/M1-T25-native.md). No second display or guest-specific
hardware selection. Distinguish VGA fallback, firmware, inbox and add-on paths.

## T25 remaining sequence

Resume only after the repository handback. Admit one S at a time. Keep
S8 suspended as the original acceptance obligation. Use one brief per S,
target-specific P commits, mirrored tests and a [preview](../README.md#preview-delivery)
at implementation exits. Keep other Apps' integrations out of RunOS work.
Plan changes to Shared separately by actual affected consumers. No frozen
tree changes. Each S records inputs, failures, measurements and residuals.

### S17 reliability and retirement

- Inventory remaining retired GPU references across implementation, tests,
  build and packaging, diagnostic scripts, fixtures and active documents.
  Delete dedicated leftovers and stale directions. Preserve shared VGA,
  PCI and device-independent assertions. Prove absence in the live graph
  and distinguish archived evidence from active instructions.
- Trace SP2 Machine errors from [S10](../history/M1-T25-native.md#s10-independent-vbe-add-on)
  and [S13](../history/M1-T25-native.md#s13-interactive-resolution).
  Capture the first failing VP return, reset, mapping and device state.
  Track stale shutdown logos across RunVid release, VGA selection, final
  scanout and frame publication. Verify guest pixels and S5 independently.
- Trace XP startup oversize through saved guest mode, DDC preference, DPI,
  work area, chrome and first settled viewport. Verify fitting and restore
  on small and scaled hosts, real focus transfer, capture loss, mouse
  edges, fullscreen and mode 13h window replacement. Preserve Fixed.
  Distinguish probe mistakes from product bugs. Record root cause and
  repair with regression evidence. Non-reproduction alone is unresolved.

### S18 shared display contract

Audit actual VGA and Board consumers. Apply the [ownership split](../design/ARCHITECTURE.md#vbe-ownership).
Inventory each service, subfunction, mode and calling convention against
[VESA VBE Core 3.0](https://pdos.csail.mit.edu/6.828/2012/readings/hardware/vbe3.pdf).
Record requirement class, implementation owner, reported flags, real
effects, failure state and test evidence in the T25 history. Start from
vbe.asm and S10, including the OEM bridge. Prove one authoritative mode
state and unchanged legacy defaults before moving reusable behavior.

### S19 complete core services

Implement and verify 4F00h through 4F09h and 4F0Bh across the declared
mode set. Cover discovery, mode set/get, preserve-memory semantics,
custom CRTC timings and pixel clocks, full state save/restore, real banked
and linear access, pitch, immediate and scheduled display start, retrace,
stereo controls where specified, DAC and palette. Test real effects,
bounds, timing, reset and unchanged state on rejected requests. Cover
DDC/EDID separately. No successful stub or unreported gap. Keep optional
facilities explicit and require owner disposition for any unmet scope.

### S20 protected mode and interoperability

Complete 4F0Ah compatibility and the distinct VBE 3 protected-mode entry,
initialization and selector handling. Verify actual real and protected
mode callers, state round trips, bank boundaries, page flips, timing and
pixel equality. Check DOS, Setup VGA, both NT5 drivers, firmware fallback,
restart, repeated VGA to linear transitions and back, BAR relocation,
revocation, direct writes without pixel exits and teardown. Keep the
SP2 bridge until an equivalent working route is proved. Every service row
needs evidence before claiming completion. Distinguish supplemental
standards from VBE Core.

### S21 performance and S8 disposition

Run the [release protocol](../design/PERFORMANCE.md#t25-release-measurements)
on the final candidate. Reconcile reliability cases, complete service
inventory, historical thresholds and seven gates. Submit the S8 decision
with both systems and hand off only explained residuals. Missing evidence,
unresolved required faults or unmet S8 minima block closure unless the
owner explicitly revises the requirement. No silent move to paired trials.
