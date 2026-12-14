# T594 S169 Windows component quality series

The owner approved a bounded quality series after 0a3df3fc1, with focused
checks for each change and one final Windows batch. The six PC products,
MyNES and MyRaidenII retain their identities. Hardware publication and
comparisons stay with S169. The eight imported trees remain byte-identical.

## Review and focused verification

P58 admits the series. P59 fixes the Base physical read entry. A frozen
RAM read with cpu_access 2 failed the new test before the fix. Both
standalone Base suites then passed 9/9 with the output sentinel intact.
Only public data reads supply an unchecked flag. Instruction and observation
reads supply constants. Writes gate fast routing, queries use the resolver.
Keep alias priority, split ownership checks and device failure notification.

P60 deletes 2,450 invocations of four inert macros and their definitions.
GCC -Isrc -O2 -S on cpu_instructions.c produced identical SHA-256
74db02ffb0ee3f8ca7846972e2559470d7937bfda9df633bbd611fc4ff748d26.
The prefix attributes test passed. Exception propagation stays local.
P61 merges eight groups of identical undefined-opcode exits and computes
legacy segment validity and LOCK together per classification. A temporary C
comparison of both extracted implementations agreed on 955,137 inputs.
It covered every byte sequence up to length two, eight prefix choices
through length six and deterministic samples through length fifteen.
Retain independent model fallback, LOCK cost, 386 rules and TSS read order.
No cache crosses instructions. The x64 standalone prefix, task32 state,
486 nominal and four instruction timing ledger binaries passed.

P62 shares ring-three switch expectations while retaining selector, NT,
backlink and descriptor differences. The x64 state test again passed
3,152 completion flags cases and nesting checks.
P63 moves standard commands and help from the factory to the product's
extensions unit without changing public headers. Rejected runs ignore stale
fault results. Keep the state recheck after callbacks. Blank planar text
skips VRAM traversal. External memory reads retain failure reporting.
The 386 timing recipes share preparation with continuation counts enabled
only for the original path. The x64 runner, factory, CT VGA, video and
80386 manifest tests passed. P64 adds the missing negative assertion on
fault publication and reruns the runner test successfully.

## Scope decisions and size

Git numstat from P57 through c976d13b0 including manifests and CMake
gives source +283/-2819 and tests +37/-149. Lizard 1.17.31 on changed
component C and header files gives source CCN 8733 to 8729 and test CCN
1973 to 1878. The additional App assertion adds one decision. Peak timing
383 to 377, task32 207 to 167. Factory and commands total 109 both ways.
Blanking adds two video decisions (64 to 66). Runner peak 36 to 37,
file total 38 unchanged. Decoder labels still count as decisions.
No throughput claim.

Keep separate pre-deadline and post-DMA sampling, WHP remap publication
after success, parity synchronization and independent cross-package fixtures.
The CT VGA, video and DMA tests retain ordered device histories. Further
splitting needs independently reproducible cases. Cleanup checks cache each
parent's reparse listing. Keep that refusal boundary until a faster equivalent
is proven. No tool or scheduler changes. No Linux builds or x86 performance
runs. No hardware delivery or S closure follows from this series.

## Final Windows verification

P65 through P67 publish by owner. P68 records [receipts](t594-s169-quality.json).
Both cached GCC Release trees used freshly trained core-pgo-39c7b7d593ef-0b44fafc761b
via tools/shared/train_core_pgo.cmake with an absolute destination. Ran
cmake -DPRODUCT=all -P cmake/BuildProducts.cmake, built build-unit-tests
and verify-current-specialized-gates on both widths and build-integration-tests
on x64. Direct strict compilation passed 494/494 on each width.
CTest unit label with eight workers passed 726 x86. The x64 unit pass had
726 successes and one EPERM creating a junction in repository.build-cleanup.
That exact test passed on the host. All 727 covered, zero skips.
Serial x64 integration passed 49/49 including WHP, zero skips. Standalone
native WHP failed creation in the sandbox and passed on the host.
MyRaidenII startup and isolated lifecycle passed on both widths with
2,000,000 instructions and frame db1f73fa40511ae0. PowerShell initially
failed to launch the startup probe with redirected output. Piped capture
worked. No x86 integration suite or performance comparison.

The P56 preview recipe ran in separate scratch. Checked pause, resume,
exit, original inputs and CRC 302f07c5 before preview publication.
All 17 files match deployment hashes, PE architecture and backend.
No other assets changed. Only 16 software releases qualify. The preview
and six missing WHP files leave all seven hardware qualifications open.
Reviewed actual diff, packet, identifiers, queue and proposal. No new S or
queue disposition. This closes only the quality series. S169 and T594 remain open.
