# M1 T22 Windows 2000 ACPI takeover

## S1 platform and lifecycle

| Field | Contract |
| --- | --- |
| Identifier Mode | New M1 T22 S1 after T21 S2 P9. |
| Admission And Approval | Owner approved at a3b038939. Combine related implementation before one final RunOS Large. |
| Objective | Install SP2 in guest, prove actual ACPI HAL and automatic S5. |
| Non-goals | No XP, frozen edits, new ROM or replacement of PIC disk. |
| Reference Baseline | T18 S4 and T21 S2, existing ACPI profile. |
| Candidate Proposal | [Takeover](../proposals/m1-pre-xp.md#windows-2000-acpi-takeover). |
| Files And ABI Surface | App firmware, board, machine, matching tests and evidence as indicated. No planned ABI change. |
| Applicable Rules | RunOS guide reading set, shared execution, architecture, coding and document rules. |
| Verification | Focused diagnostics, one Windows Large, RunOS integrations only, PIC regression. |
| Expected Markers | Actual HAL, tables, IRQ routing, timer, SCI, storage, input, RunVid, desktop, restart, cold persistence, S5. |
| Asset Needs | One disposable Direct working disk from local DOS setup sample. No media in Git. |
| Reporting Requirements | Capture guest progress, idle, controls, drift, resource use and failure evidence. |
| Stop Conditions | Failed takeover, lost interrupt, hang, data loss, unexpected scope. |
| Exit Criteria | All takeover checks, seven gates, manual preview, clean worktree and remote verification. |
| Original Owner Request | Complete T22 continuously. Code complete before unified acceptance. |
| Similar-Issue Sweep | Firmware namespace, interrupt handoff, fixed events, restart and power-off. |

One linked installation lifecycle. P1 admission, implementation and tests
by owner, publication, then evidence. Replan on independent blockers.

## S1 takeover evidence

Local English Professional SP2 OEM (SP2POEM_EN), one 2015 MiB
disposable Direct disk derived from the DOS setup asset. Start WINNT
in guest, local I386 source, keep FAT. The owner accepted the agreement
and authorized F8 and local media key use. No F5 or HAL override.
No distribution of credentials, installation files or disk.

- Original HAL initialization stopped with 5C (3000/1/8/0).
  The I/O APIC had returned 00170011. RSDT, FACP and APIC were still
  mapped. After enumeration the controller count went from one to zero.
  The SP2 HAL copied the advertised 244-byte FADT into its legacy
  layout, reaching adjacent MADT state. A 116-byte revision 1 table
  kept that state intact. CF9 remains implemented independently.
- Next A5/02 required PCI root resource reporting. Flat system-bus
  children then gave 1E in ACPI.SYS, including with an empty routing
  package. Identify the root by HID and UID, put the fixed children
  under the actual ISA bridge and omit fictitious INTx links.
  This reached 7B until the root also reported legacy I/O and VGA.
  Keep BAR decode limited to the programmable board apertures.
- On the corrected diagnostic image the guest programmed PM1 enables
  0321 (implemented bits 0101), SCI_EN and IMCR 70/01. ATAPI saw
  IDENTIFY and FLUSH. Welcome at 26 s, text Setup complete at 328 s,
  automatic restart around 344 s. New HAL PM accesses, graphics and
  input on the same child. In 279.015 s after reboot 119 B1 injections
  and repeated PM1_STS W1C, consistent with the 24-bit timer edge.
  Device detection included long waits. Installation timings include
  observation and operator time, not a normal boot benchmark.

GUI Setup finished and restarted. Both FAT copies agreed. SETUP.LOG
selected halaacpi.dll as hal.dll (5.0.2195.2787, SHA-256 prefix
3616bd95d565). Device Manager reported ACPI Uniprocessor PC.
SETUPERR included Spooler error 1055 and a final-phase warning.
Print Spooler was running later. SETUPAPI had 39 FILEOP_ABORT records
including language files, mtstocom.exe and wbemperm.exe. No claim
of optional component completeness. Staged only RunVid driver files
on detached media, installed through the guest wizard, checked Device
Manager and installed binary (9351b45965a5). Normal shutdown, cold
boot of this disk on the published executable, login and desktop.

### Release observations

- One 800x600 boot with the 30 s loader menu. RunVid by 65.7 s,
  login observed at 72-82 s, desktop by 129 s after credentials
  around 115 s. No boot median. Login CPU 5.46 percent of one core
  over 84.453-108.781 s, private bytes 187543552, 428 handles.
  Desktop 7.90 percent over 142.391-164.141 s, 187408384 to
  187473920 bytes, 422 to 423 handles. Short observations only.
- Twelve posted characters appeared in order. Region change p95
  78.79 ms including capture and polling. Synthetic title observer
  timed out. Console Ctrl+Alt+P paused, repeating at prompt did
  not resume. Ten pause and r pairs measured by console changes,
  p95 18.19 and 40.14 ms. Boot, idle, input and resume challenges
  remain open. No comparison with a PIC median.
- Guest vs active host 244.867/244.873 and 264.594/264.596 s.
  DMA 42336256 bytes read, 2150400 written, zero faults.
  Start menu shutdown, saving settings, one stale VGA logo sample,
  then console confirmed ACPI S5 power off. Machine stopped.
  The observer missed scrolled text, console readback confirmed it.
  Guest PM1 request stopped execution before q closed the monitor.
  Wall 344.094 s, CPU 81.750 s including manual interaction.

### Delivery and review

P2 5a6b447f7, P3 2129852f5. RunOS Windows Large only.
Full run-1ef0cbc9-aee4-42ad-a2ac-9aae3f1e3a97 took 69.944 s
(21.563 build). Publication run-8fb2807d-bf7d-4dfd-aec7-ceee63c9e580.
PCI missed reset after the second PCI CHECKED and guest-linear
reported error 1460. Both recorded VP status 5 reason 7.
Focused checks passed, including RGB and CF9. Cause unresolved.
Resume run-156b47e8-784d-4070-a534-df93a98ed1c3 took 17.836 s
for two failed and three unstarted batches. Original assertions
and timeouts, 28 covered including 21 integrations. Preview SHA-256
81341275c369c44c6ec2ac51e0812faee698299a89207b3e2d51d5ec1f0997cd.

Seven checks: no fallback, board owns bounds, firmware describes
them once, monitor only reports stopped S5, explicit AML checks,
timings above, matching firmware tests. No ABI or frozen changes.
Eight Git trees match 312e4595. Removed temporary media, probes
and test scratch (2653043791 bytes). Keep local diagnostic logs
and selected images for RunOS follow-up until M1 review.
Original PIC assets unchanged. XP proposal edit outside packet.
