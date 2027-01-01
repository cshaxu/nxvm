# T623 S65 Public checker boundaries

P1 2b636ca3d4 admitted concurrent Lib, outer AB and CD reviews against
be9b68ce0c. No production C or headers, ABI, sibling or Linux builds changed.

## Ownership and constraints

Lib supplies registration, include and alias checks, package header
resolution, inward links and policy collection. KVM declares its raw
publisher restriction and grants only the named internal paths access.
The platform rule rejects foreign Win32 aliases without naming consumers.
Emulator, KVM and Debug own fixture permissions. Debug and Product own
specialized link checks. Product declares the hotkey policy name.

Base, Soft, WHP, Hardware and Machine declare their test dependencies
locally. WHP owns native vocabulary, Hardware owns board edges and
generated timing headers, Machine owns backend grants and naming.
PublicPackages.cmake supplies repository selection. Standalone packages
use their own dependencies. Adding a consumer changes its declarations
and the repository composition. Removing a provider still requires
updating its actual dependants. No external repository was built.

## Evidence

Focused L0 256/256 in 15.176 s and L1 867/867 in 48.661 s including
preparation. A scope error in earlier preflight lost Base declarations.
Loading declarations per package restored the check. Sixteen disposable
cases covered adding and removing an outer symbol policy, forbidden
address-taking, authorized publishing and console writes, foreign aliases,
missing headers, plain and interface links, backend scope and CD edges.
No synthetic cases were registered for daily execution.

Windows full all run-60e545e1-4afc-477b-a029-403c24c54747 built in
38.432 s and published run-4a68bcb9-b284-4ae1-b4d3-e4a3408e097d.
RunOS guest-qualify reset took 1573 ms against 1000 ms. The first
attempt failed after 214.742 s. Resume run-20f1d473-0470-4cbe-aa91-ca378e3a3969
passed in 37.195 s on the same publication, including guest-qualify in
5.69 s. The timing variation remains unexplained. The two invocations
totalled 251.937 s before Git. No fresh single-pass speed claim.
No new visible console or LibKvm window was observed at 50 ms sampling.

1. Performance. No product runtime work added. S64 took 193.656 s
   in one pass. This delivery needed the documented continuation.
2. Complexity. Common traversal and package hooks replace component
   switches. Production functions and cyclomatic complexity unchanged.
3. Boundaries. Providers own contracts, consumers own local exceptions.
4. Economy. Shared header and link checks replace repeated implementations.
   P2 changed 57 files with 361 insertions and 291 deletions including manifests.
5. Dependencies. Independent and combined graphs retain inward links,
   fixture scope, ownership, native exclusions and missing-header checks.
6. Correspondence. All 1553 S64 names and identities matched both ways.
   Foundation 25, L0 256, L1 867, L2 225, L3 163 and gates 17 passed.
7. Execution. Failed and unfinished work used the normal continuation.
   All 16 installed images matched candidate and receipt digests.
8. Consistency. Twelve AB package trees matched the registered snapshot.
   Both Windows widths use the same policy collection mechanism.

P2 through P6 pushed 6753d40ef4, b494c1cb30, dc6e35508c, 7949934313
and db8d26e0ca. Twenty receipts archived. Current scratch empty.
Cleanup flagged the unrelated existing rc232-m0 entry, preserved.
S65 closed. T623 remains open.
