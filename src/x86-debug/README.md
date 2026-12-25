# X86 Debug

Standalone CMake projects are `shared-x86-debug` (source) and `shared-test-x86-debug` (tests).

Owns the x86 debugger in `product/` and assembler/disassembler in `xasm32/`.
The full build uses Lib and Emulator with its KVM prerequisite.
For independent assembler or linear access builds, set `X86_DEBUG_BUILD_PRODUCT=OFF` and build
`x86-debug-xasm32` or `x86-debug-product-linear`. Each requires this CMake
entry, the sibling `lib/types/` headers and its own sources. Linear uses only
`product/linear.c` and the Linear and protocol interfaces.
The DOS DEBUG-style grammar and injected CPU protocol retain their behavior.

`N` accepts a bare filename or one quoted string, decoded by the existing DEBUG
string parser. Quoted names preserve case, UTF-8 and spaces for `L` and `W`;
invalid names leave the previously selected filename unchanged.

Link x86-debug-product-linear and call x86_debug_linear_execute from the Machine adapter for SEARCH, DUMP, MOVE, COMPARE and FILL. Supply ordered guest access and a cleared response. XS uses X86_DEBUG_SEARCH_LINEAR. Each
request carries one pattern and up to 32 consecutive starting positions.
Read each window independently in order, including overlaps. Stop on
first error. Return one match bit per position in the response value.
The protocol is in-process only. Rebuild both ends together.
