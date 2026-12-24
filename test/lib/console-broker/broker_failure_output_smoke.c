#include "lib/types/test_interface.h"
#include "lib/console-broker/console_interface.h"
int main(void)
{
    lib_console_broker *broker = (lib_console_broker *)1;

    lib_test_assert(lib_console_broker_create(LIB_NULL, LIB_CONSOLE_RAW_EVENTS, &broker) ==
        LIB_STATUS_INVALID_ARGUMENT && broker == LIB_NULL);
    return 0;
}
