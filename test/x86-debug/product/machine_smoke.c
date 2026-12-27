#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/atomic_interface.h"
#include "lib/base/sync_interface.h"
#include "../../lib/storage/file_probe_interface.h"
#include "emulator/machine/machine_interface.h"
#include "x86-debug/product/debug_interface.h"

/* Only the driver behavior needed by Debug's paused-lease integration.
 * Emulator owns the sole executor; this fixture creates no thread or runner. */
typedef struct x86_debug_product_test_machine_fake {
    lib_base_sync_event *stopped, *wake, *running, *reset_completed;
    emulator_machine_executor_callback callback;
    void *callback_context;
    emulator_machine_debug_execute debug;
    void *debug_context;
    lib_atomic_i32 debug_calls;
} x86_debug_product_test_machine_fake;

static _Thread_local x86_debug_product_test_machine_fake *x86_debug_product_test_executor_fixture;

static lib_bool x86_debug_product_test_fixture_reset(void *opaque)
{
    x86_debug_product_test_machine_fake *fake = opaque;
    lib_base_sync_event_reset(fake->stopped);
    lib_base_sync_event_reset(fake->wake);
    return LIB_TRUE;
}

static lib_bool x86_debug_product_test_fixture_run(void *opaque)
{
    x86_debug_product_test_machine_fake *fake = opaque;
    lib_base_sync_event *events[] = { fake->stopped, fake->wake };
    x86_debug_product_test_executor_fixture = fake;
    if (fake->callback != LIB_NULL) fake->callback(fake->callback_context);
    for (;;) {
        lib_u32 index;
        if (lib_base_sync_wait_any(events, 2u, LIB_NULL, 5000u, &index) != LIB_BASE_SYNC_WAIT_SIGNALED)
            return LIB_FALSE;
        if (index == 0u) return LIB_TRUE;
        lib_base_sync_event_reset(fake->wake);
        if (fake->callback != LIB_NULL) fake->callback(fake->callback_context);
    }
}

static void x86_debug_product_test_fixture_stop(void *opaque)
{ lib_base_sync_event_signal(((x86_debug_product_test_machine_fake *)opaque)->stopped); }
static void x86_debug_product_test_fixture_wake(void *opaque)
{ lib_base_sync_event_signal(((x86_debug_product_test_machine_fake *)opaque)->wake); }
static void x86_debug_product_test_fixture_heartbeat(void *opaque, lib_bool enabled)
{ (void)opaque; (void)enabled; }
static void x86_debug_product_test_fixture_callback(void *opaque,
    emulator_machine_executor_callback callback, void *context)
{
    x86_debug_product_test_machine_fake *fake = opaque;
    fake->callback = callback;
    fake->callback_context = context;
}
static void x86_debug_product_test_fixture_input(void *opaque, const kvm_types_input_event *event)
{ (void)opaque; (void)event; }
static lib_status x86_debug_product_test_fixture_frame(void *opaque, kvm_types_window_frame_storage *frame,
    lib_bool *out_produced)
{
    (void)opaque;
    (void)frame;
    *out_produced = LIB_FALSE;
    return LIB_STATUS_OK;
}
static void x86_debug_product_test_invalidate(void *context) { (void)context; }

static lib_status x86_debug_product_test_capture(void *context, lib_u32 generation, kvm_types_frame_fill fill,
    void *source, const kvm_types_window_frame **out_published)
{
    (void)context;
    (void)generation;
    lib_bool produced;
    *out_published = LIB_NULL;
    return fill(source, LIB_NULL, &produced);
}

