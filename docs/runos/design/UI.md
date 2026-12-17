# Interaction

Launch runos.exe without arguments. M0 uses fixed firmware and no INI.
When VHD support lands, use [media] fixed_disk0 in runos.ini beside the EXE
for the C: disk. Never select a ROM or accept a command-line path. Report host errors separately from
guest output. No CPU speed control or host drive discovery in the first machine.

Use the same machine and input path across Console and Window. In VGA text
mode publish both character cells with attributes and a rendered window frame.
In graphics mode publish pixels to Window and show status in Console. Offer
Ctrl+Alt+F for switching presentation without resetting or reloading the guest.
A text-looking installer can draw pixels. Route by actual adapter mode and
verify the displayed output and keyboard response on original Setup.

Confirm guest pixels in the visible client after asynchronous consumption.
[Window ACK](../../nxvm/etc/evidence/t599-s1.md) alone does not establish paint.
Test delayed consumption, mode changes and retirement during shutdown.
