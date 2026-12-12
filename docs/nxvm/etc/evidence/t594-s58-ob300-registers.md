# T594 S58 MyOB300 register dispatch

The owner requested a bounded optimization at 76305bc6e and excluded the
common eight. A source scan of the five PC Apps outside S57's PC110 slice
matched 154 C function definitions in 30 files. My5170 and NXVM descriptor
validators scored 48 and 34. Their checks protect construction. No redundant
hot execution was established there. The XT plan also handles construction.
The D4 and System Card address handlers have distinct semantics. The OB300
chipset combines repeated work with state transitions on a runtime path.

## Mechanism and sweep

The old path searched up to 36 pairs per access, including misses passed
to the System Card. Reads retested the index after finding slot and socket
status. Port callbacks now handle access gating and select one indexed
operation. The data reader handles the three sensed registers directly.
Ordinary latches use a bounded immutable membership map and direct lookup.
Zero and FFh are valid data. Holes still reach card-owned decoding. Only
03h and 07h need nonzero reset values. The live array grows from 36 to 73
bytes per instance. The constant table uses 73 bytes in place of 36 pairs.
No mirrored latch state, cached pointer, public ABI or shared source change.

```text
git ls-files "src/app-myob300/*.c" "src/app-my5160/*.c" "src/app-my5170/*.c" "src/app-mydeskpro386/*.c" "src/app-nxvm/*.c"
git grep -n "startup_registers\|CHIPSET_STARTUP_REGISTER_COUNT" -- src/app-myob300 test/app-myob300
rg -n "startup_register|ob300_chipset|STARTUP_REGISTER_COUNT" cmake tools -g "*.cmake" -g "*.js"
```

The chipset header and implementation were the only owners of the packed
array and search. The board owns lifetime and reset. Card range updates,
machine management, keyboard matrix and interrupt wake remain separate.
The permanent board test checks internal holes, the upper bound, final
latch FFh readback and the second nonzero default through real bus calls.

Cyclomatic estimates count one per function plus each if, for, while,
non-default case, conditional operator and short-circuit operator after
block-comment removal. The screening pattern matched simple one-word
return types. The full chipset recount also included pointer returns.

| Operation | Old | New |
| --- | ---: | ---: |
| Port read | 28 | 9 |
| Indexed read | included above | 20 |
| Port write | 23 | 11 |
| Indexed write | included above | 13 |
| Lookup | 3 | 2 |
| Reset | 3 | 2 |

The file peak falls from 28 to 20. Total decision sites excluding the base
per function fall from 63 to 61. Git numstat from 76305bc6e excluding
docs and artifacts gives ob300_chipset.c +96/-104, ob300_chipset.h +2/-2
and board_smoke.c +11/-3. Production shrinks by eight lines, tests grow
by eight and the combined change is +109/-109.

## Differential and performance evidence

Temporary GCC C11 -O3 LTO harnesses compiled the baseline and candidate
separately for x64 and x86. The first non-LTO link could not discard unused
Core route installation references. LTO removed unused paths. The probes
used the real register handlers and card code, a detached card, a selectable
IRQ response and counters for A20 and processor reset callbacks. The real
board test passed separately on both architectures.

- All 256 indices times 128 combinations of enable, VSF disable, management
  activity, power key, system card, fixed disk and IRQ. Each reset case
  took five reads and writes with FFh, zero, index, rejected width and an
  index-port write. Status, returned value, selected index, management,
  sleep, AB access, miscellaneous, keyboard, interrupt scans and window
  bytes matched. Each 11,141,120-byte trace had SHA-256
  173e3525a15de8d06656a0924e6481c601508ce50d3089fb8aa2d9c4fdbc6330.
- Two reset passes each checked all 256 readbacks and 100,000 interleaved
  port pairs across F9, FB, EE, EF, EC, ED, B4 and B6 hex with gate changes
  and invalid widths. Status, values, gate, index, management, sleep,
  miscellaneous and callback observations matched. Each 8,806,144-byte
  trace had SHA-256
  80a25ef4fd5f8db7e219793334d2f176dbfc12167fc4197cd23240a47923e967.
- Both trace pairs compared byte for byte on each width.

Seven runs per version, interleaved in repeating old/new/new/old order,
each executed 20 million indexed write/read pairs. The selected index
cycled through 03 07 25 26 31 33 35 45 48 49 FF 3E 13 18 3C 10 hex,
with the low byte of the iteration as data. The checksum was 2078749984.
Medians in milliseconds use GetThreadTimes and QueryPerformanceCounter.

| Width | Old CPU | New CPU | Old elapsed | New elapsed |
| --- | ---: | ---: | ---: | ---: |
| x64 | 875.000 | 203.125 | 886.125 | 208.864 |
| x86 | 781.250 | 250.000 | 801.975 | 249.789 |

These measurements isolate dispatch. They exclude full guest execution,
attached card reindex cost and host presentation. No new owner-card boot,
physical desktop, device fidelity or whole-machine speed result is claimed.

## Qualification and publication

Both default Release trees built MyOB300, units, integrations and complete
specialized gates including 497 strict rows each. Supervised aggregates
passed 718 unit and 48 integration cases on x64, 717 unit and 48 integration
cases on x86, 1,531 passes with no skips. These include the synthetic board
fixture. The aggregate integration suite does not qualify a full OB300 boot.

PublishProduct.cmake copied the P1 MyOB300 0.5.0594 Release executables.
PE machine, embedded product and version strings, pre/post suite hashes
and deployed byte equality passed. Other fourteen deployed hashes matched
S55 with S57 PC110 updates. Original MyOB300 INI and CMOS were unchanged.

| File | SHA-256 |
| --- | --- |
| myob300_0_5_0594_x64.exe | b46edcfd207b4aa409ecb1b54157aaeff1b360fecaf42b5da62d9e075c6c64d2 |
| myob300_0_5_0594_x86.exe | 70feb681916430e1acbd7471dea4f94f56320bce88f7be3dcde587262311eba1 |

After exit, clear_build.js preview and apply agreed on 29 files and
80,642,772 bytes in build/t594-s58. Stable caches were retained. No
external source, firmware or media was added.
