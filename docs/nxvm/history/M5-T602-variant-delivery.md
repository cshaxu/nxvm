# T602 variant delivery

## S1 selection ledger

The four files from 427d72fc0 select WHP, x86-nxvm and all seven PC
Apps through layers.js at d65a0693f. impact.js filters only by App.
BuildProducts also filters by App. No historical binaries rebuilt.

| Input | Required coverage | Status |
| --- | --- | --- |
| WHP private | x64 NXVM, MyOB300, MyPC110 WHP and RunOS preview. Preserve 16 Soft files. | Over-selection reproduced |
| Soft private | x86 and x64 of those three PCs, My5160, My5170, MyDeskPro386 and MyRaidenII. Exclude MyNES and WHP products. | Pending |
| Common Machine | Both backend closures, matching independent packages and same-consumer links. | Pending |
| Private App and mixed roots | Union actual variants including nondefault graphs and test-only consumers. | Pending |
| Unknown or missing proof | Full 19 plus preview. Never suppress independent checks or required integrations. | Pending |

Trace each through scope, Ninja targets, release rows, protected hashes,
CTest ownership, ABI and evidence. Compare plans to actual linked targets.
Tool changes themselves require repository coverage regardless of the
narrower change being replayed.

## Subsequent gates

Per output stamp proof must survive sibling selection changes and fail
on relevant input changes. Publication must handle changed assets,
interruption, repeated failure, resume and owned cleanup. Both pending.
Keep the [proposal](../proposals/m5-variant-delivery.md) as exit contract.
