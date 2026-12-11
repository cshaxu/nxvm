# T594 S39 Windows throughput investigation (in progress)

The owner's clarification prioritizes generic execution throughput. Smooth but
sluggish pointer travel is a reported symptom, not evidence that the OEM mouse
needs a sensitivity multiplier. S39 remains research; no production or release
artifact has changed.

## Current release observations

The S38 x64 MyOB300 artifact has SHA-256
`4349fec6bd12d76d6906f80cb4e8c163f30b3d6196586f56e443de6f8d2fd0ba`.
The existing private-desktop observer reached the complete Program Manager
checkpoint `302f07c5` at 66,987 ms wall and 65,109.375 ms process CPU. The final
image was visually reviewed. Original EXE, INI, System Card, disk and CMOS
hashes remained unchanged; pause/resume/exit succeeded. This is one release
observation, not an unprofiled source comparison or an application-launch test.

A minimal extension to the same observer injects Window Enter make/break at
that checkpoint and observes another 30 seconds. This exercises the existing
Window keyboard route; it does not emulate physical or RDP input. The selected
desktop icon was Word. The final captured image visibly shows Microsoft Word
with an empty Document1, menus, toolbars and status bar. No guest files or
original writable inputs were changed.

The second run enables the existing AMD64 instruction-location sampler. Its
desktop checkpoint was at 73,191 ms wall / 71,421.875 ms process CPU. Sampling
perturbs timing, so this is not a regression against the unsampled run. There
were no sampling failures and 1.015 seconds of accumulated thread suspension.
The fixed post-launch observation is not a measured time-to-ready. Frame 70
shows the Word splash at 82,615 ms (9,424 ms after Enter); frame 77 shows
Document1 and toolbars with an hourglass at 96,117 ms (22,926 ms after Enter);
frame 82 shows the populated document/status area and an I-beam at 103,165 ms
(29,974 ms after Enter). These frames were visually reviewed. This supplies
actual program-start stages, not a claim that the final document has passed a
responsiveness test or a comparative performance improvement.

## Initial sampled locations

Symbols were read from the exact published executable. Counts are native PC
samples, not call counts, inclusive costs or guest opcode frequencies. Inlining
and LTO affect their attribution.

| Symbol | Startup samples (6,132 total) | Post-launch samples (2,665 total) |
| --- | ---: | ---: |
| ExecIns | 539 | 199 |
| execution refresh | 261 | 95 |
| Core advance scheduler | 236 | 92 |
| Core CPU bus read memory | 126 | 97 |
| Core read routed, two specializations combined | 208 | 162 |
| CPU read bus | 88 | 85 |
| Core memory route resolve, sampled specialization | Not in top 25 | 74 |
| Core run | 195 | 73 |
| Primary source instruction cost | 148 | 64 |

These locations select the generic CPU/memory/scheduler chain for further
analysis. They do not establish that any particular check is redundant, or
that all mouse latency comes from CPU throughput. No sensitivity change is
justified by these observations.

## Bounded input-path source review

Window motion scales host deltas by content/client dimensions and preserves
fractional remainder. Emulator UI forwards the event; the Machine FIFO delivers
one event per executor callback. X86 NXVM calls that callback before and after
each execution quantum, not only at frame publication. OB300 intercepts neutral
mouse events at its existing machine profile, bypassing the generic PS/2 mapper,
and accumulates unchanged deltas into its OEM 12-bit wrapping counters. IRQ12
signals the guest driver. No additional OB300 multiplier was found.

This source review does not measure queue residence, guest interrupt latency or
physical pointer gain. Following the owner clarification, sensitivity calibration
is not a prerequisite for proceeding with generic execution-cost analysis.

## Selected bounded TLB hit reuse design

`cpu_instructions.c` searches the four-way TLB during linear preparation. A hit
already establishes the way, checked permissions and copied translation facts.
Commit then calls `_kma_tlb_fill`, which searches those same ways again before
rewriting the entry and updating tree replacement state.

