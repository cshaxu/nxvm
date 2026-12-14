# T594 S150 - Legacy primary arithmetic timing

[Receipts](t594-s150-primary.json). Production 323775141 against
dde3ae821. Owner approval covers incremental simplifications and
automatic qualification. No change to public ABI, accepted clocks,
machine profiles, presets, media or product configuration.

## Design and verification

Use the existing primary classification for multiply and divide. The
8086 and 8088 still use the operand model with effective address, bus
and prefix terms added once. The 80186 uses the same group 3 memory
increment, immediate IMUL midpoints and independent odd-word and
segment terms, retaining the empty form for dynamic timing. Only
69h/6Bh produce that immediate shape. A fresh evaluator starts with
unattributed origin. Preserve explicit provenance on success, including
the control and 486 model overrides. Keep string state, 386 specialized
precedence, NEC and fallback paths. No new stored state or cache.

The [unprofiled study](t594-s149-costs.md) found 6,772,622 extra
attempts on My5160, including 353 successes now handled in primary,
and 12,292,982 always-rejected attempts on My5170 up to 7C00h.
No such pass on the 386. Checked hashes of the three candidate files
before flattening the guarded 386 selection and updating the 80186
comment. Recompiled the final selector, timing model and CPU
instructions without feedback or LTO. The ten-field stream of 552,960
synthetic cases per width again matched the original S149 SHA-256
(44,236,800 bytes per width). Existing arithmetic, V30, 486, instruction
ledger and preview regressions passed on both widths. The private
matrix complements those execution tests. No new permanent test path.

## Release comparison

A uses verified S148 executables from 8715b8237. B uses the sixteen-file
S150 release set. Retain S148 feedback digests for both unchanged
profiled translation units. The release runs are separate from the
unprofiled study. Serial AB on x64, BA on x86, one observation per
arm. Hidden console, copied INI with console display, read back
standard before start. Same hashed overlay inputs. Measure start to
the first complete welcome screen unchanged for at least one second.
Exclude the confirmation interval. Send Enter and verify transition
to defaults, then pause. Process time is user plus kernel time.

| Receiver | A seconds | B seconds | B minus A | CPU seconds A / B | Cycle change |
| --- | ---: | ---: | ---: | ---: | ---: |
| my5160-x64 | 35.281 | 35.297 | +0.016 | 34.250 / 32.672 | -3.9% |
| my5160-x86 | 35.282 | 35.296 | +0.014 | 32.953 / 32.656 | -0.1% |
| my5170-x64 | 18.422 | 18.125 | -0.297 | 17.688 / 17.531 | -1.4% |
| my5170-x86 | 23.187 | 22.453 | -0.734 | 22.672 / 22.000 | -3.7% |
| mydeskpro386-x64 | 60.359 | 59.265 | -1.094 | 56.531 / 55.688 | -1.7% |
| mydeskpro386-x86 | 94.109 | 83.391 | -10.718 | 86.797 / 80.188 | -7.3% |

My5160 remains near the pacing floor. My5170 wall and CPU time
were slightly lower on both widths. DeskPro had no legacy dynamic
pass in either arm. Its large x86 variation includes 6.609 s of
process CPU time and 4.109 s of other elapsed difference. One pair
does not distinguish host variation from binary layout or a genuine
change in the shared selector. Do not attribute the DeskPro delta
to removed arithmetic or extrapolate it to other applications.
Retain the smaller implementation and deterministic work reduction.
Study target preview separately in S151.

## Closure audit

Eight focused tests per width, plus full cached builds, 718 x64 and
717 x86 unit, 48 integration on each. No skipped or failed cases.
Both direct compilation matrices retained 497 strict entries. Verified
four Core and NXVM manifests, all sixteen PE widths, product/version
strings, publication digests and committed bytes. All forty original
non-EXE assets are unchanged. During tests an unrelated untracked
shortcut appeared. The inventory guard stopped the timing stage.
Reviewed that single path and digest, preserved it outside the
delivery, rechecked the original inventory and all test receipts,
then ran the comparisons. No interactive desktop or RDP qualification.
Production +41/-116, manifest +3/-3. No test source changes.
