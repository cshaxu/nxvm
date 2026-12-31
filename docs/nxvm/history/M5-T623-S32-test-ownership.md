# M5 T623 S32 L1 and L2 test ownership

| Field | Required record |
| --- | --- |
| Identifier Mode | Continue T623 after S31 P4 and Td S223. |
| Admission And Approval | Owner requests parallel implementation of the three-level rule. |
| Objective | Prove private behavior in L1 before trimming repeated L2 work. Keep distinct user journeys. |
| Non-goals | No new levels, public package changes, Linux outputs, production, media or ABI changes. |
| Reference Baseline | 253e78dca4 and S31 full 37f7dac4. |
| Candidate Proposal | Td S222 audit corrected by S223. |
| Files And ABI Surface | NXVM EXE and PC tests, MyNES, MyRaidenII, RunOS and Shared integration tests where justified, Windows matrix and NXVM records. |
| Applicable Rules | Selected product reading sets, shared architecture test ownership, coding boundaries, execution, documentation. |
| Verification | Review assertions and negative paths, eight-slot Windows delivery full all, compare selections and hashes, documentation and remote. |
| Expected Markers | Diagnostic details and active debugger errors at L1, preserved loader, recovery and real host observations. |
| Asset Needs | Existing local Windows fixtures only. |
| Reporting Requirements | Per-owner disposition, distinct obligations, timing, failures, eight gates and push. |
| Stop Conditions | Coverage loss, unsafe fixture, owner conflict or unverified transfer. |
| Exit Criteria | Reviewed equivalence, verified Windows delivery and clean remote-aligned checkout. |
| Original Owner Request | Use multiple agents to implement internal L1 and L2 layering only. |
| Similar-Issue Sweep | Examine all product and platform registrations and analogous negative cases. |

Helpers read this packet, their product authorities, S222 and S223 and
their tests and production callers. Host owns test/exe-nxvm only.
NES owns test/dll-nes only. Guest owns test/dll-runos only and reviews
test/integration/whp read-only. Coordinator covers remaining tests.
No helper writes generated outputs, fixtures, Git or documentation or
runs builds. Join with assertion maps before cross-review and sole
coordinator qualification. Host reviews NES, NES reviews Host and
Guest reviews coordinator changes. Coordinator reviews Guest.

## Review and delivery

P1 1ef43bf176 admitted three helpers. Host and NES cross-reviewed.
Guest independently checked the PC fixture, RunOS object group and
test header. Coordinator reviewed the combined changes. Initial admission
and some inspection commands used the default PowerShell contrary to
execution policy. Switched to explicit CMD before qualification.
A later quoting error left two empty files. Removed both and verified
the index again. No product script or Linux output added.

- Shared P2 66e6b59492 checks actual stderr and native exit in host.config.
  Both repeated section forms, repeated backend, unknown option and path
  diagnostics now have direct evidence. Retain missing INI, bad display,
  PE and ABI rejection, banner and replacement. Removed unused optional
  other-backend branch. No registered case supplied that argument.
- MyNES P3 01e3c8a652 covers paused debugger rejection and running
  transitions. L2 retains RAM stability after rejection, stepping,
  disassembly, breakpoints and returning to the monitor.
- RunOS P4 8c523ed7a0 shares one config object. L1 checks a valid VRAM
  boundary and 24 invalid inputs. L2 retains a representative ACPI
  rejection, network conflict, duplicate keys, media and lease behavior.
  WHP mapping and VP cleanup failures still need real resource transitions.
- Shared P5 38bbc40dce removes obsolete NES and RunOS binding exceptions
  and an overwritten INI write. PC launch retains legacy and CWD decoys.
  Reviewed the remaining L2 inventory for distinct firmware, desktop,
  DOS, ROM, audio and storage interactions. No exhaustive assertion audit
  claimed. Public packages and runtime code unchanged.
- Shared P6 9347712634 published two EXEs and fourteen DLLs. Checked
  installed and candidate SHA-256 and exact index bytes.

## Eight review gates

1. Static launch count drops by 31 per full selection (four per host
   width and 23 RunOS). Two CMake stderr captures added. No wall speed
   claim from resumed execution.
2. Removed five NES comparison/search helpers. New NES rejection loop
   and two RunOS input loops keep data separate from control flow.
3. Private parsing and command policy stay inside each product.
4. Exact text comparisons replace newline emulation. Relative INI
   remains in memory until needed.
5. Shared test declarations replace board-local product prototypes.
   No new binding exception or production dependency.
6. L1 covers private contracts. Preserve L2 real observations above.
7. Same selection c09a2f06721b as S31. Eight private slots. One graph
   producer for RunOS config. No new layer or case.
8. Mirrored product test paths, test interface header, unchanged ABI.
   Checked packet, queue, links, four documentation gates and diff.

## Evidence

08dfdb13 failed component-headers on the obsolete NES macro exception.
Focused review also found a local RunOS declaration. Fixed both before
the final build. fc4d9074 (183.145 s) published 51d04576 and failed
guest-native with Win32 6 after 5125 ms. Same release resume c2fecec6
(40.744 s) passed native but guest-qualify reset took 1687 ms against
1000 ms. Resume 9b392b09 (68.732 s) passed on unchanged input
3ec340e36143. No threshold adjustment. Causes unresolved. Retain
the native and reset probes. Neither failure proves an inner defect.
Final Common 1188, L1 228, L2 163, Checks 41 all passed. Six receipts
archived, current empty, pre-existing rc232-m0 reported and retained.
Seven guest disks inventoried. T623 remains open.
