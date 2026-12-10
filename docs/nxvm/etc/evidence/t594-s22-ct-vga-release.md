# T594 S22 packed CT-VGA qualification

## Implemented boundary

The selected [S21 V2](t594-s21-ct-vga-research.md) is installed byte-for-byte in
`src/x86-nxvm/chips/ct-vga/ct_vga.c`. Source +29/-15, net +14; its manifest
+1/-1. Permanent test source is unchanged. One private byte-plane helper is
replaced with one packed-plane helper and a 64-byte read-only table; no API,
mutable state, alternate path, platform branch or App-specific shortcut.

Four independent byte lanes share rotation, source selection, logic and masking.
The existing selected-plane stores retain banks, chain/odd-even addressing,
latches, validation and final generation. Zero mask skips unnecessary arithmetic
without skipping generation. No source pointer into private VRAM is exposed by
the opaque public contract; actual App adapters supply CPU-owned source bytes.

## Qualification

The [receipt](t594-s22-ct-vga-release.json) records complete cached dual-width
builds, focused CT-VGA checks, all unit/integration groups and sixteen published
EXEs with PE width, embedded product version and deployed hashes. No test or
timeout is weakened. Actual counts: x64-ct-vga: 1, x86-ct-vga: 1, x64-unit: 716, x64-integration: 48, x86-unit: 716, x86-integration: 48.

CPU instructions and Core memory are the only instrumented PGO sources; both
and their exact counters remain unchanged. The CT-VGA candidate was independently
measured without PGO before release-like native receiving. Stable Ninja/ccache
trees and formal BuildProducts publication are reused. All eight Apps refresh
Built on; their existing product versions remain coherent. Non-artifact App
files, INIs and external media are unchanged.

## Performance and limitations

S21 records 268,435,456 plane comparisons and 8,192 public memory sequences per
width, existing contract passes and nine actual-write microbenchmarks. Multi-plane
cycle reductions range from 1.41% to 67.07% across widths/modes; two x86 single-plane
cases retain +7.33% and +1.00% costs. V1's larger mode-2 regression was diagnosed
and removed rather than hidden. There is no claim of uniform acceleration.

Native V2 completes the same Windows icon digest, pause/resume on the original
Window and clean exit. Reference reaches icons but fails the later pause check;
that partial observation remains recorded. Icon-phase process CPU was 15.609 s
reference versus 14.328 s V2 in one comparison. Variable wall scheduling prevents
claiming a repeatable cumulative startup gain. Physical RDP and a new native
x86 Windows run were not performed. This incremental improvement does not close
the remaining Windows desktop latency target or T594.

## Actual-change review

Coordinator review compares the production hash to the selected research source,
checks the old helper has no remaining caller, and checks no test assertion,
configuration, media, interface or dependency was changed. Both manifest and
component/platform gates pass. The sole semantic owner remains CT-VGA; the CPU
and Machine transaction responsibilities identified by S21 remain separate.
After actual process-exit verification, the formal cleanup tool previewed and
removed 204 owned S21/S22 files, 31,871,930 bytes. The
[cleanup receipt](t594-s22-cleanup.json) preserves both phases. Stable caches,
older tasks and original inputs remain untouched. Full completion and clean
pushed commits are recorded in task history.
