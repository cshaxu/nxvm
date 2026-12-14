# Contributing

Read the selected product's guide and active status, and the shared
[Execution Rules](docs/rules/EXECUTION.md) before proposing or changing work.
NXVM work uses [NXVM status](docs/nxvm/states/CURRENT.md); MyNES work uses
[MyNES status](docs/mynes/states/CURRENT.md); MyRaidenII uses its
[guide](docs/myraidenii/README.md) and [status](docs/myraidenii/states/CURRENT.md).
For runos, read its [guide](docs/runos/README.md) and [status](docs/runos/states/CURRENT.md).
Follow the guide's **Task Reading Set** for your role and change surface.

## Change Submission

- Follow the applicable [Architecture Rules](docs/rules/ARCHITECTURE.md) and
  [Coding Rules](docs/rules/CODING.md), and always follow
  [Execution Rules](docs/rules/EXECUTION.md).
- Follow the selected product's source-and-research procedure before importing,
  deriving, or packaging third-party source, firmware, media, ROMs, or
  Microsoft material.
- Treat research and optional local tools as non-product inputs unless an
  approved task explicitly admits them.

## Review Record

Every change records:

- affected ownership boundary and user-visible behavior;
- source provenance, license, and redistributability impact when applicable;
- tests and evidence added or updated; and
- any deferred issue, owner-approved exception, or research boundary.

Use the concise, purpose-specific conversation reports required by the
[Execution Rules](docs/rules/EXECUTION.md); they index durable evidence and do
not replace the required review record.

## Commits And Tracking

Use the identifier, commit-subject, artifact, cleanup, and closure rules in
[Execution Rules](docs/rules/EXECUTION.md). Do not allocate a task identifier
or treat a local developer artifact as release evidence outside that policy.
Stable Ninja/cache directories and preview-first cleanup follow its
[Build Tree Hygiene](docs/rules/EXECUTION.md#build-tree-hygiene) section.