static lib_status x86_debug_product_test_fixture_debug(void *opaque, const void *request, lib_size size,
    void *out_response, lib_size capacity, lib_size *out_response_size)
{
    x86_debug_product_test_machine_fake *fake = opaque;
    lib_test_assert(x86_debug_product_test_executor_fixture == fake);
    lib_atomic_i32_fetch_add_explicit(&fake->debug_calls, 1, LIB_MEMORY_ORDER_SEQ_CST);
    return fake->debug(fake->debug_context, request, size, out_response, capacity,
        out_response_size);
}
static void x86_debug_product_test_machine_fake_note_state(void *opaque, emulator_machine_state state,
    lib_u32 generation)
{
    x86_debug_product_test_machine_fake *fake = opaque;
    (void)generation;
    if (state == EMULATOR_MACHINE_RUNNING) lib_base_sync_event_signal(fake->running);
    if (state == EMULATOR_MACHINE_RESET_COMPLETED)
        lib_base_sync_event_signal(fake->reset_completed);
}
static void x86_debug_product_test_machine_fake_initialize(x86_debug_product_test_machine_fake *fake,
    emulator_machine_driver *out_driver)
{
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &fake->stopped) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &fake->wake) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &fake->running) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &fake->reset_completed) == LIB_STATUS_OK);
    lib_atomic_i32_initialize(&fake->debug_calls, 0);
    *out_driver = (emulator_machine_driver) { .context = fake, .reset = x86_debug_product_test_fixture_reset,
        .run = x86_debug_product_test_fixture_run, .request_stop = x86_debug_product_test_fixture_stop,
        .request_wake = x86_debug_product_test_fixture_wake, .set_heartbeat = x86_debug_product_test_fixture_heartbeat,
        .set_executor_callback = x86_debug_product_test_fixture_callback, .deliver_input = x86_debug_product_test_fixture_input,
        .copy_frame = x86_debug_product_test_fixture_frame, .execute_debug = x86_debug_product_test_fixture_debug };
}
static void x86_debug_product_test_machine_fake_dispose(x86_debug_product_test_machine_fake *fake)
{
    lib_base_sync_event_destroy(fake->reset_completed);
    lib_base_sync_event_destroy(fake->running);
    lib_base_sync_event_destroy(fake->wake);
    lib_base_sync_event_destroy(fake->stopped);
}

typedef struct x86_debug_product_test_debug_fake {
    lib_bool register_fixture;
    lib_u32 registers[X86_DEBUG_REGISTER_COUNT];
    lib_u32 real_reads, linear_reads, register_reads;
    lib_bool memory_fixture;
    lib_u8 memory[0x10001];
} x86_debug_product_test_debug_fake;

