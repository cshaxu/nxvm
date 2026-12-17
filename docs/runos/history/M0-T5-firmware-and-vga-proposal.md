# Firmware and VGA

Archived T5 proposal under the [common contracts](../proposals/shared-reuse.md).

**Entry** — Verified Board routes and approved firmware inputs.

## Proposed stages

Qualify system and VGA ROM provenance, build inputs, hashes, reset mapping and
option ROM discovery. Check serial progress, ordered VGA access and keyboard
interaction.

Require correct memory reporting, the expected no-boot-device outcome, reset
back to POST and clean stop. An unidentified ROM or a silent hang blocks M0.

## Work within the active stage

Review system and video ROM provenance separately. Prepare serial and VGA observers against the same boot markers. Join before boot.

**Exit** — Repeatable diskless POST, VGA, keyboard, reset and clean shutdown. Measure time to POST and stop latency.
