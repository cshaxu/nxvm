# T594 S44 - Instruction scratch ownership receiving

Baseline: `74b4f0b62`; source baseline is S42 and the selected design is
[S43's four-clear patch](t594-s43-scratch-design.patch). T594 remains concerned
with generic Windows execution throughput, not a product mouse gain adjustment.

## Implemented ownership and actual change review

CPU ExecBoundary no longer zeroes bit, opr1, opr2 or result before every
instruction. Their real producers retain ownership. CMPS/SCAS still clear
operands locally before narrow reads and on every repetition. Undefined-mask
and decoded-byte clearing, architectural restart snapshots, fault guards,
retirement timing and all public contracts are unchanged. There is one execution
path and no new helper, state, branch, cache, layout padding or alignment rule.
The final source hash is identical to S43's selected LF-normalized design.

Production: +0/-4, net -4 in cpu_instructions.c. Existing tests: +8/-0,
net +8 across legacy ALU, CMPS and SCAS. These seed nonzero prior scratch before
existing arithmetic and narrow-read assertions; no new test executable or
framework. The total counted source/test change is +8/-4, net +4, excluding
manifests, documentation and generated artifacts. Two manifests update four
content hashes. Lib, Emulator and other production components are untouched.

All six S43 subjects were reviewed: the four redundant clears are removed;
undefined-mask and opcode initialization remain for their distinct qualification
and observation contracts. The retained local producers are not duplicate
fallback paths. No public reader acquires a new scratch lifetime contract.

## Real receiver without PGO

The actual stable Ninja MyOB300 link recipe supplies unchanged product/library
inputs. Isolated CPU instruction and Machine memory objects are compiled from
that recipe with its PGO flags removed; these are the only two profiled units
in the recipe. O3, LTO and the existing link order remain. Both arms use the same
unprofiled memory object. No reusable build tree or production profile is
replaced for this comparison; override objects and executables are task-owned.

The existing private-desktop observer uses copies of the same System Card, disk,
INI and CMOS. It measures the finite complete Program Manager icon checkpoint
302f07c5, then verifies pause, resume in the same Window and normal exit. All
four runs reach that checkpoint and preserve original inputs. The reference
image was visually reviewed. No foreground desktop, physical/RDP motion or
application-launch responsiveness is measured by this receiving screen.

| Architecture | Baseline wall / CPU seconds | Candidate wall / CPU seconds | Observation |
| --- | --- | --- | --- |
| x64 | 63.121 / 62.844 | 63.980 / 63.813 | 1.36% longer wall time in this pair; no demonstrated gain. |
| x86 | 104.055 / 102.969 | 81.491 / 81.516 | 21.68% shorter wall time in this pair. |

This is one pair per architecture, not a statistical or universal speedup claim.
It does not reproduce the material unpadded synthetic regression recorded in
S43. That earlier layout sensitivity remains evidence, not an erased result.
The proven benefit is 28 fewer scratch bytes written per reached instruction
boundary; application benefit remains workload and generated-layout dependent.
Proceed to qualification under the owner's structural-simplification criterion,
without production padding, guest timing changes or a mouse multiplier.

## Qualification and delivery

Both architectures pass the complete registered 716 unit and 48 integration
cases: 1,528 executions, zero failures and zero skips. Exact registered names
match S42; no selection or timeout relaxation replaces that coverage. The three
modified tests pass within these suites. Source/test manifests, Core dependency
boundaries, documentation, LF and actual diff checks pass.

Source-matched release PGO was trained separately for both profiled units on
each architecture. Existing stable Ninja/ccache trees are reused. Release builds
took about 183 seconds x64 and 182 seconds x86; most actions are dependent links,
not recompilation. All sixteen EXEs are published and checked against final
publication SHA-256 receipts, PE width and the retained per-product version.
Eleven owner INI/CMOS inputs and all four original observer inputs remain
unchanged. The aggregate build graphs were restored after per-product publication;
their unit/integration registrations exactly match the executed suites.

The [receipt](t594-s44-scratch-receiving.json) contains source and artifact
identities, complete test names/results, paired receiving outcomes, profile hashes,
commands and portable reproduction scripts. No physical/RDP pointer or post-launch
responsiveness qualification is claimed. The earlier synthetic layout regression
is retained in S43; this delivery does not claim that T594's general performance
goal is complete.

The owner redirects the next bounded task to MyPC110 start-to-pen-calibration
waiting latency. S45 is planned, not active while S44 delivery remains open.

After native task exit, preview and Apply through the existing cleanup tool
removed 359 owned files (160,075,230 bytes). The [cleanup receipt](t594-s44-cleanup.json)
retains hashes and ownership. Reusable caches and older unrelated task directories
were not removed. Final documentation, LF and diff checks pass.

Shared source/test delivery is pushed as `27ec01b84`; MyNES and MyRaidenII
publication pairs are pushed as `6be01c6f6` and `4511da932`. NXVM delivery
contains this evidence and the twelve verified PC executables.
