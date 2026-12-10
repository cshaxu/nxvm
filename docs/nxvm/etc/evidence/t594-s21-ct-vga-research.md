# T594 S21 desktop memory ownership and CT-VGA arithmetic

## Decision

Select the V2 packed-plane replacement for the next implementation batch.
Research baseline is 84b50101c; production, permanent tests and all sixteen
S19 artifacts remain unchanged. The [receipt](t594-s21-ct-vga-research.json)
preserves source identities, exact patch, differential and timed observations,
including rejected intermediate behavior and native failures.

The replacement changes one private CT-VGA helper and its sole write caller:
+29/-15 lines, net +14. It adds a 64-byte immutable nibble-expansion table,
not mutable state, cache invalidation, public API or another execution path.
Four byte lanes share rotation, source selection, logic and mask calculation;
the existing plane selection/store loop, banks, addressing and generation
publication remain. Explicit shifts define lane packing independently of host
endianness. Both implementations are constant-time; this reduces repeated
operations, not asymptotic complexity.

## Responsibility review

- CPU external BEGIN/COMMIT/CANCEL records timing and observation facts;
  Machine transaction begin/commit/cancel owns access, hold/lock and counters.
  These are distinct responsibilities, not duplicate transactions to delete.
- Core already installs the external-cycle callback only when trace or extra
  memory timing needs it. Removing an alleged unconditional callback is not a
  remaining optimization.
- Direct-index page proofs and immutable-ROM dispatch are already implemented.
  Plain RAM span proof alone does not exclude parity. Live operand aggregation
  cannot reuse an observe-only RAM span by silently skipping parity or partial
  transaction outcomes; no such change is selected here.
- MyOB300 and MyPC110 display adapters reach the same CT-VGA memory owner with
  CPU-owned source bytes. The opaque CT interface exposes no private VRAM
  pointer. Original split lanes, error ordering and device ordering remain.
- Generic EGA Video is not the same mechanism: its layout/addressing differs
  and it rejects mode 3. Do not merge chip owners merely for similar bit logic.
  Window capture is also distinct from guest memory reception.

## Proof and refinement

Each host width passes 268,435,456 old/new four-plane comparisons and 8,192
public memory sequences, including accumulated VRAM, latches, read results,
status and generation. The existing unmodified CT-VGA contract test passes
against each implementation on both widths. The temporary differential probe
does not add a permanent test framework or production test API.

Nine no-PGO scenarios call the actual public memory-write implementation,
10 million calls per arm, three alternating rounds, on the same logical CPU.
The original and candidate occupy separate translation units. These are local
device costs, not standalone CPU or whole-Windows speed measurements.

| Scenario | x64 median cycle change | x86 median cycle change |
| --- | --- | --- |
| Mode 0, all planes | -32.54% | -37.37% |
| Mode 1, all planes | -18.61% | -1.41% |
| Mode 2, all planes | -34.67% | -67.07% |
| Mode 3, all planes | -39.07% | -35.15% |
| Mode 0, one plane | -10.24% | +7.33% |
| Mode 1, one plane | -8.95% | +1.00% |
| Mode 2, one plane | -6.73% | -3.25% |
| Mode 3, one plane | -6.06% | -5.05% |
| No selected plane | -29.60% | -23.08% |

V1 regressed single-plane mode 2 on x86 by 54.74%. Disassembly showed rotation,
broadcast multiplication and a spill before the mode test even though mode 2
does not consume that value. V2 computes it only for modes 0/3 and skips the
packed helper when no plane is selected, while retaining final generation.
The smaller remaining mode-0 single-plane cost is explicit. There is no host
width special case or second scalar path to conceal it. The substantial
multi-plane reductions and receiving equivalence justify incremental selection;
this is not a claim that every workload becomes faster.

## Native receiving, including limitations

Private unswitched desktop, actual MyOB300 guest Windows, same copied disk,
System Card and CMOS hashes; originals verified unchanged. Only the CT-VGA
archive differs in matched release-like links. Existing compatible CPU/Core
PGO objects are reused here, separately from the no-PGO algorithm comparison.
The complete Main-group icon digest is a28eca09 in all runs.

| Arm | Program Manager wall / process CPU | Complete icons wall / process CPU | Icon phase wall / process CPU |
| --- | --- | --- | --- |
| Reference | 65.609 / 49.437 s | 86.453 / 65.046 s | 20.844 / 15.609 s |
| V1 | 55.172 / 48.171 s | 76.406 / 62.781 s | 21.234 / 14.610 s |
| V2 selected | 50.360 / 47.625 s | 65.157 / 61.953 s | 14.797 / 14.328 s |

Reference reached complete icons but its subsequent pause check failed; its
owned process was terminated by the fixture's job cleanup. It is a partial
timing observation, not a complete pass. V1 and V2 both pass pause, resume with
the original Window and exit zero. V1's observed paused image was inspected.
The reference pause failure is retained; its cause is not established here.

Selected icon-phase process CPU falls about 8.2% in this single comparison.
Wall scheduling differs markedly between runs, so the 21-second cumulative
wall reduction is not established as a repeatable product speedup. Physical
RDP interaction, native x86 receiving and full release suites are not performed
by this research. S22 must qualify the selected production implementation.

## Review and transfer

No Lib/Emulator, platform, timing, trace, API, media or configuration change.
Keep original chip routing and one write implementation. S21 scratch, bounded
by its existing budget, transfers only to immediate S22 for exact candidate
installation and final cleanup after qualification; all research workers have
exited. Durable hashes and outcomes are archived before transfer. The ordinary
production baseline remains S19 until that separate delivery. T594's desktop
latency objective remains open.
