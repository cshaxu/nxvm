#include "lib/types/types_interface.h"
#include <stdio.h>

#include "test/setup/console_process_interface.h"

lib_i32 main(lib_i32 argc, char **argv)
{
    static const char *const commands[] = {"exit\r"};
    static const char *const markers[] = {""};

    if (argc != 3 || !test_console_process_run(argv[2], argv[1],
            commands, markers,
            sizeof(commands) / sizeof(commands[0]))) return 1;
    printf("MODEL40:MODEL40-CONSOLE-INI:OK\n");
    return 0;
}
