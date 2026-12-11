# T594 S54 - Board FDC DOR readback delivery

## Mechanism and implementation

The actual PC110 SMC FDC37C665IR firmware reads its DOR motor-control latch.
The previous write-only Board route supplied no readback, making the guest
repeat motor-start waits. The documented read/write register now exposes the
existing Board latch through the existing port route. One immutable
`dor_readable` configuration field selects this hardware capability; PC110
opts in, all existing legacy boards remain write-only. My5160's positional
initializer explicitly retains false. No CPU timing, firmware, guest wait
constant, Lib or Emulator behavior changes.

The [research record](t594-s54-pc110-startup-research.md) supplies manual
provenance, matched no-PGO instrumentation, I/O counts and endpoint proof.
Instrumented pen-prompt time changed from 75.794s to 52.262s, with approximately
46.38 million fewer execution rounds through the normal exit tail. These
counts include REP continuations and are not endpoint-only retired instructions.
Correct hardware readback intentionally changes guest work; identical whole-boot
ticks are not an equivalence requirement. CPU timing itself is unchanged.

## Qualification and artifacts

| Verification | x64 | x86 |
| --- | --- | --- |
| Cached aggregate build | 240.11s | 220.05s |
| Complete unit suite | 716 passed after one test correction | 716 passed, 118.35s |
| Complete integration suite | 48 passed, 76.36s | 48 passed, 105.40s |
| Released PC110 pen prompt | 41.586s | 55.841s |

Final qualification covers all 1,528 registered cases without failures/skips.
The initial x64 run had 715 passes and one incorrect new test assertion: a
legacy unregistered read route returns `LIB_STATUS_UNSUPPORTED` and leaves
caller output unchanged, rather than succeeding with zero. Only this test and
its manifest were corrected; its rebuilt rerun passed and the other 715
results were retained. Production did not change. The initial failure and
selective correction are preserved in the [receipt](t594-s54-dor-readback-delivery.json).

Publication took 493.78s. All sixteen Release EXEs were
rebuilt through the existing stable Ninja/ccache trees, deployed and verified
for PE width, current version and SHA-256. Six PC products retain 0.5.0594,
MyNES 0.0.0044 and MyRaidenII 0.0.0007. Both aggregate build registrations were
restored and exactly match the tested suites. Existing PGO profiles and eleven
original INI/CMOS files are unchanged; the native probe also verifies original
external media hashes. No owner files or external firmware were committed.

Both released PC110 runs reach the same 640x475 CRC 68a22286, then pass
pause/resume/normal exit. These are actual native private-desktop runs, not
mock frames, manual RDP acceptance or completed pen calibration. Prior S53
release observations were 65.397s/x64 and 85.621s/x86; the single observations
are not a controlled statistical speedup or proof that all startup latency is
solved. Source-level no-PGO evidence and release PGO receiving remain separate.

## Actual-change review and remaining boundary

`git diff --numstat -- src test`, excluding manifests: production +9/-2
(net +7), tests +12/-0 (net +12), combined +21/-2 (net +19). Four manifest
entries are replaced (+4/-4). No new helper, function, runtime state mirror,
thread, test executable or registration. The capability is immutable hardware
configuration, not a second latch. Existing topology/media-change regressions
cover readable reset/write/repeated-read/reset and legacy refusal; the App
construction test proves the actual capability reaches the Board plan.

The Board remains the only DOR owner. Existing data/status/control routing,
IRQ, DMA and reset behavior are preserved. Repeated readback has no side effect;
legacy models do not acquire a new endpoint. The AT materializer copies the
configuration intact. All initializer/caller variants were reviewed and built.

Independent enhanced SMC command behavior remains planned for S55: 12h
Perpendicular Mode and 14h Unlock are currently rejected by the Intel-oriented
model, with thirteen observed command-ready timeout loops. S54 neither fakes
success nor bypasses those waits. S55 is not admitted: the owner requests
closure of this S and a pause. T594 remains open.

All owned jobs exit before preview-first scratch cleanup; its exact inventory
and hashes are archived. [Cleanup receipt](t594-s54-cleanup.json) records removal;
stable Ninja/ccache and PGO data are retained. Documentation, LF and diff gates,
scoped pushed delivery and independent coordinator review complete S closure.

Shared source: `ff08c2611`; MyNES receivers: `f6339d267`; MyRaidenII
receivers: `a30fc02a8`. NXVM receivers and this evidence are co-delivered.
