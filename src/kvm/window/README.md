# kvm-window

Choose `content_policy` once at creation. Scale (zero) preserves the
aspect ratio. Adaptive delegates sizing to the host and reports stable
viewport bounds to the owner. Frames remain at native size. While resizing,
the image stays fixed on screen and the moving edges clip or expose black.
At rest each axis centers spare space or clips at the right or bottom.

The asynchronous `kvm_window_set_fullscreen` control executes in FIFO
order in the root worker on the native window thread. Borderless fullscreen uses the entire current
monitor and forces Adaptive without overwriting the creation policy.
The Window root requests capture through the click path once on transition
into fullscreen and unfrozen, in either order. Repeating either setting
does not retry capture after manual release or a native refusal.
While fullscreen, focus loss alone always retains mouse capture. Native
capture loss, freeze and explicit release still take precedence.
Placement and the windowed policy return together on exit. A repeated
request for the same state is a no-op. Only the caller can retain a preference
across Window destruction. Use `kvm_window_source_identity`
to compare copied input with a live Window before routing a control.

Window owns capture transitions, keyboard normalization and cursor timing in
worker.c. layout.c chooses placement and reports the viewport. presentation.c
plans damage and cursor spans. Native code translates messages, measures
rectangles and applies the resulting window and drawing operations.

The following geometry rules apply to windowed Scale.

Win32 initial placement and the first content size fit the monitor work area.
Maximize also fits that area while preserving content aspect ratio.
Native snap fits the system-assigned client region in both dimensions. Dragging
off top snap uses restored width; dragging off a side uses restored height,
without a desktop cap. Only the last snap kind is retained, not another scale
or saved rectangle. IsWindowArranged supplies side-state on Windows 10 1903+;
older hosts retain width-led native restoration without side identification.
Unknown sizing directions defer to native handling, not failure.
Subsequent frame changes preserve the current scale; no separate snap scale is kept.
Manual horizontal edges use width, vertical edges use height, and corners use
the dominant proposed scale. Resizing has no desktop-size cap; title-bar double-click restores natural
content dimensions even beyond the work area. Native coordinate/resource limits
still apply. These operations change presentation size, never frame dimensions.

Text cells select primary/secondary bitmaps through explicit glyph-bank values;
foreground/background palette indices are independent, with no device bit layout.
Enabled underline adds foreground pixels on the frame's scanline, before the
existing surface comparison. It does not mutate fonts. One cursor may have two
disjoint spans sharing position and phase. Painting inverts their union only;
damage may include the gap to erase the preceding shape safely.

`kvm-window` depends on `types`, `base` and `kvm-base`. It uses Base's UTF-8
validator before copying titles into its existing control FIFO. Window owns one lifecycle and sends
copied KVM events to the application queue entry. It never includes `console-broker` or
makes product decisions.

`kvm_types_window_frame` contains a publication sequence and two mutually exclusive
payload pointers: text (common cells and an optional two-bank font) or complete
RGB graphics (`lib_u32` numeric `0x00RRGGBB`, no alpha). Exactly one pointer is
non-null; there is no valid flag or independent mode tag. Each producer slot is
`kvm_types_window_frame_storage`: the reference and one reusable payload backing.
The text and graphics preparation helpers reuse compatible backing and
allocate on specification changes. Do not shallow-copy storage or publish pointers into mutable input.
Graphics stride counts pixels; visible high bytes must be zero and invalid
colour/geometry is rejected by frame_commit before replacing pending output.
Row padding is never drawn. Source palettes are resolved by the publisher.
Window uses the font bitmaps directly, independent of the Console map.
Direct Unicode scalars use native masks in clipped one- or two-cell rectangles.
A wide lead owns the decoration and colours of both cells. Zero and space
are blank. Exact fallback glyphs depend on installed host fonts. No text
shaping or glyph substitution is applied to VGA bitmaps. Win32 reuses one
512-pixel mask strip at the current font height, allocated only on demand.
The producer can use a standalone exchange or the shared publisher. It
commits the writer before notifying Window.
Window borrows the same exchange until destruction; it never copies that payload.
The explicit diagnostic copy helper copies only the active payload into the
destination's backing, rebinding its pointers and preserving the sequence.
Window compares resolved colours with its existing RGB surface on consumption,
updates changed pixels and invalidates their enclosing rectangle. Skipped frames
need no damage history. Text compares eight pixels per scan and graphics compares complete
rows. Neither allocates a second full-frame buffer. First frames
and recreated surfaces require full invalidation; same-size mode transitions
compare actual pixels. Cursor position/shape/visibility changes invalidate the
old/new overlay rectangles separately. Text retains its own colour palette.
Native invalidation accumulates until paint; exposure redraws the surface.
Successful finish retains the displayed input for cursor/paint metadata until
its replacement succeeds. Failure leaves that input retained. There is no
separate previous-frame cache; the existing RGB surface remains Window-owned.

