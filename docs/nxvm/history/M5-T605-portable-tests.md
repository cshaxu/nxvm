# M5 T605 S5 portable tests

## S5 acceptance

Owner correction at S6. Original Git subjects T606 S1 P1-P9 map to T605 S5 P1-P9. No rewrite, replay or identifier reuse.

Owner approved direct refresh at 1039d2917. P1 5156fa379 admitted S1.
SoftPC main ed6c36a5bd6b60a201bdfa6d11e433f225783957 includes S42 P4
c12b03a7 and the earlier NXVM 8413f554 archive reuse. Same project MIT
authorization and notices. No external binaries or license changes.
P2 9dbc0ea62 imported test/lib, test/emulator, test/x86-debug and
test/x86-ibmpc at identical paths. Matching src trees required no edits.
Compared all 328 files and 320 SHA-256 entries plus the eight manifests.
All eight Git tree IDs agree with the [pin](../../../tools/nxvm/shared_baseline.json)
after delivery. No sibling dependency, ABI or product source change.

P3 b722e51f7 reused portable registration, diagnostics and manifest checks.
The root extends the configured link policy and retains Machine checks.
Portable registration owns interactive locking. The additional repository
gate exercises the four real suites with the expanded NXVM layer rules,
nested CMake, direct and indirect links, foreign fixtures and UINT32_C.
Host scalar enforcement remains local. P4 ff99158e3 pinned upstream and
normalized verifier work accounting. No-renames test and tools diff
+666/-290 including upstream +610/-40. Outer changes net -194 lines.
Preflight membership, local Git controls, extended negatives, package
manifests, documentation governance and LF passed. No weaker thresholds.

### Windows verification

Kitware 4.4.1 pair. The cache location gate rejected the first scratch
configuration. Corrected to the stable x64 Ninja tree. The independent
test/lib/support Release composition passed 125/125 in 26.46 s with
121 units, three desktop cases and one native audio case. No Linux builds.

Full Windows delivery used base 88a0abdb8, candidate ff99158e3.
Initial run-cffd349c-b9b1-4497-8cc0-a961344dc4d7 spent 584.989 s including
79.292 build, 63.220 discovery and 0.477 publication. Dual Release
graphs, all nine Apps, WHP and Soft, PC profiles, native resources
and real guests. Four WHP link proofs passed. Only MyPC110 desktop
missed its lifecycle pixel checkpoint after 368.25 s. Two CRCs
alternated late in the run. Root cause unconfirmed. No changed inputs,
bypass or relink. Resume against publication run-6e34ed0f-f2e4-456b-b514-7ddb392a5342
gave run-f733b5f0-23ea-4c0e-b396-eac042ff10f9 in 197.804 s. The desktop
passed in 149.31 s. Both specialized gates and Model 40 controls passed.

The full selection SHA-256 was
`1a4e7a346e93caa632486c630d5861cc38d126754e02136da521323e263c440b`.
1433 units, 171 integrations and 38 checks reconcile to 1560 successful
JUnit cases in 181 batches plus 82 mapped equivalents. Resume carried
1559 prior successes. No historical mutation reuse. The added boundary
gate executed on both widths. Workload mapping confirmed all 1642 rows.
P5 NXVM 19bf9a320, P6 MyNES a74ba8e78, P7 MyRaidenII 7c345700f and
P8 runos 3aae4eb13 used separate reviewed trees and verified pushes.
All 20 candidate and installed hashes agree. No other tracked assets
changed. Cleanup preview and application matched 816 files, 476066894
bytes. Preserve receipts and caches. S5 accepted under the corrected allocation.

### Candidate and installed SHA-256

| Receiver | SHA-256 |
| --- | --- |
| nxvm_0_5_0600_x64.exe | `e1972d2d486a9d70778498ff78c5e4df6913a63f8a5d2da7928c851818bfab46` |
| nxvm_0_5_0600_whp.exe | `70807677196c490c4d736a5cc6c6f4fd0e4f3e6163b0ffd0b4cd0467e65e2a75` |
| mypc110_x64.exe | `c4fbebd28d8ee97e225144c1b022293a3d987f222416c406cf5be248973861bf` |
| mypc110_whp.exe | `5f33a53c81d69ed7f3143e22ced184a0367c65cc964865636cac5e3c23517587` |
| myob300_0_5_0600_x64.exe | `b24cb6f75bfa7f282415fd6ba00a524ba7b874099072473b29340608322a505f` |
| myob300_0_5_0600_whp.exe | `a4606fbbdc8d1b1c58e082a6dc1451b6d121a9830bff2e6747d88182e17db249` |
| mynes_0_0_0044_x64.exe | `c0f043a7c03a3ab66dd4cfb350ec6932f92dfac2a950e419bee5a46c138b79bb` |
| myraidenii_0_0_0007_x64.exe | `254b7d82de716a88748782f0d6dfeb7550a62c67554825f67516413f7004f6d2` |
| my5160_0_5_0600_x64.exe | `3394dcb6143521891841899804b5e15bb4e3d1375a10d4722101ad4882ec2347` |
| my5170_0_5_0600_x64.exe | `ae52ec533341f91aaca615ff0eb637dcbc743fff01cf358e65f8d211c68d7c4a` |
| mydeskpro386_0_5_0600_x64.exe | `f5839e81d797f56f9f0718006d5038153350986658a73c500a62d75262aa4267` |
| runos.exe | `0acb9d987be4d03325445cb16303a2c8de9d2686653ca16f8fe205077901860c` |
| nxvm_0_5_0600_x86.exe | `c3317b8d0b88741431cad50d86b969510730c15b1f2fea5ce76542031ae1c6aa` |
| mypc110_x86.exe | `6d76074b6b922a6ebaf223ce4e8646b2f5eaca09bace42ebb1d913b267965e2d` |
| myob300_0_5_0600_x86.exe | `dd0959e19415624f6ea7f5de4bf2547fe36f815f96dd7993d373058dda87b909` |
| mynes_0_0_0044_x86.exe | `bdd71de41cba84564c9e5b79ee0cc0286f106eddb201d770905f54b05e18dcc7` |
| myraidenii_0_0_0007_x86.exe | `293cdba939a927d130504390180c8961f4311f270f4f85a9a2a6e30c43970fc7` |
| my5160_0_5_0600_x86.exe | `3cd75161a4918e8fa0195a1bedde6a543ada5e372b4dd9f73fec0e2d861dc279` |
| my5170_0_5_0600_x86.exe | `1c2afe477ffcf79a0240f967c2c03c38d8ca82f254a106210844d8055673906e` |
| mydeskpro386_0_5_0600_x86.exe | `aa13496be85efaccc8f2570070308e0b668ac435050f7284173b8bdf11d08c6c` |
