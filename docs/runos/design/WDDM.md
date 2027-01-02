# NT6 graphics design

Required for [T41](../proposals/m2-wddm.md). See [evidence and limits](../history/M2-T41-wddm.md).
T41 used Vista RTM and Windows 7 SP1 x86. T42 uses the serviced Vista SP2 and Windows 7 SP1 x86 installations. Use the shared 1.0 DDI
floor. Both guests must demonstrate hardware D3D9Ex, composition and
visible transparency under the [Glass gate](../proposals/m2-glass.md).
T41 establishes the display, paging, synchronization, resize and rollback contract. T42 owns hardware device creation and the first runtime render. T43 extends the same interface for DWM. T44 qualifies both Glass desktops, performance and recovery on the tested adapter. T45 covers single-vCPU execution and scheduling. The [QEMU and VirtualBox comparison](../history/M2-T47-comparison-proposal.md) informs [remaining performance work](../proposals/m2-performance-gaps.md) before combined regression and optional dual vCPU. A direct driver test cannot substitute for a runtime draw.

Protocol 1 uses the Board [transfer contract](../../../src/app-runos/board/transfer_interface.h).
The KMD builds 36-byte records. Retain the 3276-byte draw extension
for up to 64 instructions per stage and 32 packed constants per stage.
A larger draw uses a 10476-byte extension on the same queue. BAR3
reports the DMA limit. Only a capable host enables the three-page
context buffer in contiguous system memory. Paging stays at one page.
The extended transport holds 256 vertex and 96 pixel instructions and
256 vertex constants. A 11376-byte strip adds vertex inputs 2 through
15. A 11736-byte strip adds texture slots 1 through 15. Slot zero uses
the original packet. Only referenced slots require allocations. The
kernel relocates the copied command from the allocation list in slot
order. The Board checks every surface extent against actual VRAM.

BAR3 words 9 and 10 report draw capacity and instruction revision.
Revision 1 adds bounded LOOP and REP, revision 2 adds sparse samplers
and revision 3 adds forward CALL and RET. Revision 4 and addon ABI 10
carry vertex fog and point size and pixel depth as scalar outputs.
Revision 5 and addon ABI 11 use one reserved draw word for vertex fog.
Zero disables it. Otherwise the high byte is FF and the low bytes
carry RGB. Interpolate the clamped vertex factor separately, set
programmable PS v1.w to zero and blend RGB before output blending.
Preserve pixel alpha. The SM2 candidate supports one color target,
whole dynamic texture discard and eight interleaved texture coordinates.
Point size stays fixed at one. A
D3D9 capability reply does not establish HAL acceptance.
Revision 6 adds a 36-byte clipping extension to STRETCH. A clipped
Present preserves the complete destination extent (up to 2048 on
each axis) and the visible origin in that extent. Scale once per
visible rectangle and collect only its staging box. Earlier hosts
retain revision 5 drawing and reject the extension.
Revision 7 provides one pending scanout address in bytes for the
next retrace. The S3 driver candidate uses MMIO for immediate and
next-vsync flips. Report the effective address at the existing interrupt.
Present validates geometry. SetVidPnSourceAddress receives the resident
page. No DMA submission or second timer is needed. Fullscreen runtime
acceptance is still open.

BAR3 word 12 is read-only. It reports the remaining fraction of
the current frame in units of 1/65536, rounded up. Zero denotes
an unavailable raster, including an older host. The sample comes
from the last Machine settlement and the same next vertical
deadline used for flips. Hiding a negotiated source stops pixel
fetches but preserves the vertical clock. A deadline left over
from a longer period is unavailable until it fits the current
period. The miniport maps a valid sample to the
active signal's total rows. Blanking comes first, followed by
zero-based visible lines. This query does not advance the clock
or acknowledge interrupts. Host revision 10 and addon ABI 15
allow the UMD to advertise READ_SCANLINE through both D3D9 and
DirectDraw. Revision 9 hosts retain ABI 14 rendering without
this query. The driver stores that distinction per open adapter.

Revision 23 and ABI 28 support separate alpha blending and
a single-sample write mask. The draw blend byte carries enable,
separate alpha and sample suppression in bits 0, 1 and 2.
When separate alpha is enabled, the high nibbles of the source
factor, destination factor and operation carry its equation.
The low nibbles retain the color equation. Only bit zero of
the guest multisample mask controls the one available sample.
No multisampled surfaces are advertised.

