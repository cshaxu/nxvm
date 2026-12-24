# Test ownership

Run [the Windows test entry](../tools/README.md#windows-root-verification).
Use [the registration rules](../docs/rules/CODING.md) and
[delivery scopes](../docs/rules/EXECUTION.md#verification-tiers).
Independent package instances retain their own graph identity.

| Directory | Owner and purpose |
| --- | --- |
| [lib](lib/README.md) | Independently reusable Lib tests and fixtures. |
| [emulator](emulator/README.md) | Independently reusable neutral Emulator tests and fake machine. |
| [x86-debug](x86-debug/) | Independently reusable x86 debugger and assembler tests. |
| [ibmpc-product](ibmpc-product/) | Shared PC command, keyboard and process-entry tests. |
| [nxvm-hardware](nxvm-hardware/) | Chips, boards and optional KVM conversion. |
| [nxvm-machine](nxvm-machine/) | PC runtime, media and execution contracts. |
| [nxvm-product](nxvm-product/) | PC composition, configuration and extensions. |
| [kvm](kvm/) | Host input and display coordination. |
| [app-utils](app-utils/) | App parsing and snapshot utilities. |
| x86-core-base, x86-core-soft, x86-core-whp | CPU contracts and execution backends. |
| app-my5160, app-my5170, app-nxvm | Fixed-App assertions and App-owned integration/diagnostic cases. |
| [app-mynes](app-mynes/) | MyNES unit, integration and diagnostic cases; no PC-package dependency. |

Each shared package owns an independent CMake registration and its own
fixtures. Tests may consume inward production APIs and the common registration,
manifest and Types checks beside this file, not another package's test source.
Core and App tests follow their actual source owner. Four-PC-family setup
belongs under core/setup; App-specific assertions remain with that App.

Unit cases use code-owned inputs; setup prepares reusable external-test
conditions, integration validates actual product/guest paths, and diagnostic
tools are not silently counted as acceptance. Disposable media and INI fixtures
stay in the test workspace. Tests must not overwrite owner media, INI or
snapshots. Native desktop cases require appropriate desktop access; automated
desktop results do not imply manual RDP or complete guest GUI acceptance.

Root CMake registers the selected products and shared packages once. Reuse
the existing Ninja/ccache graphs and product runners; do not create a fresh
qualification graph for each App. Current packets select exact routes,
budgets and external inputs. See the [NXVM guide](../docs/nxvm/README.md),
[source layout](../docs/nxvm/design/CODING.md), and
[MyNES guide](../docs/mynes/README.md) for product-specific execution.
