# T594 S60 scheduler reduction

Baseline 5c925e5c2. S47 recorded 69,802,915 deadline selections on a
historical PC110 boot. That motivates screening this function, without
assuming today's count or attributing boot time to those calls.

## Differential experiment

Extract the private selector and its helper from machine_scheduler.c,
expose the selector in a separate translation unit and use the actual Machine
header. Substitute deterministic FPU, WAIT and attachment providers. Compare
all four result fields and ordered calls, including absence of a call.
Build each variant separately with both release-tree GCCs using -O3 -std=c11
-Isrc, no LTO or PGO. Also compile each complete scheduler translation unit.

Use the Cartesian product of now, FPU delay and WAIT delay from
{0,1,2,9,2^32-1,2^32,2^64-2,2^64-1}, four provider success masks, eight
combinations of V30 versus default profile and two retirement flags,
refresh values 0/1/2, absent attachment or each of eight delays and eight
combinations of immediate, compatibility and blocked flags. Both variants
matched all 3,538,944 cases per architecture. Zero FPU delay on success is
synthetic and stronger than the current provider. Time observation and
scheduler advancement share the same selector.

| GCC size text column, bytes | x64 selector / full | x86 selector / full |
| --- | --- | --- |
| Existing | 652 / 4180 | 1060 / 5792 |
| Direct relative helper with two checks | 684 / 4324 | 980 / 5744 |
| Minimum before one check | 652 / 4132 | 852 / 5328 |

These are object statistics including toolchain sections, not deployed image
sizes. For the last variant, ten million calls per sample in old/new/new/old
order gave the following C clock milliseconds. The attachment returned 90,
refresh was off, and each iteration advanced the input now by one.

| Inputs | x64 | x86 |
| --- | --- | --- |
| Both unavailable | 142/137/141/130 | 218/132/159/160 |
| FPU 20 and WAIT 10 | 143/149/140/124 | 209/179/194/204 |

Each sample checksum matched (2130000000 idle, 1330000000 active).
Timing is noisy and does not establish throughput or startup gain.
The selected scratch diff is +5/-24 by git diff --no-index --numstat.
Probe SHA256 FFF654B54CF7239D9E28A06941C9A51096CD79AC76E450414C7EA297F420F045.
Full candidate SHA256 72DCD7822271389E6AD98D792CEE855A0E55C49D84039A67EE2AAE3F06C10861.
Output SHA256 AA8D8CECEA06C1B657531B9D1BE644EAF755C14D18A477977B940FD639F0A1EF.

## Decision

Select the second variant for production receiving. Initialize from successful
FPU delay, record zero separately as immediate, merge only positive WAIT
delays by minimum and keep WAIT zero immediate. Reject the positive minimum
if it exceeds UINT64_MAX minus now. If the minimum overflows, every larger
delay overflows too. Apply this before refresh and attachment, whose existing
relative semantics differ. Retain the V30 initial POLL exclusion for both
query and advancement. No new state or ABI. This removes an internal absolute
conversion and its unreachable pointer checks. It does not change asymptotic
complexity.

## Adjacent paths

- Single tick advancement already skips selection. PIT already reuses a
  projected deadline. A general Board cache lacks invalidation across I/O,
  reset, DMA and earlier callbacks. No global cache accepted.
- PC110 UART advance refreshes IRQ. The existing next-event guard avoids
  idle IRQ work and cannot rely on a preceding deadline call on single ticks.
- Board FDC wrappers keep private chip access behind the adapter. Preserve
  that boundary and the post-PIC media readiness order. Dormant FDC work
  was already addressed in S49/S50.
- Memory transactions own cancellation, lock, SMM and observation side
  effects. No direct bypass based solely on a common address range.
- FPU and WAIT already reject idle queries at their owners. Mirroring those
  states in Machine would introduce synchronization obligations.

No production, test, manifest, media or artifact change in S60. This is
selector evidence only. Real execution and complete release qualification
belong to the implementation batch.
