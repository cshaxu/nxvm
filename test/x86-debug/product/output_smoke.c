#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "x86-debug/product/debug_interface.h"

static lib_bool x86_debug_product_test_fail_allocation;
static lib_u32 x86_debug_product_test_allocations;
static lib_u32 x86_debug_product_test_cancellations;
static volatile lib_status x86_debug_product_test_access_status = LIB_STATUS_INVALID_STATE;
static void *x86_debug_product_test_allocate(lib_size count, lib_size size)
{ ++x86_debug_product_test_allocations; return lib_allocate_zero(count, size); }
static void *x86_debug_product_test_grow(void *memory, lib_size bytes)
{ return x86_debug_product_test_fail_allocation ? LIB_NULL : lib_reallocate(memory, bytes); }
static void x86_debug_product_test_cancel(emulator_machine *machine) { if (machine != LIB_NULL) ++x86_debug_product_test_cancellations; }
static lib_status x86_debug_product_test_acquire(emulator_machine *machine, emulator_machine_debug_lease *out_lease)
{ (void)machine; (void)out_lease; return x86_debug_product_test_access_status; }
#define lib_reallocate x86_debug_product_test_grow
#define lib_allocate_zero x86_debug_product_test_allocate
#define emulator_machine_debug_cancel x86_debug_product_test_cancel
#define emulator_machine_debug_acquire x86_debug_product_test_acquire
#include "x86-debug/product/command.c"

static void x86_debug_product_test_check_failed_result(const x86_debug *command, const x86_debug_result *result)
{
    lib_test_assert(result->prompt_ready && result->keep_active &&
        result->lifecycle_request == X86_DEBUG_LIFECYCLE_NONE);
    lib_test_assert(lib_text_compare(result->prompt, "-") == 0 &&
        lib_text_compare(result->text, "Debug command failed.") == 0);
    lib_test_assert(command->continuation == COMMAND_CONTINUATION_NONE &&
        !command->pending_line_available && command->run_kind == COMMAND_RUN_NONE &&
        command->result == LIB_NULL);
}

#if defined(DEBUG_MAXNARG) || defined(DEBUG_MAXNASMARG)
#error "Retired Debug capacity names must not remain"
#endif

int main(void)
{
    x86_debug *command;
    x86_debug_result result;
    lib_test_assert(x86_debug_create(&command) == LIB_STATUS_OK);
    lib_test_assert(x86_debug_open(command, (emulator_machine *)command) == LIB_STATUS_OK);
    lib_test_assert(x86_debug_product_test_allocations == 1u); /* Only the debugger itself, not an argument table. */
    /* These original CLI operations do not access a machine at all. */
    x86_debug_product_test_fail_allocation = LIB_TRUE;
    lib_test_assert(x86_debug_submit_line(command, "?", &result) == LIB_STATUS_NO_MEMORY);
    x86_debug_product_test_check_failed_result(command, &result);
    lib_test_assert(x86_debug_product_test_cancellations == 1u);
    command->run_kind = COMMAND_RUN_TRACE_REAL;
    lib_test_assert(x86_debug_observe_machine(command, X86_DEBUG_MACHINE_PAUSED,
        LIB_STATUS_OK, &result) == LIB_STATUS_NO_MEMORY);
    x86_debug_product_test_check_failed_result(command, &result);
    lib_test_assert(x86_debug_product_test_cancellations == 2u);
    lib_test_assert(x86_debug_submit_line(command, LIB_NULL, &result) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(x86_debug_observe_machine(LIB_NULL, X86_DEBUG_MACHINE_PAUSED,
        LIB_STATUS_OK, &result) == LIB_STATUS_INVALID_ARGUMENT);
    x86_debug_product_test_check_failed_result(command, &result); /* Invalid input leaves the result untouched. */
    lib_test_assert(x86_debug_product_test_cancellations == 2u);
    x86_debug_product_test_fail_allocation = LIB_FALSE;
    lib_test_assert(x86_debug_submit_line(command, "?", &result) == LIB_STATUS_OK);
    lib_test_assert(lib_text_find_substring(result.text, "assemble") && lib_text_compare(result.prompt, "-") == 0);
    lib_test_assert(x86_debug_submit_line(command, "x?", &result) == LIB_STATUS_OK);
    lib_test_assert(lib_text_find_substring(result.text, "XA [address]"));
    lib_test_assert(x86_debug_submit_line(command, "v", &result) == LIB_STATUS_OK);
    lib_test_assert(lib_text_compare(result.text, "") == 0 && lib_text_compare(result.prompt, ":") == 0);
    lib_test_assert(x86_debug_submit_line(command, "Hello", &result) == LIB_STATUS_OK);
    lib_test_assert(lib_text_compare(result.text, "48 65 6C 6C 6F ") == 0);
    /* Fault after some output is already accepted must still return failure. */
    command_begin_output(command, &result);
    lib_test_assert(command_printf(command, "prefix") == 6);
    x86_debug_product_test_fail_allocation = LIB_TRUE;
    lib_test_assert(command_printf(command, "%10000s", "tail") == -1);
    lib_test_assert(command_end_output(command) == LIB_STATUS_NO_MEMORY);
    x86_debug_product_test_check_failed_result(command, &result);
    lib_test_assert(x86_debug_product_test_cancellations == 3u);
    x86_debug_product_test_fail_allocation = LIB_FALSE;
    lib_test_assert(x86_debug_submit_line(command, "", &result) == LIB_STATUS_OK);
    lib_test_assert(lib_text_compare(result.text, "") == 0 && lib_text_compare(result.prompt, "-") == 0);
    char line[X86_DEBUG_LINE_CAPACITY + 1u];
    for (lib_size i = 0; i < X86_DEBUG_LINE_CAPACITY; ++i)
        line[i] = i % 2u ? ' ' : '?';
    line[255] = '\0';
    lib_test_assert(x86_debug_submit_line(command, line, &result) == LIB_STATUS_OK);
    lib_test_assert(command->argument_count == 128u && command->arguments[128] == LIB_NULL);
    line[255] = ' ';
    line[256] = '\0';
    lib_test_assert(x86_debug_submit_line(command, line, &result) == LIB_STATUS_OK);
    lib_test_assert(!lib_text_compare(result.text, "Debug command is too long."));
    command->command_buffer[0] = 'x';
    command->command_buffer[1] = '0';
    for (lib_u32 i = 2u; i < sizeof(command->command_buffer) - 1u; ++i)
        command->command_buffer[i] = i % 2u ? 'a' : ' ';
    command->command_buffer[255] = '\0';
    parse(command);
    lib_test_assert(command->argument_count == 128u && command->arguments[128] == LIB_NULL);
    lib_test_assert(x86_debug_submit_line(command, "v", &result) == LIB_STATUS_OK);
    x86_debug_close(command);
    x86_debug_close(command);
    lib_test_assert(x86_debug_submit_line(command, "?", &result) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(x86_debug_open(command, (emulator_machine *)command) == LIB_STATUS_OK);
    lib_test_assert(x86_debug_product_test_allocations == 1u && command->argument_count == 0u);
    for (lib_u32 i = 0u; i < X86_DEBUG_ARGUMENT_CAPACITY; ++i) lib_test_assert(command->arguments[i] == LIB_NULL);
    lib_test_assert(x86_debug_submit_line(command, "?", &result) == LIB_STATUS_OK);
    lib_test_assert(lib_text_find_substring(result.text, "assemble") && lib_text_compare(result.prompt, "-") == 0);
    x86_debug_destroy(command);
    return 0;
}
