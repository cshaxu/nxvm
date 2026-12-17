# Single-disk Windows 2000 installation

**Entry** — Accepted preinstalled desktop and the same authorized Professional SP2 OEM x86 source on a fresh DOS VHD. Start before WINNT.EXE, independently of the prepared desktop image.

**Scope** — Retain both contracts in full, [Windows Setup](shared-reuse.md#windows-setup) and [Windows qualification](shared-reuse.md#windows-qualification).

**Outside scope** — Host Setup, additional disks, optical boot and other guest editions.

## Candidate S outcomes

1. Launch original Setup in the guest from a bootable single-disk layout.
2. Verify source survival through partition selection, file copy and first restart.
3. Complete graphical Setup and reach the first usable desktop.
4. Cold boot independently and verify saved state, application results and clean shutdown.
5. Qualify both installation paths separately under sustained load, idle and restart trials. Repeat the pre-NT DOS controls.

Before implementation record the coverage ledger in task history. Map each requirement to a fixture, evidence, owner and remaining gap. Use the [delivery rules](../states/QUEUE.md) and [performance gates](../design/PERFORMANCE.md#qualification-gates).

**Exit** — Publish separate preinstalled and installed results with measured limits and repeatability.

**Stop** — Source loss, skipped Setup phases, failed controls or unmatched workloads block M1.
