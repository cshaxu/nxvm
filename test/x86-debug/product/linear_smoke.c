#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "x86-debug/product/debug_interface.h"

#include "driver.h"
#include "../../emulator/machine/input_probe_interface.h"

static lib_u8 x86_debug_product_test_memory[0x110000];
static lib_u32 x86_debug_product_test_memory_base;
static lib_u16 x86_debug_product_test_code_segment, x86_debug_product_test_data_segment;
static lib_u32 x86_debug_product_test_reads, x86_debug_product_test_writes, x86_debug_product_test_transfers;
static lib_bool x86_debug_product_test_short_response, x86_debug_product_test_resume_after_batch;
static lib_status x86_debug_product_test_execute_x86(
    const x86_debug_request *request, x86_debug_response *out_response)
{
    *out_response = (x86_debug_response){0};
    if (request->operation == X86_DEBUG_READ_REGISTER) {
        if (request->register_id == X86_DEBUG_CS) out_response->value = x86_debug_product_test_code_segment;
        if (request->register_id == X86_DEBUG_DS) out_response->value = x86_debug_product_test_data_segment;
    } else if (request->operation == X86_DEBUG_GET_CODE_DEFAULT_SIZE) {
        out_response->value = 1u;
    } else if (request->operation == X86_DEBUG_SEARCH_LINEAR) {
        lib_u32 start = request->address - x86_debug_product_test_memory_base;
        lib_test_assert(request->windows && request->windows <= X86_DEBUG_SEARCH_WINDOWS);
        for (lib_u32 i = 0; i < request->windows; ++i) {
            ++x86_debug_product_test_reads;
            if (start + i + request->bytes > sizeof(x86_debug_product_test_memory)) return LIB_STATUS_INVALID_ARGUMENT;
            if (!lib_memory_compare(x86_debug_product_test_memory + start + i, request->data, request->bytes))
                out_response->value |= 1u << i;
        }
    } else if (request->operation >= X86_DEBUG_DUMP_LINEAR &&
            request->operation <= X86_DEBUG_FILL_LINEAR) {
        lib_u32 a = request->address - x86_debug_product_test_memory_base;
        lib_u32 b = request->second_address - x86_debug_product_test_memory_base;
        lib_u32 n = request->bytes;
        ++x86_debug_product_test_transfers;
        lib_test_assert(n && n <= X86_DEBUG_TRANSFER_BYTES && a <= sizeof(x86_debug_product_test_memory) - n);
        if (request->operation == X86_DEBUG_DUMP_LINEAR) {
            lib_memory_copy(out_response->data, x86_debug_product_test_memory + a, n);
            x86_debug_product_test_reads += n;
        } else if (request->operation == X86_DEBUG_FILL_LINEAR) {
            lib_memory_copy(x86_debug_product_test_memory + a, request->data, n);
            x86_debug_product_test_writes += n;
        } else {
            lib_test_assert(b <= sizeof(x86_debug_product_test_memory) - n);
            if (request->operation == X86_DEBUG_MOVE_LINEAR) {
                lib_memory_move(x86_debug_product_test_memory + b, x86_debug_product_test_memory + a, n);
                x86_debug_product_test_reads += n;
                x86_debug_product_test_writes += n;
            } else {
                for (lib_u32 i = 0; i < n; ++i) {
                    out_response->data[2u*i] = x86_debug_product_test_memory[a+i];
                    out_response->data[2u*i+1u] = x86_debug_product_test_memory[b+i];
                }
                x86_debug_product_test_reads += 2u*n;
            }
        }
        out_response->bytes = request->bytes;
    } else if (request->operation == X86_DEBUG_READ_LINEAR ||
               request->operation == X86_DEBUG_WRITE_LINEAR ||
               request->operation == X86_DEBUG_READ_REAL ||
               request->operation == X86_DEBUG_WRITE_REAL) {
        lib_u32 address = request->operation == X86_DEBUG_READ_REAL ||
            request->operation == X86_DEBUG_WRITE_REAL ?
            ((lib_u32)request->segment << 4) + request->offset : request->address;
        lib_test_assert(request->bytes != 0u && request->bytes - 1u <= LIB_UINT32_MAX - address);
        lib_test_assert(address >= x86_debug_product_test_memory_base && address - x86_debug_product_test_memory_base < sizeof(x86_debug_product_test_memory));
        lib_test_assert(request->bytes <= sizeof(x86_debug_product_test_memory) - (address - x86_debug_product_test_memory_base));
        if (request->operation == X86_DEBUG_WRITE_LINEAR ||
            request->operation == X86_DEBUG_WRITE_REAL) {
            lib_test_assert(++x86_debug_product_test_writes <= sizeof(x86_debug_product_test_memory));
            lib_memory_copy(x86_debug_product_test_memory + address - x86_debug_product_test_memory_base, request->data, request->bytes);
        } else {
            lib_test_assert(++x86_debug_product_test_reads <= sizeof(x86_debug_product_test_memory));
            lib_memory_copy(out_response->data, x86_debug_product_test_memory + address - x86_debug_product_test_memory_base, request->bytes);
        }
    }
    return LIB_STATUS_OK;
}
static lib_status x86_debug_product_test_execute(void *opaque,
    const void *bytes, lib_size size, void *out_response, lib_size capacity, lib_size *out_response_size)
{
    x86_debug_request request;
    x86_debug_response result;
    lib_test_assert(size == sizeof(request) && capacity == sizeof(result));
    lib_memory_copy(&request, bytes, size);
    lib_status status = x86_debug_product_test_execute_x86( &request, &result);
    lib_memory_copy(out_response, &result, sizeof(result));
    if (x86_debug_product_test_resume_after_batch && x86_debug_product_test_transfers)
        lib_test_assert(emulator_machine_resume(opaque));
    *out_response_size = x86_debug_product_test_short_response ? sizeof(result) - 1u : sizeof(result);
    return status;
}
#include "x86-debug/product/command.c"

