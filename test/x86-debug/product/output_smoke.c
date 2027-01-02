#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "x86-debug/product/debug_interface.h"

#include "driver.h"
#include "../../lib/types/allocation_interface.h"

static lib_u32 x86_debug_product_test_cancellations;
static void x86_debug_product_test_wake(void *context)
{
    ++x86_debug_product_test_cancellations;
    x86_debug_product_test_fixture_wake(context);
}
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
    x86_debug_product_test_machine_fake fake = { 0 };
    emulator_machine_driver driver;
    emulator_machine *machine;
    x86_debug_product_test_machine_fake_initialize(&fake, &driver);
    driver.request_wake = x86_debug_product_test_wake;
    lib_test_assert(emulator_machine_create(&driver, (kvm_types_frame_output){ .capture = x86_debug_product_test_capture, .invalidate = x86_debug_product_test_invalidate },
        &machine) == LIB_STATUS_OK);
    x86_debug *command;
    x86_debug_result result;
    lib_test_assert(x86_debug_create(&command) == LIB_STATUS_OK);
    lib_test_assert(x86_debug_open(command, machine) == LIB_STATUS_OK);
    lib_test_assert(lib_types_test_memory.allocations == 1u); /* Only the debugger itself, not an argument table. */
    /* These original CLI operations do not access a machine at all. */
    lib_types_test_memory.fail = LIB_TRUE;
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
    lib_types_test_memory.fail = LIB_FALSE;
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
    lib_types_test_memory.fail = LIB_TRUE;
    lib_test_assert(command_printf(command, "%10000s", "tail") == -1);
    lib_test_assert(command_end_output(command) == LIB_STATUS_NO_MEMORY);
    x86_debug_product_test_check_failed_result(command, &result);
    lib_test_assert(x86_debug_product_test_cancellations == 3u);
    lib_types_test_memory.fail = LIB_FALSE;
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
    lib_test_assert(x86_debug_open(command, machine) == LIB_STATUS_OK);
    lib_test_assert(lib_types_test_memory.allocations == 1u && command->argument_count == 0u);
    for (lib_u32 i = 0u; i < X86_DEBUG_ARGUMENT_CAPACITY; ++i) lib_test_assert(command->arguments[i] == LIB_NULL);
    lib_test_assert(x86_debug_submit_line(command, "?", &result) == LIB_STATUS_OK);
    lib_test_assert(lib_text_find_substring(result.text, "assemble") && lib_text_compare(result.prompt, "-") == 0);
    x86_debug_destroy(command);
    lib_test_assert(emulator_machine_destroy(machine) == LIB_STATUS_OK);
    x86_debug_product_test_machine_fake_dispose(&fake);
    return 0;
}
