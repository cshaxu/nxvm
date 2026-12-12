# T594 S70 - MyPC110 first-row capture attribution

The [S69 supplementary mismatch](t594-s69-cache.md) is explained by
host window decoration in the private desktop capture after a resize.
The usual reference already contains a grey strip. The alternate capture
continues that strip to the right edge. Neither is a raw guest image.

## Isolation

Reused the S52 observer and S67 scratch linking method against 87bb6f05e.
The [receipt](t594-s70-capture.json) includes probes, controls, hashes and
observations. Run black.py and skip.py on a private desktop. For the
instrumented x64 build use build.py, long.py d1, size.py and receipt.py
in the S70 scratch directory from the repository root. The receipt's
a1 through c1 were preliminary capture controls, separate from the replay.

- WM_SIZE client observations were 664x521, 320x350 and 640x400.
  The full run then reached the pen prompt at 640x475. In 84 renders
  at height 400 and 32 at 475, both the source check and the rendered
  surface counted zero nonblack pixels at x=328..639 of row zero.
  The separate 480-high transition did include nonblack pixels in two
  renders, equally in source and surface. No frame filtering.
- A standalone framed Win32 window painted only solid black. PrintWindow
  with flags 3 on the same kind of inactive desktop returned grey
  FF555555 at x=0..327 after 320 to 640. A prior width of 400 moved
  the boundary to 408. Without the narrow resize the whole first row
  was grey. With WS_POPUP it was black. Every lower row was black in
  all these controls. Skipping the intermediate capture reproduced
  the same boundaries. At 640x475 the 320 control also reproduced the
  isolated FF141414 pixel at x=328, followed by black.
- Flags 1 left the prefilled destination unchanged in the standalone
  test and could affect later captures. The full replay used flags 3
  only. All six instrumented launches preserved original inputs and
  passed pause, resume and exit.

## Full-image replay

Using the independently observed full-width grey row in place of row
zero of each saved image changes only x=328..639. The first CRC was
verified before replay. No other row or alpha byte was changed.

| Frame | Usual CRC | Replayed and S69 supplementary CRC |
| --- | --- | --- |
| Initial blank | 6f851d58 | 6a9b8953 |
| DOS phase A | 67ceedb2 | 62d079b9 |
| DOS phase B | f6f9c88f | f3e75c84 |
| Pen | 68a22286 | a1363b2c |

Correction to S69: its respective DOS phase pairing was reversed.
The same-phase XOR is 051e940b for both. The pen XOR is c99419aa.
The original failed observation remains failed. No new accepted CRC,
mask, timeout or product change. Use pre-presentation pixels to
cross-check future capture failures before attributing a performance
regression to guest execution. Keep full native checks separately.

The old run did not log WM_SIZE. Which native repaint or scheduling
sequence selected the full strip in that process is unknown. The
controls establish sufficiency without a CPU, guest or cursor. They
do not distinguish Windows internal drawing from capture implementation,
or prove what an interactive RDP user saw. No x86 rerun, product
rebuild or full qualification in this research step.
