# Interaction

Launch runos.exe without arguments. Use fixed firmware and [media] fixed_disk0 in runos.ini beside the EXE
for the C: disk. The adjacent fixed_disk0_mode key selects direct (default)
or overlay (discard changes on exit). Never select a ROM or accept a command-line path. Report host errors separately from
guest output. No CPU speed control or host drive discovery in the first machine.

The INI is required even for diskless startup. Set [machine] scsi_controller
and leave [media] fixed_disk0 empty for that case.
Use UTF-8 with an optional BOM and Lib INI syntax. Semicolons start
whole-line comments. Quotes may enclose values. Hash and semicolon
characters inside disk names are literal. Resolve relative paths beside the INI.

The optional [display] initial_full_screen setting accepts 0 (default)
or 1. At 1 select Window and seed the KVM fullscreen preference. KVM applies fullscreen before
first show, including recreation after a text frame. Only a settled
viewport reaches RunOS. An unchanged size does not wake the guest. Never reapply the INI on a frame,
reset or hotkey. Redirected output remains independent of this preference.

Use the same machine and input path across Console and Window. In VGA text
mode publish the same cells, attributes, firmware font and cursor to KVM.
Mode 3 uses 80 by 25 cells at 8 by 16 pixels. Use the common Monitor running and paused
titles. Window mode shows the Monitor running status and registered hotkeys
in Console. The version and build date belong to the startup banner. A valid text frame restores Console.
KVM retains fullscreen preference across Window recreation. Ordinary
window placement can change.
Closing the KVM window requests an enabled ACPI power button on the
machine thread. Keep showing the guest until it powers off. Without
button support retain pause. Console close is outside this contract.
After guest APM or ACPI S5 power off, a confirmed machine stop exits
the interactive session through normal cleanup. Reset and errors do not request exit. Redirected diagnostics retain their own protocol.
Use the RunOS
standard PC Ctrl+Alt bindings for I (interface), F (fullscreen), M
(release capture), P (pause/resume), D (guest Ctrl+Alt+Delete) and T
(guest Alt+Tab). With no captured pointer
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
