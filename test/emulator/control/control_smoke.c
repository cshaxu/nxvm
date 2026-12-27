#include "emulator/control/control_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/memory_interface.h"

static lib_bool emulator_control_test_fail;
static lib_u32 emulator_control_test_released;
static lib_console_event_sink emulator_control_test_bound;
static void *emulator_control_test_receiver;
static lib_status emulator_control_test_create(lib_console **out_console)
{
    return emulator_control_test_fail ? LIB_STATUS_IO_ERROR : lib_console_create(out_console);
}
static void emulator_control_test_release(lib_console *console)
{
    ++emulator_control_test_released;
    lib_console_release(console);
}
static void emulator_control_test_set_sink(lib_console *console, lib_console_event_sink sink, void *context)
{
    lib_console_set_event_sink(console, sink, context);
    emulator_control_test_bound = sink;
    emulator_control_test_receiver = context;
}
static char emulator_control_test_output[1100];
static lib_size emulator_control_test_used;
static lib_status emulator_control_test_write_text(lib_console *console, const char *text, lib_size count)
{
    lib_test_assert(console && count && emulator_control_test_used + count < sizeof(emulator_control_test_output));
    lib_test_assert(((lib_u8)*text & 0xc0u) != 0x80u);
    if (emulator_control_test_fail) return LIB_STATUS_IO_ERROR;
    lib_memory_copy(emulator_control_test_output + emulator_control_test_used, text, count);
    emulator_control_test_used += count;
    emulator_control_test_output[emulator_control_test_used] = '\0';
    return LIB_STATUS_OK;
}
#define lib_console_create emulator_control_test_create
#define lib_console_release emulator_control_test_release
#define lib_console_set_event_sink emulator_control_test_set_sink
#define lib_console_write_text emulator_control_test_write_text
#include "emulator/control/control.c"
#undef lib_console_create
#undef lib_console_release
#undef lib_console_set_event_sink
#undef lib_console_write_text

static emulator_control emulator_control_test_owner;
static void emulator_control_test_receive(void *context, const lib_console_event *event)
{ (void)context; (void)event; }
lib_status lib_console_broker_request_cooked_line(lib_console_broker *broker, lib_console *expected)
{
    lib_test_assert(expected == emulator_control_console(&emulator_control_test_owner) && broker == (lib_console_broker *)&emulator_control_test_owner);
    return emulator_control_test_fail ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}
lib_status lib_console_broker_cancel_cooked_line(lib_console_broker *broker, lib_console *expected,
    lib_bool *out_completed)
{
    *out_completed = LIB_TRUE;
    return lib_console_broker_request_cooked_line(broker, expected);
}

static void emulator_control_test_check_output(void)
{
    char text[1100];
    for (lib_size offset = 1017u; offset <= 1024u; ++offset) {
        lib_memory_set(text, 'x', offset);
        lib_text_copy(text + offset, "\xf0\x9f\x8e\xb5\n");
        emulator_control_test_used = 0u;
        lib_test_assert(emulator_control_write(&emulator_control_test_owner, text) == LIB_STATUS_OK);
        lib_test_assert(emulator_control_test_used == offset + 6u);
        lib_test_assert(lib_memory_compare(emulator_control_test_output, text, offset + 4u) == 0);
        lib_test_assert(lib_text_compare(emulator_control_test_output + offset + 4u, "\r\n") == 0);
    }
    lib_memory_set(text, 'a', 1020u);
    lib_text_copy(text + 1020u, "\r\n");
    emulator_control_test_used = 0u;
    lib_test_assert(emulator_control_write(&emulator_control_test_owner, text) == LIB_STATUS_OK);
    lib_test_assert(lib_text_compare(emulator_control_test_output, text) == 0);
    lib_memory_set(text, 0x80, sizeof(text) - 1u);
    text[sizeof(text) - 1u] = '\0';
    emulator_control_test_used = 0u;
    lib_test_assert(emulator_control_write(&emulator_control_test_owner, text) == LIB_STATUS_INVALID_ARGUMENT && !emulator_control_test_used);
}

int main(void)
{
    emulator_control_test_fail = LIB_TRUE;
    lib_test_assert(emulator_control_initialize(&emulator_control_test_owner, emulator_control_test_receive, &emulator_control_test_owner) == LIB_STATUS_IO_ERROR);
    lib_test_assert(!emulator_control_test_bound && !emulator_control_test_released);
    emulator_control_test_fail = LIB_FALSE;
    lib_test_assert(emulator_control_initialize(&emulator_control_test_owner, emulator_control_test_receive, &emulator_control_test_owner) == LIB_STATUS_OK);
    lib_test_assert(emulator_control_test_bound == emulator_control_test_receive && emulator_control_test_receiver == &emulator_control_test_owner);
    emulator_control_test_check_output();
    lib_console_broker *broker = (lib_console_broker *)&emulator_control_test_owner;
    for (lib_u32 i = 0; i < 2; ++i) {
        lib_bool completed = LIB_FALSE;
        emulator_control_test_fail = i != 0;
        lib_status status = emulator_control_test_fail ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
        lib_test_assert(emulator_control_write(&emulator_control_test_owner, "hello") == status);
        lib_test_assert(emulator_control_test_used == 5u && lib_text_compare(emulator_control_test_output, "hello") == 0);
        lib_test_assert(emulator_control_request_line(&emulator_control_test_owner, broker) == status);
        lib_test_assert(emulator_control_cancel_line(&emulator_control_test_owner, broker, &completed) == status && completed);
    }
    emulator_control_dispose(&emulator_control_test_owner);
    lib_test_assert(!emulator_control_test_bound && !emulator_control_test_receiver && emulator_control_test_released == 1u);
    return 0;
}
