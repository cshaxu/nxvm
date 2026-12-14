# Candidate packages

In priority order, pending owner admission.

1. **WHP entry probe** — Run a real-mode guest fixture, verify an interrupt,
  a transition to protected mode and a guest marker. Test cancellation and halt.
2. **Shared Machine integration** — Check NXVM chip dependencies,
  bind the WHP driver and test Console and Window with guest-produced frames.
3. **Direct Loader contract** — Establish Windows 2000 Setup entry state,
  initial BIOS requests and matching source media. Reject unsupported layouts.
4. **Installation devices** — Validate storage, interrupts, keyboard and display
  through the original Setup welcome screen.
5. **Installed boot** — Resolve NTLDR after guest reset and resume GUI Setup.
