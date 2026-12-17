# Writable DOS boot

**Entry** — Accepted diskless POST, input, reset and shutdown.

**Scope** — Retain both contracts in full, [Fixed VHD](shared-reuse.md#fixed-vhd) and [IDE and DOS](shared-reuse.md#ide-and-dos).

**Outside scope** — Window switching, NT and alternate media.

## Candidate S outcomes

1. Select a fixed VHD via adjacent runos.ini and show the validated capacity and access mode on launch.
2. Expose primary ATA PIO. Match IDENTIFY, CMOS, CHS and BIOS capacity.
3. Boot through the original MBR to a DOS prompt and exercise failed commands and reset.
4. Write a marker and verify it after reset, process restart and offline Windows mounting.

Before implementation record the coverage ledger in task history. Map each requirement to a fixture, evidence, owner and remaining gap. Use the [delivery rules](../states/QUEUE.md) and [performance gates](../design/PERFORMANCE.md#qualification-gates).

**Exit** — Direct persists writes within the payload. Verify exclusive ownership, release and intact footer. Overlay retains writes across reset, discards them at exit and preserves every base byte.

**Stop** — A lease conflict, raw fallback, extent failure or lost write blocks acceptance.
