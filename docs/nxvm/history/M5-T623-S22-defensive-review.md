# M5 T623 S22 defensive programming audit

### M5 T623 S22 Defensive programming audit

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation of open T623 after S21 P6. |
| Admission And Approval | Owner request at d585ca71d5 corrected to S22. Parallel audit and NXVM records only. |
| Objective | Identify redundant defensive work and distinguish required boundary checks. |
| Non-goals | No AB review, code changes, builds, media, performance claims or publication. |
| Reference Baseline | d585ca71d5 on master. |
| Candidate Proposal | Direct owner request. |
| Files And ABI Surface | NXVM states and history only. Inspect C/D, EXE, eight DLLs and test infrastructure without modifying consumers or ABI. |
| Applicable Rules | NXVM reading set, execution, documentation, architecture and coding review gates. |
| Verification | Inventory tracked production and test files, parallel source review, trace callers and negative cases, documentation gate, diff and remote. |
| Expected Markers | Scope ledger, line references, preserved boundaries, ranked actions and limits. |
| Asset Needs | None. |
| Reporting Requirements | Separate proven duplication, conditional candidates and retained checks. |
| Stop Conditions | Unresolved ownership or evidence gaps preclude removal advice. |
| Exit Criteria | Reviewed audit record, coverage limits and verified remote. |
| Original Owner Request | Parallel defensive programming audit of all production and tests outside AB. |
| Similar-Issue Sweep | Check repeated work across wrappers, device paths, test fixtures and tooling. |

## Scope and evidence

Baseline d585ca71d5. Three parallel reviews covered CPU, PC hardware
and machine, and NES, RaidenII and RunOS. Coordinator covered host,
traditional PCs, integration and test infrastructure, checked call sites
and independently reproduced the consecutive guard scan. Paths below
are relative to the named source or test component. Line numbers refer
to this baseline. No production, test, asset or tool changes.

Git inventory and lexical scan of source, headers, scripts, CMake,
templates, assembly, shader and module metadata. Counts include the
root CMake file under cmake. Excludes data, prose, manifests and both
roots of lib, kvm, emulator, x86-debug and ibmpc-product. External
integration consumers remain in scope. Manual review targeted candidates,
not every path or every build configuration. No dynamic coverage claim.

| Root | Files | Physical lines |
| --- | ---: | ---: |
| cmake/root | 19 | 1556 |
| cmake/mynes | 1 | 82 |
| cmake/nxvm | 115 | 9847 |
| cmake/registration | 1 | 13 |
| src/dll-5160 | 9 | 347 |
| src/dll-5170 | 8 | 299 |
| src/dll-nes | 37 | 6330 |
| src/dll-nxvm | 29 | 3274 |
| src/dll-ob300 | 18 | 1856 |
| src/dll-pc110 | 41 | 3897 |
| src/dll-raidenii | 35 | 7558 |
| src/dll-runos | 103 | 15849 |
| src/exe-nxvm | 9 | 758 |
| src/ibmpc-hardware | 141 | 27466 |
| src/ibmpc-machine | 54 | 4405 |
| src/root | 2 | 98 |
| src/x86-core-base | 54 | 7951 |
| src/x86-core-soft | 22 | 26695 |
| src/x86-core-whp | 13 | 4642 |
| test/root | 10 | 1127 |
| test/dll-5160 | 3 | 297 |
| test/dll-5170 | 10 | 733 |
| test/dll-nes | 71 | 7524 |
| test/dll-nxvm | 71 | 8349 |
| test/dll-ob300 | 4 | 1777 |
| test/dll-pc110 | 20 | 5660 |
| test/dll-raidenii | 21 | 7707 |
| test/dll-runos | 63 | 16354 |
| test/exe-nxvm | 6 | 519 |
| test/ibmpc-hardware | 281 | 67050 |
| test/ibmpc-machine | 42 | 5111 |
| test/integration | 17 | 4444 |
| test/setup | 2 | 232 |
| test/tools | 28 | 2662 |
| test/x86-core-base | 15 | 1997 |
| test/x86-core-soft | 203 | 86830 |
| test/x86-core-whp | 2 | 1594 |
| tools/root | 3 | 46 |
| tools/mynes | 2 | 252 |
| tools/myraidenii | 2 | 246 |
| tools/nxvm | 21 | 2660 |
| tools/runos | 8 | 329 |
| tools/shared | 27 | 3498 |

