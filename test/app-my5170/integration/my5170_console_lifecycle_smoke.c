#include "lib/types/types_interface.h"
#include "lib/types/file.h"

#include "test/setup/console_process.h"

lib_i32 main(lib_i32 argc, char **argv)
{
    static const char *const commands[] = {
        "speed turbo\r", "help\r", "info\r", "exit\r"
    };
    static const char *const markers[] = {
        "Speed: turbo", "Control your virtual machine:", "Machine:           ibm-5170-model-339", ""
    };

    if (argc != 3 || !emulator_console_process_run(argv[2], argv[1],
            commands, markers,
            sizeof(commands) / sizeof(commands[0]))) return 1;
    lib_c_printf("MY5170:CONSOLE-INI-LIFECYCLE:OK\n");
    return 0;
}
