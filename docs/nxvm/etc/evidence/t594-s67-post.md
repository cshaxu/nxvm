# T594 S67 - PC110 before Starting PC DOS

The [S66 release observations](t594-s66-worker.md) put the default
mean to the first DOS marker at 25.663 s of 47.541 s. Prioritize that
interval. The [S64 execution checkpoints](t594-s64-fetch.json) show
guest linear PC samples in repeated stores, port 61h refresh waits and
the FDC status loop. Samples spaced a million rounds apart do not prove
that all intervening instructions belong to one loop.

## Controller experiment

[Raw groups, hashes, exact scratch probes and observations](t594-s67-post.json).
Used the cached x64 S65 Release graph and the S66 observer with mask 4,
two independent sets of private inputs and no changes to deployed files.
The Board probe records completed reads with their guest tick and issued
writes with a placeholder zero. S rows summarize consecutive equal status
reads flushed at the next different access. The trace limit was 5,000
records. Both runs ended well below it on other accesses. No measurement
of whole-source speed with PGO or of exact guest time from host seconds.

The unchanged protocol receives 13h twice. Command length falls through
to one byte, execution returns invalid command and MSR D0h blocks parameter
writes. Consecutive status-read groups of 196608, 196608, 393216, 393216
and 393216 account for 1,572,864 reads, equivalent to eight full BIOS
three-pass waits. The chosen DSTN ROM SHA-256 matches the configured
AA2AB27A8CC4FEE059238FDBD4BD869F209F5F1C3A67096FC8704CA795857121.
The static F000:C843 routine selects 3F4h and tests the upper status bits
for 80h with three 65536-attempt loops. No firmware change.

The second **diagnostic-only** build consumes four bytes for SMC 13h
without applying their effects. This isolates the handshake, never a
production fix. All 24 requests were 13 00 30 00. MSR stayed 90h for
each parameter. The sequence then includes SPECIFY, SEEK to cylinder 5,
SENSE INTERRUPT and repeated RECALIBRATE with ST0 70h. The board models
an integrated controller but no dock drive, so there is no track-zero
signal from the unpopulated unit. Do not assert fake track zero.

| Probe | Logged MSR reads | SEEK | Recalibrate | DOS s | Pen s |
| --- | ---: | ---: | ---: | ---: | ---: |
| Current | 1,572,990 | 0 | 4 | 22.659 | 41.128 |
| Handshake only | 838 | 16 | 20 | 28.773 | 46.857 |

Both reached CRC 68a22286, passed pause/resume/exit and left originals
unchanged. Logging volume and code layout differ. A single pair cannot
quantify an eventual correct device implementation. It disproves the
assumption that suppressing the invalid-command result alone eliminates
the boot problem.

## Decision

Keep enhanced controller work in the [peripheral fidelity item](../../states/TODO.md).
The [SMC manual](t580-s49-integrated-fdc.md) command table and printed
pages 72-76 specify configuration fields and lock/reset behavior. 30h
disables FIFO and polling with no implied seek. Neither the experiment
nor the existing Intel model provides that contract. The SMC recalibration
description also gives 79 steps where the shared code currently uses 77.
A proper receiver must separate controller models, test configuration,
polling, reset, LOCK and absent-drive signals, and remeasure guest retries.
Do not treat legitimate guest delays as free ticks. Preserve the S59
perpendicular/lock repair. Continue with the common execution work that
applies to these loops as well as memory initialization.
