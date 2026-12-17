# App and Machine

Archived T1 proposal under the [common contracts](../proposals/shared-reuse.md).

**Entry** — Td S4 dependency graph rechecked on the admission revision.

## Proposed stages

Use the existing root provider and an App-local Windows x64 target. Check link
maps, capability failure before acquiring media and the same consumer object
against both Machine providers. Production must exclude the Soft CPU and FPU.

Bind 128 MiB, a reset alias and a synthetic ROM. Verify a guest-written
signature, HLT, a second reset, partial creation failure and cleanup retry. No
external firmware or disk.

## Work within the active stage

Build and link inspection can overlap synthetic ROM fixture preparation. Join before running the same consumer against both providers.

**Exit** — Signature, HLT and reset on a real VP, with startup wall and CPU time.
