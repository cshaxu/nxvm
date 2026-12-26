# Source and media policy

Before using external material, establish provenance, intended use and
applicable permissions. Record source, version, license and any adaptation.
Keep comparison checkouts independent. Use owner-provided Windows media
locally. Exclude installation files, keys, disk images and private machine
state from Git. Identify test media by edition and digest where available.

## Local test disks

RunOS execution rule for manual trials, automated checks and recovery:
keep these five protected persistent VHDs under the local RunOS media root.
Bind the ignored assets/runos/media directory junction to the owner's
existing five-disk directory once. Use mklink /J from CMD. Keep the
absolute host path local. Test inputs and recovery use this one root.
Only the preview, local INI and firmware stay beside the junction.

| File | State |
| --- | --- |
| dos.vhd | MS-DOS 5.00 reference |
| win2k_setup.vhd | DOS 6.22 and EWIN2K setup source only |
| win2k_installed.vhd | Installed Windows 2000 SP2 OEM |
| winxp_setup.vhd | DOS 6.22 and XP setup source only, 4 GiB |
| winxp_installed.vhd | Installed Windows XP SP3, 4 GiB |

Keep both setup disks uninstalled. T36 owner exception: one additional vista.vhd under this root only, 15 GiB fixed, Direct during installation and persistence checks. Preserve the other five. No duplicate, backup or host attachment.

T39 owner exception: one new win7.vhd here only, 20 GiB fixed, Direct for normal Windows 7 RTM Setup. T40 S3 also permits Direct servicing of this disk with Microsoft x86 KB2533552 and KB976932. Deliver verified packages to the guest by read-only optical media. Protect the other six. No duplicate, backup or host attachment.

For Vista and Windows 7, use only the owner's Z volume for guest disks,
installation media, update downloads, staging, captures and measurement
data. Check the resolved destination and free space before writing.
Do not use the host system drive, default temporary directory or a
different volume for spillover. Keep generated guest test data in an
owned .test-* directory under the media root. Release the optical
handle and remove owned temporary files after use. This restriction
does not change the repository location for source or tracked records.

Use Overlay for trials. Only persist
verified, authorized changes in place on the intended installed disk.
Use Direct for approved driver or hardware support updates to the installed
sample. Shut down normally and refresh its pinned digest where applicable.
Validate persistence with an Overlay cold boot and unchanged before/after
hashes. Use Overlay for routine regression and exploratory changes.
Never back up, stage, commit or publish VHDs. Keep runos.ini ignored.
No path overrides, external raw images, build-tree disks or fallback
copies. Select the disk under this root by absolute path or via the junction. Never attach a running
guest disk on the host. Verify the installed digest pinned in test/app-runos/integration/product/windows.cjs
before and after the SP2 startup and desktop check.

Check inventory and peak space before and after every round. Maintain
at least 275 GiB free on O: throughout, including builds and long runs.
Stop allocations before projected use breaches the floor. Tests needing
modified DOS payloads, destructive writes or synthetic disk layouts use
only private, short-lived .test-* directories inside assets/runos/media.
After process exit, including failure, timeout or cancellation, remove
owned fixtures and verify only the five named disks and the authorized Vista and Windows 7 experiments remain. Follow
[round cleanup](../../../../rules/EXECUTION.md#build-tree-hygiene).
