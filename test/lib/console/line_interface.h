#ifndef LIB_CONSOLE_TEST_LINE_INTERFACE_H
#define LIB_CONSOLE_TEST_LINE_INTERFACE_H

#include "lib/types/scalar_interface.h"

typedef enum lib_console_test_line_fault {
    LIB_CONSOLE_TEST_LINE_OK,
    LIB_CONSOLE_TEST_LINE_READ_FAILURE,
    LIB_CONSOLE_TEST_LINE_CLOSE_FAILURE
} lib_console_test_line_fault;

/* Borrow one UTF-16 line until the reader and its input are retired. */
void lib_console_test_line_begin(const lib_u16 *line, lib_u32 length, lib_console_test_line_fault fault);
void lib_console_test_line_end(void);

#endif
