# M5 T623 Windows isolation

## S5 proposal

Use four slots across widths and a private desktop for each Windows batch.
Reuse the native desktop probe under the existing process supervisor.
Keep device leases and separate outputs. Check nested desktop identity,
streams, exit, cleanup, total concurrency and full Windows delivery.

## S5 Windows delivery

Td S216 through 4fa5b21d12. P1 71af51be30, Shared 9eb9a8261b,
NXVM ed1c25f04e, MyNES 32b5323d4f, MyRaidenII 3e7b21f8fd,
sixteen Windows images 34cb7450b6. The local INI is outside delivery.

Full all run-c8ccf6fd-8be1-48a2-bc65-383d9eb95e4f passed in 388.635 s
including build 21.047 and qualification 343.870. Common 1196/1196,
L1 228/228, L2 163/163 and Checks 41/41. Reconciled 190 private CTest
commands across slots 0 through 3, both specialized checks, build and
binary audits. Supervisor lookup only resolves a tool path. Portable
desktop tests passed. No Linux build or manual game observation.
First attempts exposed an eight-slot cache and a shadowed launcher.
The official configure now pins both aggregate counts and the timeout
weight uses a separate name. A misplaced scratch script briefly failed
a parallel workspace check before admission. Removed before verification.

### Eight checks

- Performance. Two jobs per width, four total, retained inventory reuse.
- Complexity. One launcher, no desktop routing in product control flow.
- Boundaries. Shared test tooling owns the native Windows helper.
- Simplicity. Reused the PC probe and existing supervisor.
- Dependencies. No public package, application ABI or runtime dependency added.
- Tests. Nested desktop identity, raw arguments, streams, status and three
  process cleanup scenarios passed under the actual supervisor.
- Execution. All four layers retain device leases, coverage and job deadlines.
- Consistency. Build, qualification and diagnostic routes share the cap
  and bootstrap. Desktop creation failure stops launch.

## S5 closure

P7 4b5237923a retained the delivery evidence pending owner approval.
The owner approved cleanup for P8. Archived all 20 receipts including
the two failed attempts and preserved the credential manager sentinel
with the push record. Verified the graph digest for 1317 generated
files before cleanup. The active output directory is empty. The final
global sweep reported an unrelated RC232 workspace, left untouched.

Verified the staged patch against the exported bytes before retiring
the private checkout and branch. The local INI is byte-identical.
No product or tool changed after full verification. P8 closes S5 with
documentation checks, diff review and remote verification.
