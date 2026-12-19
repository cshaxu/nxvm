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
