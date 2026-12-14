# T594 S169 - physical write observation and hardware page permissions

## Scope

After P68 (94b95ed95), P69 changes the shared route contract and P70
updates DeskPro D4, its gate and tests. Keep the eight P57 trees frozen.
No profile dispatch in Base. No change to the software CPU snoop, ROM,
alias or parity rules.

The map copies one inclusive original physical address interval per
observer. Reject a reversed interval before publication. For a backing
write check overlap once per observer, preserving the full span for
the callback. The same predicate disallows writable hardware mapping
of any overlapping page. No per-page tracking array. CPU snooping still
precludes direct writes independently. A20 aliases retain their original
physical address for observer notification.

The video adapter registers its existing A0000h through BFFFFh aperture.
Graphics controller register 6 selects a subrange there. The chip still
handles active subranges and dirty data. D4 retains observation of the
whole address space. Its gate checks both the interval and the installed
descriptor. The initial D4 test build caught a descriptor name collision
from including the implementation. The transaction test now has its own
filler descriptor. The old gate looked for a bare callback.

## Mechanism check

The isolated default firmware and DOS prompt fixture used the Windows
x64 VP at standard speed, existing overlay media and a nominal 8 MHz
service scale from the board PIT ratio. This scale is experimental. The
diagnostic adapter omits software execution and unsupported debug operations.
It does not qualify production timing, lifecycle or a released product.

With the video descriptor widened to the whole address space in scratch,
the control reached an unsupported operation before DOS. A repeat counted
768 conventional-memory write callbacks before that error. No claim about
the exact failing instruction. With the descriptor as shipped in source,
two independent runs reached the DOS prompt. The counted run saw zero
write callbacks below A0000h and 6525 other writes. These are callback
counts, not instruction counts. No speed ratio across different endpoints.

The retained Base regression covers an unaligned two-page interval,
adjacent pages, descriptor lifetime and overlapping writes. The real VP
regression reads back an immutable ROM byte and stores it in both direct
and watched RAM. It checks transfer order, exactly one notification, both
bytes and the final halt.

## Review

Production +50/-41, tests +81/-19, manifest entries +14/-14, D4 gate
+2/-1. GCC 16.1 -O3 CFG comparison of memory.c and memory_routes.c with
the same named-function filter on both sides found 66 functions each,
summed complexity 478 to 483, peak 21 to 19, returns 185 to 187. Page
selection drops from 21 to 19. The interval check and per-page walk
increase aggregate complexity. Registration now validates and appends
in one function. Page admission scans at most the registered observer
count during mapping. The existing per-write walk skips unrelated calls.

## Windows verification

Standalone Base 9/9 and Soft Machine 53/53 per width. Native x64 WHP
executor 1/1. In both Release trees without PGO the four EGA, AT and D4
cases passed. The x64 software DOS integration also passed. Rebuilt both
profile sets using tools/shared/train_core_pgo.cmake and restored PGO.

Ran cmake -DPRODUCT=all -P cmake/BuildProducts.cmake, rebuilt the existing
experimental MyOB300 adapter and checked the 11-icon desktop CRC 302f07c5,
pause, resume, exit and original inputs. Built build-unit-tests and
verify-current-specialized-gates on both widths, build-integration-tests
on x64. Direct strict compilation 494/494 per width. CTest unit label
727/727 x64 and 726/726 x86, integration label 49/49 x64, zero skips.
No x86 integration suite, Linux build or paired performance comparison.
Both MyRaidenII software probes reached 2,000,000 instructions with
frame db1f73fa40511ae0 and passed the isolated Console lifecycle.

P71 through P73 refresh 16 Windows software files and the MyOB300 preview
by owner. P74 records [verification hashes](t594-s169-watch.json).
All 17 PE widths, software versus VP imports and deployed hashes match.
Non-EXE assets are unchanged. The six missing hardware variants and
all seven hardware qualifications remain open. Next, extract shared
Machine bus and lifecycle operations without exporting transaction state
or routing a VP through the software interpreter.
