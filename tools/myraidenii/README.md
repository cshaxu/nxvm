# MyRaidenII Tools

Run the inventory verifier against an exact external ZIP and its reviewed metadata.

```cmd
node tools/myraidenii/verify_rom_inventory.js docs/myraidenii/etc/evidence/t1-s1-rom-inventory.json <owner-supplied-archive>
```

This is an archival verifier, not the future runtime ROM loader. It verifies
the recorded container length/SHA-256 and every expected member's name, length,
SHA-1 and SHA-256. The exact container fingerprint deliberately rejects a
repacked ZIP even if its payloads are equivalent; it proves reproducibility of
the audited input, not compatibility of every possible package.

Member reads are bounded to the reviewed length and the selected board's
2 MiB image bound; the selected-set envelope is at most 15 images and a 32 MiB
container. Duplicate/case-colliding, path-like, missing or altered
members fail. No extraction, download, payload output or source modification
occurs. A single bounded archive snapshot supplies both the container and member checks.
Only structured metadata is printed on success; errors terminate the command.

ROM-free synthetic unit coverage lives in test/app-myraidenii/unit/tools. Actual
owner-ROM execution will belong to integration, not this metadata check.

The selected-set diagnostic stages verified runtime images in a disposable
child directory of the supplied work root. Use a verified headless-run
installation for the probe and Product Console smoke routes.

```cmd
node tools/myraidenii/selected_set_startup_probe.js --inventory <inventory.json> --archive <owner-archive.zip> --temporary-root <work-root> --probe <probe.exe>
```

Select one optional coin-start mode with `--coin-start-held`, `--coin-start-pulse`,
`--coin-start-sequence` or `--coin-start-frame-sequence`. The default instruction
budget is 2,000,000. Use `--product <product.exe>` to observe the visible
product, or add `--product-smoke <smoke.exe>` for the Console handoff test.
The wrapper removes the generated child directory on exit.
