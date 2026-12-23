# X86 Debug

Standalone CMake projects are `shared-x86-debug` (source) and `shared-test-x86-debug` (tests).

Owns the x86 debugger in `product/` and assembler/disassembler in `xasm32/`.
Uses Lib and Emulator with its KVM prerequisite; no board, firmware or machine-product configuration.
The DOS DEBUG-style grammar and injected CPU protocol retain their behavior.

`N` accepts a bare filename or one quoted string, decoded by the existing DEBUG
string parser. Quoted names preserve case, UTF-8 and spaces for `L` and `W`;
invalid names leave the previously selected filename unchanged.

The Machine adapter must handle X86_DEBUG_SEARCH_LINEAR for XS. Each
request carries one pattern and up to 32 consecutive starting positions.
Read each window independently in order, including overlaps. Stop on
first error. Return one match bit per position in the response value.
The protocol is in-process only. Rebuild both ends together.