Win32 mailbox notifications use SendNotifyMessage to the owned Window, not an
Event-to-message bridge. Notifications coalesce; requests stay in the private
control FIFO/latest-frame mailbox. Native move/size/menu loops dispatch the
same notification. The worker-thread consumer prevents recursive drains and
stops before further controls/frames on terminal failure. Closure cancels native
modal interaction before the worker's existing destruction/retirement tail.
This changes only leaf-support implementation, not application APIs.

The Window owns only host presentation mechanics: it draws a content text cursor
from copied position/shape/mode fields. DISABLED hides it; HOST toggles every
250 ms while unfrozen, using one owned native Window timer; SOURCE draws exactly
the supplied cursor_phase. Timer messages never advance or redraw SOURCE mode.
Returning to HOST starts a fresh bright interval. No outer-loop blink
timeout remains; native move/size/menu loops dispatch the same timer message.
Timer startup/transition failures use the existing failure path. Native Window
timer delivery advances the original 250ms phase grid, including missed periods;
it does not restart a new 250ms interval at every delayed message. Text glyphs
and cursor geometry use the same active frame font height (1--32 rows), with
a fixed 32-byte glyph-slot stride. Zero height uses the KVM Types-owned
`KVM_TYPES_TEXT_FONT_DEFAULT_HEIGHT` (16), so a short glyph is not drawn above an
unrelated default-height cursor cell.
Native Window destruction removes its timer; stale queued ticks cannot bypass
frozen/due checks.
Checked destroy requests terminal stop, wakes the native message wait, then
joins the actual worker exit. If exit cannot be confirmed, the process terminates
without application callbacks; no live worker is freed or returned as a half object.
`freeze()` submits one control; the Window worker prevents capture, releases any
capture, and holds the cursor at its current drawn state; `unfreeze()` resumes
the blink but waits for a later client-area click before it captures. A real
frozen-to-unfrozen transition requests foreground/focus once, subject to host
policy. Repeated unfreeze changes neither focus nor blink phase/deadline. Native
Raw Console cursor blinking remains outside this component.

Frozen Window keyboard transitions still enter the shared registered-hotkey
matcher. A matched hotkey is delivered to the application sink; ordinary
key/text/mouse input is silently consumed and is never retained for a later
unfreeze. The Window does not interpret a hotkey identifier.

Relative mouse scaling retains signed integer remainders per axis. Capture,
release and scale changes reset those remainders; copied event deltas remain
integers. While captured, only WM_INPUT produces motion: relative records supply
deltas directly; absolute records are mapped from 0..65535 to desktop units and
differenced, with the first sample establishing a baseline. Repeated absolute
positions produce no motion. Device, coordinate-space and geometry changes
reset the baseline. No pointer recentering or edge thresholds are used.
Legacy messages supply five buttons and both signed wheel axes, never
duplicate motion. Pending motion precedes a button or wheel transition.
Capture loss releases held buttons. Window relative motion carries no cell. Native relative
motion bypasses system pointer acceleration; absolute input is still limited by
the positions supplied by its device. Neither path changes system mouse settings.
Capture acquires process-wide raw mouse registration only when none exists;
release removes only its own registration. Applications must serialize other
raw mouse registration changes with capture/release; an existing registration
causes capture to be declined, never stolen. In windowed mode, focus loss and deactivation
release capture by default. Set `keep_mouse_capture_on_unfocus` at creation to
keep a capture that the host still grants. Both choices release held
buttons and reset keyboard and motion state. Capture or clip loss, explicit
release, freeze, input failure and teardown still release ownership.
Reentry after release requires another click.
All post-start worker exits stop input, release capture, close the
Window and retire the source once quiescent, before releasing storage. First
failure is reported on the detecting thread, not delayed until this cleanup.
Destroy consumes the object on every normal return, including native cleanup
failure. Independent cleanup continues; a bitmap still selected into a DC is
not deleted. Such post-join resource errors do not trigger process termination.
Paint acquisition, pixel transfer, cursor inversion and redraw-request failures
use that same terminal path, without retry loops. A successful BeginPaint is
always paired with EndPaint even if drawing fails. Empty/minimized content
does not require drawing. Missing transparent-cursor resources fail creation
rather than silently changing capture visibility.

The public component contract is cross-platform. This corpus currently has a
supported Win32 implementation only; the Linux leaf is an intentional
`LIB_STATUS_UNSUPPORTED` placeholder, not a claimed Linux presenter.

Pure rectangle/cursor calculations, pixel conversion and relative-motion scaling
live at the component root. Platform code only obtains native values, marshals
rectangles and performs native drawing, capture and message operations.
