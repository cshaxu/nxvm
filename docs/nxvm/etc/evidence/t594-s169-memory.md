# M5 T594 S169 P24 through P29 physical memory

Baseline 3f6df2ea3. [Build and test receipts](t594-s169-memory.json)
and [prior ROM gates](t594-s169-rom.md). S169 continues.

## Ownership and verification

- Base owns the physical RAM allocation, address decoding, ROM images and
  borrowed aliases, parity and device route ordering. It can operate with no
  software CPU. Both RAM and original ROM allocations use one checked page
  alignment operation. Each original may cost up to 4095 bytes of padding.
  Aliases allocate no image. The Machine now owns one additional map allocation.
- Soft retains Machine lifecycle admission, transaction boundaries, software
  CPU snooping, invalidation and firmware callback authority. One ordered
  owner walk binds optional fetch, probe and prefetch operations. Removing
  a device also releases its parity registration. Failure before replacement
  preserves the installed RAM. Board and firmware gates check the live owners.
- Only the map owner lends the storage. A storage description alone cannot
  justify a direct guest mapping. Decoder changes, active aliases, MMIO,
  write observers and parity still require a page eligibility decision.
  The board timer, interrupt and DMA boundaries remain to be qualified.
- The registration fixture follows the private table to Base. It exercises
  allocation faults, route priority, rollback, callback slot reuse and ROM
  alias lifetime. Soft gates continue through Machine admission and bus reads.
  The native WHP case lends the first page of an 8192-byte Base allocation.
  After a real hardware halt the physical reader sees the x87 result 2.
  This validates backing identity, not a production PC boot.
- Rebuilt standalone Base and selected Soft tests on both widths, retrained
  both release profiles after changing object ownership, verified published
  hashes and PE machine fields for sixteen software executables and checked
  byte identity of non-executable assets. The cached aggregate runs include
  both unit suites and x64 integration. No x86 integration or performance
  comparison. None of these software products is a WHP delivery.

## Compute-only VP service experiment

A disposable x64 probe linked the real WHP, Base and Lib archives. A
two-byte jump to itself runs in one page from the new allocator. The
outer process deadline was 12 seconds. All 64 cancellations sent before
entry returned CANCELLED. For a second run series a separate thread
waited on an armed high-resolution waitable timer and cancelled the VP.
Each sample starts just before arming the timer and ends after run
returns CANCELLED. All 192 requests completed during the release build.

| Requested microseconds | Samples | Min | Upper median | Nearest rank p95 | Max |
| --- | ---: | ---: | ---: | ---: | ---: |
| 100 | 64 | 540 | 570 | 639 | 707 |
| 1000 | 64 | 1055 | 1574 | 2025 | 3036 |
| 4000 | 64 | 4048 | 4213 | 4701 | 5755 |

The test demonstrates progress and late wakeups on this host. It does
not guarantee hard real-time service, prove that every timer fired after
VP entry or define a CPU clock. Device deadlines must be consumed in
order by the existing scheduler. Neither the requested timeout nor
the number of exits measures guest instruction retirement.

## Direct page feasibility

A temporary test in the same translation unit as the private page
classifier rejected unfrozen, partially overlaid, parity and raw reset
pages. It resolved a low RAM page and its A20 alias and compared original
and wrapped ROM backing. The real executor ran HLT from the aligned
read-only image at F000:0000. The first probe incorrectly requested
overlay for an original image and was rejected. The corrected probe uses
standard for image creation. No product mapping policy, high reset alias
execution, live shadow change or DeskPro parity equivalence is claimed.

## Complexity review

GCC tree CFG with C11, NDEBUG, O3 and runtime trace off. Count distinct
defined x86_core functions in cpu_bus, debug, machine, memory,
memory_interface, machine_firmware and rom_mapping_interface, including
the new memory_rom and memory_routes files on the candidate. Count the
synthetic entry edge and both entry and exit nodes in E - N + 2.

The installation entry goes from 24 to 9, with 16 in Base installation.
Reconfigure goes from 11 to 8. Creation including allocation injection
goes from 20 to 23. Overall 202 functions and 1245 summed complexity
become 215 and 1276. Removing the per-function baseline leaves 1043
versus 1061 decisions. The same translation units contain 492 versus
513 return keywords after stripping comments. The boundary has a measured cost. Its benefit
is a single physical route implementation usable by both executors.
No throughput improvement or aggregate complexity drop is inferred.

## Source delta

- Shared production, 20 paths, +1855 / -1719, net +136.
- Shared tests, 18 paths, +653 / -570, net +83.
- Shared build, 2 paths, +7 / -4, net +3.
- NXVM checks, 14 paths, +41 / -32, net +9.
