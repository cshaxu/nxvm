# NXVM T594 S173 receiving review

The old Board freed backing even when Core Machine destruction failed.
Construction unwind duplicated that path. Normal Product teardown
released the adapter and stream before learning the executor outcome.
After Emulator shutdown and unbind, both paths now check status and
retain the owner on failure. The integration probe also reports failed
cleanup. No change to the shared ABI, software timing or V30 identity.

## Similar-issue sweep and closure check

Run at repository root. Inspect every matched call for status propagation.
The last check catches a standalone discard in this App's production C.

```powershell
rg -l 'x86_core_machine_destroy\(|myraidenii_core_board_destroy\(|myraidenii_machine_destroy\(' src test cmake docs
git grep -n -F 'x86_core_machine_destroy(' -- src
$hits=git grep -n -E '(x86_core_machine_destroy|myraidenii_core_board_(release_machine|destroy)|myraidenii_machine_destroy|lib_audio_pcm_stream_destroy)\(' -- 'src/app-myraidenii/*.c'
if($LASTEXITCODE -or !$hits){throw 'Missing release sites'}
$bad=$hits | Where-Object {$_ -notmatch '(lib_status | = |return |if \()'}
if($bad){throw ($bad -join [Environment]::NewLine)}
$hits
```

The [caller audit](../../../nxvm/etc/evidence/t594-s169-contract.md#similar-issue-sweep)
still applies outside this App. Fifteen PC Board construction sites,
one plan construction site, two Soft and one WHP allocation unwind
precede execution and fallible VP acquisition. The running PC session
checks status. MyNES has no such executor. Test fixture disposal,
declarations and historical references do not own a production
session. MyRaidenII now has one checked Core destroy call. Board
creation returns a retained owner on cleanup failure. Product checks
the Board, adapter and any stream whose ownership never transferred.

## Verification

On both GNU Release widths link the Board test with wrappers at reset
and executor destruction. Fail reset and its cleanup, then release the
returned Board. Separately refuse normal destruction, check the original
borrowed handle, then release and finalize once. The wrappers inject a
status before the real call. They do not model a new guest CPU.
The composition test checks a failed join binding, later executor
failure, withheld adapter destruction, failed stream cleanup, retry
and a new session. The driver test exercises stop, wake and reset.
A permanent failure leaves resources alive until process termination.
The opt-in startup and Console probes use the existing inventory
and external archive. Candidate hashes and checks follow.

| File or log | SHA-256 |
| --- | --- |
| myraidenii_0_0_0007_x64.exe | cb331081ec0b1547f98a843bc0b77127b6e2c60e906dbfe63ce6c14a584c9af6 |
| x64 startup | 93c227871443ea25173ae18d2563fbe0290888adfdc61f19e413c0c12d3564d0 |
| x64 console | cfb32958610899ce0ecdceb463bdaad56c39a58cc620c8dd47e8ef08f488b9b5 |
| myraidenii_0_0_0007_x86.exe | 4ccb89c8f776fc6f9933b229c53f64a969428c51d8acb1e4321f09b42907a56c |
| x86 startup | 93c227871443ea25173ae18d2563fbe0290888adfdc61f19e413c0c12d3564d0 |
| x86 console | cfb32958610899ce0ecdceb463bdaad56c39a58cc620c8dd47e8ef08f488b9b5 |
