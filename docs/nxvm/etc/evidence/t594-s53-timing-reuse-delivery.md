# T594 S53 - Local retirement timing reuse delivery

Baseline: clean pushed ad6d24cb2. Qualification/publication complete.
Implements the exact [S52 candidate and boundary proof](t594-s52-retirement-handoff.md).

## Actual change and retained semantics

`src/x86-core/machine/machine.c` moves its existing copied timing-result local
to the enclosing run scope, defines its initial value and captures CPU timing
once when resuming pending work. Each actual CPU refresh still supplies the
new timing result at the original location. Pending retirement reuses that
round's event subtotal instead of copying the same public result again.

Counted C diff: +6/-2, net +4. One source-manifest hash changes; no test source,
public API, persistent Machine field, CPU timing model or product branch changes.
The extra lines establish the resumed-run lifetime, not a second state owner.
No new fixture is required: S52 exercised ten existing Machine fixtures for
baseline/candidate in both widths, including partial budgets, READY, retirement
events, debug, stopped lifecycle, system power and V30 execution/time.

Keep post-execution stop/reset/debug, refresh, hold, READY, event settlement,
overflow and budget checks exactly where they were. Keep separate physical
qualification and retirement-observer captures. CPU still owns timing; Core
owns pending completion/time publication. Public reset and register mutation
cannot invalidate this local during a legitimate RUNNING call; reset branches
return and the next run recaptures its own snapshot.

## Performance evidence carried from research

Same nine-case guest work preserves instruction count, final registers and
all tick totals in both widths. Source-level Core timing captures reduce from
23,236,575 to 13,941,945. These are not native call or byte-traffic counts.
No-PGO x64 fixed-work observations are 6.818/6.780s; x86 9.293/8.638s.
Actual no-PGO x64 PC110 startup is 78.659/78.256s at the same pen prompt.
Single observations do not establish a stable whole-boot speedup or solve the
remaining PC110 latency. S53 publishes the bounded work reduction, not that
broader claim. Existing CPU/memory training is retained, not expanded or
retrained for this change.

## Qualification record

Full cached dual-width unit/integration suites, sixteen product publication,
identity/input preservation and native released PC110 receiving pass. Original
registered budgets and suite names stay unchanged. The initial source-manifest
precheck rejected a lowercase
hash where this corpus requires uppercase; the single hash was canonicalized,
the failed receipt retained and the corrected manifest passed. This happened
before any compilation or test run, not as a suppressed test failure.

| Verification | x64 | x86 |
| --- | --- | --- |
| Cached aggregate build | 173.36s | 170.83s |
| Complete unit suite | 716 passed, 321.52s | 716 passed, 102.26s |
| Complete integration suite | 48 passed, 91.54s | 48 passed, 98.37s |
| Released PC110 pen prompt | 65.397s | 85.621s |

All 1,528 tests passed with zero skips. Product publication took 430.98s and
verified sixteen PE widths, current versions and deployed hashes. The six PC
Apps retain 0.5.0594; MyNES and MyRaidenII retain 0.0.0044 and 0.0.0007.
The [machine-readable receipt](t594-s53-timing-reuse-delivery.json) contains
all identities, hashes, suite names, scripts and actual native observations.
Both aggregate build registrations were restored and match the tested suites;
the existing CPU/memory PGO profiles and eleven original INI/CMOS inputs remain
unchanged. The native probe also verifies original external media hashes.

Both released PC110 runs reach 640x475 CRC 68a22286 and pass pause/resume/normal
exit. These are native private-desktop tests, not manual RDP, completed pen
calibration or a controlled proof of whole-startup speedup. The endpoint timings
exclude probe setup/cleanup; complete probe processes take 71.10s and 89.02s.
The remaining startup latency is the next investigation target, not completed
by this local work reduction.

One post-publication read-only CTest registration query showed no useful progress
for several minutes and was terminated independently of the completed suites.
Its error receipt is archived. The query was rerun with file output and a 180s
budget; both architectures' exact names matched. Output piping is not a proven
root cause. No completed test/build/publication was restarted or test budget
relaxed. This transient tooling observation is not a guest-performance result.

## Actual-change review and cleanup

The selected patch matches S52: +6/-2 production C, +0/-0 test source and one
manifest hash replacement (+1/-1). No public contract, timing algorithm, App
source, user configuration or other Shared package changes. The resumed local
is initialized before use and refreshed by the existing CPU round; all original
control boundaries and independent observation captures remain. No new fallback,
persistent mirror or duplicate execution path was introduced.

After all owned processes exited, archived hashes authorized preview-first
removal of 330 temporary files, 26,214,919 bytes; see
[cleanup receipt](t594-s53-cleanup.json). Stable Ninja/ccache and training data
remain. Documentation, LF and diff checks pass. Scoped delivery and coordinator
acceptance are recorded in task history; T594 remains open for actual startup
performance work.

Source delivery: `9211a8800`; MyNES receivers: `8dbd8d6df`; MyRaidenII
receivers: `00476cf95`. NXVM receivers are co-delivered with this evidence.
