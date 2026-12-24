#include "emulator/control/control_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/memory_interface.h"

static lib_bool fail;
static lib_u32 released;
static lib_console_event_sink bound;
static void *receiver;
static lib_status create(lib_console **out)
{
    return fail ? LIB_STATUS_IO_ERROR : lib_console_create(out);
}
static void release(lib_console *console)
{
    ++released;
    lib_console_release(console);
}
static void set_sink(lib_console *console, lib_console_event_sink sink, void *context)
{
    lib_console_set_event_sink(console, sink, context);
    bound = sink;
    receiver = context;
}
static char output[1100];
static lib_size used;
static lib_status write_text(lib_console *console, const char *text, lib_size count)
{
    lib_test_assert(console && count && used + count < sizeof(output));
    lib_test_assert(((lib_u8)*text & 0xc0u) != 0x80u);
    if (fail) return LIB_STATUS_IO_ERROR;
    lib_memory_copy(output + used, text, count);
    used += count;
    output[used] = '\0';
    return LIB_STATUS_OK;
}
#define lib_console_create create
#define lib_console_release release
#define lib_console_set_event_sink set_sink
#define lib_console_write_text write_text
#include "emulator/control/control.c"
#undef lib_console_create
#undef lib_console_release
#undef lib_console_set_event_sink
#undef lib_console_write_text

static emulator_control owner;
static void receive(void *context, const lib_console_event *event)
{ (void)context; (void)event; }
lib_status console_broker_request_cooked_line(console_broker *broker, lib_console *expected)
{
    lib_test_assert(expected == emulator_control_console(&owner) && broker == (console_broker *)&owner);
    return fail ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}
lib_status console_broker_cancel_cooked_line(console_broker *broker, lib_console *expected,
    lib_bool *completed)
{
    *completed = LIB_TRUE;
    return console_broker_request_cooked_line(broker, expected);
}

static void check_output(void)
{
    char text[1100];
    for (lib_size offset = 1017u; offset <= 1024u; ++offset) {
        lib_memory_set(text, 'x', offset);
        lib_text_copy(text + offset, "\xf0\x9f\x8e\xb5\n");
        used = 0u;
        lib_test_assert(emulator_control_write(&owner, text) == LIB_STATUS_OK);
        lib_test_assert(used == offset + 6u);
        lib_test_assert(lib_memory_compare(output, text, offset + 4u) == 0);
        lib_test_assert(lib_text_compare(output + offset + 4u, "\r\n") == 0);
    }
    lib_memory_set(text, 'a', 1020u);
    lib_text_copy(text + 1020u, "\r\n");
    used = 0u;
    lib_test_assert(emulator_control_write(&owner, text) == LIB_STATUS_OK);
    lib_test_assert(lib_text_compare(output, text) == 0);
    lib_memory_set(text, 0x80, sizeof(text) - 1u);
    text[sizeof(text) - 1u] = '\0';
    used = 0u;
    lib_test_assert(emulator_control_write(&owner, text) == LIB_STATUS_INVALID_ARGUMENT && !used);
}

int main(void)
{
    fail = LIB_TRUE;
    lib_test_assert(emulator_control_initialize(&owner, receive, &owner) == LIB_STATUS_IO_ERROR);
    lib_test_assert(!bound && !released);
    fail = LIB_FALSE;
    lib_test_assert(emulator_control_initialize(&owner, receive, &owner) == LIB_STATUS_OK);
    lib_test_assert(bound == receive && receiver == &owner);
    check_output();
    console_broker *broker = (console_broker *)&owner;
    for (lib_u32 i = 0; i < 2; ++i) {
        lib_bool completed = LIB_FALSE;
        fail = i != 0;
        lib_status status = fail ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
        lib_test_assert(emulator_control_write(&owner, "hello") == status);
        lib_test_assert(used == 5u && lib_text_compare(output, "hello") == 0);
        lib_test_assert(emulator_control_request_line(&owner, broker) == status);
        lib_test_assert(emulator_control_cancel_line(&owner, broker, &completed) == status && completed);
    }
    emulator_control_dispose(&owner);
    lib_test_assert(!bound && !receiver && released == 1u);
    return 0;
}
