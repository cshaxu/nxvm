#include "../line_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_console_interface.h"

static const lib_u16 *lib_console_win32_test_line;
static lib_u32 lib_console_win32_test_length;
static lib_console_test_line_fault lib_console_win32_test_fault;
static lib_win32_handle lib_console_win32_test_input;

void lib_console_test_line_begin(const lib_u16 *line, lib_u32 length, lib_console_test_line_fault fault)
{
    lib_console_win32_test_line = line;
    lib_console_win32_test_length = length;
    lib_console_win32_test_fault = fault;
}

static lib_win32_bool lib_console_win32_test_read_line(lib_win32_handle input,
    void *buffer, lib_win32_dword capacity, lib_win32_lpdword read, void *control)
{
    const lib_u16 *line = lib_console_win32_test_line;
    (void)control;
    lib_test_assert(line && capacity >= lib_console_win32_test_length);
    lib_console_win32_test_input = input;
    lib_console_win32_test_line = LIB_NULL;
    if (lib_console_win32_test_fault == LIB_CONSOLE_TEST_LINE_READ_FAILURE) return LIB_WIN32_FALSE;
    lib_memory_copy(buffer, line, lib_console_win32_test_length * sizeof(*line));
    *read = lib_console_win32_test_length;
    return LIB_WIN32_TRUE;
}

static lib_win32_bool lib_console_win32_test_close(lib_win32_handle handle)
{
    lib_win32_bool ok = lib_win32_close_handle(handle);
    if (handle != lib_console_win32_test_input) return ok;
    lib_test_assert(ok);
    lib_console_win32_test_input = LIB_NULL;
    return lib_console_win32_test_fault != LIB_CONSOLE_TEST_LINE_CLOSE_FAILURE;
}

void lib_console_test_line_end(void)
{
    lib_test_assert(!lib_console_win32_test_line && !lib_console_win32_test_input);
}

#undef lib_win32_read_console_w
#define lib_win32_read_console_w lib_console_win32_test_read_line
#include "lib/console/win32/reader.c"
#undef lib_win32_close_handle
#define lib_win32_close_handle lib_console_win32_test_close
#include "lib/console/win32/console.c"