The [exact candidate](t594-s39-tlb-way-design.patch) replaces the private
translation's one-byte hit Boolean with its one-byte way (four means no hit).
Fill receives that hint, verifies the slot is still valid with the same tag,
and otherwise performs the original search. Entry publication, attributes,
replacement policy and LRU touch remain unchanged. No public API, persistent
state, second cache or App branch is added. Estimated production diff is
**+12/-8, net +4**, entirely within the existing CPU source file, plus its
manifest hash. The patch uses zero context; apply with `git apply --unidiff-zero`
only after checking the recorded baseline.

The guard is necessary: preparation of a crossing access can invoke the bus for
the second page before committing the first. A saved slot alone is not authority.
Preview still returns before committing anything. Dirty-bit walks keep the
ordinary search; the optimization does not bypass page permissions, A/D writes,
fault order, test registers or replacement policy. For a surviving hit it removes
a repeated search of up to four ways, replacing it with one slot validation.
The hardware capacity remains four ways; this is reduced bounded work, not a
claim that the whole CPU changes asymptotic complexity.

The existing TLB, execution-paging and cache fixtures passed on both widths for
reference and candidate (12 executions). A temporary extension reuses the TLB
fixture and injects TLB invalidation while reading the second page-table entry
of a crossing word read. Both versions retain the first prepared translation,
return `0x3412`, and repopulate its TLB entry. This passes for 386, AM386SXLV and
486 on both host widths: four executable runs, twelve injected cases. It is a
fault-boundary screen, not new production recovery machinery.

An unprofiled fixed-work screen rotates four same-set data pages through real
CPU MOV dispatch for 300,000 instructions. Every reference/candidate run returns
checksum 27,000,000 and exactly 1,200,000 guest ticks. CPU instruction objects
disable PGO/LTO; unchanged fixture/libraries are reused. Reference/candidate/
candidate/reference wall times were 0.3165/0.3162/0.3139/0.3120 seconds on x64
and 0.2807/0.2795/0.2871/0.2335 on x86. These short process-level screens do not
establish a speedup or a material regression. Select the candidate for eliminating
unnecessary repeated work with unchanged state/contract under the owner's
incremental-optimization criterion; do not advertise it as fixing Windows speed.

## Review, verification and receiver

[Observation data](t594-s39-windows-observations.json) retains the input hashes,
frame checkpoints and native sampled locations. Symbol attribution was checked
against the executable PE's executable sections, not a guessed image extent.
[Screen receipt](t594-s39-tlb-screen.json) records the actual compile/link/run
results and original/candidate source hashes. The isolated CPU objects disable
PGO/LTO; unchanged libraries do not constitute a complete unprofiled product.

Actual-change review confirms a single optional diagnostic path in the existing
App observer (+21/-3), plus research/governance records. The new option requires
a desktop checkpoint, sends one Enter pair, and explicitly ends at a bounded
observation limit rather than asserting that the application is ready. Normal
checkpoint mode remains the original path. No production/API/Shared test or
manifest change is included. No new test framework is introduced.

[Research gates](t594-s39-research-gates.json) pass documentation, Python syntax,
repository LF and whitespace checks. All sixteen release artifacts, eleven
owner inputs and three S38 source/manifest hashes match the frozen release.
No full repository test rerun or EXE refresh is warranted by this research-only
change. Physical RDP pointer behavior, x86 desktop launch and complete Word
responsiveness remain unmeasured; the source candidate has not received release
qualification or proved a user-visible speedup.

Native inspection confirmed the owned observers and screens had exited. The
real cleanup tool previewed and removed 208 files / 88,770,407 bytes, including
reviewed disposable media/configuration copies. The original inputs and stable
caches are retained. [Cleanup inventory](t594-s39-cleanup.json) preserves hashes.

S40 receives the exact CPU design and a minimal crossing-page invalidation case
in the existing TLB fixture, followed by both-width cached qualification and
all sixteen artifacts. Continue generic CPU/memory/scheduler research after that
integration; neither this candidate nor the existing scalar-copy optimization
establishes that the remaining Windows execution-cost problem is solved.
