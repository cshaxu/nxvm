# Long-Term Review Ledger

Only unplanned debt belongs here; [Queue](QUEUE.md) owns candidate receivers.
The public-component entries were transferred to the open
[T564 S6--S13 plan](../proposals/m5-softpc-rgb-frame-import.md) by owner
direction; transfer is not a repair or a claim of implementation.

[T597](../history/M5-T597-memory-routing.md) resolved the masked memory
transaction entry. [T599](../etc/evidence/t599-s1.md) qualified the linear
display prototype. Before production adoption, qualify an owner-visible
dirty handoff with a real App. Diagnostic link observation stays test-only.

- [ ] **WHP idle and scalar cost (`TODO(High)`).** After [T598](../etc/evidence/t598-s2.md)
  the confirmed real-mode MMIO read path avoids redundant translation.
  Preserve per-access effects. Investigate high HLT CPU, service precision
  and intermittent PC110 DSTN POST 102 independently of display bandwidth.

- [ ] **WHP mapping enumeration (`TODO(High)`).** Shared WHP.
  [Local GPA updates](../etc/evidence/t596-s4.md) reduce remapped
  bytes. Revision changes still rescan eligible pages. Before changing
  enumeration, measure a real high-churn owner and fragmented interval
  list movement separately. Retain watcher and parity proofs.
  Qualify the final ordinary ROM page separately before direct fetch.
- [ ] **Presentation and control tails (`TODO(High)`).** NXVM Console
  and PC110 owners. Reproduce the [S13](../etc/evidence/t595-s13.md)
  row-zero difference and S12 delayed input removal on matched images.
  Compare generation, cursor, publication and consumer timestamps. Test
  OB300 pre-render waits separately. Retain original CRCs. If the public
  observation boundary prevents attribution, submit a separate frozen
  interface proposal with evidence before touching any P57 tree.

- [ ] **Native App extension limits (`TODO(Medium)`).** Before a future
  App needs physical addresses above 32 bits, qualify end arithmetic,
  device and DMA routes, aliases and map lifetimes together. Before
  adding asynchronous storage, prove completion ordering and cancellation
  through the existing consumer interfaces.
  See [S6 constraints](../etc/evidence/t595-s6.md). No product, frozen
  change or new common API admitted.

- [ ] **MyPC110 peripheral extensions and fidelity (`TODO(Medium)`).** The
  current bounded device qualification retains external PC Card I/O-card
  transport, UART host serial/IR/modem connection, dynamic AC/battery/lid
  modeling, complete ES488/OPL2 synthesis, and physical panel fidelity as
  distinct future receivers. Complete enhanced FDC configuration/FIFO/flux
  behavior also remains separate from the bounded
  [startup command contract](../etc/evidence/t594-s59-fdc-design.md).
  The [PC110 POST trace](../etc/evidence/t594-s67-post.md) confirms SMC
  CONFIGURE rejection. Cover polling, lock/reset, model-specific recalibration
  and absent-drive retries together before claiming a performance benefit.
  Keep the current single guest clock and actual
  component ownership; do not infer them from a memory card, UART loopback or
  fixed AC status. Admit a focused receiver when a concrete guest or external
  endpoint and verification corpus exist; until then software using those
  absent features can fail or produce approximate output. See
  [S23 coverage](../etc/evidence/t585-s23-device-coverage.md).
- [ ] **MyPC110 additional RAM configurations (`TODO(Medium)`).** The present
  PC110 plan implements 20 MiB and rejects other explicit sizes. Audit possible
  additional RAM sizes and their chipset, CMOS and open-bus mapping before
  implementing them; do not silently accept a size that is not constructed.
  Do not treat a lower RAM setting as the T582 performance solution. See
  [S39 evidence](../etc/evidence/t582-s39-execution-convergence.md).
- [ ] **MyPC110 usable startup and guest execution performance (`TODO(High)`).**
  T582 delivered bounded optimizations, but the latest private-media runs still
  needed minutes to reach the sampled interface. Establish a repeatable
  representative improvement and desktop/RDP usability before considering
  this goal met; see [S39 evidence](../etc/evidence/t582-s39-execution-convergence.md).
- [ ] **Historical T546 x86 external-throughput qualification (`TODO(Medium)`).** The
  fixed 180-second Turbo DOS-installation terminal is not presently a
  differentiating CPU-semantic result: the isolated accepted S20 executable
  exceeds the same budget on the current host while current source reaches at
  least as much guest progress. Preserve the unchanged ROM/CMOS/media and
  terminal; admit a separate IBM PC/runtime throughput investigation only with
  a reproducible host baseline. Do not solve it by extending the timeout,
  changing the profile, or inventing guest time.
- [ ] **DevBox exploration (`TODO(Low)`).** Requires an explicit product goal,
  trust boundary and corpus; not an automatic extension of these machine builds.
- [ ] **Browser storage (`TODO(Low)`).** Native file-backed storage already has
  its Lib owner. OPFS/IndexedDB/HTTP-backed pending I/O is a separate host
  capability, admitted only with a future browser consumer and no second
  guest-time or storage path.
- [ ] **Linux runtime verification (`TODO(Medium)`).** Portability source is
  not runtime support proof. Admit POSIX runtime validation when an approved
  environment exists; no WSL installation is implied.

- [ ] **Directory scan race (Medium).** During [T608](../history/M5-T608-viewport.md#s1-closure), repository.build-environment created its ordinary scratch while repository.build-cleanup compared two directory listings. Isolate concurrent root mutations without weakening link rejection. Original negative passed on scoped resume. Recurred in [S10](../history/M5-T608-viewport.md#s10-platform-and-window-ownership) at 7bab16e0.
- [ ] **Headless supervision PID handoff (Medium).** f71ec11a reported PID zero. File existence can precede PID contents. Confirm with the producer and publish a complete marker atomically while keeping the process termination assertions. Unchanged check passed on resume and final qualification.
