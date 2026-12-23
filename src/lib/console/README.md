# console

`console` provides the platform-neutral `lib_console` logical Console object,
synchronously borrowed events and output, and lifetime contracts. It depends only on
`types` and `base`. `console-broker` binds one caller-owned logical Console to native I/O;
`kvm-console` creates one for its raw Console lifecycle. This component contains
no native Console handle, platform mode, monitor, or application lifecycle policy.
RAW keys carry one copied lib_key_record per input edge. Reading a record does
not combine UTF-16 units, expand repeats or choose a keyboard layout.
Independent Base mutexes serialize callbacks and output respectively.
The atomic generation admits current events. Invalidation does not
wait for callbacks that already passed admission. Sink callbacks cannot synchronously reenter
binding replacement or destruction; detach remains a quiescence barrier.
The adapter-only `binding_interface.h` installs one copied output binding:
text callback, text-frame callback and a shared borrowed context. Replacing it
with NULL clears both. The output gate covers either callback and replacement;
after replacement returns, no previous output uses the old context. A valid
object always accepts replacement. An absent stream callback accepts text.
An absent frame callback returns INVALID_STATE so a barrier can report
skipped output. Input generation and its separate event gate are unchanged.

Text-frame cells contain UTF-16 units. Wide characters own two adjacent
cells in one row, with a blank continuation for BMP scalars. A supplementary
scalar in one cell displays U+FFFD without overwriting the next cell.
Each four-byte cell packs foreground and background into the low and high
nibbles of one byte and has a separate underline flag. The producer validates
visible cells and both character banks. Console checks dimensions and capacity.
The native renderer forwards them without code-page interpretation. Character
mapping belongs to the producer; this component stores no encoding table or
bitmap font and cannot reproduce arbitrary uploaded fonts.
`cells_unchanged` permits cell reuse relative to the preceding successful frame
on the same logical Console. Its writer serializes comparison and publication;
false always requests complete cells. Output still carries the complete frame,
palette and cursor, so a binding or native-surface change can force restoration.
This value adds no retained frame storage to the logical Console.
