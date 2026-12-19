# M5 T603 owner-local registration

## S1 inventory

Owner request after Td S204 at a106b59ee. The
[proposal](../proposals/m5-owner-local-registration.md) governs scope.
Separate registration before discovery. Object deduplication and App
budgets retain separate queue entries.

Historical Windows receipt run-3c536556-66f3-4d47-82cc-bf4f78fe98b4
contains 21 CTest lists with 5288 entries. The 251 owners.json batches
assign 2605 direct cases and 134 coverage references. Their union by
tree and name has 2739 distinct keys, matching every selection.json
entry. The other 2549 list entries were outside selection. These are
historical assignments, not current executions or savings.

| Registration receiver | x86 direct | x64 direct | Covered by receiver |
| --- | ---: | ---: | ---: |
| emulator | 38 | 42 | 12 |
| lib | 140 | 150 | 30 |
| my5160 | 2 | 6 | 0 |
| my5170 | 6 | 12 | 0 |
| mydeskpro386 | 28 | 35 | 0 |
| mynes | 62 | 62 | 0 |
| myob300 | 1 | 3 | 1 |
| mypc110 | 18 | 23 | 0 |
| myraidenii | 15 | 15 | 0 |
| nxvm | 61 | 67 | 0 |
| repository | 7 | 19 | 11 |
| runos | 0 | 28 | 0 |
| x86-core-base | 18 | 20 | 6 |
| x86-core-soft | 366 | 378 | 33 |
| x86-core-whp | 0 | 21 | 0 |
| x86-debug | 16 | 20 | 12 |
| x86-ibmpc | 12 | 16 | 12 |
| x86-nxvm | 444 | 454 | 17 |

## Convergence ledger

Every row starts open. Expand by graph, ABI, variant, test name and
purpose from the old registration. Retain the source, command, working
directory, environment, labels, deadlines, skip rules, dependencies,
fixtures, serial and resource requirements. Check new registrations
since this receipt against current CMake before migrating. Include
unselected entries and report their actual owner or exclusion reason.
Historical selected DEPENDS edges stayed within x86-nxvm. Recheck
generated dependencies and host resource conflicts independently.

- S1 reconcile current sources and historical coverage. The default
  graphs span 17 x64 and 16 x86 owners. x64-at, model, xt and runos
  selected 6/663, 7/664, 4/661 and 28/606 respectively.
- S2 assign registration at source for packages, Apps and repository.
  Preserve standalone and composition obligations, including WHP,
  Soft and link parity. Escalate frozen blockers with the exact edge.
- S3 compose owner discovery, selection, coverage and recovery without
  aggregate parity or unrelated inner enumeration.
- S4 reconcile each key to direct evidence, proven equivalent coverage
  or justified exclusion. Block on unresolved differences, missing
  proof or unassigned cases. Record costs and recovery using normal
  Windows gates, 19 releases and RunOS preview. No control runs.

## Source review

P1 3f7ce69b2 reconciled the historical keys. P2 checked CMake source
boundaries against receipt backtraces. Native test subdirectories
already separate the eight packages, portable and console Apps and
RunOS. Keep those registrations. MyNES spans four populated leaves.
Move the MyOB300 data check out of the repository list. Root PC units
derive ownership from project_test_app_label, PC integrations from
the configured machine, media from the consuming product, timing from
Board and link probes from the provider. Preserve explicit RunOS link
ownership. Keep the fifteen standalone ABI contexts separate.

S1 accepts the source inventory only. All migration rows remain open.
The root registration and separation gates read generated root lines.
Qualification checks embedded versus standalone parity after global
discovery. Replace both assumptions together. Retain independent
target, command, route and automation checks. Follow the owner's
single acceptance direction by consolidating S2 through S4 into one
implementation S2 with normal Windows delivery after code completion.
No frozen or executable edits. Documentation, links, diff and receipt
ownership reviewed without new workloads.
