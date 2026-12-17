# Preinstalled Windows 2000 desktop

**Entry** — Accepted interactive DOS and pre-NT controls plus an identified Windows 2000 Professional SP4 x86 VHD.

**Scope** — Retain both contracts in full, [Windows boot](shared-reuse.md#windows-boot) and [Windows desktop](shared-reuse.md#windows-desktop).

**Outside scope** — Setup, optical media and other Windows versions.

## Candidate S outcomes

1. Trace original BIOS reads and NTLDR on the fixed disk.
2. Follow kernel, HAL and IDE takeover to a readable system volume.
3. Verify a rendered desktop with keyboard, mouse and persistent file operations.
4. Exercise pause, resume, guest restart, shutdown and cold launch in a new process.

Before implementation record the coverage ledger in task history. Map each requirement to a fixture, evidence, owner and remaining gap. Use the [delivery rules](../states/QUEUE.md) and [performance gates](../design/PERFORMANCE.md#qualification-gates).

**Exit** — Repeat the interactive desktop with stable hardware identity and intact disk bounds. Record the exact HAL and drivers.

**Stop** — Missing media, startup failure, changed identity or lost persistence blocks Setup.
