# Interaction

Launch runos.exe without arguments. Use fixed firmware and [media] fixed_disk0 in runos.ini beside the EXE
for the C: disk. The adjacent fixed_disk0_mode key selects direct (default)
or overlay (discard changes on exit). Never select a ROM or accept a command-line path. Report host errors separately from
guest output. No CPU speed control or host drive discovery in the first machine.

The optional [display] initial_full_screen setting accepts 0 (default)
or 1. At 1 present VGA text as pixels from startup and seed the Emulator
Window fullscreen preference. A normal window may briefly appear before
the existing asynchronous transition. Never reapply the INI on a frame,
reset or hotkey. Redirected output remains independent of this preference.

Use the same machine and input path across Console and Window. In VGA text
mode publish both character cells with attributes and a rendered window frame.
When Window presents the running guest, show only RunOS, the build
timestamp and hotkeys in Console. Keep the cursor hidden and the command
reader inactive. Pause returns Console to the monitor.
Closing the KVM window requests an enabled ACPI power button on the
machine thread. Keep showing the guest until it powers off. Without
button support retain pause. Console close is outside this contract.
After guest APM or ACPI S5 power off, a confirmed machine stop exits
the interactive session through normal cleanup. Reset and errors do not request exit. Redirected diagnostics retain their own protocol.
Use the RunOS
Ctrl+Alt bindings for P (pause/resume), I (switch Console / Window), F (toggle fullscreen), D (guest
Ctrl+Alt+Delete) and M (release Window capture). With no captured pointer
M has no effect. Losing focus clears pressed keys, buttons and motion
state while keeping valid mouse capture. Pause or Ctrl+Alt+M releases it.
If Windows transfers capture, RunOS does not reclaim it. Use the monitor to resume when it owns Console input.
F must preserve guest state and send no guest Alt+Enter. Graphics requires Window.
A text-looking installer can draw pixels. Route by actual adapter mode and
verify the displayed output and keyboard response on original Setup.

In mode 3, use the guest CRTC position and scan lines in both views.
SeaVGABIOS selects the CRTC through VGA miscellaneous output readback
(3CCh) and writes the index and data with a single OUTW. Check the
native cursor after scrolling and CLS, then the painted underline in
the same cell after switching to Window. Keep the guest's hidden cursor
hidden during Setup.

Confirm guest pixels in the visible client after asynchronous consumption.
[Window ACK](../../nxvm/etc/evidence/t599-s1.md) alone does not establish paint.
Test delayed consumption, mode changes and retirement during shutdown.

With RunGuest and RunVBE, use [window-following resolution](../etc/display-firmware.md#window-following-desktop). Verify the actual guest mode and visible frame separately from one-to-one cropping and black borders during drag. Preserve the offline first desktop without additions.
