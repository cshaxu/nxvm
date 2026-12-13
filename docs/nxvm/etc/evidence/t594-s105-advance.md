# T594 S105 Sequential advance delivery

Integrated [S104 E](t594-s104-advance.md) by digest in 06c0fc4ba.
34 adjacent advance/immediate pairs use one private helper. Only complete
direct byte pairs with matching instruction entry and prefetch position
skip the intermediate advance. Prefix, wrap and bus-visible cases retain
the two operations. No change to ABI, guest ticks or port handlers.

[Receipts](t594-s105-advance.json) record both plain focused suites,
retrained PGO, strict matrices, 16 committed PE hashes, 1435 unit and
96 integration passes. Rechecked logs, XML, assets and commit bytes.

Hidden MyOB300 Console, affinity mask 4, [S100](t594-s100-dos.json)
DOS copy and original card, F1 on prompt, first DIR CONFIG.SYS to
prompt. A is 061b7f9c4, B is this release. One pair per width in ms.

| Width | Boot A | Boot B | DIR A | DIR B |
| --- | ---: | ---: | ---: | ---: |
| x64 | 20656 | 19906 | 1500 | 1500 |
| x86 | 34656 | 31515 | 2547 | 3000 |

Discarded a pilot whose free-space assertion assumed an extra 512-byte
diagnostic. Plain DOS reported 15341056 free and one 690-byte file on
all measured runs. Both boot samples improved, but x86 DIR took 453 ms
longer with 2.4% more process cycles. Single pairs cannot establish a
repeatable release gain or explain scheduling. Retain the measured
plain CPU simplification. No claim of meeting the one-second target.
