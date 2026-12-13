# T594 S138 - Test display capacity

[Receipts](t594-s138-display.json). Resolve the
[S137](t594-s137-observer.md) test reader defect. No production
or build change. The existing S135 deployment is current. Verify all
16 retained executable digests and the other 40 asset files without
relinking customer binaries.

## Change and verification

Use X86_VIDEO_PIXEL_CAPACITY for the observer instead of multiplying
two unrelated legacy mode dimensions. The fixture grows by 144,640
bytes to match the guest snapshot. Share the video definitions for
text, glyphs and palette as well. Use the same private graphics
conversion in the observer and in the existing frame smoke. Reject a
count above capacity before writing pixels. The Machine converter
prepares packed rows with stride equal to width. A bound view builds
indices from RGB and still rejects a 257th colour. An unbound view
copies active input indices and the source palette unchanged.

Check the final RGB pixel through the resulting index at 640 by 480
and 720 by 512. Clear the last test pixel before exercising the raw
snapshot branch so stale output cannot satisfy the index check.
These deterministic tests cover the S137 transient frame's size even
when polling misses the transition. Direct consumers are in the
shared floppy matrix and default PC display, DOS and Windows tests
and diagnostics. No new executable, thread, test target or timing
contract. Test source +55 / -51, manifest +3 / -3.

Rebuild both cached test graphs including specialized gates. Focused
frame test passed on both widths. Full x64 718 unit and 48 integration,
x86 717 unit and 48 integration passed, no skips. Rebuild the S136
dual variant observer and a single production timer control from the
same reader at x86, mask 0 and CPU 6. Use the existing private overlays,
query standard speed first, wait for the Setup Enter prompt. Verify all
888 boundary PCs, refresh counts, guest ticks and rolling hashes.
Both reached PC fdf51 at refresh 58,195,968, guest tick 399267571
and hash 18675d34bde680e1. This is a correctness comparison only.
Do not use older observer timings as a release claim. No new manual
desktop or RDP qualification.
