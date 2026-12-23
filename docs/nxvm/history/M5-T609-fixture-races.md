# M5 T609 test fixture races

### M5 T609 S1 test fixture races

Identifier Mode: New. Owner priority after T608 S11 closed at 903967f46.
[Plan](../proposals/m5-fixture-races.md) and [record](../history/M5-T609-fixture-races.md).
Read the NXVM guide, status, queue, roadmap, architecture and coding guides,
Contributing, shared execution, architecture, coding and documentation rules.
Scope shared Windows cleanup and headless fixtures. No product, ABI, release,
media, peer tree or Linux changes. Use the registered Windows repository
checks with original deadlines, real reparse rejection and real process
termination. Verify cleanup, seven gates, docs and remote. Stop for a
weakened check, a live descendant or unexpected ownership. P1 admission,
Shared P2 cleanup, Shared P3 PID handoff, NXVM P4 closure.

- **Directory scan race (Medium).** During [T608](../history/M5-T608-viewport.md#s1-closure), repository.build-environment created its ordinary scratch while repository.build-cleanup compared two directory listings. Isolate concurrent root mutations without weakening link rejection. Original negative passed on scoped resume. Recurred in [S10](../history/M5-T608-viewport.md#s10-platform-and-window-ownership) at 7bab16e0.
- **Headless supervision PID handoff (Medium).** f71ec11a reported PID zero. File existence can precede PID contents. Confirm with the producer and publish a complete marker atomically while keeping the process termination assertions. Unchanged check passed on resume and final qualification.