static lib_status x86_debug_product_test_fake_execute_x86(void *opaque,
    const x86_debug_request *request,
    x86_debug_response *out_response)
{
    x86_debug_product_test_debug_fake *fake = (x86_debug_product_test_debug_fake *)opaque;
    if (request == LIB_NULL || out_response == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_response = (x86_debug_response) { .value = request->address };
    if (fake->memory_fixture && (request->operation == X86_DEBUG_READ_REAL ||
        request->operation == X86_DEBUG_WRITE_REAL ||
        request->operation == X86_DEBUG_DUMP_LINEAR ||
        request->operation == X86_DEBUG_READ_LINEAR ||
        request->operation == X86_DEBUG_WRITE_LINEAR)) {
        lib_u32 address = request->operation == X86_DEBUG_READ_REAL ||
            request->operation == X86_DEBUG_WRITE_REAL ?
            ((lib_u32)request->segment << 4) + request->offset : request->address;
        lib_test_assert(address + request->bytes <= sizeof(fake->memory));
        if (request->operation == X86_DEBUG_DUMP_LINEAR) ++fake->linear_reads;
        out_response->bytes = request->bytes;
        if (request->operation == X86_DEBUG_WRITE_REAL ||
            request->operation == X86_DEBUG_WRITE_LINEAR)
            lib_memory_copy(fake->memory + address, request->data, request->bytes);
        else lib_memory_copy(out_response->data, fake->memory + address, request->bytes);
        return LIB_STATUS_OK;
    }
    if (fake->register_fixture) {
        switch (request->operation) {
        case X86_DEBUG_READ_REGISTER:
            ++fake->register_reads;
            out_response->value = fake->registers[request->register_id];
            break;
        case X86_DEBUG_WRITE_REGISTER:
            fake->registers[request->register_id] = request->address;
            break;
        case X86_DEBUG_READ_REAL:
            ++fake->real_reads;
            lib_memory_set(out_response->data, 0x90, sizeof(out_response->data));
            break;
        case X86_DEBUG_READ_LINEAR:
            ++fake->linear_reads;
            lib_memory_set(out_response->data, 0x90, sizeof(out_response->data));
            break;
        case X86_DEBUG_GET_CODE_BASE:
            out_response->value = 0x10000000u;
            break;
        case X86_DEBUG_GET_CODE_DEFAULT_SIZE:
            out_response->value = 1u;
            break;
        case X86_DEBUG_GET_EXECUTION_RESULT:
            out_response->enabled = LIB_TRUE;
            out_response->value = 1u;
            break;
        default:
            break;
        }
    }
    return LIB_STATUS_OK;
}

static lib_status x86_debug_product_test_fake_execute_debug(void *opaque, const void *bytes, lib_size size,
    void *out_response, lib_size capacity, lib_size *out_response_size)
{
    x86_debug_request request;
    x86_debug_response result;
    lib_status status;
    lib_test_assert(size == sizeof(request) && capacity == sizeof(result));
    lib_memory_copy(&request, bytes, size);
    status = x86_debug_product_test_fake_execute_x86(opaque, &request, &result);
    if (status == LIB_STATUS_OK) {
        lib_memory_copy(out_response, &result, sizeof(result));
        *out_response_size = sizeof(result);
    }
    return status;
}

static lib_status x86_debug_product_test_execute_x86(emulator_machine *machine,
    const emulator_machine_debug_lease *lease, const x86_debug_request *request,
    x86_debug_response *out_response)
{
    lib_size size;
    lib_status status = emulator_machine_debug_execute_with_lease(machine, lease,
        request, sizeof(*request), out_response, sizeof(*out_response), &size);
    lib_test_assert(size == (status == LIB_STATUS_OK ? sizeof(*out_response) : 0u));
    return status;
}

static void x86_debug_product_test_extended_registers(x86_debug *debug, x86_debug_product_test_debug_fake *fake)
{
    x86_debug_result result;
    const char *names[] = { "eax", "ecx", "edx", "ebx", "esp", "ebp",
        "esi", "edi", "eip", "eflags", "es", "cs", "ss", "ds", "fs", "gs",
        "cr0", "cr1", "cr2", "cr3" };
    const char *commands[] = { "xr", "xreg", "x r", "x reg", "xt", "xg 12345678" };
    const char *expected =
        "EAX=12340000 EBX=12340003 ECX=12340001 EDX=12340002\n"
        "ESP=12340004 EBP=12340005 ESI=12340006 EDI=12340007\n"
        "EIP=12340008 EFL=00037FD7: VM RF NT IOPL=3 OF DF IF TF SF ZF AF PF CF \n";
    lib_u32 index;
    fake->register_fixture = LIB_TRUE;
    for (index = 0; index < 10u; ++index)
        fake->registers[index] = 0x12340000u + index;
    fake->registers[X86_DEBUG_EFLAGS] = 0x37fd7u;
    for (index = 0; index < sizeof(commands) / sizeof(commands[0]); ++index) {
        fake->real_reads = fake->linear_reads = 0u;
        lib_test_assert(x86_debug_submit_line(debug, commands[index], &result) == LIB_STATUS_OK);
        if (index >= 4u) {
            lib_test_assert(result.lifecycle_request == X86_DEBUG_LIFECYCLE_RESUME);
            lib_test_assert(x86_debug_observe_machine(debug, X86_DEBUG_MACHINE_PAUSED,
                LIB_STATUS_OK, &result) == LIB_STATUS_OK);
        }
        lib_test_assert(lib_text_find_substring(result.text, expected) != LIB_NULL);
        lib_test_assert(lib_text_find_substring(result.text, "L22340008 90") != LIB_NULL);
        lib_test_assert(fake->real_reads == 0u && fake->linear_reads == 1u);
    }
    fake->registers[X86_DEBUG_EFLAGS] = 2u;
    fake->register_reads = 0u;
    lib_test_assert(x86_debug_submit_line(debug, "xr", &result) == LIB_STATUS_OK);
    lib_test_assert(fake->register_reads == 10u);
    fake->register_reads = 0u;
    lib_test_assert(lib_text_find_substring(result.text,
        "EFL=00000002: vm rf nt IOPL=0 of df if tf sf zf af pf cf \n") != LIB_NULL);
    fake->real_reads = fake->linear_reads = 0u;
    lib_test_assert(x86_debug_submit_line(debug, "r", &result) == LIB_STATUS_OK);
    lib_test_assert(fake->register_reads == 14u);
    lib_test_assert(lib_text_compare_n(result.text, "AX=0000  BX=0003", 15u) == 0);
    lib_test_assert(lib_text_find_substring(result.text, "EAX=") == LIB_NULL && fake->linear_reads == 0u &&
        fake->real_reads == 1u);
    lib_test_assert(lib_text_find_substring(result.text, "0000:0008 90") != LIB_NULL);
    for (index = 0; index < sizeof(names) / sizeof(names[0]); ++index) {
        char line[32];
        char value[16];
        lib_bool segment = index >= X86_DEBUG_ES && index <= X86_DEBUG_GS;
        if (segment && index <= X86_DEBUG_DS) {
            fake->registers[index] = 0xabcd0000u;
            lib_c_snprintf(line, sizeof(line), "r %s", names[index]);
            lib_test_assert(x86_debug_submit_line(debug, line, &result) == LIB_STATUS_OK);
            lib_test_assert(x86_debug_submit_line(debug, "1234", &result) == LIB_STATUS_OK);
            lib_test_assert(fake->registers[index] == 0x1234u);
        }
        lib_c_snprintf(line, sizeof(line), "xr %s", names[index]);
        lib_test_assert(x86_debug_submit_line(debug, line, &result) == LIB_STATUS_OK);
        if (!segment) {
            lib_c_snprintf(value, sizeof(value), "%08X", fake->registers[index]);
            lib_test_assert(lib_text_find_substring(result.text, value) != LIB_NULL);
        }
        lib_test_assert(x86_debug_submit_line(debug, segment ? "5678" : "89abcdef", &result) == LIB_STATUS_OK);
        lib_test_assert(fake->registers[index] == (segment ? 0x5678u : 0x89abcdefu));
        if (segment) fake->registers[index] = 0u;
    }
    lib_test_assert(x86_debug_submit_line(debug, "xsreg", &result) == LIB_STATUS_OK);
    lib_test_assert(lib_text_find_substring(result.text, "Data, e, rw, big") != LIB_NULL);
    fake->register_fixture = LIB_FALSE;
}
static void x86_debug_product_test_transcript(x86_debug *debug, const char *line,
    const char *text, const char *prompt)
{
    x86_debug_result result;
    lib_size length = lib_text_length(text);

    while (length != 0u && (text[length - 1u] == '\r' || text[length - 1u] == '\n'))
        --length;
    lib_test_assert(x86_debug_submit_line(debug, line, &result) == LIB_STATUS_OK);
    lib_test_assert(lib_text_compare_n(result.text, text, length) == 0 &&
        result.text[length] == '\0');
    lib_test_assert(result.prompt_ready && lib_text_compare(result.prompt, prompt) == 0);
    lib_test_assert(result.lifecycle_request == X86_DEBUG_LIFECYCLE_NONE);
}

static void x86_debug_product_test_original_cli(x86_debug *debug, x86_debug_product_test_debug_fake *fake)
{
    x86_debug_result result;
    const char *names[] = { "ax", "cx", "dx", "bx", "sp", "bp", "si", "di", "ip" };
    fake->register_fixture = fake->memory_fixture = LIB_TRUE;
    lib_memory_set(fake->registers, 0, sizeof(fake->registers));
    lib_memory_set(fake->memory, 0, sizeof(fake->memory));
    x86_debug_product_test_transcript(debug, "h 1 2", "0003  FFFF\n", "-");
    x86_debug_product_test_transcript(debug, "", "", "-");
    x86_debug_product_test_transcript(debug, " \t ", "", "-");
    /* Names survive the real command parser and Storage read/write boundary. */
    x86_debug_product_test_transcript(debug, "n \"debug space-\xe6\xb5\x8b-\xf0\x9f\x8e\xb5.bin\"", "", "-");
    const char *bad_names[] = { "n \"\"", "n \"unterminated", "n \"file\"tail" };
    for (lib_size i = 0; i < sizeof(bad_names) / sizeof(bad_names[0]); ++i) {
        lib_test_assert(x86_debug_submit_line(debug, bad_names[i], &result) == LIB_STATUS_OK);
        lib_test_assert(lib_text_find_substring(result.text, "Error") != LIB_NULL);
    }
    fake->registers[X86_DEBUG_ECX] = 3u;
    lib_memory_copy(fake->memory + 0x500u, "ABC", 3u);
    x86_debug_product_test_transcript(debug, "w 0:500", "Writing 00000003 bytes\n", "-");
    lib_c_file *file = lib_storage_test_open_binary("debug space-\xe6\xb5\x8b-\xf0\x9f\x8e\xb5.bin");
    lib_u8 bytes[3];
    lib_test_assert(file != LIB_NULL && lib_c_fread(bytes, 1u, 3u, file) == 3u);
    lib_test_assert(lib_memory_compare(bytes, "ABC", 3u) == 0 && lib_c_fclose(file) == 0);
    x86_debug_product_test_transcript(debug, "w ffff:ffff", "File exceeds real address range.\n", "-");
    x86_debug_product_test_transcript(debug, "l ffff:ffff", "File exceeds real address range.\n", "-");
    x86_debug_product_test_transcript(debug, "l 0:510", "", "-");
    lib_test_assert(lib_memory_compare(fake->memory + 0x510u, "ABC", 3u) == 0);
    x86_debug_product_test_transcript(debug, "l 0:fffe", "", "-");
    lib_test_assert(lib_memory_compare(fake->memory + 0xfffe, "ABC", 3u) == 0 && !fake->memory[0]);
    fake->memory[0x10000] = 'Z';
    x86_debug_product_test_transcript(debug, "w 0:fffe", "Writing 00000003 bytes\n", "-");
    x86_debug_product_test_transcript(debug, "l 0:510", "", "-");
    lib_test_assert(lib_memory_compare(fake->memory + 0x510u, "ABZ", 3u) == 0);
    lib_test_assert(lib_storage_test_remove_file("debug space-\xe6\xb5\x8b-\xf0\x9f\x8e\xb5.bin"));
    fake->registers[X86_DEBUG_EBX] = 1u;
    x86_debug_product_test_transcript(debug, "l", "File not found\n", "-");
    lib_test_assert(fake->registers[X86_DEBUG_EBX] == 1u && fake->registers[X86_DEBUG_ECX] == 3u);
    lib_memory_set(fake->registers, 0, sizeof(fake->registers));
    lib_memory_set(fake->memory, 0, sizeof(fake->memory));
    /* All original low-word assignments must retain their 32-bit aliases. */
    for (lib_u32 i = 0; i < 9u; ++i) {
        char line[16], expected[32];
        fake->registers[i] = 0x89abcdefu;
        lib_c_snprintf(line, sizeof(line), "r%s", names[i]);
        lib_c_snprintf(expected, sizeof(expected), "%c%c CDEF\n", names[i][0] - 32, names[i][1] - 32);
        x86_debug_product_test_transcript(debug, line, expected, ":");
        x86_debug_product_test_transcript(debug, "1234", "", "-");
        lib_test_assert(fake->registers[i] == 0x89ab1234u);
        lib_c_snprintf(expected, sizeof(expected), "%c%c 1234\n", names[i][0] - 32, names[i][1] - 32);
        x86_debug_product_test_transcript(debug, line, expected, ":");
        x86_debug_product_test_transcript(debug, "", "", "-");
        lib_test_assert(fake->registers[i] == 0x89ab1234u);
    }
    x86_debug_product_test_transcript(debug, "xr eax", "EAX 89AB1234\n", ":");
    x86_debug_product_test_transcript(debug, "12345678", "", "-");
    lib_test_assert(fake->registers[X86_DEBUG_EAX] == 0x12345678u);
    x86_debug_product_test_transcript(debug, "rf", "", "NV UP DI PL NZ NA PO NC  -");
    x86_debug_product_test_transcript(debug, "cy", "", "-");
    lib_test_assert((fake->registers[X86_DEBUG_EFLAGS] & 1u) != 0u);
    x86_debug_product_test_transcript(debug, "e0:500", "", "0000:0500  00.");
    x86_debug_product_test_transcript(debug, "ab", "", "-");
    lib_test_assert(fake->memory[0x500] == 0xab);
    x86_debug_product_test_transcript(debug, "xe 500", "", "L00000500  AB.");
    x86_debug_product_test_transcript(debug, "cd", "", "-");
    lib_test_assert(fake->memory[0x500] == 0xcd);
    x86_debug_product_test_transcript(debug, "xe 500", "", "L00000500  CD.");
    x86_debug_product_test_transcript(debug, "", "", "-");
    lib_test_assert(fake->memory[0x500] == 0xcd);
    x86_debug_product_test_transcript(debug, "v", "", ":");
    x86_debug_product_test_transcript(debug, "Ab", "41 62 \n", "-");
    x86_debug_product_test_transcript(debug, "a0:510", "", "0000:0510 ");
    x86_debug_product_test_transcript(debug, "nop", "", "0000:0511 ");
    x86_debug_product_test_transcript(debug, "; comment", "", "0000:0511 ");
    x86_debug_product_test_transcript(debug, "clc", "", "0000:0512 ");
    x86_debug_product_test_transcript(debug, "", "", "-");
    lib_test_assert(fake->memory[0x510] == 0x90 && fake->memory[0x511] == 0xf8);
    x86_debug_product_test_transcript(debug, "xa 520", "", "L00000520 ");
    x86_debug_product_test_transcript(debug, "nop", "", "L00000521 ");
    lib_test_assert(x86_debug_submit_line(debug, "not_an_instruction", &result) == LIB_STATUS_OK);
    lib_test_assert(lib_text_find_substring(result.text, "^ Error") && lib_text_compare(result.prompt, "L00000521 ") == 0);
    x86_debug_product_test_transcript(debug, "clc", "", "L00000522 ");
    x86_debug_product_test_transcript(debug, "", "", "-");
    x86_debug_product_test_transcript(debug, "xa", "", "L00000522 ");
    x86_debug_product_test_transcript(debug, "", "", "-");
    lib_test_assert(fake->memory[0x520] == 0x90 && fake->memory[0x521] == 0xf8);
    lib_memory_set(fake->memory + 0x540, 0x66, 14u);
    fake->memory[0x54e] = 0x90;
    lib_test_assert(x86_debug_submit_line(debug, "xu 540 1", &result) == LIB_STATUS_OK);
    lib_test_assert(lib_text_find_substring(result.text, "<ERROR>") == LIB_NULL);
    lib_test_assert(x86_debug_submit_line(debug, "xu", &result) == LIB_STATUS_OK);
    lib_test_assert(lib_text_compare_n(result.text, "L0000054F", 9) == 0);
    lib_test_assert(x86_debug_submit_line(debug, "u 0:540 54e", &result) == LIB_STATUS_OK);
    lib_test_assert(lib_text_find_substring(result.text, "<ERROR>") == LIB_NULL);
    x86_debug_product_test_transcript(debug, "r zz", "br Error\n", "-");
    x86_debug_product_test_transcript(debug, "t 0", "", "-");
    x86_debug_product_test_transcript(debug, "xt 0", "", "-");
    x86_debug_product_test_transcript(debug, "xg 500 0", "", "-");
    /* Original dump formatting, all 256 rows, including its backspace dash.
     * This exceeds both old copied buffers; no prefix/tail may disappear. */
    lib_memory_set(fake->memory, 'A', sizeof(fake->memory));
    fake->linear_reads = 0u;
    lib_test_assert(x86_debug_submit_line(debug, "xd 0 1000", &result) == LIB_STATUS_OK);
    lib_test_assert(fake->linear_reads == 256u);
    const char *cursor = result.text;
    for (lib_u32 address = 0; address < 0x1000; address += 16) {
        char row[128];
        lib_size row_length;
        lib_c_snprintf(row, sizeof(row), "L%08X  41 41 41 41 41 41 41 41 \b-41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA\n", address);
        row_length = lib_text_length(row);
        if (address + 16u == 0x1000u) --row_length;
        lib_test_assert(lib_text_compare_n(cursor, row, row_length) == 0);
        cursor += row_length;
    }
    lib_test_assert(*cursor == '\0' && lib_text_length(result.text) > 16384u);
    lib_test_assert(x86_debug_submit_line(debug, "xd", &result) == LIB_STATUS_OK);
    lib_test_assert(lib_text_compare_n(result.text, "L00001000", 9) == 0);
    fake->memory_fixture = LIB_FALSE;
    lib_test_assert(x86_debug_submit_line(debug, "g", &result) == LIB_STATUS_OK);
    lib_test_assert(result.lifecycle_request == X86_DEBUG_LIFECYCLE_RESUME);
    lib_test_assert(x86_debug_observe_machine(debug, X86_DEBUG_MACHINE_PAUSED,
        LIB_STATUS_OK, &result) == LIB_STATUS_OK);
    lib_test_assert(lib_text_find_substring(result.text, "AX=") && !lib_text_find_substring(result.text, "EAX="));
    for (lib_u32 linear = 0; linear < 2u; ++linear) {
        lib_test_assert(x86_debug_submit_line(debug, linear ? "xt 2" : "t 2", &result) == LIB_STATUS_OK);
        lib_test_assert(x86_debug_observe_machine(debug, X86_DEBUG_MACHINE_RUNNING,
            LIB_STATUS_OK, &result) == LIB_STATUS_OK && !result.lifecycle_request);
        for (lib_u32 step = 0; step < 2u; ++step) {
            lib_test_assert(x86_debug_observe_machine(debug, X86_DEBUG_MACHINE_PAUSED,
                LIB_STATUS_OK, &result) == LIB_STATUS_OK);
            lib_size length = lib_text_length(result.text);
            lib_test_assert(length != 0u && result.text[length - 1u] != '\r' &&
                result.text[length - 1u] != '\n');
            lib_test_assert(result.lifecycle_request == (step == 0u ?
                X86_DEBUG_LIFECYCLE_RESUME : X86_DEBUG_LIFECYCLE_NONE));
        }
    }
    lib_test_assert(x86_debug_submit_line(debug, "t 2", &result) == LIB_STATUS_OK);
    lib_test_assert(x86_debug_observe_machine(debug, X86_DEBUG_MACHINE_STOPPED,
        LIB_STATUS_OK, &result) == LIB_STATUS_OK && !result.lifecycle_request);
    lib_test_assert(x86_debug_observe_machine(debug, X86_DEBUG_MACHINE_PAUSED,
        LIB_STATUS_OK, &result) == LIB_STATUS_OK && !result.lifecycle_request);
    fake->register_fixture = fake->memory_fixture = LIB_FALSE;
}

int main(void)
{
    x86_debug_product_test_machine_fake fake = { 0 };
    x86_debug_product_test_debug_fake protocol = { 0 };
    emulator_machine_driver driver = { 0 };
    emulator_machine *machine = LIB_NULL;
    emulator_machine_debug_lease lease = { 0 };
    x86_debug_response debug_result = { 0 };
    x86_debug *debug = LIB_NULL;
    x86_debug_result debug_command_result = { 0 };

    x86_debug_product_test_machine_fake_initialize(&fake, &driver);
    fake.debug = x86_debug_product_test_fake_execute_debug;
    fake.debug_context = &protocol;
    lib_test_assert(emulator_machine_create(&driver, (kvm_types_frame_output){ .capture = x86_debug_product_test_capture, .invalidate = x86_debug_product_test_invalidate },
        &machine) == LIB_STATUS_OK);
    emulator_machine_set_state_sink(machine, x86_debug_product_test_machine_fake_note_state, &fake);
    lib_test_assert(x86_debug_create(&debug) == LIB_STATUS_OK);
    lib_test_assert(x86_debug_open(debug, machine) == LIB_STATUS_OK);
    lib_test_assert(lib_atomic_i32_load_explicit(&fake.debug_calls, LIB_MEMORY_ORDER_SEQ_CST) == 0);
    lib_test_assert(x86_debug_submit_line(debug, "?", &debug_command_result) == LIB_STATUS_OK);
    lib_test_assert(debug_command_result.keep_active && lib_atomic_i32_load_explicit(&fake.debug_calls, LIB_MEMORY_ORDER_SEQ_CST) == 0);
    lib_test_assert(x86_debug_submit_line(debug, "h 1 2", &debug_command_result) == LIB_STATUS_OK);
    lib_test_assert(lib_text_find_substring(debug_command_result.text, "0003") != LIB_NULL && lib_atomic_i32_load_explicit(&fake.debug_calls, LIB_MEMORY_ORDER_SEQ_CST) == 0);
    lib_test_assert(x86_debug_submit_line(debug, "r", &debug_command_result) == LIB_STATUS_OK);
    lib_test_assert(lib_text_find_substring(debug_command_result.text, "must be paused") != LIB_NULL && lib_atomic_i32_load_explicit(&fake.debug_calls, LIB_MEMORY_ORDER_SEQ_CST) == 0);
    lib_test_assert(emulator_machine_start(machine));
    lib_test_assert(lib_base_sync_event_wait(fake.running, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(x86_debug_submit_line(debug, "d", &debug_command_result) == LIB_STATUS_OK);
    lib_test_assert(lib_text_find_substring(debug_command_result.text, "must be paused") != LIB_NULL);
    const char *running[] = { "g", "xg", "t", "xt" };
    for (lib_size i = 0; i < sizeof(running) / sizeof(running[0]); ++i) {
        lib_test_assert(x86_debug_submit_line(debug, running[i], &debug_command_result) == LIB_STATUS_OK);
        lib_test_assert(lib_text_find_substring(debug_command_result.text, "must be paused") &&
            debug_command_result.lifecycle_request == X86_DEBUG_LIFECYCLE_NONE);
    }
    lib_test_assert(x86_debug_submit_line(debug, "q", &debug_command_result) == LIB_STATUS_OK);
    lib_test_assert(!debug_command_result.keep_active);
    lib_test_assert(emulator_machine_state_get(machine) == EMULATOR_MACHINE_RUNNING);
    lib_test_assert(x86_debug_open(debug, machine) == LIB_STATUS_OK);
    lib_test_assert(lib_atomic_i32_load_explicit(&fake.debug_calls, LIB_MEMORY_ORDER_SEQ_CST) == 0);
    lib_test_assert(emulator_machine_reset(machine));
    lib_test_assert(lib_base_sync_event_wait(fake.reset_completed, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(emulator_machine_state_get(machine) == EMULATOR_MACHINE_PAUSED);
    lib_test_assert(emulator_machine_debug_acquire(machine, &lease) == LIB_STATUS_OK);
    lib_test_assert(x86_debug_product_test_execute_x86(machine, &lease,
        &(x86_debug_request) {
            .operation = X86_DEBUG_READ_REGISTER,
            .address = 0x1234u }, &debug_result) == LIB_STATUS_OK);
    lib_test_assert(debug_result.value == 0x1234u &&
        lib_atomic_i32_load_explicit(&fake.debug_calls, LIB_MEMORY_ORDER_SEQ_CST) == 1);
    lib_test_assert(x86_debug_open(debug, machine) == LIB_STATUS_OK);
    lib_test_assert(lib_atomic_i32_load_explicit(&fake.debug_calls, LIB_MEMORY_ORDER_SEQ_CST) == 1);
    lib_test_assert(x86_debug_submit_line(debug, "?", &debug_command_result) ==
        LIB_STATUS_OK);
    lib_test_assert(lib_text_find_substring(debug_command_result.text, "assemble") != LIB_NULL);
    x86_debug_product_test_extended_registers(debug, &protocol);
    x86_debug_product_test_original_cli(debug, &protocol);
    x86_debug_close(debug);
    x86_debug_destroy(debug);
    /* Immediate paused destruction must not need a caller-side STOP barrier. */
    lib_test_assert(emulator_machine_destroy(machine) == LIB_STATUS_OK);
    x86_debug_product_test_machine_fake_dispose(&fake);
    return 0;
}
