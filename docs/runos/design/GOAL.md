# Product goal

Launch a guest with `runos.exe <loader> [options]` on modern x64 Windows.
Start with Windows 2000 Professional SP4 x86. A user supplies installation
media and an instance directory, interacts with original Setup in Console or Window,
then reopens the installed system. Preserve the installation across guest resets.

Planned loader selections include `runos.exe I386\SETUPLDR.BIN` for installation
and `runos.exe NTLDR` for an installed volume. Bind each to matching media.

The long-term scope includes NT 3.x, NT 4.0, XP, Vista and Windows 7.
Compatibility requires evidence for each system and installation stage.
