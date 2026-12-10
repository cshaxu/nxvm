# T594 S12 live device prefetch spans

The accepted S11 release is `d6550277d`. This batch extends the existing CPU
prefetch-span path to a certified live provider. The System Card is its only
opted-in provider. Construction registers a callback on each current legacy
route. Core still requires an existing proof for a single decoded page and
rejects observational reads and devices with separate instruction callbacks.
The assembler, CPU timing, and route precedence remain unchanged.

The App resolves a contiguous common-space range against current card
registers and copies it when fully mapped. The same resolver advances ordinary
reads within each contiguous range, keeping attribute addressing, open bus
values, and the high common window semantics. An unsuccessful prefetch
returns before writing any bytes, leaving ordinary scalar fetch authoritative.
The existing CPU bus path retains guest transaction counts and last access.

## Focused proof before PGO

Both widths passed the existing Core memory-device registration and MyOB300
board fixtures. The extended Core fixture checks construction opt-in,
scalar warmup, changed bytes, a declined read, providers without opt-in,
cross-page requests, observational reads, bus ownership, relocation, and
the count and width of committed guest transactions. The
[S10 research](t594-s10-execution-latency-review.md) retains the independent preview-guard
negative probe and the device-only differential corpus.

The refreshed fixed-work comparison uses the same linked Release executable
on each width with PGO off and one switch evaluated at device construction.
Both arms use the same card-local read implementation, so this isolates span
dispatch rather than the entire release diff. Two pairs per width reverse
execution order. Separate traced runs confirm 2,000,000 retirements,
12,429,020 guest ticks, final PC `000e4fd5`, and timing digest
`4b81a34b5fd72b2a` for both arms. The optimized mode replaces the equivalent
5,764,919 host lane reads with 720,615 host span reads. Guest accounting
still represents the lanes.

| Width | Worker cycles, paired changes | Fixed-work wall time, paired changes |
| --- | --- | --- |
| x64 | -0.37%, -22.03% | -6.39%, -24.88% |
| x86 | -22.04%, -17.19% | -20.12%, -15.72% |

The x64 magnitude is sensitive to the pair. One pair is essentially flat in
cycles. The build-time corpus tests and the user-release receiving runs
remain separate gates. The pilot switch in the diagnostic harness was first
set after machine construction, so that invalid run did not enter the
callback. The measured experiment reads the switch at construction and
asserts the actual positive and negative span counts before using timings.

## Similar paths

`rg -n 'set_memory_(instruction_read|cache_probe|prefetch_read)|read_prefetch_span' src test`
identifies the CPU call and Machine forwarding path, the sole opted-in App,
the independent PC110 cache probe and existing fixture calls. PC110's probe
describes cache-line filling and does not certify this fetch capability.
Unregistered providers preserve their existing read and query paths.
Existing guards cover external wait providers, special/reset/SMM access,
lock/trace/cache control and address decode. No other provider was changed.

## Separate Windows desktop diagnostics

The x64 S9 and S11 published executables reached the original Windows Program
Manager in 61.359 s and 60.875 s respectively on the same private-desktop
setup and original-media copies. A matching icon-region fingerprint first
appeared at 87.188 s and 80.969 s. Those are polling checkpoints and do not
measure actual mouse latency. A subsequent S11 worker sample matched the
published executable's `.text` against its symbol-bearing qualification
binary. During the 20 s after the desktop frame, RTC next-IRQ calculation
accounted for 171 of 1,186 samples. Of these, 159 matched instructions in
the alarm-search region of the published executable. CPU memory routing
was more prominent between the
first 640×480 frame and Program Manager. The sampled worker is the emulator
thread, so this comparison does not rule out other costs in the Win32 UI.

This is historical diagnostic evidence, outside the S12 production change.
Evaluate equivalent alarm lookups under unchanged guest state before choosing
an RTC change. Preserve exact next-event ticks and the calendar's midnight,
daylight transition, invalid input and register-write behavior. The OS desktop
and raw mouse interaction are separate workloads from the firmware prefix.

An isolated RTC experiment checked a stateless early rejection of impossible
alarm encodings. For valid calendar time fields, future second transitions
cannot match an alarm field outside its canonical value set. Wildcards, both
hour formats, and the existing search for malformed current time retain their
semantics. The current implementation and the scratch candidate agreed over
8,192 seeded states plus 512 valid-calendar `24:00:00` alarm cases per width.
This validates the local rule. The sample does not reveal whether the current
Windows desktop still programs that alarm, so it does not establish a
desktop speedup for this candidate.

## Diagnostic evidence identities

| Record | SHA-256 |
| --- | --- |
| Fixed-work comparison result | `70cea322d4a224a7cfd76a4ac33ce6f054e4ff1c0118a2459b3b295ee10e7fe8` |
| S9 Windows checkpoint log | `28030b14e584c154e190ff73942bb3434e3e2398f994c0749fb56b056e54e0b0` |
| S11 Windows checkpoint log | `440e4f22c6809101b4567a4268772c81425b9768c7a0ffe31b0635bc3975cadb` |
| S11 Windows worker samples | `f5fddff93c5a0c656e302471945ffb732bacc3b20f8831a96b726f9bc8cbfeb3` |
| S12 Windows checkpoint log | `b4b8ed6f7c12bca206007bf6abbd862bfd72f8683ec1ee3cbe7b2a6e9324ea97` |

## Published receiving and actual-change review

Both architectures passed the complete configured unit suite (716 each) and
integration suite (48 each). All sixteen receiving EXEs were rebuilt and
deployed through the existing Ninja/ccache trees; publication verified PE width,
version, linked-product identity and SHA-256. The [release receipt](t594-s12-live-fetch-release.json) records
the frozen source hashes, test membership and artifact identities.

| Published DOS checkpoint | S11 | S12 |
| --- | --- | --- |
| x64 prompt | 22.015 s | 21.906 s |
| x64 first DIR | 1.719 s | 1.687 s |
| x86 prompt | 29.047 s | 27.547 s |
| x86 first DIR | 2.219 s | 2.125 s |

The native pairs used identical guest inputs, with prior/selected order on
x64 and selected/prior on x86. The first-DIR T target remains unmet.

The S12 x64 published EXE then reached Program Manager at 50.500 s and the
matching icon-region fingerprint `a28eca09` at 69.047 s. Against the earlier
same-harness S11 measurements (60.875 s and 80.969 s), these are reductions of
17.0% and 14.7%. This is one sequential published-build observation, not an
isolated pre-PGO causal estimate or a mouse-response measurement. The native
probe uses a private, unswitched Windows desktop and real guest execution;
it does not validate physical mouse or RDP latency. Pause retained the
640x480 client, resume used the original window, and the product exited
successfully. External source media and CMOS seed hashes remained unchanged.

Actual-change review covers all nine production/test/manifest paths against
the S11 baseline: production +84/-12 (net +72), the existing test fixture
+114/-1 (net +113), and manifest rows +6/-6. The additional callback is the
explicit device capability for the existing span mechanism, not a second CPU
executor or a cache of guest bytes. Scalar access remains necessary for
side-effecting, unproven, cross-page, observational and refused reads; current
device mapping remains its sole owner. No Lib, Emulator, CPU instruction or
timing implementation changed. The two manifests, whitespace check and NXVM
documentation gate passed. No full-Windows-responsiveness claim is made.

The separate RTC experiment remains research only. Its receiver is the next
bounded T594 desktop-hotspot investigation after S12 acceptance; it is not
silently included in this release.