Level 9 resets all sixteen vertex stream bindings. Layout and
binding use the same sixteen-slot limit, independent of the eight
fixed-function texture stages. Zero fill, culling and depth comparison
during reset restore solid fill, CCW and less-or-equal. The all-zero
viewport restores the existing target-sized default.
Legacy stipple rows may reset to zero only. Inactive third arguments
and bump parameters never enable their unsupported operations.

Revision 22 and ABI 27 assign low nibble 14 to flat V16U16.
Earlier revisions rejected that combination as a V8U8 cube.
Both signed two-channel formats remain 2D only. Decode the low
nibble before deciding the number of faces or bytes per texel.
V16U16 uses four bytes and a native R16G16 signed normalized view.

Revision 21 and ABI 26 add linear mip generation and sRGB output.
Bit 6 of address V requests automatic levels for a single guest
RGB level per 2D texture or cube face. The host uploads the top of
each face at the native chain stride and generates the lower levels
before sampling. Explicit chains retain their original layout.
Bit 7 of the color write mask selects the sRGB render target view
for draws. The low four bits still select the channels. Non-draw
transfers use the linear view of the same storage.

Revision 20 and ABI 25 add V8U8 and Q8W8V8U8 signed normalized
sampling. V8U8 uses two bytes per texel and only 2D views.
Q8W8V8U8 uses four and also supports cubes. Only codes 3 through
5 use block layout. DXT2 and DXT4 share BC2 and BC3 storage with
DXT3 and DXT5. The driver preserves premultiplied data as supplied.
Bit 7 of address V selects native sRGB decoding for RGB and BC
inputs, independently of W addressing and mip selection. The texture
view cache includes this bit. Writes remain linear at revision 20.

Revision 19 and ABI 24 support RGB and L8 volumes up to 256 texels
per axis. Each mip level contains all its depth slices. Depth halves
alongside width and height down to one. Allocation and board validation
use the same footprint calculation. A depth of zero means a non-volume
resource. The kernel supplies slot zero depth in the extended packet
and the remaining depths above bit 7 of each sampler code. Compact
draws clear any previous depth. Bits 4 and 5 of address V select
the W mode. The host uses a native Texture3D view in a third resource
bank and includes depth in its cache key. The packet size is unchanged.

Revision 18 and ABI 23 add square cube maps. Sampler bit 3 selects
a cube except for the later flat V16U16 code. Bits 0 through 2 retain the format. Store the six faces in
positive and negative X, Y and Z order, all levels of each face
consecutive. The miniport derives shape from allocation data and
rejects cubes for scanout. The board checks space for all six chains.
The host binds either a 2D or a cube resource per sampler, clearing
the other view on each bind. Shader model 2 cube declarations use
three coordinates. Neither cube render targets nor shared cubes
are advertised.

Packed vertex inputs expand in the guest before submission. Byte
vectors use component order. D3DCOLOR swaps red and blue. Signed
normalized short inputs clamp the minimum to negative one.
The vertex packet and host shader still consume float vectors.

Revision 17 and ABI 22 add explicit 2D mip chains in one allocation.
The low nibble of the sampler code selects the format. The high nibble
counts additional levels. Halve each dimension down to one, round
compressed tails up to whole blocks and align rows to four bytes.
The kernel derives the chain from the allocation. The board checks
the entire range before the host uploads each level to D3D11.

Sampler high nibbles carry MAXMIPLEVEL in address U, mip filtering
in minification and maximum anisotropy minus one in magnification.
Zero preserves single-level packets. Anisotropy up to 2 uses one
native D3D11 filter for the whole sampler, without independent point
magnification in mixed anisotropic modes. Automatic generation,
shared chains and rendering into lower levels remain unsupported.

Revision 16 and ABI 21 add the standard 256-entry RGB gamma ramp.
The miniport validates the borrowed VidPn path, packs the high byte
of each 16-bit channel for 8-bit scanout and publishes the staged
table with one BAR3 write. Both active updates and committed paths
can carry a ramp. A reset or identity table uses unmodified output.
The display applies the table only to the 32-bit scanout copy.
Render targets and guest VRAM retain their input values. The DXGI
floating point ramp is unsupported.

Revision 15 and ABI 20 add single-level DXT1, DXT3 and DXT5 textures.
Sampler values 3, 4 and 5 select native BC1, BC2 and BC3 views.
Use whole 4 by 4 blocks. The DDI retains pixel coordinates. Convert
to block rows and byte offsets only at the memory boundary. A block
occupies eight bytes for BC1 and sixteen for BC2 and BC3. These
textures cannot be shared, scaled by a copy, rendered to or scanned out.

