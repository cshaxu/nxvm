#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "x86-debug/product/debug_interface.h"

static lib_u8 memory[0x110000];
static lib_u32 memory_base;
static lib_u16 code_segment, data_segment;
static lib_u32 reads, writes, transfers;
static lib_bool short_response, resume_after_batch;
static lib_status acquire(emulator_machine *m, emulator_machine_debug_lease *lease)
{
    (void)m;
    *lease = (emulator_machine_debug_lease){0};
    return resume_after_batch && transfers ? LIB_STATUS_INVALID_STATE : LIB_STATUS_OK;
}
static void cancel(emulator_machine *m) { (void)m; }
static lib_status execute_x86(emulator_machine *m, const emulator_machine_debug_lease *lease,
    const x86_debug_request *request, x86_debug_response *result)
{
    (void)m; (void)lease;
    *result = (x86_debug_response){0};
    if (request->operation == X86_DEBUG_READ_REGISTER) {
        if (request->register_id == X86_DEBUG_CS) result->value = code_segment;
        if (request->register_id == X86_DEBUG_DS) result->value = data_segment;
    } else if (request->operation == X86_DEBUG_GET_CODE_DEFAULT_SIZE) {
        result->value = 1u;
    } else if (request->operation == X86_DEBUG_SEARCH_LINEAR) {
        lib_u32 start = request->address - memory_base;
        lib_test_assert(request->windows && request->windows <= X86_DEBUG_SEARCH_WINDOWS);
        for (lib_u32 i = 0; i < request->windows; ++i) {
            ++reads;
            if (start + i + request->bytes > sizeof(memory)) return LIB_STATUS_INVALID_ARGUMENT;
            if (!lib_memory_compare(memory + start + i, request->data, request->bytes))
                result->value |= 1u << i;
        }
    } else if (request->operation >= X86_DEBUG_DUMP_LINEAR &&
            request->operation <= X86_DEBUG_FILL_LINEAR) {
        lib_u32 a = request->address - memory_base;
        lib_u32 b = request->second_address - memory_base;
        lib_u32 n = request->bytes;
        ++transfers;
        lib_test_assert(n && n <= X86_DEBUG_TRANSFER_BYTES && a <= sizeof(memory) - n);
        if (request->operation == X86_DEBUG_DUMP_LINEAR) {
            lib_memory_copy(result->data, memory + a, n);
            reads += n;
        } else if (request->operation == X86_DEBUG_FILL_LINEAR) {
            lib_memory_copy(memory + a, request->data, n);
            writes += n;
        } else {
            lib_test_assert(b <= sizeof(memory) - n);
            if (request->operation == X86_DEBUG_MOVE_LINEAR) {
                lib_memory_move(memory + b, memory + a, n);
                reads += n;
                writes += n;
            } else {
                for (lib_u32 i = 0; i < n; ++i) {
                    result->data[2u*i] = memory[a+i];
                    result->data[2u*i+1u] = memory[b+i];
                }
                reads += 2u*n;
            }
        }
        result->bytes = request->bytes;
    } else if (request->operation == X86_DEBUG_READ_LINEAR ||
               request->operation == X86_DEBUG_WRITE_LINEAR ||
               request->operation == X86_DEBUG_READ_REAL ||
               request->operation == X86_DEBUG_WRITE_REAL) {
        lib_u32 address = request->operation == X86_DEBUG_READ_REAL ||
            request->operation == X86_DEBUG_WRITE_REAL ?
            ((lib_u32)request->segment << 4) + request->offset : request->address;
        lib_test_assert(request->bytes != 0u && request->bytes - 1u <= LIB_UINT32_MAX - address);
        lib_test_assert(address >= memory_base && address - memory_base < sizeof(memory));
        lib_test_assert(request->bytes <= sizeof(memory) - (address - memory_base));
        if (request->operation == X86_DEBUG_WRITE_LINEAR ||
            request->operation == X86_DEBUG_WRITE_REAL) {
            lib_test_assert(++writes <= sizeof(memory));
            lib_memory_copy(memory + address - memory_base, request->data, request->bytes);
        } else {
            lib_test_assert(++reads <= sizeof(memory));
            lib_memory_copy(result->data, memory + address - memory_base, request->bytes);
        }
    }
    return LIB_STATUS_OK;
}
static lib_status execute(emulator_machine *m, const emulator_machine_debug_lease *lease,
    const void *bytes, lib_size size, void *response, lib_size capacity, lib_size *response_size)
{
    x86_debug_request request;
    x86_debug_response result;
    lib_test_assert(size == sizeof(request) && capacity == sizeof(result));
    lib_memory_copy(&request, bytes, size);
    lib_status status = execute_x86(m, lease, &request, &result);
    lib_memory_copy(response, &result, sizeof(result));
    *response_size = short_response ? sizeof(result) - 1u : sizeof(result);
    return status;
}
#define emulator_machine_debug_acquire acquire
#define emulator_machine_debug_execute_with_lease execute
#define emulator_machine_debug_cancel cancel
#include "x86-debug/product/command.c"