## First changes to consider

1. RaidenII core/video.c 273-303 and core/sprite.c 25. Successful
   decoding reads the tile word at offset two. Zero bytes imply a zero
   tile, already skipped, even with the current overlap order. Remove
   the all-zero reduction, keep decode status and zero-tile rejection.
   At 4096 / 8 this removes 512 reductions per rendered sprite pass.
   At 365-373 use the same buffer and layer-enabled condition for copying
   and drawing. A disabled layer currently copies 4096 bytes when the
   buffer exists. Keep failure before clearing pixels, preserve latch
   timing and test disabled, empty, attributes-only, overlapping and
   visible sprites in core/graphics_smoke.c. No measured speedup or
   stack reduction claimed.
2. C tests. Matching adjacent identical if expressions just inside a
   guarded block found ten cases. Soft machine/80386_paging_smoke.c
   240,248,280,341,434,522,542,595,610 and hardware board-base/qualification/
   machine_80286_timing_manifest_runner.c 1254. Remove only the inner
   first predicate. The outer block dominates that operation. Keep
   every subsequent status test, diagnostic, failure injection and
   teardown. Ten fewer source decisions, no test action removed.
3. WHP test store_smoke.c 22-56. Assert VP zero once at each register
   wrapper entry. This covers the ES/DS early return which only checks
   DS today. Keep all name, width, count and reduced-path assertions.
   Verify a nonzero VP fails even on that path. Test gap, no observed
   product failure.
4. NES core/cartridge.c 45-99,170. The low nibble rejection subsumes
   the masked 0x08 case. Private descriptor output is a stack address.
   The MMC3 and byte-eight restrictions share a predicate, but preserve
   profile failure semantics. Current profiles bound PRG and CHR to
   32 banks each, so the 16-byte header and payload fit 786448 bytes.
   Remove redundant overflow branches only with a maintained bound.
   Keep magic, short input, exact length, flags, allocation errors and
   mapper limits. Exercise truncated, unsupported and maximum images.
5. Default machine_config.c 100-123 checks the same requested bit mask
   as board-base/profile_contract.c 158 with the same allowed options.
   Prefer one owner after confirming malformed combinations cannot cause
   invalid reads or different errors before validation. Keep zeroing on
   failure, CMOS type, CPU/FPU and memory validation. 5170
   machine_config.c 121-133 can reuse a single requested-memory decision.
   The descriptor callback itself validates machine wiring. Keep it.
6. RunOS machine/session.c 290-303 evaluates routed transport failure
   twice. Give failure one status path then share cleanup with presentation.
   Disconnect only when host is gone. Exercise routed failure with and
   without presentation, live host, headless execution and OHCI cleanup.
   Keep integration/product/native.c 343-345 across fullscreen changes
   and integration/machine/control.c 278-282 across power events.

## Contract-dependent work

