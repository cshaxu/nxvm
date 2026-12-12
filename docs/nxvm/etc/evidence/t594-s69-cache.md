# T594 S69 - 486 cache validity and write completion

[Work distribution](t594-s68-post.md) and [reproduction scripts,
measurements and qualification](t594-s69-cache.json). Source baseline
b627c325c. The scratch base include tree contains byte-verified copies
of the original CPU C and header files. The alternate build uses the
working tree. All five CPU translation units and Machine memory were
compiled without feedback for the comparisons. Tests used child mask 4
for these comparisons only.

## Review

Each set owns four valid bits in one byte ordered as in TR4. On an empty
set the lookup skips all four way checks. Occupied sets preserve ascending
hit order and the original LRU replacement rule. TR4 reads the same mask.
Full invalidation clears the masks and LRU without erasing tags or data.
Both reset paths still clear all three. The cache fill overwrites all data
words, so no intermediate zeroing is needed. Preview borrows the original
owner for both data and validity. Checked test-register reads and writes,
partial sets, fill faults, page-table updates, snoops, flush, SMM and
debug/preview boundaries. Existing fixtures compare validity separately
where a line copy previously included it.

On a successful external store the write-completion path only consults
cache residency for buffered transfers. The first lookup still controls
the cache update, even under CD. Buffered completion still observes any
invalidation by the bus callback. No changes to fetching, guest clocks,
device events, public headers, application code or firmware.

Production C/H +29/-25, test C +50/-39, two manifests +6/-6. Line size
24 to 20 bytes. Execution context x64 13,960 to 12,040 and x86 13,904
to 11,984. Saves 1,920 bytes per context with no extra validity copy.
The [S68 counts](t594-s68-post.json) project elimination of 167,822,060
individual way checks through round 35,127,296. The 5,486,288 unbuffered
completion searches are included in that count.

## No-feedback controls

The S52 packed FAT12 loop matched all 72 results for AM386SXLV and
486SX across mappings and cache settings. Retired totals, ticks and
final values were identical. Initial ABBA process CPU means in seconds
were 5.172 to 5.398 x64 and 7.211 to 7.203 x86. Disassembly shows the
old extra constant-propagated physical access functions serving descriptor,
system management and reset-related handlers. Ordinary linear memory
callers still used the general access functions. Function counts alone
cannot explain mixed-loop cost.

A separate x64 loop repeats 8,192 dword stores 192 times and checks
both endpoints. Both builds report 1,573,637 executions, 14,158,475
ticks and 0x68AC. The first scratch harness omitted its hash helper,
so the interrupted invocation supplied no sample. The first complete
ABBA set overlapped training/publish and had mixed results. With no
build or suite running, ABBA BAAB yielded mean process cycles of
1,628,796,384 versus 1,455,517,875, down 10.6 percent. Each candidate
sample was below every baseline sample. This is specific to the store
loop. No extrapolation to all instructions or the complete boot.

The idle x64 FAT12 BAAB check gave CPU means of 5.180 and 5.188 s.
The initial slowdown did not reproduce consistently. Code placement,
other work and host scheduling remain uncontrolled variables. No proven
cause for the spread. The smaller context and empty-set savings justify
keeping the change. The boot comparison does not show a large net gain.

| Private x64 without feedback | DOS s | Pen s |
| --- | ---: | ---: |
| Baseline, first | 23.765 | 43.433 |
| Candidate, first | 24.761 | 43.746 |
| Candidate, supplementary | CRC mismatch | CRC mismatch |
| Baseline, control | 24.392 | 43.458 |
| Same candidate, fresh copy | 23.502 | 41.919 |

Across the two complete pairs, mean wall time to DOS was 24.079 s
before and 24.132 s after, while mean process CPU time was 23.711 s
before and 23.641 s after. Both differences are below 0.3 percent.
The initial baseline overlapped focused checks. The direction reversed
between pairs. The store-loop gain did not translate into a repeatable
reduction of total pre-DOS time.

The supplementary candidate reached the visible prompt at 43.359 s
but the CRC of the PrintWindow image was a1363b2c. The 180 s
exact-CRC check failed. In 61 of 66
captured images a matching frame from the first candidate differed
only in row zero, pixels 328 through 639. This includes the final
prompt. The two 640x400 DOS cursor phases in the supplementary log
gave f3e75c84 and 62d079b9. Each differs from its usual CRC
(67ceedb2 and f6f9c88f respectively) by the same XOR value 9429b136.
That is consistent with a persistent image difference across cursor
phases. It does not locate the cause in the guest or host.
The candidate executable hashes match in all three runs.
The fresh baseline and same candidate both passed unchanged
full-image checks. The isolated mismatch remains unexplained. No
exclusion mask, new accepted CRC or budget change. All launches
passed pause/resume/exit and original input checks. The diagnostic
failure is separate from the complete registered suites below.


## Release

Reused the two stable Ninja/ccache graphs. Nine focused checks per
architecture before retraining. Both direct compilation matrices passed
all 497 strict rows. Both widths published all eight products. Checked
PE machine, product/version bytes and SHA-256 against deployment.
x64 718 unit and 48 integration, x86 717 unit and 48 integration,
zero failures and skips. The focused checks overlap the full suites.

| Default scheduling | S67 DOS s | S69 DOS s | S67 pen s | S69 pen s |
| --- | ---: | ---: | ---: | ---: |
| x64 | 22.807 | 21.775 | 40.826 | 39.227 |
| x86 | 28.536 | 27.750 | 51.806 | 50.019 |

One native observation per release and width. Fresh feedback, scheduling
and screen polling limit causal interpretation. Both deployed products
reached 640x475 CRC 68a22286, passed pause/resume/exit and preserved
the original input hashes. No interactive RDP evaluation.
