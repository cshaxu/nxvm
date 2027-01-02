#include "emulator/control/control_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/memory_interface.h"

#include "../../lib/console/probe_interface.h"

static emulator_control emulator_control_test_owner;
static lib_bool emulator_control_test_activated;

static void emulator_control_test_receive(void *context, const lib_console_event *event)
{
    lib_test_assert(context == &emulator_control_test_owner);
    if (event->kind == LIB_CONSOLE_EVENT_ACTIVATED) emulator_control_test_activated = LIB_TRUE;
}

static void emulator_control_test_check_output(void)
{
    char text[1100];
    for (lib_size offset = 1017u; offset <= 1024u; ++offset) {
        lib_memory_set(text, 'x', offset);
        lib_text_copy(text + offset, "\xf0\x9f\x8e\xb5\n");
        lib_console_test_probe.used = 0u;
        lib_test_assert(emulator_control_write(&emulator_control_test_owner, text) == LIB_STATUS_OK);
        lib_test_assert(lib_console_test_probe.used == offset + 6u);
        lib_test_assert(lib_memory_compare(lib_console_test_probe.text, text, offset + 4u) == 0);
        lib_test_assert(lib_text_compare(lib_console_test_probe.text + offset + 4u, "\r\n") == 0);
    }
    lib_memory_set(text, 'a', 1020u);
    lib_text_copy(text + 1020u, "\r\n");
    lib_console_test_probe.used = 0u;
    lib_test_assert(emulator_control_write(&emulator_control_test_owner, text) == LIB_STATUS_OK);
    lib_test_assert(lib_text_compare(lib_console_test_probe.text, text) == 0);
    lib_memory_set(text, 0x80, sizeof(text) - 1u);
    text[sizeof(text) - 1u] = '\0';
    lib_console_test_probe.used = 0u;
    lib_test_assert(emulator_control_write(&emulator_control_test_owner, text) == LIB_STATUS_INVALID_ARGUMENT && !lib_console_test_probe.used);
}

int main(void)
{
    lib_console_test_fail_next_create();
    lib_test_assert(emulator_control_initialize(&emulator_control_test_owner, emulator_control_test_receive, &emulator_control_test_owner) == LIB_STATUS_IO_ERROR);
    lib_test_assert(!emulator_control_console(&emulator_control_test_owner));
    lib_test_assert(emulator_control_initialize(&emulator_control_test_owner, emulator_control_test_receive, &emulator_control_test_owner) == LIB_STATUS_OK);
    lib_console *console = emulator_control_console(&emulator_control_test_owner);
    lib_console_broker *broker;
    lib_test_assert(lib_console_broker_create(console, LIB_CONSOLE_COOKED_LINES, &broker) == LIB_STATUS_OK);
    lib_test_assert(emulator_control_test_activated);
    emulator_control_test_check_output();
    lib_console_test_probe.completed = LIB_TRUE;
    for (lib_u32 i = 0; i < 2; ++i) {
        lib_bool completed = LIB_FALSE;
        lib_status status = i ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
        lib_console_test_probe.status = status;
        lib_test_assert(emulator_control_write(&emulator_control_test_owner, "hello") == status);
        lib_test_assert(lib_console_test_probe.used == 5u && lib_text_compare(lib_console_test_probe.text, "hello") == 0);
        lib_test_assert(emulator_control_request_line(&emulator_control_test_owner, broker) == status);
        lib_test_assert(emulator_control_cancel_line(&emulator_control_test_owner, broker, &completed) == status && completed);
    }
    lib_test_assert(lib_console_broker_destroy(broker) == LIB_STATUS_OK);
    lib_console_retain(console);
    emulator_control_dispose(&emulator_control_test_owner);
    lib_test_assert(lib_console_test_detached(console));
    lib_console_release(console);
    return 0;
}
