# kvm-console

Native Console is an approximate character presenter: an enabled in-font
underline becomes a host-positioned character underline. Cursor shape uses the
topmost normalized span's height through the existing native percentage mapping;
two segments cannot be represented exactly. Native blinking remains host-owned.
These documented approximations do not reject the frame or stop the product.
Actual I/O failures remain errors. Exact scanline output belongs to Window.

`kvm-console` depends on `types`, `base`, `console`, and `kvm-base` only. It owns one raw Console lifecycle,
creates its logical Console object, and publishes copied text frames through
that object. It never opens, registers, or renders native Console I/O.
Console consumes an immutable `kvm_types_text_frame` through its exchange reader.
A publisher shares text with Window and provides a status page for graphics. The worker owns
the taken pointer through output, retaining the previous displayed pointer
until successful finish. The last successful input remains held while idle.
It reads only the character maps of an optional bitmap font.
The caller supplies character meaning; this component has no built-in encoding.
A glyph reference selects its character map independently of colour.
Direct scalars use Lib Console projection without a font. A wide lead
owns both colors and underline for its continuation in the same row.
Foreground/background indices pass unchanged to the logical Console boundary.
The worker compares each mapped cell with its previous output before
overwriting it. It permits native cell reuse when identical, without skipping palette,
cursor or geometry handling. Native binding, stream writes and surface changes
invalidate reuse; the broker keeps no duplicate character/colour arrays.
DISABLED hides the native cursor. HOST and SOURCE both enable the native cursor:
Console owns its blinking, and source phase is deliberately ignored. This is a
presentation limitation, not a claim of precise source-phase reproduction.
Malformed text returns INVALID_ARGUMENT before changing pending output or
notifying the worker. Notification after closure returns INVALID_STATE; the producer's exchange remains
independent and must outlive Console destruction.
The public component contract is cross-platform. This corpus currently has a
supported Win32 implementation only; the Linux leaf is an intentional
`LIB_STATUS_UNSUPPORTED` placeholder, not a claimed Linux presenter.

The component root owns event dispatch and the mouse-position baseline.
The selected platform owns worker startup/join. Broker delivers copied records.
Console owns the source-local Base decoder. Each unconsumed record produces
one KEY, including its original fields and any decoded key or scalar.
The receiver chooses how to use the record. No separate text event follows.

Before a new native input stream starts, the broker synchronously delivers INPUT_RESET.
The callback clears unfinished UTF-16 before the new reader starts, plus the
existing held-key ledger and mouse baseline. Registrations and pending output
survive. It neither renders nor
retires the source. The next mouse record establishes a zero-motion baseline.
Native records carry zero-based buffer cells in absolute_x/y with cell_valid
and relative both set. Synthesized releases have no cell. Wheel values are
signed in units of 1/120 detent, positive right and up. Five held button bits
are independent of both motion and wheel deltas. Subsequent differences
use a fixed logical scale of 8 units horizontally and 16 vertically per cell;
these are not measured host-font pixels or guest-device coordinates. The
product adapter owns conversion to its guest input protocol.

Successful broker binding delivers a neutral Console activation event. The callback
requeues held input only when no newer frame is pending, then signals the existing
worker's wake; it neither renders nor reenters the broker.
A failed activation notification enters the same terminal failure path as a
failed frame/control notification. Checked destroy uses the shared terminal
wake and joins actual exit. Unconfirmed exit terminates the process without
application callbacks. Every normal destroy return consumes the component;
post-join cleanup errors are reported without retaining a recovery object.
The worker draws a pending exchange frame, or does nothing if empty.
An unbound or superseded output returns INVALID_STATE. The worker retains
the skipped frame for redraw and reports the status through ACK.
Activation and host resize redraw through the same output path even when
the producer has not published another frame. Invalidation prevents stale redraw.
Accepted barriers consume pending frames before normal retirement. There is no separate activation
renderer or polling retry.
