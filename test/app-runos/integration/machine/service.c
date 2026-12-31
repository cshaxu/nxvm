#include "lib/types/test_interface.h"
#include "board/profile_interface.h"
#include "machine/probe_interface.h"

void app_runos_test_integration_machine_check_power(x86_core_base_machine_context *machine);
void app_runos_test_integration_machine_check_bar(x86_core_base_machine_context *machine);
void app_runos_test_integration_machine_check_busy(x86_core_base_machine_context *machine);
void app_runos_test_integration_machine_check_wake(x86_core_base_machine_context *machine);

static void app_runos_test_integration_machine_check_service(void (*check)(x86_core_base_machine_context *))
{
    /* Far jump from the reset vector to the fixture at 0000:1000. */
    static const lib_u8 boot[4096] = {[0xff0] = 0xea, 0x00, 0x10, 0x00, 0x00};
    x86_core_base_machine_context *machine;
    lib_test_assert(x86_core_base_machine_neutral_create(&app_runos_board_profile, &machine) == LIB_STATUS_OK);
    lib_test_assert(app_runos_machine_map_probe(machine, boot) == LIB_STATUS_OK);
    check(machine);
    lib_test_assert(x86_core_base_machine_destroy(machine) == LIB_STATUS_OK);
}

int main(int argc, char **argv)
{
    (void)argv;
    if (argc == 2) {
        app_runos_test_integration_machine_check_service(app_runos_test_integration_machine_check_bar);
        return 0;
    }
    app_runos_test_integration_machine_check_service(app_runos_test_integration_machine_check_power);
    app_runos_test_integration_machine_check_service(app_runos_test_integration_machine_check_wake);
    app_runos_test_integration_machine_check_service(app_runos_test_integration_machine_check_busy);
    return 0;
}
