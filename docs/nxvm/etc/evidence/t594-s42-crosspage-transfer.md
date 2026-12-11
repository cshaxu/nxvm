# T594 S42 - Shared CPU crossing-transfer reduction

Baseline: `d34fd8567`. This implements the exact refined source selected by
[S41 research](t594-s41-nonpaged-transfer-research.md), not its superseded
extraction-only candidate. Production CPU SHA-256 is
`aad453e792c1752c3c9d42c1f79d88749324f7afcbc2d84d485ecdef350c2090`.

## Actual change review

The production change is confined to `src/x86-core/cpu/cpu_instructions.c`:
Git reports +57/-69, net -12. S41's equivalent retained patch had +59/-71
because its diff partition differed; the complete resulting file hash is identical.
One private helper owns crossing-page read/write preparation and transfer.
It uses the existing compiler-guarded noinline convention to keep crossing
temporaries out of the ordinary transfer frames. No public interface, persistent
state, alternate executor, App branch or timing downgrade is introduced.

Non-paged crossing addresses are already physical and use zero paging attributes.
The helper skips two otherwise unused translation records and their no-op commits.
With paging enabled, both pages are still prepared before either is committed;
commits precede ordered first/second physical transfers. Each existing exception
check remains. Provider calls, bus lanes, preview/provenance, legacy segment
wrapping and the 486 timing tail retain their owners and ordering. Validation-only
access is deliberately retained separately because it must not perform device I/O.

The existing CPU TLB/translation fixture gains one non-paged word-crossing
regression for its existing 386, AM386SXLV and 486 profile table: actual MOV read
returns the expected word without writes; actual MOV write updates both bytes
and produces exactly two byte-write callbacks. Test diff is +20/-1, net +19.
No test executable, framework or private testing API is added. Existing TLB,
page-fault, bus, alignment/cache and segment tests cover the preserved paths.
Both manifest changes replace exactly one content hash each.

Lib, Emulator, X86 Debug, X86 IBM-PC, X86 NXVM and App production sources remain
unchanged. All sixteen publications are required by the approved Shared batch,
including the two Apps that do not consume this CPU change directly. User inputs
and media are not part of the source or publication changes.

## Qualification and scope

The hidden qualification driver reuses the original two Ninja/ccache trees,
refreshes the two source-matched release PGO datasets, builds all registered
targets and runs both widths' complete unit/integration sets. It verifies exact
test identities against S40 and current registration, not just counts. Aggregate
publication uses the existing repository recipe and verifies final PE width,
version and SHA-256 against each publication message. Its budget is 900 seconds,
based on the preceding measured 507-second aggregate publication, rather than
the originally drafted 300-second aggregate allowance.

Both complete builds and registered test suites pass:

| Architecture | Build | Unit | Integration |
| --- | --- | --- | --- |
| x64 | 527 steps, 187.17 seconds | 716 passed, 281.32 seconds | 48 passed, 92.04 seconds |
| x86 | 527 steps, 198.89 seconds | 716 passed, 120.95 seconds | 48 passed, 112.42 seconds |

There are no failures or skips in the 1,528 executions. Each exact name set matches
current registration and S40. The added translation regression passes in both
widths. Build warnings are limited to the existing serial LTRANS notices.

Aggregate publication completes in 439.68 seconds. All sixteen deployed files
have new hashes and independently match their final publication receipts, PE
width and current product version. All eleven owner INI/CMOS inputs are unchanged.
The final CPU source still exactly matches S41's selected candidate. Documentation,
LF and diff checks pass. [Qualification receipts](t594-s42-crosspage-transfer.json)
retain exact test names, log/JUnit hashes, PGO identities, artifact identities and
owner-input hashes.

No Windows startup, application-launch or physical RDP mouse responsiveness
improvement is claimed from this publication. S41's no-PGO fixed-work results
remain separate from release PGO and correctness qualification.

After native task exit, the real cleanup tool previewed and deleted 31 owned
scratch files (2,428,406 bytes); stable Ninja and ccache remain. The
[cleanup inventory](t594-s42-cleanup.json) records file hashes and applied result.
Shared `b36fcfc1b`, MyNES `664286dcc` and MyRaidenII `77f9aaca9` were each pushed
immediately after their scoped commits. NXVM delivery contains the twelve PC
artifacts and this evidence; coordinator acceptance follows its push and final
clean-state verification.