static x86_debug *debug;
static x86_debug_result result;
static const char *submit(const char *line)
{
    reads = writes = transfers = 0u;
    lib_test_assert(x86_debug_submit_line(debug, line, &result) == LIB_STATUS_OK);
    return result.text;
}

int main(void)
{
    const char *invalid[] = {
        "xm ffffffff 0 2", "xm 0 ffffffff 2", "xc ffffffff 0 2",
        "xc 0 ffffffff 2", "xd ffffffff 2", "xe ffffffff 11 22",
        "xf ffffffff 2 11", "xs ffffffff 2 11"
    };
    lib_test_assert(x86_debug_create(&debug) == LIB_STATUS_OK);
    lib_test_assert(x86_debug_open(debug, (emulator_machine *)debug) == LIB_STATUS_OK);

    x86_debug_response response;
    short_response = LIB_TRUE;
    lib_test_assert(command_execute(debug, &(x86_debug_request){
        .operation = X86_DEBUG_GET_CODE_DEFAULT_SIZE }, &response) != 0);
    lib_test_assert(debug->access_status == LIB_STATUS_IO_ERROR && response.value == 0u);
    short_response = LIB_FALSE;
    lib_test_assert(x86_debug_open(debug, (emulator_machine *)debug) == LIB_STATUS_OK);

    lib_memory_copy(memory, "ABCDE", 5);
    lib_test_assert(lib_text_compare(submit("xm 0 1 4"), "") == 0);
    lib_test_assert(lib_memory_compare(memory, "AABCD", 5) == 0 && reads == 4 && writes == 4);
    lib_memory_copy(memory, "ABCDE", 5);
    submit("xm 1 0 4");
    lib_test_assert(lib_memory_compare(memory, "BCDEE", 5) == 0 && reads == 4 && writes == 4);
    short_response = LIB_TRUE;
    lib_test_assert(lib_text_compare(submit("xd 0 20"), "Debug machine access failed.") == 0);
    lib_test_assert(transfers == 1 && reads == 16 && lib_text_compare(result.prompt, "-") == 0);
    short_response = LIB_FALSE;
    submit("xm 0 0 4"); lib_test_assert(reads == 0 && writes == 0);
    submit("xm 0 10 0"); lib_test_assert(reads == 0 && writes == 0);
    submit("xm 0 10 4"); lib_test_assert(lib_memory_compare(memory, memory + 0x10, 4) == 0);

    resume_after_batch = LIB_TRUE;
    lib_test_assert(lib_text_find_substring(submit("xf 100 23 41"), "must be paused"));
    lib_test_assert(transfers == 1 && writes == 16 && memory[0x10f] == 'A' && !memory[0x110]);
    resume_after_batch = LIB_FALSE;
    submit("xf 0 23 41 42 43");
    lib_test_assert(transfers == 3 && writes == 35);
    for (lib_u32 i = 0; i < 35; ++i) lib_test_assert(memory[i] == "ABC"[i % 3u]);
    submit("xm 0 1 23");
    lib_test_assert(transfers == 3 && reads == 35 && writes == 35);
    for (lib_u32 i = 0; i < 35; ++i) lib_test_assert(memory[i+1] == "ABC"[i % 3u]);
    submit("xm 1 0 23");
    lib_test_assert(transfers == 3 && reads == 35 && writes == 35);
    for (lib_u32 i = 0; i < 35; ++i) lib_test_assert(memory[i] == "ABC"[i % 3u]);
    lib_memory_copy(memory + 0x40, memory, 35);
    memory[0x50] = 'X';
    lib_test_assert(lib_text_compare(submit("xc 0 40 23"), "L00000010  42  58  L00000050") == 0);
    lib_test_assert(transfers == 3 && reads == 70);
    submit("xd f 12");
    lib_test_assert(transfers == 3 && reads == 18 && debug->dump_linear == 0x30);
    lib_test_assert(lib_text_find_substring(result.text, "L00000020  43 "));

    lib_test_assert(lib_text_find_substring(submit("xd 1234 xyz"), "Error") && debug->dump_linear == 0x30);
    submit("e 100");
    submit("'A'");
    lib_test_assert(memory[0x100] == 'A' && reads == 0 && writes == 1);
    submit("xe 101");
    submit("'Z'");
    lib_test_assert(memory[0x101] == 'Z' && reads == 0 && writes == 1);
    submit("xe 101");
    submit("");
    lib_test_assert(!reads && !writes);
    submit("xa 100");
    submit("");
    lib_test_assert(lib_text_find_substring(submit("xa z"), "Error") && debug->assemble_linear == 0x100);
    short_response = LIB_TRUE;
    lib_u16 cursor = debug->dump_offset;
    lib_test_assert(lib_text_compare(submit("d"), "Debug machine access failed.") == 0 &&
        reads == 1u && debug->dump_offset == cursor);
    short_response = LIB_FALSE;

    lib_memory_set(memory, 0x90, sizeof(memory)); /* One-byte NOPs. */
    submit("xu 0 100"); lib_test_assert(reads == 256 && debug->unassemble_linear == 256);
    lib_test_assert(lib_text_find_substring(submit("xu 42 z"), "Error") && debug->unassemble_linear == 256);
    submit("xu 0 0"); lib_test_assert(reads == 0);
    submit("xu 0"); lib_test_assert(reads == 16);
    submit("xu"); lib_test_assert(reads == 10);

    /* Both debugger entry points stop on an overlong instruction, then recover. */
    lib_memory_set(memory, 0x66, 15);
    lib_test_assert(lib_text_find_substring(submit("u 0 l1"), "<ERROR>") != LIB_NULL && reads == 1);
    lib_test_assert(lib_text_find_substring(submit("xu 0 1"), "<ERROR>") != LIB_NULL && reads == 1);
    memory[14] = 0x90;
    lib_test_assert(lib_text_find_substring(submit("u 0 l1"), "NOP") != LIB_NULL);
    lib_test_assert(debug->unassemble_offset == 15);
    lib_test_assert(lib_text_find_substring(submit("xu 0 1"), "NOP") != LIB_NULL);
    lib_test_assert(debug->unassemble_linear == 15);

    memory_base = 0x10000u;
    lib_memory_copy(memory, "AAAA", 4);
    lib_test_assert(lib_text_compare(submit("xs 10000 3 41 41"), "L00010000\nL00010001") == 0);
    lib_test_assert(reads == 2);
    lib_test_assert(lib_text_compare(submit("xs 10000 1 41 41"), "") == 0 && reads == 0);
    lib_test_assert(lib_text_compare(submit("xs 10000 0 41"), "") == 0 && reads == 0);
    lib_test_assert(lib_text_compare(submit("xs 10000 2 41 41"), "L00010000") == 0 && reads == 1);

    for (lib_size i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        lib_test_assert(lib_text_find_substring(submit(invalid[i]), "^ Error") != LIB_NULL);
        lib_test_assert(reads == 0 && writes == 0);
    }
    lib_memory_set(memory + sizeof(memory) - 2u, 0x41, 2u);
    lib_test_assert(lib_text_compare(submit("xs 11fffe 5 41 41"),
        "Debug machine access failed.") == 0 && reads == 2);
    memory_base = 0xfffff000u;
    lib_memory_set(memory, 0x90, sizeof(memory));
    submit("xu ffffffff 100");
    lib_test_assert(reads == 1 && debug->unassemble_linear == LIB_UINT32_MAX);
    lib_test_assert(lib_text_find_substring(result.text, "<ERROR>") == LIB_NULL);
    memory[4095] = 0x0f; /* Incomplete instruction cannot be padded into a decode. */
    lib_test_assert(lib_text_find_substring(submit("xu ffffffff 2"), "<ERROR>") != LIB_NULL && reads == 1);
    submit("xd ffffffff 1"); lib_test_assert(reads == 1 && debug->dump_linear == LIB_UINT32_MAX);
    submit("xe ffffffff 41"); lib_test_assert(writes == 1 && memory[4095] == 0x41);
    lib_test_assert(lib_text_compare(submit("xs ffffffff 1 41"), "LFFFFFFFF") == 0 && reads == 1);
    submit("xf fffffffe 2 42"); lib_test_assert(writes == 2);
    submit("xm fffffffe fffffffd 2"); lib_test_assert(reads == 2 && writes == 2);
    submit("xc fffffffe fffffffe 2"); lib_test_assert(reads == 4);
    submit("xa ffffffff");
    lib_test_assert(lib_text_find_substring(submit("mov eax,12345678"), "^ Error") != LIB_NULL && writes == 0);
    submit("xa ffffffff"); submit("nop");
    lib_test_assert(writes == 1 && debug->assemble_linear == LIB_UINT32_MAX);
    lib_test_assert(lib_text_compare(result.prompt, "-") == 0);

    /* DOS list syntax is fully validated before any E/F/XE/XF write. */
    memory_base = 0u;
    const char *partial[] = { "e 0:0 11 zz", "f 0:0 1 11 zz",
        "xe 0 11 zz", "xf 0 2 11 zz", "f 0 0 11 zz", "xf 0 1 11 zz" };
    for (lib_size i = 0; i < sizeof(partial) / sizeof(partial[0]); ++i) {
        lib_memory_set(memory, 0, sizeof(memory));
        lib_test_assert(lib_text_find_substring(submit(partial[i]), "^ Error") != LIB_NULL);
        lib_test_assert(writes == 0 && memory[0] == 0 && memory[1] == 0);
    }
    lib_test_assert(lib_text_compare(submit("  , "), "") == 0);
    lib_test_assert(reads == 0 && writes == 0);
    const char *bad_ranges[] = { "m 20 10 30", "c 20 10 30", "s 20 10 41",
        "f 20 10 41", "d 20 10", "u 20 10", "f ffff l2 41",
        "d 1 l0", "u 0 l", "e :10 41", "e 1: 41", "e 1:2:3 41",
        "e 0 \"unterminated", "xe 0 'bad'zz" };
    for (lib_size i = 0; i < sizeof(bad_ranges) / sizeof(bad_ranges[0]); ++i) {
        lib_test_assert(lib_text_find_substring(submit(bad_ranges[i]), "^ Error"));
        lib_test_assert(reads == 0 && writes == 0);
    }
    submit("E0:100 \"Ab C\" 21 'D''E' \"\"\"F\"");
    lib_test_assert(lib_text_compare(result.text, "") == 0);
    lib_test_assert(lib_memory_compare(memory + 0x100, "Ab C!D'E\"F", 10) == 0 && writes == 10);
    submit("xe 120 \"Ab C\" 21 'D''E' \"\"\"F\"");
    lib_test_assert(lib_memory_compare(memory + 0x100, memory + 0x120, 10) == 0);
    submit("f 200 l 5 'Ab'"); lib_test_assert(lib_memory_compare(memory + 0x200, "AbAbA", 5) == 0);
    submit("xf 220 5 'Ab'"); lib_test_assert(lib_memory_compare(memory + 0x220, "AbAbA", 5) == 0);
    submit("c 200 l5 220"); lib_test_assert(lib_text_compare(result.text, "") == 0 && reads == 10);
    submit("m 200 l5 201"); lib_test_assert(lib_memory_compare(memory + 0x200, "AAbAbA", 6) == 0);
    submit("m 201 205 200"); lib_test_assert(lib_memory_compare(memory + 0x200, "AbAbA", 5) == 0);
    submit("f 300 l4 'A'");
    lib_test_assert(lib_text_compare(submit("s 300 303 'AA'"),
        "0000:0300  \n0000:0301  \n0000:0302  ") == 0);
    lib_test_assert(lib_text_compare(submit("s 300 l1 'AA'"), "") == 0 && reads == 0);
    lib_test_assert(lib_text_compare(submit("xs 300 1 'AA'"), "") == 0 && reads == 0);
    submit("s 300 l2 'AA'"); lib_test_assert(reads == 2);
    submit("f 0  ffff 90"); lib_test_assert(writes == 65536);
    submit("s 0 ffff 41"); lib_test_assert(reads == 65536);
    submit("f ffff l1 41"); lib_test_assert(writes == 1 && memory[65535] == 0x41);
    submit("e ffff 'AB'"); lib_test_assert(memory[65535] == 'A' && memory[0] == 'B');
    submit("d ffff"); lib_test_assert(reads == 1 && debug->dump_offset == 0);
    submit("d ffff l1"); lib_test_assert(reads == 1);
    submit("d ffff:10 l1"); lib_test_assert(reads == 1); /* No artificial 1 MiB clamp. */
    lib_memory_set(memory, 0x90, sizeof(memory));
    submit("u 0 l20"); lib_test_assert(debug->unassemble_offset == 32);
    submit("u ffff l1"); lib_test_assert(debug->unassemble_offset == 0);
    memory[65535] = 0xb8; memory[0] = 0x34; memory[1] = 0x12;
    submit("u ffff l1"); /* Whole instruction crosses the segment offset. */
    lib_test_assert(lib_text_find_substring(result.text, "1234") && debug->unassemble_offset == 2);
    submit("u ffff:10 l1"); lib_test_assert(lib_text_find_substring(result.text, "<ERROR>") == LIB_NULL);
    submit("d 0"); lib_test_assert(reads == 128);
    submit("u 0"); lib_test_assert(debug->unassemble_offset >= 32);
    code_segment = 0x100u; data_segment = 0x200u;
    lib_test_assert(lib_text_compare_n(submit("u 0 0"), "0100:0000", 9) == 0);
    lib_test_assert(lib_text_compare_n(submit("u 0 l1"), "0100:0000", 9) == 0);
    lib_test_assert(lib_text_compare_n(submit("d 0 l1"), "0200:0000", 9) == 0);
    submit("e DS:10 41"); lib_test_assert(memory[0x2010] == 0x41);
    code_segment = data_segment = 0u;
    submit("f 0 l0 42"); lib_test_assert(writes == 65536);
    submit("m 0 l0 1000:0"); lib_test_assert(reads == 65536 && writes == 65536);
    lib_test_assert(memory[0x10000] == 0x42 && memory[0x1ffff] == 0x42);
    submit("c 0 l0 1000:0"); lib_test_assert(reads == 131072 && lib_text_compare(result.text, "") == 0);
    submit("f 0 l2 41"); submit("m 0 l2 ffff");
    lib_test_assert(memory[0xffff] == 0x41 && memory[0] == 0x41);
    lib_test_assert(lib_text_find_substring(submit("s ffff l1 41"), "0000:FFFF"));
    lib_test_assert(reads == 1);
    lib_test_assert(lib_text_compare(submit(""), "") == 0 && reads == 0 && writes == 0);
    x86_debug_destroy(debug);
    return 0;
}
