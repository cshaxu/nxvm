# T594 S59 - Enhanced FDC startup contract

Baseline 2280b4f23; S54 captured actual DOR/data/status traffic. The current
chip still accepts only the Intel command grammar. A 12h byte is treated as
an invalid one-byte command, publishes D0h and result 80h, and prevents the
BIOS from submitting its parameter. Thirteen command-ready timeout loops
were observed in S54; current native receiving must recheck the practical effect.

## Authority and bounded design

SMC FDC37C665IR/FDC37C666IR datasheet, archived externally, SHA-256
6BADCD602795E02168F99EA15F84B9231DB740747BEE906A57E2D99CC5EA9606.
Provenance: [T580 S49](t580-s49-integrated-fdc.md). Printed pages 62 and 75
were visually reviewed in this S, alongside extracted pages 43, 60, 72-76.
Page 62 defines 12h plus one parameter, no result; 14h/94h return lock bit
at bit 4. Page 75 defines OW-gated per-drive fields, unconditional GAP/WGATE
updates, software-reset preservation of drive fields, hardware-reset clearing,
and LOCK preservation across software reset but clearing on hardware reset.

Use one explicit chip model (Intel default; selected SMC). Append that model
to existing Board config; pass it into the sole chip constructor. Keep one
command parser and one parameter/result phase. Existing fixture creation and
allocation-failure interception must follow the same constructor. No App name,
firmware address or host time belongs in the chip.

The initial bounded implementation covers the observed 12h/14h family. Store
perpendicular/lock registers in existing chip data. Existing set_reset is the
Board DOR software reset; whole-chip reset clears the new registers. Keep
unsupported enhanced commands invalid rather than advertise complete FIFO,
implied-seek or physical perpendicular recording. The existing record-level
media interface does not expose flux/precompensation; no such fidelity claim.
If the corrected handshake exposes further commands, reconcile their complete
contract before extending the admitted batch. No ignored-command success.

Expected production +70-110/-10-20, existing tests +70-110/-0-10, manifests
separate. No new test target, thread, public mutable layout or second queue.
No Lib/Emulator/Core changes. All sixteen receivers required if integrated.

The parameter-phase review also found that MSR omitted CB while waiting for
command bytes. The sole MSR builder now derives CB from the existing command
index. This applies to both models and introduces no new state; all valid
multi-byte forms in the existing 256-byte grammar test must report 90h after
their first byte. Invalid forms still return the existing one-byte 80h result.
No new alias is accepted on the Intel model. An invalid constructor model is
rejected before allocation and leaves the output null.

## Verification ledger

- Intel all-256 command grammar: retained, including invalid 12h/14h/94h.
- SMC 12h: waits for parameter, no result, no spurious IRQ/DRQ, overwrite mask.
- SMC lock/unlock: correct one-byte result, invalid high-bit aliases rejected.
- Software versus hardware reset: distinct preserved/cleared fields.
- Command-parameter MSR CB: both models and every valid multi-byte form.
- Existing data-transfer, failure and reset regressions remain authoritative.
- Board port wiring and actual PC110 immutable plan select the model.
- Actual deployed startup uses copied inputs; same pen frame and normal lifecycle.
- Complete cached dual-width units/integration and sixteen publications, followed
  by actual diff review, input/hash verification, scoped push and cleanup.

This is a bounded command contract, not complete SMC implementation or complete
startup-performance qualification. Subsequent protocol discoveries are recorded
before implementation rather than hidden by a later screen.

## Ownership and similar-path review

The existing S54 traffic contains SENSE INTERRUPT (08h), SPECIFY (03h),
RECALIBRATE (07h), PERPENDICULAR (12h) and UNLOCK (14h). The first three
retain their existing execution and IRQ/media owners. The last two use the
new chip model; LOCK (94h) is the other documented form of the same command.
All 256 first-byte values are checked on both models. Reserved high bits
remain rejected. The actual per-drive overwrite and reset masks come directly
from the manual; the overall record-level SMC approximation remains L2.

The three constructor callers are Board initialization, the existing chip
fixture and the existing Board allocation-failure injection. They all pass
the same explicit model. AT materialization copies the supplied configuration
before replacing ports/IRQ/DMA, so it preserves model selection. PC110 opts in;
zero-initialized configurations and My5160's positional initializer retain
Intel. No App identity test exists in the chip or Board.

Reviewed queries: `rg -n 'x86_fdc_create|x86_fdc_command_opcode|x86_fdc_command_length'
src test`, `rg -n 'dor_readable|fdc_config|topology.fdc' src test`, and the full
FDC command/MSR/reset implementation diff. No second enhanced-command decoder
was found. CONFIGURE, DUMPREG, VERSION and physical perpendicular/FIFO operation
are outside this batch and remain unsupported rather than successful no-ops.
They are part of the existing PC110 peripheral-fidelity follow-up, not a claim
that this S implemented the entire controller.