static x86_debug *x86_debug_product_test_debug;
static x86_debug_result x86_debug_product_test_result;
static const char *x86_debug_product_test_submit(const char *line)
{
    x86_debug_product_test_reads = x86_debug_product_test_writes = x86_debug_product_test_transfers = 0u;
    lib_test_assert(x86_debug_submit_line(x86_debug_product_test_debug, line, &x86_debug_product_test_result) == LIB_STATUS_OK);
    return x86_debug_product_test_result.text;
}

int main(void)
{
    x86_debug_product_test_machine_fake fake = { 0 };
    emulator_machine_driver driver;
    emulator_machine *machine;
    x86_debug_product_test_machine_fake_initialize(&fake, &driver);
    lib_test_assert(emulator_machine_create(&driver, (kvm_types_frame_output){ .capture = x86_debug_product_test_capture, .invalidate = x86_debug_product_test_invalidate },
        &machine) == LIB_STATUS_OK);
    fake.debug_context = machine;
    fake.debug = x86_debug_product_test_execute;
    emulator_machine_set_state_sink(machine, x86_debug_product_test_machine_fake_note_state, &fake);
    lib_test_assert(emulator_machine_start(machine));
    lib_test_assert(lib_base_sync_event_wait(fake.running, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_base_sync_event_reset(fake.reset_completed);
    lib_test_assert(emulator_machine_reset(machine));
    lib_test_assert(lib_base_sync_event_wait(fake.reset_completed, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    const char *invalid[] = {
        "xm ffffffff 0 2", "xm 0 ffffffff 2", "xc ffffffff 0 2",
        "xc 0 ffffffff 2", "xd ffffffff 2", "xe ffffffff 11 22",
        "xf ffffffff 2 11", "xs ffffffff 2 11"
    };
    lib_test_assert(x86_debug_create(&x86_debug_product_test_debug) == LIB_STATUS_OK);
    lib_test_assert(x86_debug_open(x86_debug_product_test_debug, machine) == LIB_STATUS_OK);

    x86_debug_response response;
    x86_debug_product_test_short_response = LIB_TRUE;
    lib_test_assert(command_execute(x86_debug_product_test_debug, &(x86_debug_request){
        .operation = X86_DEBUG_GET_CODE_DEFAULT_SIZE }, &response) != 0);
    lib_test_assert(x86_debug_product_test_debug->access_status == LIB_STATUS_IO_ERROR && response.value == 0u);
    x86_debug_product_test_short_response = LIB_FALSE;
    lib_test_assert(x86_debug_open(x86_debug_product_test_debug, machine) == LIB_STATUS_OK);

    lib_memory_copy(x86_debug_product_test_memory, "ABCDE", 5);
    lib_test_assert(lib_text_compare(x86_debug_product_test_submit("xm 0 1 4"), "") == 0);
    lib_test_assert(lib_memory_compare(x86_debug_product_test_memory, "AABCD", 5) == 0 && x86_debug_product_test_reads == 4 && x86_debug_product_test_writes == 4);
    lib_memory_copy(x86_debug_product_test_memory, "ABCDE", 5);
    x86_debug_product_test_submit("xm 1 0 4");
    lib_test_assert(lib_memory_compare(x86_debug_product_test_memory, "BCDEE", 5) == 0 && x86_debug_product_test_reads == 4 && x86_debug_product_test_writes == 4);
    x86_debug_product_test_short_response = LIB_TRUE;
    lib_test_assert(lib_text_compare(x86_debug_product_test_submit("xd 0 20"), "Debug machine access failed.") == 0);
    lib_test_assert(x86_debug_product_test_transfers == 1 && x86_debug_product_test_reads == 16 && lib_text_compare(x86_debug_product_test_result.prompt, "-") == 0);
    x86_debug_product_test_short_response = LIB_FALSE;
    x86_debug_product_test_submit("xm 0 0 4"); lib_test_assert(x86_debug_product_test_reads == 0 && x86_debug_product_test_writes == 0);
    x86_debug_product_test_submit("xm 0 10 0"); lib_test_assert(x86_debug_product_test_reads == 0 && x86_debug_product_test_writes == 0);
    x86_debug_product_test_submit("xm 0 10 4"); lib_test_assert(lib_memory_compare(x86_debug_product_test_memory, x86_debug_product_test_memory + 0x10, 4) == 0);

    lib_base_sync_event_reset(fake.running);
    x86_debug_product_test_resume_after_batch = LIB_TRUE;
    lib_test_assert(lib_text_find_substring(x86_debug_product_test_submit("xf 100 23 41"), "must be paused"));
    lib_test_assert(x86_debug_product_test_transfers == 1 && x86_debug_product_test_writes == 16 && x86_debug_product_test_memory[0x10f] == 'A' && !x86_debug_product_test_memory[0x110]);
    x86_debug_product_test_resume_after_batch = LIB_FALSE;
    lib_test_assert(lib_base_sync_event_wait(fake.running, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_base_sync_event_reset(fake.reset_completed);
    lib_test_assert(emulator_machine_reset(machine));
    lib_test_assert(lib_base_sync_event_wait(fake.reset_completed, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    x86_debug_destroy(x86_debug_product_test_debug);
    lib_test_assert(emulator_machine_destroy(machine) == LIB_STATUS_OK);
    driver.execute_debug = x86_debug_product_test_execute;
    machine = emulator_machine_test_debug_loop(driver);
    lib_test_assert(x86_debug_create(&x86_debug_product_test_debug) == LIB_STATUS_OK);
    lib_test_assert(x86_debug_open(x86_debug_product_test_debug, machine) == LIB_STATUS_OK);
    x86_debug_product_test_submit("xf 0 23 41 42 43");
    lib_test_assert(x86_debug_product_test_transfers == 3 && x86_debug_product_test_writes == 35);
    for (lib_u32 i = 0; i < 35; ++i) lib_test_assert(x86_debug_product_test_memory[i] == "ABC"[i % 3u]);
    x86_debug_product_test_submit("xm 0 1 23");
    lib_test_assert(x86_debug_product_test_transfers == 3 && x86_debug_product_test_reads == 35 && x86_debug_product_test_writes == 35);
    for (lib_u32 i = 0; i < 35; ++i) lib_test_assert(x86_debug_product_test_memory[i+1] == "ABC"[i % 3u]);
    x86_debug_product_test_submit("xm 1 0 23");
    lib_test_assert(x86_debug_product_test_transfers == 3 && x86_debug_product_test_reads == 35 && x86_debug_product_test_writes == 35);
    for (lib_u32 i = 0; i < 35; ++i) lib_test_assert(x86_debug_product_test_memory[i] == "ABC"[i % 3u]);
    lib_memory_copy(x86_debug_product_test_memory + 0x40, x86_debug_product_test_memory, 35);
    x86_debug_product_test_memory[0x50] = 'X';
    lib_test_assert(lib_text_compare(x86_debug_product_test_submit("xc 0 40 23"), "L00000010  42  58  L00000050") == 0);
    lib_test_assert(x86_debug_product_test_transfers == 3 && x86_debug_product_test_reads == 70);
    x86_debug_product_test_submit("xd f 12");
    lib_test_assert(x86_debug_product_test_transfers == 3 && x86_debug_product_test_reads == 18 && x86_debug_product_test_debug->dump_linear == 0x30);
    lib_test_assert(lib_text_find_substring(x86_debug_product_test_result.text, "L00000020  43 "));

    lib_test_assert(lib_text_find_substring(x86_debug_product_test_submit("xd 1234 xyz"), "Error") && x86_debug_product_test_debug->dump_linear == 0x30);
    x86_debug_product_test_submit("e 100");
    x86_debug_product_test_submit("'A'");
    lib_test_assert(x86_debug_product_test_memory[0x100] == 'A' && x86_debug_product_test_reads == 0 && x86_debug_product_test_writes == 1);
    x86_debug_product_test_submit("xe 101");
    x86_debug_product_test_submit("'Z'");
    lib_test_assert(x86_debug_product_test_memory[0x101] == 'Z' && x86_debug_product_test_reads == 0 && x86_debug_product_test_writes == 1);
    x86_debug_product_test_submit("xe 101");
    x86_debug_product_test_submit("");
    lib_test_assert(!x86_debug_product_test_reads && !x86_debug_product_test_writes);
    x86_debug_product_test_submit("xa 100");
    x86_debug_product_test_submit("");
    lib_test_assert(lib_text_find_substring(x86_debug_product_test_submit("xa z"), "Error") && x86_debug_product_test_debug->assemble_linear == 0x100);
    x86_debug_product_test_short_response = LIB_TRUE;
    lib_u16 cursor = x86_debug_product_test_debug->dump_offset;
    lib_test_assert(lib_text_compare(x86_debug_product_test_submit("d"), "Debug machine access failed.") == 0 &&
        x86_debug_product_test_reads == 1u && x86_debug_product_test_debug->dump_offset == cursor);
    x86_debug_product_test_short_response = LIB_FALSE;

    lib_memory_set(x86_debug_product_test_memory, 0x90, sizeof(x86_debug_product_test_memory)); /* One-byte NOPs. */
    x86_debug_product_test_submit("xu 0 100"); lib_test_assert(x86_debug_product_test_reads == 256 && x86_debug_product_test_debug->unassemble_linear == 256);
    lib_test_assert(lib_text_find_substring(x86_debug_product_test_submit("xu 42 z"), "Error") && x86_debug_product_test_debug->unassemble_linear == 256);
    x86_debug_product_test_submit("xu 0 0"); lib_test_assert(x86_debug_product_test_reads == 0);
    x86_debug_product_test_submit("xu 0"); lib_test_assert(x86_debug_product_test_reads == 16);
    x86_debug_product_test_submit("xu"); lib_test_assert(x86_debug_product_test_reads == 10);

    /* Both debugger entry points stop on an overlong instruction, then recover. */
    lib_memory_set(x86_debug_product_test_memory, 0x66, 15);
    lib_test_assert(lib_text_find_substring(x86_debug_product_test_submit("u 0 l1"), "<ERROR>") != LIB_NULL && x86_debug_product_test_reads == 1);
    lib_test_assert(lib_text_find_substring(x86_debug_product_test_submit("xu 0 1"), "<ERROR>") != LIB_NULL && x86_debug_product_test_reads == 1);
    x86_debug_product_test_memory[14] = 0x90;
    lib_test_assert(lib_text_find_substring(x86_debug_product_test_submit("u 0 l1"), "NOP") != LIB_NULL);
    lib_test_assert(x86_debug_product_test_debug->unassemble_offset == 15);
    lib_test_assert(lib_text_find_substring(x86_debug_product_test_submit("xu 0 1"), "NOP") != LIB_NULL);
    lib_test_assert(x86_debug_product_test_debug->unassemble_linear == 15);

    x86_debug_product_test_memory_base = 0x10000u;
    lib_memory_copy(x86_debug_product_test_memory, "ABCDEFGHIJKLMNOPQRSTUVWXYZ123456", 32u);
    lib_test_assert(lib_text_compare(x86_debug_product_test_submit("xs 10000 20 'ABCDEFGHIJKLMNOPQRSTUVWXYZ123456'"),
        "L00010000") == 0 && x86_debug_product_test_reads == 1);
    lib_test_assert(lib_text_compare(x86_debug_product_test_submit("xs 10000 40 'ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567'"),
        "XS pattern exceeds 32 bytes.") == 0 && x86_debug_product_test_reads == 0);
    lib_test_assert(lib_text_compare(x86_debug_product_test_submit("xs 10000 1 'ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567'"),
        "XS pattern exceeds 32 bytes.") == 0 && x86_debug_product_test_reads == 0);
    lib_memory_copy(x86_debug_product_test_memory, "AAAA", 4);
    lib_test_assert(lib_text_compare(x86_debug_product_test_submit("xs 10000 3 41 41"), "L00010000\nL00010001") == 0);
    lib_test_assert(x86_debug_product_test_reads == 2);
    lib_test_assert(lib_text_compare(x86_debug_product_test_submit("xs 10000 1 41 41"), "") == 0 && x86_debug_product_test_reads == 0);
    lib_test_assert(lib_text_compare(x86_debug_product_test_submit("xs 10000 0 41"), "") == 0 && x86_debug_product_test_reads == 0);
    lib_test_assert(lib_text_compare(x86_debug_product_test_submit("xs 10000 2 41 41"), "L00010000") == 0 && x86_debug_product_test_reads == 1);

    for (lib_size i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        lib_test_assert(lib_text_find_substring(x86_debug_product_test_submit(invalid[i]), "^ Error") != LIB_NULL);
        lib_test_assert(x86_debug_product_test_reads == 0 && x86_debug_product_test_writes == 0);
    }
    lib_memory_set(x86_debug_product_test_memory + sizeof(x86_debug_product_test_memory) - 2u, 0x41, 2u);
    lib_test_assert(lib_text_compare(x86_debug_product_test_submit("xs 11fffe 5 41 41"),
        "Debug machine access failed.") == 0 && x86_debug_product_test_reads == 2);
    x86_debug_product_test_memory_base = 0xfffff000u;
    lib_memory_set(x86_debug_product_test_memory, 0x90, sizeof(x86_debug_product_test_memory));
    x86_debug_product_test_submit("xu ffffffff 100");
    lib_test_assert(x86_debug_product_test_reads == 1 && x86_debug_product_test_debug->unassemble_linear == LIB_UINT32_MAX);
    lib_test_assert(lib_text_find_substring(x86_debug_product_test_result.text, "<ERROR>") == LIB_NULL);
    x86_debug_product_test_memory[4095] = 0x0f; /* Incomplete instruction cannot be padded into a decode. */
    lib_test_assert(lib_text_find_substring(x86_debug_product_test_submit("xu ffffffff 2"), "<ERROR>") != LIB_NULL && x86_debug_product_test_reads == 1);
    x86_debug_product_test_submit("xd ffffffff 1"); lib_test_assert(x86_debug_product_test_reads == 1 && x86_debug_product_test_debug->dump_linear == LIB_UINT32_MAX);
    x86_debug_product_test_submit("xe ffffffff 41"); lib_test_assert(x86_debug_product_test_writes == 1 && x86_debug_product_test_memory[4095] == 0x41);
    lib_test_assert(lib_text_compare(x86_debug_product_test_submit("xs ffffffff 1 41"), "LFFFFFFFF") == 0 && x86_debug_product_test_reads == 1);
    x86_debug_product_test_submit("xf fffffffe 2 42"); lib_test_assert(x86_debug_product_test_writes == 2);
    x86_debug_product_test_submit("xm fffffffe fffffffd 2"); lib_test_assert(x86_debug_product_test_reads == 2 && x86_debug_product_test_writes == 2);
    x86_debug_product_test_submit("xc fffffffe fffffffe 2"); lib_test_assert(x86_debug_product_test_reads == 4);
    x86_debug_product_test_submit("xa ffffffff");
    lib_test_assert(lib_text_find_substring(x86_debug_product_test_submit("mov eax,12345678"), "^ Error") != LIB_NULL && x86_debug_product_test_writes == 0);
    x86_debug_product_test_submit("xa ffffffff"); x86_debug_product_test_submit("nop");
    lib_test_assert(x86_debug_product_test_writes == 1 && x86_debug_product_test_debug->assemble_linear == LIB_UINT32_MAX);
    lib_test_assert(lib_text_compare(x86_debug_product_test_result.prompt, "-") == 0);

    /* DOS list syntax is fully validated before any E/F/XE/XF write. */
    x86_debug_product_test_memory_base = 0u;
    const char *partial[] = { "e 0:0 11 zz", "f 0:0 1 11 zz",
        "xe 0 11 zz", "xf 0 2 11 zz", "f 0 0 11 zz", "xf 0 1 11 zz" };
    for (lib_size i = 0; i < sizeof(partial) / sizeof(partial[0]); ++i) {
        lib_memory_set(x86_debug_product_test_memory, 0, sizeof(x86_debug_product_test_memory));
        lib_test_assert(lib_text_find_substring(x86_debug_product_test_submit(partial[i]), "^ Error") != LIB_NULL);
        lib_test_assert(x86_debug_product_test_writes == 0 && x86_debug_product_test_memory[0] == 0 && x86_debug_product_test_memory[1] == 0);
    }
    lib_test_assert(lib_text_compare(x86_debug_product_test_submit("  , "), "") == 0);
    lib_test_assert(x86_debug_product_test_reads == 0 && x86_debug_product_test_writes == 0);
    const char *bad_ranges[] = { "m 20 10 30", "c 20 10 30", "s 20 10 41",
        "f 20 10 41", "d 20 10", "u 20 10", "f ffff l2 41",
        "d 1 l0", "u 0 l", "e :10 41", "e 1: 41", "e 1:2:3 41",
        "e 0 \"unterminated", "xe 0 'bad'zz" };
    for (lib_size i = 0; i < sizeof(bad_ranges) / sizeof(bad_ranges[0]); ++i) {
        lib_test_assert(lib_text_find_substring(x86_debug_product_test_submit(bad_ranges[i]), "^ Error"));
        lib_test_assert(x86_debug_product_test_reads == 0 && x86_debug_product_test_writes == 0);
    }
    x86_debug_product_test_submit("E0:100 \"Ab C\" 21 'D''E' \"\"\"F\"");
    lib_test_assert(lib_text_compare(x86_debug_product_test_result.text, "") == 0);
    lib_test_assert(lib_memory_compare(x86_debug_product_test_memory + 0x100, "Ab C!D'E\"F", 10) == 0 && x86_debug_product_test_writes == 10);
    x86_debug_product_test_submit("xe 120 \"Ab C\" 21 'D''E' \"\"\"F\"");
    lib_test_assert(lib_memory_compare(x86_debug_product_test_memory + 0x100, x86_debug_product_test_memory + 0x120, 10) == 0);
    x86_debug_product_test_submit("f 200 l 5 'Ab'"); lib_test_assert(lib_memory_compare(x86_debug_product_test_memory + 0x200, "AbAbA", 5) == 0);
    x86_debug_product_test_submit("xf 220 5 'Ab'"); lib_test_assert(lib_memory_compare(x86_debug_product_test_memory + 0x220, "AbAbA", 5) == 0);
    x86_debug_product_test_submit("c 200 l5 220"); lib_test_assert(lib_text_compare(x86_debug_product_test_result.text, "") == 0 && x86_debug_product_test_reads == 10);
    x86_debug_product_test_submit("m 200 l5 201"); lib_test_assert(lib_memory_compare(x86_debug_product_test_memory + 0x200, "AAbAbA", 6) == 0);
    x86_debug_product_test_submit("m 201 205 200"); lib_test_assert(lib_memory_compare(x86_debug_product_test_memory + 0x200, "AbAbA", 5) == 0);
    x86_debug_product_test_submit("f 300 l4 'A'");
    lib_test_assert(lib_text_compare(x86_debug_product_test_submit("s 300 303 'AA'"),
        "0000:0300  \n0000:0301  \n0000:0302  ") == 0);
    lib_test_assert(lib_text_compare(x86_debug_product_test_submit("s 300 l1 'AA'"), "") == 0 && x86_debug_product_test_reads == 0);
    lib_test_assert(lib_text_compare(x86_debug_product_test_submit("xs 300 1 'AA'"), "") == 0 && x86_debug_product_test_reads == 0);
    x86_debug_product_test_submit("s 300 l2 'AA'"); lib_test_assert(x86_debug_product_test_reads == 2);
    x86_debug_product_test_submit("f 0  ffff 90"); lib_test_assert(x86_debug_product_test_writes == 65536);
    x86_debug_product_test_submit("s 0 ffff 41"); lib_test_assert(x86_debug_product_test_reads == 65536);
    x86_debug_product_test_submit("f ffff l1 41"); lib_test_assert(x86_debug_product_test_writes == 1 && x86_debug_product_test_memory[65535] == 0x41);
    x86_debug_product_test_submit("e ffff 'AB'"); lib_test_assert(x86_debug_product_test_memory[65535] == 'A' && x86_debug_product_test_memory[0] == 'B');
    x86_debug_product_test_submit("d ffff"); lib_test_assert(x86_debug_product_test_reads == 1 && x86_debug_product_test_debug->dump_offset == 0);
    x86_debug_product_test_submit("d ffff l1"); lib_test_assert(x86_debug_product_test_reads == 1);
    x86_debug_product_test_submit("d ffff:10 l1"); lib_test_assert(x86_debug_product_test_reads == 1); /* No artificial 1 MiB clamp. */
    lib_memory_set(x86_debug_product_test_memory, 0x90, sizeof(x86_debug_product_test_memory));
    x86_debug_product_test_submit("u 0 l20"); lib_test_assert(x86_debug_product_test_debug->unassemble_offset == 32);
    x86_debug_product_test_submit("u ffff l1"); lib_test_assert(x86_debug_product_test_debug->unassemble_offset == 0);
    x86_debug_product_test_memory[65535] = 0xb8; x86_debug_product_test_memory[0] = 0x34; x86_debug_product_test_memory[1] = 0x12;
    x86_debug_product_test_submit("u ffff l1"); /* Whole instruction crosses the segment offset. */
    lib_test_assert(lib_text_find_substring(x86_debug_product_test_result.text, "1234") && x86_debug_product_test_debug->unassemble_offset == 2);
    x86_debug_product_test_submit("u ffff:10 l1"); lib_test_assert(lib_text_find_substring(x86_debug_product_test_result.text, "<ERROR>") == LIB_NULL);
    x86_debug_product_test_submit("d 0"); lib_test_assert(x86_debug_product_test_reads == 128);
    x86_debug_product_test_submit("u 0"); lib_test_assert(x86_debug_product_test_debug->unassemble_offset >= 32);
    x86_debug_product_test_code_segment = 0x100u; x86_debug_product_test_data_segment = 0x200u;
    lib_test_assert(lib_text_compare_n(x86_debug_product_test_submit("u 0 0"), "0100:0000", 9) == 0);
    lib_test_assert(lib_text_compare_n(x86_debug_product_test_submit("u 0 l1"), "0100:0000", 9) == 0);
    lib_test_assert(lib_text_compare_n(x86_debug_product_test_submit("d 0 l1"), "0200:0000", 9) == 0);
    x86_debug_product_test_submit("e DS:10 41"); lib_test_assert(x86_debug_product_test_memory[0x2010] == 0x41);
    x86_debug_product_test_code_segment = x86_debug_product_test_data_segment = 0u;
    x86_debug_product_test_submit("f 0 l0 42"); lib_test_assert(x86_debug_product_test_writes == 65536);
    x86_debug_product_test_submit("m 0 l0 1000:0"); lib_test_assert(x86_debug_product_test_reads == 65536 && x86_debug_product_test_writes == 65536);
    lib_test_assert(x86_debug_product_test_memory[0x10000] == 0x42 && x86_debug_product_test_memory[0x1ffff] == 0x42);
    x86_debug_product_test_submit("c 0 l0 1000:0"); lib_test_assert(x86_debug_product_test_reads == 131072 && lib_text_compare(x86_debug_product_test_result.text, "") == 0);
    x86_debug_product_test_submit("f 0 l2 41"); x86_debug_product_test_submit("m 0 l2 ffff");
    lib_test_assert(x86_debug_product_test_memory[0xffff] == 0x41 && x86_debug_product_test_memory[0] == 0x41);
    lib_test_assert(lib_text_find_substring(x86_debug_product_test_submit("s ffff l1 41"), "0000:FFFF"));
    lib_test_assert(x86_debug_product_test_reads == 1);
    lib_test_assert(lib_text_compare(x86_debug_product_test_submit(""), "") == 0 && x86_debug_product_test_reads == 0 && x86_debug_product_test_writes == 0);
    x86_debug_destroy(x86_debug_product_test_debug);
    lib_test_assert(emulator_machine_destroy(machine) == LIB_STATUS_OK);
    x86_debug_product_test_machine_fake_dispose(&fake);
    return 0;
}
