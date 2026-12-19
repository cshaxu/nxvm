# M1 T17 interrupts and timers

S1 begins from T16 d01595566. Retain the [legacy measurements](M1-T14-timing.md) at their original boundaries.

## S1 acceptance

P1 ea2f4246d. Retain T14 S5 PIC data. Desktop raised and
acknowledged 1099 IRQ0s, 199.27 due settlements/s. Scrolling raised
5193 with 3206 acknowledges and 1987 overlapping assertions, zero
host waits. No APIC or new HAL credit. RTC, PIT, keyboard and IDE
use board wiring. PIC pending and acknowledge feed Core through the
attachment. The current WHP injection checks IF, shadow, NMI blocking
and notification before acknowledge. Reset recreates the VP.
RunOS reserves FEE00000 as absent and requests HOST_SERVICE only.

Independent WHP single-VP probes in build/t17s1, no firmware changes.
Feature bit set, xAPIC base FEE00900, ID zero, version 50014.
Direct host reads of SVR, LVT timer and IRR2 returned C0350006.
With native xAPIC HLT waited in WHP until cancel (exit 2001,
RIP 109), unlike the legacy halt exit. VP deletion and recreation
restored the observed reset identity. No guest interrupt claim from
that cancellation.

timer and request are invalid diagnostics. JS replacement reduced
the NASM section origin to the current address. The latter pointed
at 17D instead of 1CF and exited on unrelated memory. Retain both
logs. fixed uses the absolute handler and no external IRQ. Protected
mode, SVR FF to 1FF, vector 40, divide by one, count 100000.
HLT resumed and OUT 80 exited with one ISR entry, ISR bank 2 bit 0
set inside handler, remaining count zero. level set count zero and
requested one physical level vector after 100 ms. Exit 9 reported
EOI 40. Next run reached OUT 80 with one handler. The independent
watchdog joined before VP disposal. No wall-time performance claim.

Use an explicitly requested Core capability, native APIC at partition
creation and ordinary cancellation budgets. Do not infer readiness
from CPUID. Board owns line selection and EOI feedback. Keep PIC
and legacy waits for existing profiles. Qualify mask, priority, reset,
timer pause behavior and legacy delivery before advertising anything.
S1 changed no production files. Retain source and logs through M1
integration. Cleared nine executables and binary payloads after exit.

## S2 acceptance

P1 95db8cfa5. Explicit single local xAPIC capability in the common
contract, admission on WHP with native support, HOST_SERVICE and
32-bit reset only. Soft does not offer this capability. Legacy
clients do not request it. No historical CPU, FPU or timing change.
Partition time suspends between Machine budgets to prevent running
the APIC timer across a caller pause. Keep VP budgets, control
cancellation and NMI delivery. S3 owns external routing and EOI.
No firmware or APIC product boot claim here.

- S1 proved VP wake. Separate suspend trace programmed count
  10000000. The diagnostic final printf has four conversions but
  three arguments. Discard the malformed line as proof. Check the
  corrected pause trace separately.
- Added guest test with flat PM interrupt gate 40h. Wait for IRR2
  at TPR 40h, lower threshold, verify one handler and ISR before
  and after EOI. Mask LVT timer, wait to zero, verify no IRR.
  Both resets start at SVR FF. First local invocation selected no
  tests due to the wrong CTest separator, failed closed. Executor
  then passed, Machine failed at 16B with FEE000F0 routed as memory.
  Reset had discarded the option. Preserving it across context
  reconstruction fixed the exact assertion. Both standalone and
  aggregate integration passed in formal delivery.

Windows scope based on 16ff9e99e. Both widths, affected eight apps,
four outer components, independent checks and linked consumers.
No MyNES publication. All eight frozen tree hashes and 18 installed
hashes checked. 15 NXVM family, two MyRaidenII and RunOS preview
7164ab805777e75b9e2bb98eee02ff298b233a2ad76b6b2958de7819aff844d4.

- Build ba58aefb-b669-4a22-809f-a38ffb5fcf2b 1523.312 s.
- Publish 2ad34bbb-58cf-4177-acaf-d4e7aadc7cbe 10.580 s.
- Test 146e4c4b-4f66-43ad-9a7e-de0ead79799c 654.713 s.
  All 160 batches passed, 2020 executed and 57 equivalent.
  Includes SP2 25.506 s. Default x64 discovery 176.972 s.

Corrected paused.c after strict format check also caught DWORD types.
paused.log records 9996240 before suspension and 9956720 on resume
after 120 ms with one ISR and remaining zero after wake. The reads
include boundary overhead. No exact clock rate inferred. Six temporary
files removed after exit. Keep compact sources and logs for M1 audit.

Delivered and remote checked Shared 862b907df, NXVM 22222a0c2,
MyRaidenII c5dbe34b1 and RunOS e66db5a1f. No S3 routing yet.

## S3 acceptance

