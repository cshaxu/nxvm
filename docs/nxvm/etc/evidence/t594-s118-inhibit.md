# T594 S118 - Keyboard clock inhibition

[Receipts](t594-s118-inhibit.json) and [original failure](t594-s116-setup.md).
Baseline 09a8704d9. S117 repaired the controller replies that exposed
the race. The independently reproducible break loss was still present.

## Evidence and ownership

IBM Personal Computer AT Technical Reference, March 1986, keyboard
sections 4-6 and 4-15 (84-key), 4-38 and 4-62 (101/102-key), PDF pages
157, 166, 189 and 213, SHA-256
3224C26B424A4745C765F56AF7D957D3C4AD959E0F719EBEB39540A2508E95D5.
The keyboard buffers scan codes while its clock is held low. Automatic
repeats must not fill the queue. The physical lock and override on
system board 1-48 are a separate policy. Retain existing lock rejection.
This change makes no electrical timing or physical FIFO capacity claim.

The AT attachment and test callback both use x86_keyboard_admit.
It already checks scanning and pending parameters, prepares complete
sequences and commits typematic bookkeeping only when capacity permits.
Removed the redundant preflight observation. The 8042 now checks the
physical lock at admission and keeps the clock-disable bit at delivery
and repeat. No added queue, state, public contract shape or machine
branch. Scanning disabled by F5 remains ineligible. Controller self-test
still clears previous transport bytes and inhibits delivery. A subsequent
make can now wait for AE. IRQ, BAT, serial timing and translation remain
with their current owners. Capacity exhaustion still rejects an entire
sequence. No claim of recovering events rejected under lock or saturation.

## Review and verification

Updated the existing chip and board tests that had equated blocked
delivery with rejection. Assert no early OBF or IRQ and require the same
buffered input after enable without resubmission. Exercise a translated
make, active typematic, AD, F0 break, disabled advance beyond repeat
delay, AE, two zero-delay serial steps, one break and no further deadline.
The board check verifies the PIC request. Existing queue saturation,
serial cadence, keyboard command and physical lock tests retained.
Both changed tests failed on old production. The first fixed run exposed
the old two-observation assertion. A disposable line probe identified
the removed preflight. The normal zero-delay path now requires one
observation and the release test explicitly arms repeat before AD.
Six focused checks per width passed.

Production +14/-15, tests +27/-10, manifests +3/-3. The two manifests
cover 161 and 306 files. API and ABI unchanged. This is a correctness
change with one fewer query per eligible input. No throughput claim.

## Release checks

Both original Ninja/ccache graphs with retained profiles and 497
strict matrix entries each. 16 PE files match product, architecture,
version, publisher and Git hashes. All other 40 assets preserved.
x64 passed 718 unit and 48 integration. x86 passed 717 unit and 48
integration. No skipped tests. Serial LTRANS warning remains.

Repeated the [S117 protocol](t594-s117-replies.md) using its four
unchanged probe files and standard speed only. Each hidden Console
received one Enter tap. All reached and retained the defaults page.
The deterministic chip test forces AD during release. These real
launches check integration and do not guarantee that race happened.
No physical input, RDP or Window validation.

| Machine | Width | Welcome s | Enter to defaults ms | Paired S117 s | Paired S118 s |
| --- | --- | ---: | ---: | ---: | ---: |
| My5170 | x64 | 44.359 | 344 | 30.344 | 30.078 |
| My5170 | x86 | 59.204 | 547 | 47.672 | 41.156 |
| MyDeskPro386 | x64 | 115.547 | 328 | 92.203 | 88.297 |
| MyDeskPro386 | x86 | 152.282 | 391 | 121.938 | 118.422 |

The relatively long welcome times in the input checks prompted an
adjacent release comparison without Enter. A is 09a8704d9, B is this
delivery. Same machine, processor affinity per width, both widths
concurrent, x64 AB and x86 BA. Each screen stable for one second,
confirmation excluded. Earlier slowdown did not reproduce. DeskPro
x86 used 199.69 vs 195.97 billion process cycles despite a shorter
wall time. One pair per width cannot establish an execution speedup.
Continue with fixed-work non-PGO analysis of the [IBM loops](t594-s106-setup.md).
