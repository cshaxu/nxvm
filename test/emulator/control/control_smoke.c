#include "emulator/control/control_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/text_interface.h"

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
static lib_status write_text(lib_console *console, const char *text, lib_size count)
{
    lib_test_assert(console && lib_text_compare(text, "hello") == 0 && count == 5u);
    return fail ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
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
    lib_test_assert(expected == owner.monitor && broker == owner.broker);
    return fail ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}
lib_status console_broker_cancel_cooked_line(console_broker *broker, lib_console *expected,
    lib_bool *completed)
{
    *completed = LIB_TRUE;
    return console_broker_request_cooked_line(broker, expected);
}

int main(void)
{
    fail = LIB_TRUE;
    lib_test_assert(emulator_control_initialize(&owner, receive, &owner) == LIB_STATUS_IO_ERROR);
    lib_test_assert(!bound && !released);
    fail = LIB_FALSE;
    lib_test_assert(emulator_control_initialize(&owner, receive, &owner) == LIB_STATUS_OK);
    lib_test_assert(bound == receive && receiver == &owner);
    owner.broker = (console_broker *)&owner;
    for (lib_u32 i = 0; i < 2; ++i) {
        lib_bool completed = LIB_FALSE;
        fail = i != 0;
        lib_status status = fail ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
        lib_test_assert(emulator_control_write(&owner, "hello") == status);
        lib_test_assert(emulator_control_request_line(&owner) == status);
        lib_test_assert(emulator_control_cancel_line(&owner, &completed) == status && completed);
    }
    emulator_control_dispose(&owner);
    lib_test_assert(!bound && !receiver && released == 1u);
    return 0;
}