Admitted 939b480e1. Opt-in local controller boards route resolved
ISA levels to a 24-pin I/O APIC, IRQ0 on input 2. Masked reset,
IMCR disconnect without PIC acknowledgement, edge latch and
level Remote IRR through EOI. The source belongs to Board. Both
implementations expose the same binding. Soft has no such capability.
WHP consumes one request at VP entry and returns level EOI on the
same thread. A failed submission faults without replay. Fixed and
lowest priority encoding only. No SMP or firmware discovery claim.

The first strict compile caught IMCR read using the write width
instead of the tick. Corrected before delivery. One consumer object
linked twice. Two actual WHP boots each observed SVR FF, version
170011, masked reset 10000, edge 40, level C040, three interrupts,
last masked 18040 and IMCR 1 then 0. Four focused tests 2.54 s.
The shipping DOS and SP2 profiles still use the cascaded PIC.

Scope from e66db5a1f. Four outer components and eight apps, both
Windows widths and standalone graphs. No MyNES changes. Verified
eight frozen trees and all 18 installed hashes including RunOS
c2a6ed2b7f7d11e69fd4d9a3b6addb7b654809cd7cbd86f2922265d49dfeb0cf.

- Build 42ebd807-cd0d-4bd6-9520-329be322031a 685.771 s.
- Publish 13be16eb-b0c7-46ff-b846-7f87b1e1a30b 9.209 s.
- Test 1519987a-415e-4572-958f-0a444c03dbfe 477.741 s.
  Passed 160 batches, 2020 executed, 57 equivalent, SP2 27.575 s.

Pushed and verified Shared e4d69d98a, NXVM 669efd6d5, MyRaidenII
74e07d7f2 and RunOS 6c17353e8. Removed the temporary guest binary.
Keep small build/t17s3 sources and logs for RunOS through M1 review.

## S4 acceptance

Admitted c6c81d71b. The combined guest armed PIT INTIN2 with IF
clear and entered HLT. Both a fixed injection round and a verified
post-marker injection left counts 0/0. Expanded scope at 70a4c2d4a.
Register injection did not wake this native HLT. Requesting NMI
with Vector 2 failed. A zero-initialized native NMI request delivered
vector 2 correctly. No programmable vector or software wake. No
change to Soft, PIC injection, timer rate or the public interface.

The WHP Machine regression now requires exactly one NMI and a
post-IRET marker after masked timer expiry on both boots. The local
combined program against release archives recorded NMI before IRQ,
then one edge and two held-level services across EOI. It observed
SVR FF, cleared Remote IRR on final mask, IMCR 1 then 0 and clean
reset. Sources and logs in build/t17s4 through RunOS M1 review.

| State | Calls | Wall s | Guest s | Process CPU % of core | Stop to return ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| HLT | 92 | 1.015021 | 1.001431 | 1.539 | 2.649 |
| Busy | 96 | 1.014336 | 1.000218 | 98.587 | 2.894 |

One short process sample per state, stop requested between calls.
A 1 ms requested slice is not a wall-time guarantee. Host scheduling
and cancellation overshoot remain visible. Guest accounting behind
wall by 13.590 and 14.118 ms respectively. Neither long-term drift,
control p95 nor desktop idle is established here. Retain OS measurements
for Windows performance. Firmware discovery belongs to ACPI, actual
OS controller selection to XP.

Verification from 6c17353e8. tools/shared/layers.js fans WHP out
through x86-nxvm to all seven PC products, including Soft-only apps.
Keep this known excess for graph work outside this packet. No MyNES
or MyRaidenII rebuild. Checked the eight frozen trees and 16 receiver
hashes, including preview
c6aab289728074e2e04436f006f8804f7a69b6dd4c37126cffdc49a6c132345a.

- Build de30db6a-d6f3-4448-bde3-1c4fcdc22cd1 121.263 s.
- Publish c546026c-471d-4893-ac9a-56e5a22b01f6 8.455 s.
- Failed acf0ec9c-1b8d-4ff7-b183-382d6951ddeb 260.750 s.
  MyPC110 service-resume at F699A after 27516425 ticks instead
  of 39333. Same intermittent failure documented in NXVM T601.
  Concurrent WHP workloads overlapped, but history includes isolated
  failures. PC110 does not enable local APIC. Keep cause open.
- Resume a101ff4b-1f5d-4470-8d4a-ee2d9ca5dce9 62.392 s.
  Unchanged assertion passed in 7.874 s. Across attempts 135 batches
  passed, 1208 direct and 18 equivalent. WHP aggregate and independent
  integrations passed, SP2 24.061 s. No fresh build or publication.

Seven-point review retained the existing machine ownership and shared
ABI. One opt-in branch uses the hardware request. No new service layer,
duplicate validation or guest workaround. Matching integration extends
the two existing reset passes. Measured actual counts and costs above.
No SMP, ACPI OS or long-term precision claim. Temporary binaries
removed after process exit. Confirmed remote Shared 427d72fc0,
NXVM 609c2ba06 and RunOS 44007f1b6. T17 closes with PIC still default.
