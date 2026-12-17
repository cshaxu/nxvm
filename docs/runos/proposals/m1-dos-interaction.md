# Interactive DOS machine

**Entry** — Accepted writable DOS boot and a repeatable DOS workload.

**Scope** — Retain both contracts in full, [Display and input](shared-reuse.md#display-and-input) and [Machine performance](shared-reuse.md#machine-performance).

**Outside scope** — NT boot, new PCI devices and mandatory linear video.

## Candidate S outcomes

1. Display DOS text in Console and Window with live keyboard input.
2. Render a graphics workload and verify actual client pixels and mouse interaction.
3. Switch presentation during use and exercise focus loss, reset and shutdown.
4. Qualify the integrated machine before NT. Include PIO, display, LFB feasibility and M0 controls.

Before implementation record the coverage ledger in task history. Map each requirement to a fixture, evidence, owner and remaining gap. Use the [delivery rules](../states/QUEUE.md) and [performance gates](../design/PERFORMANCE.md#qualification-gates).

**Exit** — Match input and frames across transitions. Publish the complete pre-NT DOS performance matrix and persistence results.

**Stop** — Missing client paint, lost input, failed controls or unexplained regression blocks Windows 2000 work.
