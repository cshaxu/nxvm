# T594 S34 - Joint CPU instruction cleanup

Status: coordinator-accepted and closed after pushed delivery `8fb6f808d`.
Implementation, matched no-PGO comparison, full dual-width qualification and
final sixteen-artifact deployment review are complete. T594 remains open.
Baseline: `5a6806f18`. S33 designs are the research authority for this batch.

Production `cpu_instructions.c` changes +48/-109 (net -61). Scalar PUSH retains
its protected underflow guards and the single logical write owner; whole-frame
preflight remains. Byte/word IDIV uses 32-bit host arithmetic after existing
zero/overflow guards. Nine identical profile branches are flattened. BA removes
one handler peek and an unused private argument. The 486 permission window reads
two bytes through the existing TSS/logical-memory owner; the 386 path remains.
No public API, helper, thread, cache or persistent state is added.

Four existing tests change: bit-test, port-I/O, nominal-486 timing and repeat-486
timing. Cold BA retains two physical reads (one profile-admission peek and one
decode), rather than the old three. The first new assertion wrongly expected
one and was corrected after tracing actual provenance; no extra production
shortcut was introduced. The port test checks trailing-byte TSS bounds and
actual missing first/second pages with no device transfer and correct CR2.

The two timing tests initially assumed one bitmap-byte read per port byte.
Their existing cold/warm/split cases now count one map-base read plus one full
permission-window read. A window at a cache-line end has two fragments but one
field read, and a word can incur the existing alignment term. Production timing
formulas are unchanged; the expectations follow those existing owners instead
of replacing failures with arbitrary constants. Temporary diagnostic prints
were removed; durable failure reporting remains for the new BA case.

Both widths pass the two targeted tests and all 134 CPU tests. The final CPU
build also rebuilds decoder/inventory executables; the initial runner did not
recognize those target names and was corrected. Script-based checks execute via
CTest rather than being treated as build targets. Source/test manifests,
inward CPU/FPU/Machine boundary, documentation governance, repository LF and
whitespace checks pass. See [the receipt](t594-s34-instruction-reuse.json).

This is not yet full repository qualification or a performance claim. The
matched no-PGO comparison uses the existing fixed-work Machine workload with
three mapping forms and asserts 1,549,105 instructions, 6,668,907 guest ticks
and final DX 15,552 per form. It is not a Windows desktop measurement and does
not exercise every changed instruction. Release PGO and sixteen artifacts are
qualified separately after this source-level comparison.


## Combined fixed-work result

Both architectures and both arms satisfy the workload's exact instruction,
tick and final-DX assertions for all three mapping forms. The comparison strips
PGO/LTO from both instruction objects; unchanged no-PGO archives are shared.
The executable still uses link-time optimization for those unchanged archives.
It is a matched isolated-object comparison, not the final release binary.

| Host | Reference seconds (outer runs) | Candidate seconds (inner runs) |
| --- | --- | --- |
| x64 | 4.7567, 4.0463 | 4.8498, 4.0207 |
| x86 | 3.9533, 3.7684 | 3.8599, 3.6393 |

The x64 pair changes direction amid substantial run-to-run variation; no clear
throughput gain is established. x86 candidates are lower in these two pairs,
but this small sample is not a general speed guarantee. Structural simplification
and narrower IDIV code generation remain separate admission evidence; the
workload does not exercise all five changes. No guest timing reduction is used
to manufacture this comparison's apparent speed.

## Implementation and deployment review

The actual production diff retains whole-frame stack preflight users and the
32-bit guest IDIV path. The permission change is confined to the 80486SX profile;
the original per-port 386 path remains. BA reuses the decoder's suboperation
instead of performing an independent handler read. These are changes to existing
owners, not alternate execution paths or additional persistent state.

Release deployment has two existing owners: the PC product's post-build
deployment verifies PE architecture before copying, while repository publish
targets copy the actual target executable into its App asset directory. A later
full build can relink targets after the initial publication. Final delivery must
therefore verify deployment identity after qualification, not treat the earlier
publish command alone as proof that all assets are current. The four PC profile
builds reuse one internal target filename; its final contents cannot verify all
four previously published profiles. Per-profile publication receipts must be
retained alongside final artifact hashes.

The initial sixteen-artifact publish command completed successfully in 585.770
seconds. Both PGO training stages and their configuration stages succeeded.
The existing serial-LTO worker warning remains visible; no warning policy was
changed. These are build/publication receipts, not full test qualification.

The x64 full build completed in 166.685 seconds. Its 716 unit tests then passed
in 317.234 seconds and all 48 integration tests passed in 98.612 seconds.
JUnit receipts contain no failures, errors or skipped cases. Integration includes
five desktop-labelled contracts and native audio.

The x86 full build completed in 192.068 seconds. All 716 unit tests passed in
126.863 seconds and all 48 integration tests passed in 125.424 seconds, again
including the desktop and native-audio contracts. Both complete JUnit name sets
match their actual CTest registrations, with no failure, error or skipped case.
The receipt retains individual names and durations, stage results and log hashes.

Final publication reused the existing publisher for ten current build outputs;
the other six profiles match their individual initial publication receipts.
All sixteen deployed files have the expected names, embedded versions, PE widths
and SHA-256 identity. No App source, user configuration or media was modified.

The additional CTest inventory query temporarily waited in a native Windows
file-open call. A debugger stack established that location; it did not establish
the underlying filesystem cause. The query eventually completed. Its output was
reused, the other architecture's inventory completed, and the final verifier
passed. No test was rerun and no product code was changed for this tooling wait.

No new physical RDP or MyOB300 Windows desktop latency measurement is claimed.
The registered Windows boot and native frontend contracts establish their tested
behaviors; they do not prove a desktop speedup. The matched source-level workload
and structural simplification are the performance admission evidence for this
batch, with their limitations stated above.

After all task processes exited, the real cleanup tool's preview and Apply
removed only `build/t594-s34`: 89 files, 8,934,889 bytes. The
[cleanup inventory](t594-s34-cleanup.json) retains file hashes; persistent Ninja
and ccache trees remain intact. Final source/test diff is +143/-121, excluding
manifest rows (+5/-5), documentation and binary artifacts.

Scoped implementation commits: Shared `fc7c24ff5`, MyNES artifacts `cbe26da28`,
and MyRaidenII artifacts `86ffe06e2`. NXVM delivery and subsequent coordinator
acceptance are recorded in the task history after remote verification.
