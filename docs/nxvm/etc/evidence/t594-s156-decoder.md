# T594 S156 - Combined decoder release trial

[Measurements](t594-s156-decoder.json). Reject C for this release.
The full [S155 source and isolated controls](t594-s155-modrm.md)
remain available, including the replacement and its hash. Trial Shared
commit c9bc3afd7, +114/-585 production and +1/-1 manifest. No change
to ABI or tests. No trial EXE is a published Git artifact.

## Qualification

Rechecked the two source hashes, the four Core and NXVM manifests,
497 strict matrix entries per width, nine focused CPU cases per width
before feedback, retrained both feedback sets, cached full release,
all sixteen PE identities and deployment hashes, 41 preserved non-EXE
inputs. Passed 718 x64 and 717 x86 unit cases plus 48 x64 integrations,
no skips. No x86 integration or performance comparisons.

## Performance decision

A = 072d40029 release, B = C decoder with refreshed feedback.
Same serial x64 speed=standard [method](t594-s154-level.md).
Seconds from start to the first stable observation, one second
confirmation excluded. All pairs reached their intended endpoints.

| Product | A | B | Additional full pairs A / B |
| --- | ---: | ---: | --- |
| NXVM | 1.594 | 1.500 | |
| My5160 | 35.297 | 35.296 | |
| My5170 | 20.578 | 18.891 | |
| MyDeskPro386 | 55.562 | 75.453 | 65.484 / 92.187, 60.875 / 75.031 |
| MyPC110 | 50.307 | 72.509 | 48.672 / 49.577 |
| MyOB300 | 115.887 | 98.848 | 71.519 / 129.761 |

Second pairs B then A. Third DeskPro pair A then B. Same isolated
inputs. DeskPro median elapsed 60.875 to 75.453 seconds (+23.9%),
process cycles 113.59 to 132.51 billion (+16.7%). Across all three
pairs the extra process cycles after the first KB mark alone are
12.74, 15.16 and 8.66 billion. The short separate ABBA control to
that mark averaged 39.72 versus 39.90 billion cycles. Thus first
memory count alone does not explain the repeatable release risk.

PC110 reverse order CPU time 45.94 versus 45.78 seconds. OB300 order
reversed the apparent gain. Concurrent unrelated host load was observed
during follow-up. These samples cannot isolate placement, compiler
feedback or host effects. Do not infer general speedup or attribute all
of the slowdown to decoder arithmetic. Next isolate register selection
from memory addressing under the same DeskPro boot workload, reporting
CPU cycles before and after the KB mark before another publication.

The initial OB300 pair matched the Program Manager region 302f07c5
and every row below the top, with distinct full CRCs as in S154.
An additional B attempt failed with helper exit 1 and an effectively
black last capture, no valid stable receipt. The wrapper did not retain
the child traceback. Cause unknown. A separate logged BA pair reached
the same target, both full CRC c67671e0. Failed attempt excluded and
retained as a failure, not counted as passing. No manual RDP session.

## Restoration

Restored the exact 16 pre-trial EXEs, source and manifest after
checking the trial and prior hashes. Returned both cached Ninja trees
to the previous verified feedback directories. Rebuilt and ran nine
focused CPU cases per width on the restored source. The full counts
above refer to the trial. The unchanged accepted release retains its
[S154 qualification](t594-s154-level.json).