| Owner | Evidence and disposition | Regression boundary |
| --- | --- | --- |
| Hardware | board-base/machine_board.c 394-409 binds the allocated board. board_advance.c 41,48,55,67,106,114,130 silently tolerate absent owners. Require live binding through final callback before removing seven tests. chips/video/video.c 145,170 receive an already accessed adapter and inline palette at 2301,2348. | Keep zero ticks, optional PIT, absent devices, device teardown and blanking. Run DMA, IRQ, clock and palette paths. |
| Machine | runtime/waiting.c 58,76-79,123-171 passes local observations and filters standard speed at all three callers. Pick one speed check per path, retain observation availability. | Speed changes, unavailable clock, backwards time, HLT, cancellation and overflow. display.c and adapter frame checks have independent direct consumers including RunOS. |
| Soft | cpu/cpu_instructions.c 441-447 proves at least three bytes before machine/cpu_bus.c 9. Specify this minimum before simplifying the private span guard. | Keep destination, trace, locks, cache eligibility and observe-only behavior. Replay immutable ROM and device registration tests. |
| Base | machine/runtime.c 68,82-83 passes through configuration.c 121 and clock.c 23. Both standalone entries need validation. Low priority, avoid an unchecked public variant. | Invalid ratios, overflow and unchanged state on error. |
| WHP | machine.c 58 private SMI callback receives initialized CPU through Base debug.c 338-342. Separate context validity from optional SMI attachment. Capability and selected execution mode are distinct at 131-137. | Retain unsupported status, capability rejection and partial init cleanup. |
| PC110 | pc110_uart.c 20,32,63-68 checks an owner already bound at route install. pc110_es488.c 85,95 and pc110_plan.c 277 pass concrete deadline storage. | Prove uninstall order and nonnull outputs. Keep chip lifetime, request, pause, capacity and port width checks. |
| OB300 | ob300_card.c 164,177-179 repeats high range membership. Direct span at 227 also needs the bounds. | Prefer one validated span operation if low-window dispatch remains clear. Test high end crossing, absent data and probe-only destination. |
| 5160 | firmware_map.c 56-73 checks ROM presence against size before optional mapping. machine_plan.c 13 checks count. Different invariants. | Preserve absent optional ROM, malformed pair and Xebec topology cases. |
| EXE | main.c 11-63 pins the selected file, checks actual module path and validates the returned ABI. config.c 34,49-57,96 differentiates duplicate keys, sections and capacity. | Keep loader, malformed INI and diagnostics tests. No app-specific logic in host. |
| RaidenII | product/composition.c 65,84,151-175 binds allocated context. Simplify private null fallbacks only after verifying self-calls. Test product/composition_smoke.c 45-143 should assert required stub inputs. | Preserve null emulator detachment, injected errors and worker ownership on failed shutdown. |
| NES | core/machine.c 420-440 and core/cartridge.c 413-435 repeatedly ask battery size. A local value suffices only within the same ownership interval. | Keep zero-size rejection, mapper and content identity, dirty flag and corrupt save tests. |

## Test fixtures and infrastructure

- Default machine_apply_smoke.c 34 onward reads floppy information four
  times in one condition through machine runtime/support/session_checks.c
  61-64. Take one geometry snapshot. In nxvm_ega_sequencer_system_smoke.c
  20-33 keep only a stable core reference across port accesses. Never
  reuse a changing register snapshot across writes. Likewise separate HDC
  observations before and after a transition in chips/hdc/hdc_taskfile_smoke.c
  206-217. A textual repeat is insufficient evidence.
- NES integration/video_rom_fixture.h 33-37 can read frame count once
  initially and once per driver step. Keep the 256-step bound and final
  assertion. Hardware board-base/board_pit_divider_smoke.c 16,25,57,73,87
  binds a real probe. Prefer an explicit test failure to a silent return.
- Machine backend/setup/session_ini.c 127-148 ignores milliseconds in
  resume, while the outer wait owns the deadline. Remove that unused
  argument after migrating direct users. Preserve distinct invalid state
  and invalid argument results and the final deadline sample.
- Retain 5160 machine_smoke.c 234-243 failed creation and cleanup,
  5170 machine_firmware_fdc_topology_smoke.c 19-36 contract assertions,
  PC110 machine_construction_smoke.c 626 onward staged failure stops,
  OB300 integration/desktop_native.c 68-94 process identity and window
  checks, EXE config fixture errors and WHP integration cleanup injection.
- test/setup/console_process.c 87-96,124-149 handles process liveness,
  restoration and exit separately. test/tools/build_cleanup.js 28-33
  checks syntax, not a quota ceiling. tools/shared/publication.js
  37-38,61,74-79,102-103 validates different objects and ownership
  intervals. Do not deduplicate across a possible external write.
  No blanket removal from CMake, integration scripts or isolated desktop
  checks is supported by this static pass.

## Review and disposition

Performance estimates count operations only. Complexity estimates count
dominated source decisions only. Keep validation at owning boundaries,
simplify internal work, preserve dependency direction and pair tests
with their owners. Review fixtures at the same observation instant and
retain independent entry points. Prefer local values and existing names
over new wrappers. These eight review dimensions apply to future changes.

Suggested order is test dominance and WHP assertions, RaidenII and NES
local simplifications, machine and CPU hot callbacks after lifetime proof,
then PC profiles, RunOS and fixture cleanup. Re-run affected unit,
integration and negative paths before any acceptance. No implementation
or runtime verification in S22. Coordinator checked queue, scope, Git
history and documentation structure. T623 remains open.
