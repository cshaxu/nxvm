# M5 T609 test fixture races

### M5 T609 S1 test fixture races

Identifier Mode: New. Owner priority after T608 S11 closed at 903967f46.
[Plan](M5-T609-fixture-races-proposal.md).
Read the NXVM guide, status, queue, roadmap, architecture and coding guides,
Contributing, shared execution, architecture, coding and documentation rules.
Scope shared Windows cleanup and headless fixtures. No product, ABI, release,
media, peer tree or Linux changes. Use the registered Windows repository
checks with original deadlines, real reparse rejection and real process
termination. Verify cleanup, seven gates, docs and remote. Stop for a
weakened check, a live descendant or unexpected ownership. P1 admission,
Shared P2 cleanup, Shared P3 PID handoff, NXVM P4 closure.

- **Directory scan race (Medium).** During [T608](../history/M5-T608-viewport.md#s1-closure), repository.build-environment created its ordinary scratch while repository.build-cleanup compared two directory listings. Isolate concurrent root mutations without weakening link rejection. Original negative passed on scoped resume. Recurred in [S10](../history/M5-T608-viewport.md#s10-platform-and-window-ownership) at 7bab16e0.
- **Headless supervision PID handoff (Medium).** f71ec11a reported PID zero. File existence can precede PID contents. Confirm with the producer and publish a complete marker atomically while keeping the process termination assertions. Unchanged check passed on resume and final qualification.

## S1 acceptance and closure

P1 5e2cb2092 admitted the two T608 follow-ups directly at owner request.
Shared P2 4a0cecf30 isolates environment probes and limits cleanup checks
to relevant entries. Shared P3 46e621e64 publishes the PID by rename.
No remaining S. Baseline 903967f46, Windows tooling only.

Historical 7bab16e0 named a concurrently created build-contract-x64
directory. It was absent from the earlier CMD snapshot. The cleaner now
retains the non-reparse name set per parent for this preflight and checks
the exact names traversed. Whole-root coverage still uses require-clean.
In a targeted probe a real sibling was created after CMD returned but
before the caller received its output. Only the selected file was planned.
Its eight bytes and the empty sibling were removed. All nested targets
remain under the existing no-live-writers rule. Exact spelling is required
for a positive Windows directory entry match.

Historical f71ec11a reported a live descendant with identifier zero.
An empty string converted to zero. The grandchild now closes a private
temporary marker and renames it in the same directory. An observer at the
rename boundary confirmed absence before and the complete PID after.
This did not replace the real process tests below.

### Windows verification

Local evidence run-42165347-0dfb-405a-87d6-70066584bfba contains x64.log, x86.log,
coverage.log and scratch.jsonl. All five affected CTest executions passed
with original deadlines. Cache hits were two for each compiler contract.
The temporary reporting command returned 1 due to a plural-only summary
match. Both CTest children returned 0. Verified the individual pass records
and both summaries directly without a rerun.

| Check | Seconds |
| --- | ---: |
| x64 build-cleanup | 7.09 |
| x64 build-environment | 4.54 |
| x86 build-environment | 3.91 |
| headless-run-behavior | 3.51 |
| coverage | 1.14 |

### Seven review gates

1. Validation passed. The cleanup contract still rejects junctions,
   Git data, unreviewed media and protected caches. A mixed apply must
   reject the later junction before deleting the first ordinary file.
   PID zero cannot reach the process observer.
2. Layering passed. CMD enumerates Windows attributes. The cleanup owner
   validates selected paths. CMake uses the assigned workspace or a
   per-ABI standalone path. No App dependencies.
3. Reuse passed. The fixture owner removes published and interrupted
   markers. Removed the competing manual list of PID files.
4. Complexity passed. One listing per visited parent, batched child
   scans, no second full sibling comparison or timing retries.
   The existing PID wait loop retains its original bound.
5. Readability passed. Separate pending and published names express
   readiness. The environment probe uses identifiable stable paths.
6. Performance passed. Four concurrent checks finished in 7.11 s of
   CTest wall time. Additional slot coverage took 1.15 s. No control run.
7. Coverage passed. Both compiler graphs exercised. Host-only checks
   executed once across widths. The same headless script also backs the
   aggregate target. Arguments, streams, direct exit, deadline, supervisor
   kill and descendant termination all passed. No changed production
   objects, links, registrations, integration consumers or releases.

All three workspace batches verified clean at release. No contract scratch,
PID files or active leases remained. Retain Ninja, ccache and evidence.
Free space 279.39 GiB. No guest asset or frozen tree changes.
