# T594 S169 common verification after P81

Baseline 9a7a8818e. P82 Shared and P83 NXVM address the
[post-P80 prerequisites](../../proposals/m5-x86-execution-latency.md#s169-common-prerequisites).
P84 through P86 refresh software by owner. P87 retains these findings and
[Windows receipts](t594-s169-writeback.json). S169 remains open for the
release obligation. S170 is not implemented.

## Actual defects and owners

1. A native REP INSB into RAM failed on the first run. The port transfer
   had already taken CPU ownership. The destination write attempted to
   begin another CPU transaction while the accepted read was still live.
   WHP machine.c now sends that write through the normal physical map
   inside the existing CPU port read. Only the executor completes the
   operand, including terminal error. No extra storage or lock. The
   ordinary MMIO, CPU lock, OUTS and DMA paths retain their own rules.
2. The same after_run error returned INTERNAL_ERROR on both links but
   only Soft reported STOP_FAULT with firmware detail 46575245h. Base
   runtime.c now records reason and detail at the common boundary. The
   existing Soft fault path still accounts for partial instruction time.
   A reset following the error reaches the same high alias and HLT.
3. Both session links returned NO_MEMORY when the selected implementation
   rejected an incompatible request. X86-NXVM machine.c now passes through
   the actual initialization status. Check UNSUPPORTED, null output, no
   post-firmware callback and one profile release. Genuine allocation
   errors still propagate. No production selection, timing or ABI change.

Counting manifests, build wiring and tests, 16 paths gained 463 lines and
lost 21 before assets and records. Production C accounts for ten additions
and one deletion. The only new hot-path check is at the WHP memory callback.
There is no second transaction registry or instruction decoder.

## Similar-issue sweep

Run from the repository root.

```text
rg -n 'x86_core_machine_transaction_begin|CPU_PORT_READ|whp_complete\(|x86_core_machine_complete_run_boundary\(|x86_nxvm_machine_initialize\(' src/x86-core-whp src/x86-core-base/machine src/x86-core-soft/machine src/x86-nxvm/machine -g '*.c'
rg -n 'return LIB_STATUS_NO_MEMORY|= LIB_STATUS_NO_MEMORY' src/x86-nxvm/machine src/x86-nxvm/product src/x86-nxvm/board-base -g '*.c'
rg -n 'x86_nxvm_machine_create|NO_MEMORY' src/x86-nxvm/product/factory.c src/x86-nxvm/machine/machine.c
```

The first search covers both run implementations, transaction owners and
the session entry. Soft cpu_bus.c handles its own reads, writes, locks,
special cycles and completions. Base owns arbitration, bus and DMA and has
no native operand writeback. WHP executor.c already completes an accepted
read after the native callback, including failed emulation. Only WHP
machine.c acquired the overlapping write. All Soft return sites and the
WHP successful exit reach the common boundary. Other PC memory-error sites
cover actual allocation, medium creation, configuration and status mapping.
The factory propagates session failure. MyRaidenII has its own driver and
does not construct PC sessions. Tests, fixtures and CMake are outside this
production count. Direct negative coverage follows.

## Verification and limits

- The generated consumer exercises all eight modeled CPUs crossed with
  four FPU choices, four unresolved defaults, invalid host fields, missing
  rate, unknown capability, unsupported prefetch and zero budgets. It
  checks nested reset/run/destroy, CS base and IP at reset, EAX access,
  SMI, stop clock, NMI level versus pulse and the existing lifecycle tests.
  SMI input admission alone does not prove management mode. A host request
  still makes no absent-FPU guarantee.
- Both x64 links use the same Board contract object, session archive and
  Board archive. Both read 8254 channel zero through ports before and after
  execution. The session probe supplies a 386/no-FPU unqualified request
  and a synthetic nominal service request. The native model query and a
  256-instruction runner-shaped request explicitly reject. This test uses
  public session construction and an after_firmware callback. It never
  launches the production runner or changes the default AT descriptor.
- Machine INSB and INSW store three distinct values and save DI and CX.
  An unaligned word spans ordinary RAM and a device at 1000h. The device
  rejects a nested DMA attempt. Failure on the second operand leaves the
  first visible to observational inspection. Re-entry without reset does
  not replay. After reset a pending DMA write succeeds. A lower-level VP
  probe counts one completion per accepted input even on writeback error.
- A delayed OUT requests processor reset. Two synthetic one-tick deadlines
  inside one service interval order DMA before pending IRQ. The CLI guest
  halts without acknowledging that IRQ. A separate input callback signals
  NMI and stop together. The current native exit finishes before reset.
  Cross-thread cancellation uses only request_stop. Join before teardown.
  A real Board PIT readback is a separate check, not a physical-time claim.
- GNU link wrappers inject missing host support, failed capture after a real
  HLT, retained creation failure and first destruction failure. These prove
  error paths, not actual platform absence. All three native integration
  tests passed five consecutive times. Missing symbols, signature changes,
  attempted destruction of a borrowed context, missing WHP imports and a
  leaked Soft constructor were rejected. No P57 tree changed.
- Rebuild standalone Base, Soft and X86-NXVM on both widths and WHP on x64.
  All 855 cases passed. Retrain both Core PGO profiles, publish all products
  from cached Windows trees, rebuild unit and specialized targets on both
  widths and integration on x64. Strict compilation passed 494/494 per
  width. Unit 735/735 x64 and 730/730 x86, serial x64 integration 52/52.
  No skips. Both MyRaidenII startup digests matched db1f73fa40511ae0 after
  2,000,000 instructions and both isolated Console checks passed.
- Verify all 16 manifests, software PE widths, versions, imports, INIs
  and hashes. The 40 non-EXE inputs and P71 preview are unchanged. No x86
  performance or integration runs, Linux claims or WHP product acceptance.
  Keep the six paired comparisons, MyRaidenII V30 and full 23-file audit.
