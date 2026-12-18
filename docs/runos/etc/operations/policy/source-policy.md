# Source and media policy

Before using external material, establish provenance, intended use and
applicable permissions. Record source, version, license and any adaptation.
Keep comparison checkouts independent. Use owner-provided Windows media
locally. Exclude installation files, keys, disk images and private machine
state from Git. Identify test media by edition and digest where available.

## Local test disks

Across the entire assets tree keep at most three VHD samples, one per
role in assets/runos. Use dos.vhd for pure DOS, setup.vhd for the clean
DOS installation source and installed.vhd for the installed system.
Keep them and the single adjacent runos.ini local and ignored by Git.
Use Overlay for ordinary startup. Keep Direct tests on private disposable
copies under build. Keep scratch copies, backups and capacity fixtures
out of assets and follow [round cleanup](../../../../rules/EXECUTION.md#build-tree-hygiene).
