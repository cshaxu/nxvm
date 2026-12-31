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
| [ibmpc-hardware](ibmpc-hardware/) | Chips, boards and optional KVM conversion. |
| [ibmpc-machine](ibmpc-machine/) | PC runtime, media and execution contracts. |
| [ibmpc-machine/backend](ibmpc-machine/backend/) | PC composition, configuration and extensions. |
| [kvm](kvm/) | Host input and display coordination. |
| x86-core-base, x86-core-soft, x86-core-whp | CPU contracts and execution backends. |
| app-5160, app-5170, app-default | Fixed-App assertions and App-owned integration/diagnostic cases. |
| [app-nes](app-nes/) | MyNES unit, integration and diagnostic cases; no PC-package dependency. |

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