Revision 14 and ABI 19 add single-level L8 textures. The existing
sampler format field encodes ARGB (0), opaque XRGB (1) or luminance
(2). A luminance row uses one byte per texel with four-byte pitch
alignment in video memory. The host samples R8_UNORM, replicates
red to all color channels and supplies opaque alpha. Copies between
L8 surfaces preserve row padding. Rendering to L8, mixed-format
copies and L8 shared handles are outside this revision.

Revision 13 and ABI 18 add D24S8. The extended draw uses its last
16 reserved bytes for format, masks, reference and front/back
stencil operations. Clockwise primitives use the front state.
The depth allocation follows the last sampled texture. Each pixel
has a 24-bit normalized depth below an 8-bit stencil. Clearing one
plane preserves the other, including rows outside the rectangle.
Compact draws keep the D16 layout. Older revisions do not expose
D24S8 or two-sided stencil.

Revision 12 and ABI 17 give two extended padding words to
[depth bias](https://learn.microsoft.com/en-us/windows/win32/direct3d9/depth-bias).
Only depth-enabled triangles with nonzero offsets need promotion.
Add the constant and the slope factor times the larger absolute
screen-space Z derivative before depth testing. Explicit pixel
shader depth still replaces the interpolated value. A compact
packet never reads the optional words.

Host revision 11 and addon ABI 16 add linear StretchRect for
color surfaces, with the same two allocation references and
validated subrectangles as point sampling. The host clamps to
the source rectangle, preserving ARGB or supplying opaque XRGB
before sampling. Point copies and scanout use their existing paths.

Revision 8 and addon ABI 12 distinguish XRGB to ARGB copies from
ordinary copies. Both 1:1 and scaled conversions read BGRX through
the hardware stretch path, so the unused byte becomes opaque. Include
the input format in texture reuse. Same-format blits stay unchanged.
Revision 9 and addon ABI 14 use the last two reserved state words
for a D16 address, aligned pitch, comparison and write enable.
Comparison zero keeps the color-only path. A private non-lockable
depth allocation follows sampled textures. Only the kernel resolves
its address. CLEAR_D16 fills a rectangle in 16-bit units. Draws
use a D3D11 depth view and one completion for both outputs. Publish
only the affected rows after both mappings succeed. No stencil,
multisample or depth texture support.
The host validates reachable
control flow within the execution budget. A newer driver on an older
host keeps Basic scanout and declines incompatible draw instructions.
These limits alone do not imply shader model support. The host checks
the same layout without importing WDK types.
The UMD/KMD allocation contract remains private to the guest.
ABI 13 passes SharedResource in the surface description. Leave
CpuVisible clear on those allocations. Exchange the kernel token
and read through a local lockable copy. Standard surfaces and
local event markers retain their CPU mapping. This flag does not
select permissions or replace the runtime's ownership checks.

## One adapter

Keep PCI 5255:0004 and one output. Setup and safe mode retain VGA and
VBE. RunVBE remains the NT5 driver and NT6 rollback package. NT6 binds
one active display stack at a time. Driver negotiation selects enhanced
operation after start. No disk or OS detection. Keep all scanout release
and reacquisition in the existing display owner, including reset, S5,
warm reboot and failed start. Discard stale presentation state before
returning the aperture to VGA. Real text still goes to Console.

In src/app-runos/board/display.c BAR0 is direct VRAM, BAR1 is mode
and viewport I/O, BAR2 is extended scanout. Preserve all three. Two
1920x1080x32 tightly packed buffers use 16588800 bytes, leaving only
188416 bytes in 16 MiB before alignment. Keep direct scanout.
Do not promise triple buffering or treat all resources as resident here.
Prefer separately accounted system-memory backing and host GPU objects.
Use pre-1.2 QUERYSEGMENT with count then descriptions, matching the
actual mapping, alignment, aperture and paging model.

### Common memory target

Use 2048 MiB default RAM and a 256 MiB graphics memory budget on one
board for Windows 2000, XP, Vista and Windows 7. S3 selects these defaults.
Keep explicit memory_mib=1024 and 4096 valid. Do not select by OS or VHD. Under [machine], vram_mib accepts every integer from 16 through 256. Default 256. Round only the PCI aperture up to a power of two.

Count scanout once within 256 MiB. Distinguish real backed capacity,
PCI aperture, VBE-visible bytes and WDDM residency. Test a full aligned
BAR0 before deciding its size. If legacy mapping is constrained, retain
a smaller direct aperture and account for remaining resources separately.
Keep BIOS bank bounds and RunVBE mapping consistent. Do not clear the
entire enlarged pool on every mode switch. Preserve required clear and
data isolation semantics. Check cold boot, memory pressure, reset,
resize and exit on all four guests and preserve DOS boot.

### Control resources

T41 assigns a 4096-byte BAR3 control page on the same adapter.
Protocol 1 accepts one list at a time and latches completion until acknowledgment. The six-entry PCI array alone proves no
routing. Verify sizing probes, decode enable, relocation, BIOS allocation,
ACPI ranges, reserved holes, bus mastering and DMA limits at 1/2/4 GiB.
Require an explicit negotiated version, capability intersection and
disabled reset state. No reinterpreted legacy registers or forced BAR
growth. Preserve boot devices if resources are unavailable.

RunWDM 1.17 probes read-only BAR3 word 17 after protocol 1 activation.
Bit 31 advertises the interrupt snapshot. Older boards return zero and
retain separate pending, mask and fence reads. Bits 0 through 3 report
pending causes enabled by the hardware mask at the instant of the read.
Bits 4 through 30 carry the completed board transfer serial only when
completion is enabled and pending and the entire serial fits. On completion
with a zero field, read the full fence register before acknowledgement,
including on wrap to zero. No read consumes a cause. Keep the scanout read
for VSync, acknowledge only reported causes and retire only the next exact
transfer in queue order. The Windows submission fence remains KMD-owned.

RunWDM 1.18 reads BAR3 word 18. A result of 0xfff permits
one write to word 18 for the head or word 19 for the next list.
Bits 31 through 12 carry a 4096-byte aligned DMA address and
bits 11 through 0 the packet count, including empty paging work.
Other boards, offsets within a page and larger counts use the
existing count then address writes. Check slot ownership before
changing either field. Validation, service, fault and completion
rules are identical for both encodings.

## From a draw to a frame

1. Keep guest DDI code under addon/wddm with its own x86 SYS, DLL,
   INF and CAT build. Share only wire layouts and pure format computations
   actually used by both sides. No NT headers in Board, Core or common
   display logic. Mirror tests under test/app-runos. No guest linkage
   to the host executable.
2. Register UserModeDriverName. The D3D9 UMD opens the adapter,
   queries capabilities, creates resources and records bounded operations.
   Submit via runtime callbacks on Flush, Present, required Lock or
   buffer pressure. Dxgkrnl schedules work. KMD Render and Present
   validate references and build DMA packets. Implement paging, patching
   and SubmitCommand in their real scheduling phases. Never ring a host
   doorbell directly from user mode.
3. Start with one bounded submission queue and one engine. Guest memory
   holds versioned batches with size, operation, allocation IDs, offsets
   and fence association. Negotiate limits before enabling the queue.
   Publish complete entries before notifying once per batch. Reject
   overflow, stale IDs, unowned ranges, invalid pitches, excessive work
   and undefined operations. Apply backpressure without overwriting
   outstanding entries. Copy mutable descriptors before consumption.
   Use existing Machine grants for bounded data transfer. Do not retain
   guest pointers after release or pass native host handles or arbitrary
   shader binaries through the protocol.
4. The renderer owns host objects. Machine alone publishes guest-visible
   results. Complete a fence after actual execution and required data
   visibility. Schedule completion through existing service boundaries.
   Never block the VP on each draw or spin while idle. Keep submission,
   preemption and presentation completion distinct. A preempt request
   must notify the scheduler even at the completion race. Test wrap,
   resource release with queued work, timeout and late completion.
5. Use one VidPN source and target. Bind EDID, enumerate supported
   paths, validate cofunctional modes, commit topology and update
   primary addresses separately. Implement pointer shape, clipping,
   positioning, power and actual scan timing for any advertised flip.
   Verify ISR and DPC ordering, scanline and vblank notifications and
   no double cursor. Start with a correct copy into existing scanout.
   Keep the existing Emulator frame exchange and one KVM window.

## Notifications and recovery

Keep legacy BAR1+12 scoped to viewport changes. A render fence must never impersonate resize. Preserve legacy behavior while
enhanced IRQs are disabled. In negotiated operation distinguish viewport,
completion, fault and vblank pending causes, acknowledge only serviced
causes and derive the line from unmasked pending causes. Test simultaneous
causes, shared IRQ rejection and reassertion. Do not signal GPU activity
to an old driver. On TDR stop submissions, quiesce access, invalidate
stale completions, reset and restart through Dxgkrnl. On removal drain
callbacks and release mappings before handing ownership back. No invented
successful completion for lost work.

RunGuest consumes settled sizes through the viewport mailslot and the active
miniport service key. Keep the legacy RunVBE binding. RunWDM uses its own
Viewport key. Win7 can refresh the active display configuration when GDI
still caches a previous mode. Keep the enumerated ChangeDisplaySettingsW
path on Vista. Use notifications, with no periodic mode polling. Test 1280x649, maximize, restore, fullscreen and return.
During drag clip or show black borders at 1:1. Never reprogram modes
per mouse movement. A missing custom mode is a visible capability gap.

## Host choice

The [shader generator](../../../tools/runos/shaders.c) uses the existing
Windows D3DCompiler at build time. [Strip](../../../src/app-runos/machine/strip.hlsl)
and [stretch](../../../src/app-runos/machine/stretch.hlsl) are fixed SM4
programs. The product and hardware tests consume the same generated
header through the GPU object. Keep generated bytecode in the Ninja
tree. Only create D3D11 objects at runtime. No guest input reaches the
compiler. The draw validator still owns the guest vector program limits.

The first sampler can retain one packed ARGB or XRGB image alongside
its existing view after repeated use. Compare bytes before skipping
an upload, including after CPU and DMA writes. View replacement, padded
input and device loss invalidate that copy. Other samplers and mip,
volume and cube chains always upload their data.

Start with D3D11 hardware offscreen on the existing Windows host. No
swap chain is required for a texture test. This avoids adding a focus
window or borrowing a KVM handle. Use one selected non-software adapter,
log its identity, hardware capability and GPU timestamps. Prefer a
known shader and bounded operations for the first fixture. D3D9 states,
shader bytecode, pixel centers, formats, blending, sRGB, readback and
loss semantics need explicit translation and reference pixels before
exposure. Fixed test shaders prove only that fixture. No parallel
software renderer. Reject unimplemented capabilities.

[D3D9Ex HAL](https://learn.microsoft.com/en-us/windows/desktop/api/d3d9/nf-d3d9-idirect3d9ex-createdeviceex)
would reduce state translation but requires a valid device or focus
window and [readback restrictions](https://learn.microsoft.com/en-us/windows/win32/api/d3d9/nf-d3d9-idirect3ddevice9-getrendertargetdata).
Revisit instead of D3D11 if measured translation or compatibility
blocks the first workload. Defer Vulkan until another host requires it.

For the first frame use bounded staging and [GPU completion queries](https://learn.microsoft.com/en-us/windows/win32/api/d3d11/ne-d3d11-d3d11_query)
with scheduled checks while work exists. On Context3 use
[Flush1](https://learn.microsoft.com/en-us/windows/win32/api/d3d11_3/nf-d3d11_3-id3d11devicecontext3-flush1)
to signal an auto-reset event for the outstanding render. A busy
VP can yield and a halted VP can wake. Drain each registered wait
before collecting or destroying resources. A late signal may only
shorten a slice. Require the existing query and successful maps
before publishing pixels or completion. Keep host CPU, GPU duration,
readback and presentation separate. Full 1080p60 costs about 475 MiB/s
per whole-frame copy before overhead. Count actual bytes, stalls and
dirty regions. Hardware rendering does not imply zero-copy presentation.
If measured readback dominates, propose shared presentation separately
with KVM ownership review before changing any frozen boundary.

A malformed draw rejected before submission faults the packet and
clears partial context bindings. Keep compiled programs and the device.
A failed graphics API call still invalidates the host device.

Win7 can mark an MMIO flip with
[FlipWithNoWait](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dkmddi/ns-d3dkmddi-_dxgk_presentflags).
Accept that modifier without enabling command buffer flips. Only
the scheduler's source address callback selects the visible page.

Draw revision 24 maps to user ABI 29. Constant blend factors use
the extended ARGB word after volume depth. Existing packet lengths
are unchanged. D3D11 consumes normalized RGBA, including a separate
alpha factor. The default color is opaque white.

[DWM blit markers](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dumddi/ns-d3dumddi-_d3dddi_bltflags)
delimit ordered rectangles. Each video copy already submits on
arrival. For a same-format, same-size system memory destination,
lock the selected source region for reading, copy individual rows
using each side's pitch and unlock before returning.
