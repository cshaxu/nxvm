# Vista installation

At S29 the owner confirmed Ultimate x86 RTM build 6000 as the T36
acceptance target. No Vista service pack installation or qualification.
Keep Windows 2000 SP2 regression and all other gates.

Use [display gates](../etc/display-firmware.md#vista-and-windows-7) and [media policy](../etc/operations/policy/source-policy.md#local-test-disks).

### M2 T36 S1 Vista installation

| Field | Required record |
| --- | --- |
| Identifier Mode | New after T35 closed at 7e69bf0bf6. |
| Admission And Approval | Owner directed visible Vista installation after T612 S3. Only vista.vhd under the approved media root is added, 15 GiB, no other disk writes. |
| Objective | Boot original DVD on LSI, complete normal offline x86 Setup on a blank fixed disk, eject installer and cold boot to interactive inbox desktop. Identify actual edition and service level. |
| Non-goals | No unattended switches, product keys in records, x64, host disk attachment, other install targets or SP2 claims from RTM. |
| Reference Baseline | T612 S3 23bc5bcc57 preview and T35 handback. |
| Candidate Proposal | [Vista installation](../states/QUEUE.md). |
| Files And ABI Surface | RunOS validation, media policy and evidence. No ABI change planned. P1 admission, separate corrective deliveries if required, then evidence. |
| Applicable Rules | Guide reading set, execution, documentation, architecture, coding, source policy and display firmware gates. |
| Verification | Reuse unchanged Windows qualification. Visible x86 setup, inbox desktop, input, current mode, shutdown and detached cold boot. Verify changed inputs by scope. |
| Expected Markers | Setup sees one blank 15 GiB disk and DVD. Desktop and Start menu after independent boot. |
| Asset Needs | Five protected disks plus authorized sixth Vista experiment in Direct. Windows read-only DVD mount. Keep 275 GiB free on O drive. |
| Reporting Requirements | Visible steps, guest errors, actual media build, clock, size and delivery scope. |
| Stop Conditions | Unknown media, license decision, unapproved writes, space, corruption or lost ownership. |
| Exit Criteria | Document actual install and independent boot. Keep unmet SP2 or display requirements explicit. |
| Original Owner Request | 使用现有介质在获准的 15 GB 实验盘上实际安装 Vista，独立启动进入桌面。 |
| Similar-Issue Sweep | Confirm LSI handoff, BIOS disk order, reboot, ACPI and no changes to the five existing disks. |

## Post-S15 execution plan

S16 through S20 admitted together after S15. The [active packet](../states/CURRENT.md#active-packet)
still owns S3 through S5. Rebase of the isolated branch onto 31d2dd292b
does not publish an executable. Earlier measurements and commit names
refer to the original builds. After rebase S6 WHP is 7ccb8a38b5, S10
ff5f3e1d47, S12 f39d62dd2b, S13 6087fd441f and S15 ends at 2ec1248ed5.
Keep the main worktree independent until integration is coordinated.

### Evidence and decision rule

[S11](../history/M2-T36-vista.md#s11-eight-local-findings) cut continuation
time from 2732 to 1952 ms in a 24.813 s Vista window. Translation still
took 898 ms. Failed probes took 46 ms overlapping other costs.
PCI CF8 exits rose from 10229 to 17297 while the associated VP plus
post-exit time fell from 573 to 252 ms. IDE C124 retained about 77000
continued transfers, yet post-exit time excluding continuation grew
from 1251 to 2589 ms. Neither association establishes causation.

Prefer lower whole-machine wall time with acceptable CPU and input
latency. More VM exits can be a win. Compare the marginal cost of
continuing **after** the current transfer against the avoidable part
of returning to WHP and taking a future exit. Never credit the exit
already taken, shared device work, guest computation or blocked time.
Keep correctness eligibility ahead of pricing. Return at the last
committed instruction on uncertainty. No guest identity heuristics,
second executor, added worker or per-instruction clock reads.

### Candidate sequence

1. **S16, reuse and contention.** Reconcile the rebased WHP and RunOS
   changes with qualified master names, manifests and targeted tests.
   Attribute cold misses, true replacement, proof invalidation and
   cooldown separately for origin, tail, scalar layout and legacy
   translation histories. Exercise two and three conflicting sites,
   reset, paging changes and same IP under another CR3. Record work
   lost per cause. Change placement only for demonstrated loss.
   Preserve S6 two-way origins and S12 grant-local PAE authorization.
   No PAE reuse across VP execution without proof of active PDPTEs.
2. **S17, cost attribution.** Use the S16 sites and local diagnostics
   to reconcile exclusive Machine-thread intervals with wall time.
   Separate VP residence, exit dispatch, state transfer, useful and
   abandoned software work, translation, device service, scheduling
   and waits. Report unexplained residual and observer cost. Estimate
   avoidable transitions only where identifiable. Separate short
   pairs, long chains and tails by access class and paging mode.
3. **S18, adaptive continuation.** Extend the existing WHP price_grant
   decision only where S17 demonstrates a crossover. The present PAE
   scalar rule compares walks + steps / 64 against 1.5 per completion.
   Evaluate bounded integer history per origin using completed transfers,
   steps, walks and unproductive probes. Keep productive prefixes, back
   off expensive tails, retry after bounded cooldown and reset stale
   state. Use sparse samples only if counters cannot explain costs.
   Cover PIO, MMIO, legacy and PAE eligibility separately. Keep the
   existing path for unproven cases. Test phase reversal, interrupts,
   fault and cancellation boundaries, exactly-once effects and reset.
4. **S19, IDE handoff.** Follow command issue through Machine yield,
   RunOS IDE service, authorized PRD copies, IRQ assertion, delivery
   and VP re-entry. Split host scheduling from actual device work.
   Retain S13 validation before coalescing, including table overlap.
   Correct only measured overhead. Preserve device ordering, DMA error
   handling, pending interrupt semantics and time publication.
5. **S20, joint delivery.** Once code is complete qualify the cumulative
   impact once on Windows, including affected Shared consumers, RunOS
   integrations only, manifests, eight review gates and preview identity.
   No control group or warmup. Use the three installed disks serially
   on the visible desktop in Overlay, keep 275 GiB free on O. Match
   boot order, media and observation points, record host load. Measure
   taskbar, interactive Start, input, resize, idle CPU, early and
   settled X to S5 to exit separately. Report exit counts, CPU, time
   per continued transfer, failed probes, build cost and code delta.
   Verify the SP2 timing hold. Follow the [XP recurrence rule](../states/TODO.md)
   only if the slow case returns. Keep Vista RTM distinct from SP2.

S16 through S19 share one implementation and verification window.
Each finding needs an owner, checkpoint and disposition before joint
review. Stop on invalid state, unaccounted regression or an unsafe
measurement. Retain S3 through S5 targets of 7.127 s taskbar, 3.966 s
X to exit, 80 ms resize, 30 ms menu and 2% idle. Investigate Vista
service startup overlap separately from execution cost. Do not alter
services or delay X to obtain a pass. Recovery and default mode
remain separate T36 obligations if still unverified after S20.
