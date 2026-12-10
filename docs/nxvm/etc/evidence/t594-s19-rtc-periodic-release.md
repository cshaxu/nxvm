# T594 S19 RTC periodic arithmetic release

## Scope and actual implementation

Admission 3eac1a606 consumes the selected member of the
[S18 research](t594-s18-device-calculation-research.md). The complete applied
RTC source matches the screened candidate SHA-256
6a7e122173124510ebb54e832f9921382e6cc2cee161371132102e089f5f4679.
Only src/x86-nxvm/chips/rtc146818/rtc.c and its source manifest change in
production. Git numstat against admission counts +15/-17, net -2 source
lines; manifest +1/-1. No test source, interface, persistent state or product
configuration changes are required.

The private periodic-rate helper now returns its exponent, with zero the
unambiguous disabled result. Advance, IRQ deadline and square-wave consumers
use that one definition. The deadline retains arbitrary-timebase remainder
and replaces only the final ceiling division with ((remaining - 1) >> shift)
+ 1. The existing oscillator-frequency helper remains necessary for the
update window; it is not a duplicate periodic-rate table.

Coordinator review checks unsigned arithmetic bounds, rate-1/2 divider
aliases, disabled rates, latched PF, PIE-independent flag generation, calendar
and callback order, and nonmutation of deadline queries. No frequency,
timing origin, guest tick, deadline boundary or IRQ policy changes.

## Proof and regression ownership

S18 independently compared both complete implementations without PGO:
1,310,720 query/square-wave executions and 6,553,600 complete-state advance
executions per host width. The finite corpus and arithmetic proof remain in
its receipt, rather than becoming a second permanent RTC implementation.
Local periodic-query cycle medians decreased 19.02% on x64 and 16.93% on x86.
These percentages are not whole-Windows or desktop-icon gains.

Existing rtc_contract_smoke covers all divider/rate combinations, square
wave, PF/enable/IRQ edges, arbitrary and wide timebases, split advancement,
and reset. Its wide-deadline oracle still uses the independent frequency and
ceiling formula. rtc_calendar_smoke owns alarm/calendar interactions; board
and product integration cases retain real wiring. No new fixture or target
is needed to repeat these assertions.

## Qualification and boundaries

Both widths pass eight focused rtc-name cases (including matching CRTC cases),
716 full unit tests and 48 full integration tests. All sixteen artifacts are
published and verified by deployed hash, PE width and embedded banner version.
The [receipt](t594-s19-rtc-periodic-release.json) retains actual stage results
and reusable PGO counter identities. Only CPU instruction and Core
memory sources are PGO-instrumented and both are unchanged; RTC is not.

This batch adds no native desktop latency or physical RDP measurement. It
retains the existing integration receiving route and makes no claim that the
remaining Program Manager icon delay is resolved. S16 sampling placed nearly
all process CPU in execution, not host presentation; the next research must
continue from that evidence rather than throttle frames or add App-specific
shortcuts. T594 remains open.

The original stable Ninja/ccache trees are reused, with eight build jobs.
The initial sandbox-local hidden launcher did not persist after its parent
exited; actual process inspection confirmed this before the host-side hidden
launch. No tests or builds from that empty attempt are counted. The single
completed qualification run passes without retries or changed assertions.
The rtc-name selection includes two matching CRTC cases; it is eight focused
cases, not eight distinct RTC tests. Full groups retain their original labels.

The same two unchanged instrumented Core source files and exact PGO counter
hashes are reused. Formal publication refreshes Built on through the existing
build owner for all eight Apps, including artifact-only MyNES/MyRaidenII.
Tracked INIs and other non-artifact App files remain unchanged. No new external
input or native desktop probe is created. Existing native integration cases
pass; physical RDP interaction and a new Windows latency pair are not executed.

After actual process-exit confirmation, the formal cleanup previews and
removes only owned S18/S19 scratch. The
[cleanup receipt](t594-s19-cleanup.json) records 35 files and 1,030,575 bytes;
Stable caches and pre-existing task directories/seed inputs remain outside
this bounded cleanup; this is not a claim that the entire build root is clean. Research and
qualification identities are archived before deletion. Actual-diff review
confirms one periodic-rate owner, no alternate production route, no hidden
state and no weakened tests. This is an incremental execution-cost reduction,
not closure of T594 or of the remaining Windows desktop latency target.
