# Variant-aware Windows delivery

Use [T601 closure](../history/M5-T601-verification-throughput.md#s19-evidence-and-closure)
and [T17](../../runos/history/M1-T17-interrupts.md) as historical evidence.
Deliver working tools and regression cases before RunOS changes. Keep the
19 releases plus separate preview, frozen packages and App-owned stamps.
No runtime backend dispatch, new product or historical timing change.

## Candidate stages

1. Resolve actual link and test consumers by target, backend and ABI.
   Replay T17 S4 selection. WHP-private changes select three WHP products
   and RunOS plus relevant component, parity and integration checks.
   Prove pure Soft outputs untouched. Exercise Soft-only, nondefault App,
   common Machine headers, mixed edits and missing graph evidence. Expand
   conservatively with recorded reason on uncertain dependencies.
2. Key timestamp mechanism proof per product and ABI by entry, generation
   inputs, recipe, toolchain and verifier. Changing selected peers alone
   must not invalidate it. Change each relevant input and prove rejection
   of stale proof. Refresh and verify every actual new binary.
3. Exercise interrupted publication, changed pending assets, second
   failure and successful resume. Reject stale outputs, preserve unrelated
   files and reconcile only owned temporaries after processes exit.

## Exit

At admission list product variants, independent checks and failure cases
in a ledger. Record expected and actual selection, compile and link counts,
untouched hashes, executed and reused coverage, elapsed time and cleanup.
Use historical costs and one applicable Windows acceptance per stage.
Block on missing affected consumers, false reuse, unexplained residuals
or release mismatch. Hand the verified invocation to RunOS.
