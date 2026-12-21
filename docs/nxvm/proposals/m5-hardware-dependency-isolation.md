# Isolate hardware dependencies by consumer

## Scope and evidence

At 7ce1e3540, RunOS selects 8042 and ATA. Its board-base dependency
still pulls in board-xt, xtkeyboard and ppi8255. The public Board header
embeds the XT configuration. Planning, assembly, input, timing and teardown
reference XT functions. The published preview also contains Xebec and CGA
symbols. Symbol presence proves linkage only. Check protocol branches
separately before attributing size, execution cost or hardware use.

At admission record a ledger by feature, consumer and variant with header,
object, link, test and runtime evidence. Include production and observable
Board targets. Account for every affected App and preserve the pinned eight
trees, Machine contract, historical timing and the release matrix. Scope
implementation to Shared x86-nxvm, its tests, build and impact rules and
the consuming product bindings. Keep changes separated by owner.

## Candidate stages

1. Move XT configuration, validation, keyboard, PPI, fault input, IRQ,
   speaker, NMI and lifecycle wiring to the XT owner. Check existing profile
   capacity and event ordering before changing contracts. My5160 and XT
   tests select the binding explicitly. Remove XT includes, unresolved
   references and target edges from common Board consumers.
2. Separate Xebec, WD1003 and ATA protocol selection, including Board DMA
   routing. Share common media and transfer logic. Keep My5160 Xebec,
   My5170 WD1003 and RunOS ATA PIO, bus-master DMA and LBA48 working.
3. Audit standalone CGA memory and remaining legacy model paths including
   FDC. Isolate proven independent implementations. Preserve VGA text,
   compatible modes, planar access, SMC reset, PIC, PIT, DMA and port 61h.
   Record actual consumers and reasons for every retained shared path.
4. Verify the consumer matrix against headers, Ninja dependencies, link
   maps or symbols, actual build actions and selected tests. Reconcile
   package checks and manifests. Record compile, link, test and size effects
   separately from guest performance.

## Exit criteria

An XT-only or Xebec-only implementation change must cause zero RunOS
compilations, links and tests. Confirm positive propagation to real consumers.
Check equivalent isolation for each separated feature. Changing link visibility
alone cannot remove a symbol dependency. Avoid per-App builds of board-base,
dummy implementations and product branches in common code.

Require affected Windows qualification and publication under the execution
rules. Verify My5160 POST, keyboard, speaker, NMI and disk, My5170 storage,
and RunOS DOS, Windows 2000 and XP boots using the existing installed media
in overlay mode, including input, display and storage checks. Preserve each
product's integration boundary. Unexplained dependencies, lost checkpoints
or timing regressions block closure.
