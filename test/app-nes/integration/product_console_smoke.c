#include "test/setup/console_process_interface.h"

int main(int argc, char **argv)
{
    const char *const commands[] = {"speed\r", "start\r", "pause\r", "resume\r",
        "stop\r", "rom eject\r", "start\r", "exit\r"};
    const char *const markers[] = {"Speed: standard", "Machine started.", "Machine paused.",
        "Machine resumed.", "Machine stopped.", "Cartridge ejected.",
        "Insert a cartridge before starting.", ""};
    return argc == 3 && test_console_process_run(argv[1], argv[2], commands, markers,
        sizeof(commands) / sizeof(commands[0])) ? 0 : 1;
}
