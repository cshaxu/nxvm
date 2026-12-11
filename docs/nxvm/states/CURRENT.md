# M5 T594 - Shared x86 execution architecture and latency

S52 closed at ad6d24cb2. S53 qualification and sixteen-product publication passed; scoped delivery and coordinator acceptance are pending.
T594 remains open. [Proposal](../proposals/m5-x86-execution-latency.md).

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S53, single-session coordinator/executor. |
| Admission And Approval | Owner standing automatic admission/acceptance, instruction to integrate justified work reductions and prioritize actual PC110 startup; all Shared changes require sixteen-product qualification. S52 is verified progress, not goal completion. |
| Objective | Integrate S52's exact local timing reuse, preserve control/time semantics and deliver fully qualified current products. |
| Non-goals | No new API, persistent state, skipped control boundary, CPU timing change, product fast path, PGO retraining or guest firmware/media/INI/CMOS change. No new permanent test framework or unnecessary test duplication. |
| Reference Baseline | Clean pushed ad6d24cb2 and S52 exact patch/equivalence proof. S50 full qualification and current sixteen EXEs are the pre-change baseline. |
| Candidate Proposal | Apply +6/-2 to src/x86-core/machine/machine.c: extend existing timing-result local to one run, initialize resumed pending work from CPU and reuse its event subtotal. Keep refresh capture and all stop/reset/debug/READY/refresh/event/budget/qualification logic intact. Update the source manifest only. |
| Files And ABI Surface | Shared src/x86-core/machine/machine.c and MANIFEST.sha256; NXVM packet/proposal/history/evidence. Receiver artifacts for six PC Apps, MyNES and MyRaidenII (16 EXEs); no App sources, public interfaces, Lib/Emulator or test source changes. |
| Applicable Rules | NXVM guide reading set, CONTRIBUTING; shared EXECUTION/ARCHITECTURE/CODING/DOCUMENT, NXVM architecture/layout/source policy; architecture/coding governance. CPU remains timing owner; the existing local is not new persistent Machine state. |
| Verification | Exact S52 diff review; manifests and cached x64/x86 complete registered unit/integration suites with original budgets; sixteen Release product builds/deployment/PE/version/hash checks; restore aggregate registrations. Actual released PC110 reaches pen prompt in both widths and passes pause/resume/exit with original inputs unchanged. Docs/LF/diff gates. |
| Expected Markers | All registered suites pass without skips; all sixteen product identities verified; PC110 640x475 CRC 68a22286. Report actual runtime without inferring stable speedup from a single sample. |
| Asset Needs | Existing external owner inputs and copied PC110 media. Preserve original INI/CMOS hashes, external media and snapshots. Current versions: PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Reporting Requirements | Actual source/test/manifest diff, full qualification and publication hashes, actual receiving and limitations, immediate scoped P pushes and final clean coordinator closure. |
| Stop Conditions | Hidden background jobs in build/t594-s53; poll live handles, do not restart on observation timeout. Build stages 1800s, suites/publication 2400s, native endpoint 300s. Retain stable Ninja/ccache and valid CPU/memory PGO profiles. Archive then preview-first clean owned scratch after exit. |
| Exit Criteria | Exact selected patch, all required cached builds/tests/publications/receiving and owner preservation, actual diff review, archived evidence and cleanup, scoped pushed delivery and coordinator acceptance. Remaining whole-startup latency keeps T594 open. |
| Original Owner Request | Improve generic x86 performance and actual PC110 boot to user pen-location prompt; integrate justified incremental simplifications without firmware bypass or hiding regression. |
| Similar-Issue Sweep | S52 finite writer/control ledger is the boundary proof. Keep independent physical/observer timing captures and post-execution control edge; check no other timing snapshot gained stale cross-run lifetime. |
