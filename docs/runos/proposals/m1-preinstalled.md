# Preinstalled Windows 2000 desktop

**Entry** — Accepted interactive DOS and pre-NT controls plus the authorized Windows 2000 Professional SP2 OEM x86 source on the T6 DOS disk.

Prepare a system disk through original in-guest Setup. After clean shutdown, identify and preserve that disk, then qualify independent cold boots on copies. A successful preparation run cannot count as the separate clean installation trial.

**Scope** — Retain both contracts in full, [Windows boot](shared-reuse.md#windows-boot) and [Windows desktop](shared-reuse.md#windows-desktop).

**Outside scope** — Independent installation qualification, optical media and other Windows versions.

## Candidate S outcomes

1. Compare default and Standard PC startup on disposable Setup checkpoints.
2. Resolve the observed hardware blockers and prepare the first installed image.
3. Trace original BIOS reads and NTLDR on the fixed disk.
4. Follow kernel, HAL and IDE takeover to a readable system volume.
5. Verify a rendered desktop with keyboard, mouse and persistent file operations.
6. Exercise pause, resume, guest restart, shutdown and cold launch in a new process.

Before implementation record the coverage ledger in task history. Map each requirement to a fixture, evidence, owner and remaining gap. Use the [delivery rules](../states/QUEUE.md) and [performance gates](../design/PERFORMANCE.md#qualification-gates).

**Exit** — Repeat the interactive desktop with stable hardware identity and intact disk bounds. Record the exact HAL and drivers.

**Stop** — Missing media, startup failure, changed identity or lost persistence blocks desktop acceptance.
